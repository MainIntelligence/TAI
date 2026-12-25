#pragma once
#include <ctime>
#include <fstream>
#include <map>
#include <memory>
#include <sstream>
#include "Crypt.h"

/******************** IS IT WHO IT SAYS ***********************/
/* A site shows a certificate: its name and key, signed by someone, whose own certificate is signed by someone, up to one of
   the authorities the system trusts (AUTHORITIES). Chain::Ok says why not, "" if all of it holds:
     every signature is by the key above it, every certificate is in its time
     all but the first may sign others (CA, key usage, how many under it)
     the first is for this host (its alternative names; *.a.org is one name under a.org) and for being a site
     nothing in one that must be understood isn't
   Anything out of form is refused: these are bytes from outside (DER, X.509: RFC 5280).
   PROBLEM: one taken back by its authority before its time isn't noticed (no CRL or OCSP) */
namespace net {
using seal::Bytes;
using std::string_view;

struct Der {  //one element: what it is, what's in it, and all its bytes
  uint8_t tag = 0;
  string_view body, whole;
};
struct DerIn {
  string_view s;
  bool bad = false;
  bool More() const { return !bad && !s.empty(); }
  uint8_t Peek() const { return More() ? s[0] : 0; }
  Der Next(int tag = -1) {  //the next, which has to be a tag if one's given
    const auto no = [&]() { bad = true; return Der{}; };
    if (bad || s.size() < 2 || (s[0] & 0x1f) == 0x1f) { return no(); }
    size_t n = uint8_t(s[1]), at = 2;
    if (n >= 0x80) {
      const size_t k = n & 0x7f;
      if (k < 1 || k > 3 || s.size() < 2 + k) { return no(); }
      n = 0;
      for (size_t i = 0; i < k; i++) { n = n << 8 | uint8_t(s[at++]); }
      if (n < 0x80 || (k > 1 && n >> (8 * (k - 1)) == 0)) { return no(); }  //one way to write a length only
    }
    if (s.size() - at < n || (tag >= 0 && uint8_t(s[0]) != tag)) { return no(); }
    const Der d{uint8_t(s[0]), s.substr(at, n), s.substr(0, at + n)};
    s.remove_prefix(at + n);
    return d;
  }
  DerIn In(int tag) { const Der d = Next(tag); return {d.body, bad}; }
};
enum DerTag { BOOL = 1, INT = 2, BITS = 3, OCTETS = 4, OID = 6, UTCTIME = 0x17, TIME = 0x18, SEQ = 0x30, SET = 0x31 };

struct Key {  //one that signs: an RSA number and exponent, or a point on a curve
  bool rsa = false;
  Bytes n, e, point;
  const seal::Curve& On() const { return point.size() == 65 ? seal::Curve::P256() : seal::Curve::P384(); }
  bool Ecdsa(seal::Hash h, string_view text, string_view sig) const {
    if (rsa) { return false; }
    DerIn d{sig};
    DerIn rs = d.In(SEQ);
    const Der r = rs.Next(INT), s = rs.Next(INT);
    if (rs.bad || rs.More() || d.More() || r.body.empty() || s.body.empty() || (r.body[0] & 0x80) || (s.body[0] & 0x80)) { return false; }
    return seal::EcdsaOk(On(), point, seal::Digest(h, text), r.body, s.body);
  }
};

struct Cert {
  Bytes raw;
  string_view signedPart, issuer, subject, sig, alg;  //into raw: never copied without it
  int64_t from = 0, to = 0;
  Key key;
  std::vector<std::string> hosts;
  bool ca = false, signs = true, site = true;  //may sign others' (basic constraints, key usage); may be a site (extended key usage)
  int under = -1;                              //how many between it and a site's, -1 any
  bool strange = false;                        //something in it that must be understood isn't
  std::string err;

  Cert() = default;
  Cert(const Cert&) = delete;
  explicit Cert(string_view der) : raw(der) { if (!Read()) { err = err.empty() ? "a certificate out of form" : err; } }
  static int64_t Time(const Der& d) {  //seconds from 1970, -1 if it's no time
    string_view s = d.body;
    if ((d.tag != UTCTIME || s.size() != 13) && (d.tag != TIME || s.size() != 15)) { return -1; }
    if (s.back() != 'Z' || std::ranges::any_of(s.substr(0, s.size() - 1), [](char c) { return c < '0' || c > '9'; })) { return -1; }
    auto two = [&](size_t i) { return (s[i] - '0') * 10 + s[i + 1] - '0'; };
    int64_t y = d.tag == TIME ? two(0) * 100 + two(2) : two(0) + (two(0) < 50 ? 2000 : 1900);
    s.remove_prefix(d.tag == TIME ? 4 : 2);
    const int mo = two(0), da = two(2), h = two(4), mi = two(6), se = two(8);
    if (mo < 1 || mo > 12 || da < 1 || da > 31 || h > 23 || mi > 59 || se > 60) { return -1; }
    y -= mo <= 2;  //days from 1970, years starting in March so a leap day is last
    const int64_t era = y / 400, yoe = y - era * 400, doy = (153 * (mo + (mo > 2 ? -3 : 9)) + 2) / 5 + da - 1, doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
    return (era * 146097 + doe - 719468) * 86400 + h * 3600 + mi * 60 + se;
  }
  bool Read() {
    DerIn all{raw};
    DerIn c = all.In(SEQ);
    const Der t = c.Next(SEQ), a = c.Next(SEQ), b = c.Next(BITS);
    if (c.bad || c.More() || all.More() || b.body.empty() || b.body[0]) { return false; }
    signedPart = t.whole;
    alg = a.whole;
    sig = b.body.substr(1);
    DerIn s{t.body};
    DerIn v = s.In(0xa0);
    if (v.Next(INT).body != "\2" || v.More()) { err = "a certificate of an old kind"; return false; }
    s.Next(INT);
    const Der a2 = s.Next(SEQ);
    issuer = s.Next(SEQ).whole;
    DerIn w = s.In(SEQ);
    from = Time(w.Next());
    to = Time(w.Next());
    subject = s.Next(SEQ).whole;
    DerIn k = s.In(SEQ);
    if (s.bad || w.bad || w.More() || from < 0 || to < 0 || a2.whole != a.whole) { return false; }
    if (!ReadKey(k)) { return false; }
    while (s.More()) { const Der x = s.Next(); if (x.tag == 0xa3) { DerIn e{x.body}; if (!ReadMore(e)) { return false; } } else if (x.tag != 0x81 && x.tag != 0x82) { return false; } }
    return !s.bad;
  }
  bool ReadKey(DerIn& k) {
    DerIn a = k.In(SEQ);
    const Der kind = a.Next(OID), b = k.Next(BITS);
    if (k.bad || k.More() || a.bad || b.body.empty() || b.body[0]) { return false; }
    if (kind.body == string_view("\x2a\x86\x48\x86\xf7\x0d\x01\x01\x01")) {
      DerIn r{b.body.substr(1)};
      DerIn ne = r.In(SEQ);
      key.rsa = true;
      key.n = ne.Next(INT).body;
      key.e = ne.Next(INT).body;
      return !ne.bad && !ne.More() && !r.More() && !key.n.empty() && !key.e.empty();
    }
    const Der on = a.Next(OID);
    key.point = b.body.substr(1);
    const bool p256 = on.body == string_view("\x2a\x86\x48\xce\x3d\x03\x01\x07"), p384 = on.body == string_view("\x2b\x81\x04\x00\x22", 5);
    if (a.bad || kind.body != string_view("\x2a\x86\x48\xce\x3d\x02\x01") || (p256 && key.point.size() != 65) || (p384 && key.point.size() != 97) || (!p256 && !p384)) { err = "a certificate with a key of a kind I can't check"; return false; }
    return true;
  }
  bool ReadMore(DerIn& x) {  //what else it says of itself: each part a kind, whether it must be understood, and its bytes
    DerIn l = x.In(SEQ);
    std::vector<string_view> had;
    while (l.More()) {
      DerIn e = l.In(SEQ);
      const string_view id = e.Next(OID).body;
      const bool must = e.Peek() == BOOL && e.Next(BOOL).body != string_view("\0", 1);
      DerIn d = e.In(OCTETS);
      if (e.bad || e.More() || std::ranges::find(had, id) != had.end()) { return false; }
      had.push_back(id);
      const int n = id.size() == 3 && id.starts_with("\x55\x1d") ? uint8_t(id[2]) : -1;
      if (n == 19) {  //may it sign others?
        DerIn b = d.In(SEQ);
        if (b.Peek() == BOOL) { ca = b.Next(BOOL).body != string_view("\0", 1); }
        if (b.Peek() == INT) { const string_view u = b.Next(INT).body; if (u.size() != 1 || u[0] < 0) { return false; } under = u[0]; }
        if (b.bad || b.More()) { return false; }
      }
      else if (n == 15) { const string_view u = d.Next(BITS).body; if (u.size() < 2) { return false; } signs = u[1] & 0x04; }
      else if (n == 37) {
        DerIn u = d.In(SEQ);
        site = false;
        while (u.More()) { const string_view o = u.Next(OID).body; site |= o == string_view("\x2b\x06\x01\x05\x05\x07\x03\x01") || o == string_view("\x55\x1d\x25\x00", 4); }
        if (u.bad) { return false; }
      }
      else if (n == 17) {
        DerIn u = d.In(SEQ);
        while (u.More()) { const Der h = u.Next(); if (h.tag == 0x82) { hosts.push_back(std::string(h.body)); } }
        if (u.bad) { return false; }
      }
      else { strange |= must || n == 30; continue; }  //30: names it may only sign for. What isn't looked at isn't trusted
      if (d.bad || d.More()) { return false; }
    }
    return !l.bad && !x.More();
  }
  bool For(string_view host) const {
    auto low = [](string_view s) { std::string o(s); for (char& c : o) { if (c >= 'A' && c <= 'Z') { c |= 32; } } return o; };
    const std::string h = low(host);
    return std::ranges::any_of(hosts, [&](const std::string& x) {
      const std::string s = low(x);
      if (s == h) { return true; }
      const size_t dot = h.find('.');
      return s.starts_with("*.") && s.find('.', 2) != std::string::npos && s.find('*', 1) == std::string::npos && dot != std::string::npos && dot > 0 && h.substr(dot) == s.substr(1);
    });
  }
  //Is it signed by the holder of k?
  bool SignedBy(const Key& k) const {
    using seal::Hash;
    DerIn a{alg};
    DerIn in = a.In(SEQ);
    const string_view id = in.Next(OID).body;
    if (in.bad) { return false; }
    if (id.size() == 8 && id.starts_with("\x2a\x86\x48\xce\x3d\x04\x03") && !in.More()) { return id[7] >= 2 && id[7] <= 4 && k.Ecdsa(id[7] == 2 ? Hash::S256 : id[7] == 3 ? Hash::S384 : Hash::S512, signedPart, sig); }
    if (id.size() == 9 && id.starts_with("\x2a\x86\x48\x86\xf7\x0d\x01\x01") && k.rsa) { return id[8] >= 11 && id[8] <= 13 && seal::RsaOk(k.n, k.e, id[8] == 11 ? Hash::S256 : id[8] == 12 ? Hash::S384 : Hash::S512, signedPart, sig); }
    return false;  //older hashes can be forged
  }
};

struct Authorities {  //who's trusted to say who's who
  static constexpr const char* AT[] = {"/etc/ssl/certs/ca-certificates.crt", "/etc/pki/tls/certs/ca-bundle.crt", "/etc/ssl/cert.pem"};  //where systems keep them
  std::multimap<Bytes, std::unique_ptr<Cert>, std::less<>> by;  //by its name
  static Bytes Base64(string_view s) {
    Bytes o;
    uint32_t v = 0;
    int have = 0;
    for (char c : s) {
      const int x = c >= 'A' && c <= 'Z' ? c - 'A' : c >= 'a' && c <= 'z' ? c - 'a' + 26 : c >= '0' && c <= '9' ? c - '0' + 52 : c == '+' ? 62 : c == '/' ? 63 : -1;
      if (x < 0) { continue; }
      v = v << 6 | x;
      if ((have += 6) >= 8) { have -= 8; o += char(v >> have); }
    }
    return o;
  }
  void Add(string_view pem) {
    constexpr string_view A = "-----BEGIN CERTIFICATE-----", Z = "-----END CERTIFICATE-----";
    for (size_t a = 0, z; (a = pem.find(A, a)) != string_view::npos && (z = pem.find(Z, a)) != string_view::npos; a = z) {
      auto c = std::make_unique<Cert>(Base64(pem.substr(a + A.size(), z - a - A.size())));
      if (c->err.empty()) { const Bytes n(c->subject); by.emplace(n, std::move(c)); }  //one with a kind of key I can't check vouches for no one
    }
  }
  bool Load() {
    for (const char* f : AT) { if (std::ifstream in(f); in) { std::stringstream ss; ss << in.rdbuf(); Add(ss.str()); if (!by.empty()) { return true; } } }
    return false;
  }
};

struct Chain {
  std::vector<std::unique_ptr<Cert>> certs;  //as shown: the site's first, then any that help
  static constexpr int MOST = 10, TRIES = 40;
  int tries = 0;
  bool Add(string_view der) { certs.push_back(std::make_unique<Cert>(der)); return certs.size() <= MOST; }
  std::string Ok(string_view host, const Authorities& trusted, int64_t now) {
    if (certs.empty()) { return "it showed no certificate"; }
    const Cert& c = *certs[0];
    if (!c.err.empty()) { return c.err; }
    if (c.strange) { return "its certificate says something I don't understand and must"; }
    if (!c.For(host)) { return "its certificate isn't for " + std::string(host); }
    if (!c.site) { return "its certificate isn't for a site"; }
    if (now < c.from || now > c.to) { return "its certificate is out of its time"; }
    std::vector<bool> used(certs.size());
    used[0] = true;
    tries = 0;
    return Up(c, 0, used, trusted, now) ? "" : "no one I trust says it's " + std::string(host);
  }
  static bool May(const Cert& c, int under, int64_t now) { return c.err.empty() && !c.strange && c.ca && c.signs && (c.under < 0 || under <= c.under) && now >= c.from && now <= c.to; }
  bool Up(const Cert& c, int under, std::vector<bool>& used, const Authorities& trusted, int64_t now) {  //under: how many are between c and the site
    for (auto [i, e] = trusted.by.equal_range(c.issuer); i != e; ++i) { if (May(*i->second, under, now) && ++tries < TRIES && c.SignedBy(i->second->key)) { return true; } }
    for (size_t k = 0; k < certs.size(); k++) {
      const Cert& u = *certs[k];
      if (used[k] || !May(u, under, now) || u.subject != c.issuer || ++tries >= TRIES || !u.site || !c.SignedBy(u.key)) { continue; }
      used[k] = true;
      if (Up(u, under + 1, used, trusted, now)) { return true; }
      used[k] = false;
    }
    return false;
  }
};
}
