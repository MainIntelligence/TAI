#pragma once
#include <cerrno>
#include <chrono>
#include <functional>
#include <fcntl.h>
#include <netdb.h>
#include <poll.h>
#include <sys/socket.h>
#include <unistd.h>
#include "Cert.h"

/******************** THE NETWORK ***********************/
/* From the socket up, in parts that can be used apart:
     Wire     bytes there and back, by a time: a socket (Dial), or anything given for one (the tests: what was once heard)
     Tls      a private, checked connection over a wire (TLS 1.3, RFC 8446: this side is who connects)
     Http     asks for a page over one, and reads the answer
     Get      all three: an https address' text
   All that comes in is from outside: every length is checked, everything has a most (Limits), and one thing out of order ends it.
   PROBLEM: TLS 1.3 with X25519 and ChaCha20-Poly1305 only: a site with neither can't be talked to
   PROBLEM: finding a host's address waits as long as the system does */
namespace net {
using Clock = std::chrono::steady_clock;

struct Limits {
  int seconds = 20;
  size_t body = 5 << 20, head = 64 << 10;
};

/******************** WIRES ***********************/
struct Wire {
  std::function<bool(string_view)> send;       //all of it, or false
  std::function<long(char*, size_t)> take;     //some, 0 at the end, -1 if it failed
  std::function<void()> close = []() {};
};
struct Socket {
  int fd = -1;
  Clock::time_point by;
  Socket() = default;
  Socket(const Socket&) = delete;
  ~Socket() { Close(); }
  void Close() { if (fd >= 0) { ::close(fd); } fd = -1; }
  bool Wait(short what) const {
    for (;;) {
      const auto left = std::chrono::duration_cast<std::chrono::milliseconds>(by - Clock::now()).count();
      if (left <= 0) { return false; }
      pollfd p{fd, what, 0};
      const int r = ::poll(&p, 1, int(left));
      if (r > 0) { return true; }
      if (r == 0 || errno != EINTR) { return false; }
    }
  }
  bool Open(const std::string& host, const std::string& port, std::string& err) {
    addrinfo want{}, *all = nullptr;
    want.ai_socktype = SOCK_STREAM;
    want.ai_flags = AI_ADDRCONFIG;
    if (::getaddrinfo(host.c_str(), port.c_str(), &want, &all) || !all) { err = "can't find " + host; return false; }
    for (const addrinfo* a = all; a && fd < 0; a = a->ai_next) {
      fd = ::socket(a->ai_family, SOCK_STREAM | SOCK_NONBLOCK | SOCK_CLOEXEC, 0);
      if (fd < 0) { continue; }
      if (::connect(fd, a->ai_addr, a->ai_addrlen) == 0) { break; }
      int e = errno;
      socklen_t n = sizeof e;
      if (e != EINPROGRESS || !Wait(POLLOUT) || ::getsockopt(fd, SOL_SOCKET, SO_ERROR, &e, &n) || e) { Close(); }
    }
    ::freeaddrinfo(all);
    if (fd < 0) { err = "can't reach " + host; }
    return fd >= 0;
  }
  bool Send(string_view s) {
    while (!s.empty()) {
      const ssize_t n = ::send(fd, s.data(), s.size(), MSG_NOSIGNAL);
      if (n > 0) { s.remove_prefix(n); continue; }
      if (errno == EINTR) { continue; }
      if ((errno != EAGAIN && errno != EWOULDBLOCK) || !Wait(POLLOUT)) { return false; }
    }
    return true;
  }
  long Take(char* p, size_t n) {
    for (;;) {
      if (Clock::now() >= by) { return -1; }  //one that sends a byte at a time doesn't get longer
      const ssize_t k = ::recv(fd, p, n, 0);
      if (k >= 0) { return k; }
      if (errno == EINTR) { continue; }
      if ((errno != EAGAIN && errno != EWOULDBLOCK) || !Wait(POLLIN)) { return -1; }
    }
  }
};
//A wire to host, for seconds from now
inline bool Dial(const std::string& host, const std::string& port, int seconds, Wire& w, std::string& err) {
  auto s = std::make_shared<Socket>();
  s->by = Clock::now() + std::chrono::seconds(seconds);
  if (!s->Open(host, port, err)) { return false; }
  w.send = [s](string_view b) { return s->Send(b); };
  w.take = [s](char* p, size_t n) { return s->Take(p, n); };
  w.close = [s]() { s->Close(); };
  return true;
}

/******************** TLS ***********************/
struct Tls {
  enum { CHANGE = 20, ALERT = 21, HANDSHAKE = 22, DATA = 23 };                                      //kinds of record
  enum { HELLO = 1, HELLO_BACK = 2, TICKET = 4, EXTRAS = 8, CERTS = 11, PROOF = 15, FINISHED = 20, NEWKEY = 24 };  //kinds of message
  static constexpr size_t MOST = 1 << 14, MOST_HAND = 1 << 17;
  static constexpr int MOST_NOTES = 64;  //records with nothing in them, tickets and new keys in a row: more is someone wasting our time
  struct Way {  //one direction's key, and how many records it has sealed
    Bytes secret, key, iv;
    uint64_t n = 0;
    bool on = false;
    void Set(const Bytes& s) { secret = s; key = Label(s, "key", "", 32); iv = Label(s, "iv", "", 12); n = 0; on = true; }
    Bytes Nonce() { Bytes o = iv; for (int i = 0; i < 8; i++) { o[11 - i] ^= char(n >> (8 * i)); } n++; return o; }
  };
  Wire& wire;
  std::function<bool(uint8_t*, size_t)> random = seal::Random;  //the tests: known ones
  std::string err;
  Way out, in;
  Bytes hand, said, plain, got;  //messages not whole yet; all said in the handshake; text for the reader; bytes off the wire
  bool ready = false, ended = false;
  int notes = 0;

  explicit Tls(Wire& w) : wire(w) {}
  bool No(const std::string& why) { if (err.empty()) { err = why; } return false; }
  static Bytes Label(string_view secret, const std::string& label, string_view with, int n) {
    Bytes i;
    seal::PutBe(i, n, 2);
    i += char(6 + label.size());
    i += "tls13 " + label;
    i += char(with.size());
    i += with;
    return seal::Expand(secret, i, n);
  }
  static Bytes Sized(const Bytes& s, int n) { Bytes o; seal::PutBe(o, s.size(), n); return o + s; }

  //Reads fields one after another; bad once something isn't there
  struct In {
    string_view s;
    bool bad = false;
    string_view Take(size_t n) { if (s.size() < n) { bad = true; s = {}; return {}; } const string_view r = s.substr(0, n); s.remove_prefix(n); return r; }
    uint32_t Num(int n) { uint32_t v = 0; for (char c : Take(n)) { v = v << 8 | uint8_t(c); } return v; }
    In Part(int n) { const uint32_t k = Num(n); return {Take(k), bad}; }
    bool Done() const { return !bad && s.empty(); }
  };

  /******************** RECORDS ***********************/
  bool Fill(size_t n) {
    char b[8192];
    while (got.size() < n) {
      const long k = wire.take(b, sizeof b);
      if (k == 0) { ended = true; return No("it hung up"); }
      if (k < 0) { return No("it took too long, or the connection broke"); }
      got.append(b, k);
    }
    return true;
  }
  bool Put(int kind, string_view s) {
    while (true) {
      const string_view p = s.substr(0, std::min(s.size(), MOST));
      Bytes h{char(kind), 3, 3};
      if (out.on) {
        h[0] = DATA;
        seal::PutBe(h, p.size() + 17, 2);
        if (!wire.send(h + seal::Seal(out.key, out.Nonce(), h, Bytes(p) + char(kind)))) { return No("the connection broke"); }
      } else {
        seal::PutBe(h, p.size(), 2);
        if (!wire.send(h + Bytes(p))) { return No("the connection broke"); }
      }
      s.remove_prefix(p.size());
      if (s.empty()) { return true; }
    }
  }
  //The next record, opened: its kind, 0 if there's none
  int Record(Bytes& body) {
    for (;;) {
      if (!Fill(5)) { return 0; }
      int kind = uint8_t(got[0]);
      const size_t n = uint8_t(got[3]) << 8 | uint8_t(got[4]);
      if (kind < CHANGE || kind > DATA || got[1] != 3 || n > MOST + (in.on ? 256 : 0)) { No("it doesn't talk TLS 1.3"); return 0; }
      if (!Fill(5 + n)) { return 0; }
      const Bytes head = got.substr(0, 5);
      body = got.substr(5, n);
      got.erase(0, 5 + n);
      if (kind == CHANGE && !ready) {  //a word of older TLS, said for machines between that expect it
        if (body != "\1" || said.empty() || ++notes > MOST_NOTES) { No("it said something out of place"); return 0; }
        continue;
      }
      if (in.on) {
        if (kind != DATA) { No("it said something out of place"); return 0; }
        Bytes p;
        if (!seal::Open(in.key, in.Nonce(), head, body, p)) { No("something was changed on the way"); return 0; }
        while (!p.empty() && !p.back()) { p.pop_back(); }
        if (p.empty() || p.size() > MOST + 1) { No("it said something out of place"); return 0; }
        kind = uint8_t(p.back());
        p.pop_back();
        body = p;
      } else if (kind == DATA) { No("it said something out of place"); return 0; }
      if (body.empty() && kind != DATA) { No("it said nothing"); return 0; }
      if (kind == ALERT) {
        ended = body.size() == 2 && body[1] == 0 && in.on;  //a goodbye; anything else is a complaint
        if (!ended) { No("it refused (alert " + std::to_string(body.size() == 2 ? uint8_t(body[1]) : -1) + ")"); }
        return 0;
      }
      return kind;
    }
  }
  //The next handshake message whole: its kind, 0 if there's none
  int Message(Bytes& m) {
    for (;;) {
      if (hand.size() >= 4) {
        const size_t n = 4 + (size_t(uint8_t(hand[1])) << 16 | uint8_t(hand[2]) << 8 | uint8_t(hand[3]));
        if (n > MOST_HAND) { No("it said too much"); return 0; }
        if (hand.size() >= n) { m = hand.substr(0, n); hand.erase(0, n); return uint8_t(m[0]); }
      }
      Bytes b;
      const int k = Record(b);
      if (!k) { No("it hung up"); return 0; }
      if (k != HANDSHAKE) { No("it said something out of place"); return 0; }
      hand += b;
    }
  }

  /******************** THE HANDSHAKE ***********************/
  bool Shake(const std::string& host, const Authorities& trusted, int64_t now) {
    uint8_t r[96];
    if (!random(r, sizeof r)) { return No("the system has no random numbers"); }
    const Bytes rnd(reinterpret_cast<char*>(r), 32), session(reinterpret_cast<char*>(r) + 32, 32);
    Bytes secret(reinterpret_cast<char*>(r) + 64, 32);
    auto ext = [](int id, const Bytes& b) { Bytes o; seal::PutBe(o, id, 2); return o + Sized(b, 2); };
    const Bytes extras = ext(0, Sized(Bytes(1, 0) + Sized(host, 2), 2)) + ext(10, Sized(Bytes("\0\x1d", 2), 2)) + ext(16, Sized(Sized("http/1.1", 1), 2)) +
                         ext(13, Sized("\4\3\5\3\x8\4\x8\5\x8\6\4\1\5\1\6\1", 2)) + ext(43, "\2\3\4") + ext(51, Sized(Bytes("\0\x1d", 2) + Sized(seal::Shown(secret), 2), 2));
    const Bytes hello = Bytes("\3\3") + rnd + Sized(session, 1) + Sized("\x13\3", 2) + Bytes("\1\0", 2) + Sized(extras, 2);
    said = Bytes(1, HELLO) + Sized(hello, 3);
    if (!Put(HANDSHAKE, said)) { return false; }

    Bytes m;
    if (Message(m) != HELLO_BACK) { return No("it doesn't talk TLS 1.3"); }
    In h{string_view(m).substr(4)};
    const uint32_t ver = h.Num(2);
    const Bytes theirs(h.Take(32));
    const string_view sess = h.Part(1).s;
    const uint32_t suite = h.Num(2), none = h.Num(1);
    In xs = h.Part(2);
    if (!h.Done() || ver != 0x303 || sess != session || none) { return No("it doesn't talk TLS 1.3"); }
    if (theirs == seal::Sha256("HelloRetryRequest") || suite != 0x1303) { return No("it wants another kind of key than I have"); }
    Bytes point;
    bool three = false;
    while (!xs.bad && !xs.s.empty()) {
      const uint32_t id = xs.Num(2);
      In x = xs.Part(2);
      if (id == 43) { three = x.Num(2) == 0x304 && x.Done(); }
      else if (id == 51) { const uint32_t g = x.Num(2); point = x.Part(2).s; if (g != 0x1d || !x.Done()) { return No("it wants another kind of key than I have"); } }
      else { return No("it said something out of place"); }
    }
    if (xs.bad || !three) { return No("it doesn't talk TLS 1.3"); }
    const Bytes both = seal::X25519(secret, point);
    secret.assign(32, 0);
    if (both.empty() || !hand.empty()) { return No("it said something out of place"); }
    said += m;

    const Bytes zero(32, 0), nothing = seal::Sha256("");
    const Bytes early = seal::Hmac(zero, zero), mid = seal::Hmac(Label(early, "derived", nothing, 32), both), so = seal::Sha256(said);
    const Bytes mine = Label(mid, "c hs traffic", so, 32), its = Label(mid, "s hs traffic", so, 32);
    in.Set(its);

    if (Message(m) != EXTRAS) { return No("it said something out of place"); }
    said += m;
    if (Message(m) != CERTS) { return No("it wants to know who I am, or said something out of place"); }
    In c{string_view(m).substr(4)};
    if (!c.Part(1).s.empty()) { return No("it said something out of place"); }
    In list = c.Part(3);
    Chain chain;
    while (!list.bad && !list.s.empty()) { const string_view d = list.Part(3).s; list.Part(2); if (!list.bad && !chain.Add(d)) { return No("it showed too many certificates"); } }
    if (list.bad || !c.Done()) { return No("it said something out of place"); }
    if (const std::string w = chain.Ok(host, trusted, now); !w.empty()) { return No(w); }
    said += m;

    if (Message(m) != PROOF) { return No("it said something out of place"); }
    In p{string_view(m).substr(4)};
    const uint32_t how = p.Num(2);
    const string_view sig = p.Part(2).s;
    const Bytes text = Bytes(64, ' ') + "TLS 1.3, server CertificateVerify" + Bytes(1, 0) + seal::Sha256(said);
    const Key& k = chain.certs[0]->key;
    using seal::Hash;
    const bool ok = p.Done() && (how == 0x403   ? k.point.size() == 65 && k.Ecdsa(Hash::S256, text, sig)
                                 : how == 0x503 ? k.point.size() == 97 && k.Ecdsa(Hash::S384, text, sig)
                                 : how >= 0x804 && how <= 0x806 ? k.rsa && seal::PssOk(k.n, k.e, how == 0x804 ? Hash::S256 : how == 0x805 ? Hash::S384 : Hash::S512, text, sig) : false);
    if (!ok) { return No("it can't show the certificate is its own"); }
    said += m;

    if (Message(m) != FINISHED) { return No("it said something out of place"); }
    if (!seal::Same(string_view(m).substr(4), seal::Hmac(Label(its, "finished", "", 32), seal::Sha256(said))) || !hand.empty()) { return No("something was changed on the way"); }
    said += m;
    const Bytes master = seal::Hmac(Label(mid, "derived", nothing, 32), zero), all = seal::Sha256(said);
    if (!Put(CHANGE, "\1")) { return false; }
    out.Set(mine);
    if (!Put(HANDSHAKE, Bytes(1, FINISHED) + Sized(seal::Hmac(Label(mine, "finished", "", 32), all), 3))) { return false; }
    out.Set(Label(master, "c ap traffic", all, 32));
    in.Set(Label(master, "s ap traffic", all, 32));
    said.clear();
    return ready = true;
  }

  /******************** TALKING ***********************/
  bool Send(string_view s) { return ready && Put(DATA, s); }
  //More of what it says, onto s. false at the end: a goodbye (ended, no err), or something wrong
  bool Read(Bytes& s) {
    while (ready) {
      Bytes b;
      const int k = Record(b);
      if (k == DATA) { if (b.empty()) { if (++notes > MOST_NOTES) { return No("it said nothing, over and over"); } continue; } notes = 0; s += b; return true; }
      if (k != HANDSHAKE) { return false; }
      hand += b;
      if (hand.size() > MOST_HAND || ++notes > MOST_NOTES) { return No("it said too much"); }
      while (hand.size() >= 4) {
        const size_t n = 4 + (size_t(uint8_t(hand[1])) << 16 | uint8_t(hand[2]) << 8 | uint8_t(hand[3]));
        if (hand.size() < n) { break; }
        const Bytes m = hand.substr(0, n);
        hand.erase(0, n);
        if (m[0] == TICKET) { continue; }  //for coming back sooner: not used
        if (m[0] != NEWKEY || n != 5 || uint8_t(m[4]) > 1 || !hand.empty()) { return No("it said something out of place"); }
        in.Set(Label(in.secret, "traffic upd", "", 32));
        if (m[4]) { if (!Put(HANDSHAKE, Bytes("\x18\0\0\1\0", 5))) { return false; } out.Set(Label(out.secret, "traffic upd", "", 32)); }
      }
    }
    return false;
  }
  void Bye() { if (ready) { Put(ALERT, Bytes("\1\0", 2)); } wire.close(); }
};

/******************** HTTP ***********************/
struct Answer {
  int status = 0;     //0: there was none, err says why
  std::string err, body;
  std::map<std::string, std::string> head;  //names in small letters
  bool Ok() const { return status == 200 && err.empty(); }
  std::string Head(const std::string& k) const { const auto i = head.find(k); return i == head.end() ? "" : i->second; }
};
//Asks host for path over wire. as: how this program names itself
inline Answer Ask(Wire& w, const std::string& host, const std::string& path, const std::string& as, const Authorities& trusted, int64_t now, const Limits& lim = {}, std::function<bool(uint8_t*, size_t)> random = seal::Random) {
  Answer a;
  auto no = [&](const std::string& why) { a.err = why; a.body.clear(); w.close(); return a; };
  if (std::ranges::any_of(path + host + as, [](unsigned char c) { return c < 32 || c > 126; }) || (path + host).contains(' ') || !path.starts_with("/")) { return no("that isn't an address"); }  //nothing that could end a line
  Tls t(w);
  t.random = random;
  if (!t.Shake(host, trusted, now)) { return no(t.err); }
  if (!t.Send("GET " + path + " HTTP/1.1\r\nHost: " + host + "\r\nUser-Agent: " + as + "\r\nAccept-Encoding: identity\r\nConnection: close\r\n\r\n")) { return no(t.err); }
  Bytes s;
  size_t end;
  for (;;) {
    while ((end = s.find("\r\n\r\n")) == Bytes::npos) { if (s.size() > lim.head) { return no("its answer starts with too much"); } if (!t.Read(s)) { return no(t.err.empty() ? "it hung up" : t.err); } }
    if (end > lim.head) { return no("its answer starts with too much"); }
    if ((!s.starts_with("HTTP/1.1 ") && !s.starts_with("HTTP/1.0 ")) || s.size() < 12) { return no("its answer isn't HTTP"); }
    a.status = 0;
    for (int i = 9; i < 12; i++) { if (s[i] < '0' || s[i] > '9') { return no("its answer isn't HTTP"); } a.status = a.status * 10 + s[i] - '0'; }
    if (a.status >= 200) { break; }
    s.erase(0, end + 4);  //100: wait, there's more
    if (++t.notes > Tls::MOST_NOTES) { return no("its answer isn't HTTP"); }
  }
  for (size_t i = s.find("\r\n") + 2; i < end;) {
    const size_t e = s.find("\r\n", i), c = s.find(':', i);
    if (c == Bytes::npos || c > e) { return no("its answer isn't HTTP"); }
    std::string k = s.substr(i, c - i), v = s.substr(c + 1, e - c - 1);
    for (char& x : k) { if (x >= 'A' && x <= 'Z') { x |= 32; } }
    while (!v.empty() && (v[0] == ' ' || v[0] == '\t')) { v.erase(0, 1); }
    while (!v.empty() && (v.back() == ' ' || v.back() == '\t')) { v.pop_back(); }
    if (a.head.contains(k) && (k == "content-length" || k == "transfer-encoding")) { return no("its answer says two lengths"); }
    a.head[k] = v;
    i = e + 2;
  }
  s.erase(0, end + 4);
  auto more = [&]() { return s.size() <= lim.body + lim.head && t.Read(s); };
  auto cut = [&]() { return no(!t.err.empty() ? t.err : s.size() > lim.body ? "it's too long" : "it was cut off"); };
  if (const std::string te = a.Head("transfer-encoding"); !te.empty()) {
    if (te != "chunked") { return no("its answer is packed some way I can't open"); }
    for (;;) {
      size_t e;
      while ((e = s.find("\r\n")) == Bytes::npos) { if (s.size() > 4096) { return no("its answer isn't HTTP"); } if (!more()) { return cut(); } }
      size_t n = 0, i = 0;
      for (; i < e && std::isxdigit((unsigned char)s[i]); i++) { if (n > lim.body) { return no("it's too long"); } n = n * 16 + (s[i] <= '9' ? s[i] - '0' : (s[i] | 32) - 'a' + 10); }
      if (!i || (i < e && s[i] != ';' && s[i] != ' ')) { return no("its answer isn't HTTP"); }
      if (a.body.size() + n > lim.body) { return no("it's too long"); }
      if (!n) { break; }  //what may follow the last piece isn't used
      while (s.size() < e + 2 + n + 2) { if (!more()) { return cut(); } }
      if (s.compare(e + 2 + n, 2, "\r\n")) { return no("its answer isn't HTTP"); }
      a.body.append(s, e + 2, n);
      s.erase(0, e + 2 + n + 2);
    }
  } else if (const std::string cl = a.Head("content-length"); !cl.empty()) {
    if (cl.size() > 12 || std::ranges::any_of(cl, [](char c) { return c < '0' || c > '9'; })) { return no("its answer isn't HTTP"); }
    const size_t n = std::stoull(cl);
    if (n > lim.body) { return no("it's too long"); }
    while (s.size() < n) { if (!more()) { return cut(); } }
    a.body = s.substr(0, n);
  } else {
    while (more()) {}
    if (!t.err.empty() || !t.ended || s.size() > lim.body) { return cut(); }  //only a goodbye says that was all of it
    a.body = s;
  }
  if (const std::string ce = a.Head("content-encoding"); !ce.empty() && ce != "identity") { return no("its answer is packed some way I can't open"); }
  t.Bye();
  return a;
}
//An https address' answer. Only https, on its own port, and never sent on elsewhere (a 301 is given as it is)
inline Answer Get(const std::string& url, const std::string& as, const Limits& lim = {}, const Authorities* trust = nullptr, const std::string& port = "443", const std::string& at = "") {
  Answer a;
  if (!url.starts_with("https://")) { a.err = "that isn't an https address"; return a; }
  const size_t sl = url.find('/', 8);
  const std::string host = url.substr(8, sl == std::string::npos ? sl : sl - 8), path = sl == std::string::npos ? "/" : url.substr(sl);
  if (host.empty() || host.size() > 253 || std::ranges::any_of(host, [](unsigned char c) { return !std::isalnum(c) && c != '-' && c != '.'; })) { a.err = "that isn't an address"; return a; }
  static Authorities& system = *new Authorities;  //never gone: an errand may still be out when the program ends (Errand.h)
  if (!trust) { if (system.by.empty() && !system.Load()) { a.err = "this system has no list of who to trust"; return a; } trust = &system; }
  Wire w;
  if (!Dial(at.empty() ? host : at, port, lim.seconds, w, a.err)) { return a; }
  return Ask(w, host, path, as, *trust, std::time(nullptr), lim);
}
}
