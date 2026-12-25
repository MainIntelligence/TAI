#pragma once
#include <algorithm>
#include <array>
#include <bit>
#include <cstdint>
#include <cstring>
#include <string>
#include <string_view>
#include <vector>
#include <sys/random.h>

/******************** SEALING AND SIGNING ***********************/
/* What a private, checked connection is made of (Net.h TLS), each by its standard:
     Sha256 Sha512 Sha384   a short digest no one can make another text for (FIPS 180-4)
     Hmac Expand            keys from a secret (RFC 2104, RFC 5869)
     Seal Open              ChaCha20-Poly1305: hidden, and any change to it noticed (RFC 8439)
     X25519                 a secret two make in the open (RFC 7748)
     EcdsaOk RsaOk PssOk    is this signature by the holder of that key? (FIPS 186-5, RFC 8017)
   Only ever the caller's side of a connection, so no key of ours lasts longer than one: what only checks what's public
   (signatures) may take a time that depends on it, the rest doesn't.
   PROBLEM: checked against the standards' examples and OpenSSL, but no expert has reviewed it: for public pages, not for
   passwords or private mail
   PROBLEM: no AES: a site that has only that can't be talked to */
namespace seal {
using Bytes = std::string;  //any bytes
inline uint32_t Be32(const uint8_t* p) { return uint32_t(p[0]) << 24 | uint32_t(p[1]) << 16 | uint32_t(p[2]) << 8 | p[3]; }
inline uint32_t Le32(const uint8_t* p) { return uint32_t(p[3]) << 24 | uint32_t(p[2]) << 16 | uint32_t(p[1]) << 8 | p[0]; }
inline uint64_t Le64(const uint8_t* p) { return uint64_t(Le32(p + 4)) << 32 | Le32(p); }
inline const uint8_t* U8(std::string_view s) { return reinterpret_cast<const uint8_t*>(s.data()); }
inline void PutBe(Bytes& o, uint64_t v, int n) { for (int i = n - 1; i >= 0; i--) { o += char(v >> (8 * i)); } }
//Same bytes, in a time that doesn't say where they differ
inline bool Same(std::string_view a, std::string_view b) {
  if (a.size() != b.size()) { return false; }
  uint8_t d = 0;
  for (size_t i = 0; i < a.size(); i++) { d |= a[i] ^ b[i]; }
  return d == 0;
}
//n bytes no one can guess, from the system; false if it has none
inline bool Random(uint8_t* p, size_t n) {
  while (n) {
    const ssize_t k = getrandom(p, n, 0);
    if (k <= 0) { return false; }
    p += k;
    n -= k;
  }
  return true;
}

/******************** DIGESTS ***********************/
//The constants are the first bits of the roots of the first primes: worked out here, not copied. root: 2 or 3
constexpr uint64_t RootBits(int prime, int root) {  //the 64 bits after the point of prime^(1/root)
  unsigned __int128 lo = 0, hi = (unsigned __int128)20 << 64;  //x, 64 bits after the point; no prime here has a root over 20
  auto over = [&](unsigned __int128 x) {  //x^root > prime?  in 32-bit pieces, as x^3 has 192 bits after the point
    uint32_t a[4] = {uint32_t(x), uint32_t(x >> 32), uint32_t(x >> 64), 0}, r[12] = {1};
    int n = 1;
    for (int k = 0; k < root; k++) {
      uint32_t o[12] = {};
      for (int i = 0; i < n; i++) { uint64_t c = 0; for (int j = 0; j < 3 || c; j++) { if (i + j >= 12) { break; } c += o[i + j] + (j < 3 ? uint64_t(r[i]) * a[j] : 0); o[i + j] = uint32_t(c); c >>= 32; } }
      for (int i = 0; i < 12; i++) { r[i] = o[i]; }
      n = std::min(12, n + 3);
    }
    for (int i = 11; i > 2 * root; i--) { if (r[i]) { return true; } }
    return r[2 * root] >= uint32_t(prime);  //never exact: a prime has no whole root
  };
  while (hi - lo > 1) { const unsigned __int128 m = lo + (hi - lo) / 2; (over(m) ? hi : lo) = m; }
  return uint64_t(lo);
}
struct Roots {
  uint64_t cube[80] = {}, square[16] = {};
  constexpr Roots() {
    int n = 0;
    for (int p = 2; n < 80; p++) {
      bool prime = true;
      for (int d = 2; d * d <= p; d++) { prime &= p % d != 0; }
      if (!prime) { continue; }
      cube[n] = RootBits(p, 3);
      if (n < 16) { square[n] = RootBits(p, 2); }
      n++;
    }
  }
};
inline const Roots roots;

//SHA-2 with W-bit words: 32 (SHA-256) or 64 (SHA-512, and SHA-384 from another start)
template <typename W> struct Sha {
  static constexpr int WB = sizeof(W), BLOCK = WB * 16, ROUNDS = WB == 4 ? 64 : 80;
  W h[8];
  uint8_t buf[BLOCK];
  size_t have = 0;
  uint64_t all = 0;
  int out = WB * 8;
  explicit Sha(int outs = WB * 8) : out(outs) {
    for (int i = 0; i < 8; i++) { h[i] = WB == 4 ? W(roots.square[i] >> 32) : W(roots.square[outs == 48 ? i + 8 : i]); }
  }
  static W R(W x, int n) { return std::rotr(x, n); }
  void Block(const uint8_t* p) {
    W w[ROUNDS];
    for (int i = 0; i < 16; i++) { w[i] = 0; for (int k = 0; k < WB; k++) { w[i] = W(w[i] << 8) | p[i * WB + k]; } }
    constexpr bool S = WB == 4;
    for (int i = 16; i < ROUNDS; i++) {
      const W a = w[i - 15], b = w[i - 2];
      w[i] = w[i - 16] + w[i - 7] + (S ? R(a, 7) ^ R(a, 18) ^ (a >> 3) : R(a, 1) ^ R(a, 8) ^ (a >> 7)) + (S ? R(b, 17) ^ R(b, 19) ^ (b >> 10) : R(b, 19) ^ R(b, 61) ^ (b >> 6));
    }
    W v[8];
    std::copy(h, h + 8, v);
    for (int i = 0; i < ROUNDS; i++) {
      const W e = v[4], a = v[0], k = S ? W(roots.cube[i] >> 32) : W(roots.cube[i]);
      const W t1 = v[7] + (S ? R(e, 6) ^ R(e, 11) ^ R(e, 25) : R(e, 14) ^ R(e, 18) ^ R(e, 41)) + ((e & v[5]) ^ (~e & v[6])) + k + w[i];
      const W t2 = (S ? R(a, 2) ^ R(a, 13) ^ R(a, 22) : R(a, 28) ^ R(a, 34) ^ R(a, 39)) + ((a & v[1]) ^ (a & v[2]) ^ (v[1] & v[2]));
      for (int j = 7; j > 0; j--) { v[j] = v[j - 1]; }
      v[4] += t1;
      v[0] = t1 + t2;
    }
    for (int i = 0; i < 8; i++) { h[i] += v[i]; }
  }
  Sha& Add(std::string_view s) {
    all += s.size();
    for (size_t i = 0; i < s.size();) {
      const size_t n = std::min(s.size() - i, BLOCK - have);
      std::memcpy(buf + have, s.data() + i, n);
      have += n;
      i += n;
      if (have == BLOCK) { Block(buf); have = 0; }
    }
    return *this;
  }
  Bytes Done() {
    const uint64_t bits = all * 8;
    Bytes pad(1, char(0x80));
    pad.append((BLOCK * 2 - WB * 2 - have - 1) % BLOCK + WB * 2 - 8, 0);
    PutBe(pad, bits, 8);
    Add(pad);
    Bytes o;
    for (W x : h) { PutBe(o, x, WB); }
    return o.substr(0, out);
  }
};
enum class Hash { S256, S384, S512 };
inline Bytes Digest(Hash h, std::string_view s) { return h == Hash::S256 ? Sha<uint32_t>().Add(s).Done() : Sha<uint64_t>(h == Hash::S384 ? 48 : 64).Add(s).Done(); }
inline Bytes Sha256(std::string_view s) { return Digest(Hash::S256, s); }

inline Bytes Hmac(std::string_view key, std::string_view s) {  //by SHA-256
  Bytes k = key.size() > 64 ? Sha256(key) : Bytes(key);
  k.resize(64);
  Bytes in = k, out = k;
  for (char& c : in) { c ^= 0x36; }
  for (char& c : out) { c ^= 0x5c; }
  return Sha256(out + Sha256(in + Bytes(s)));
}
inline Bytes Expand(std::string_view key, std::string_view info, size_t n) {
  Bytes o, t;
  for (uint8_t i = 1; o.size() < n; i++) { t = Hmac(key, t + Bytes(info) + char(i)); o += t; }
  return o.substr(0, n);
}

/******************** SEALED TEXT ***********************/
inline void ChaCha(const uint8_t* key, uint32_t count, const uint8_t* nonce, uint8_t out[64]) {
  uint32_t s[16] = {0x61707865, 0x3320646e, 0x79622d32, 0x6b206574}, x[16];  //expand 32-byte k
  for (int i = 0; i < 8; i++) { s[4 + i] = Le32(key + 4 * i); }
  s[12] = count;
  for (int i = 0; i < 3; i++) { s[13 + i] = Le32(nonce + 4 * i); }
  std::copy(s, s + 16, x);
  auto q = [&](int a, int b, int c, int d) {
    x[a] += x[b]; x[d] = std::rotl(x[d] ^ x[a], 16); x[c] += x[d]; x[b] = std::rotl(x[b] ^ x[c], 12);
    x[a] += x[b]; x[d] = std::rotl(x[d] ^ x[a], 8); x[c] += x[d]; x[b] = std::rotl(x[b] ^ x[c], 7);
  };
  for (int i = 0; i < 10; i++) { q(0, 4, 8, 12); q(1, 5, 9, 13); q(2, 6, 10, 14); q(3, 7, 11, 15); q(0, 5, 10, 15); q(1, 6, 11, 12); q(2, 7, 8, 13); q(3, 4, 9, 14); }
  for (int i = 0; i < 16; i++) { const uint32_t v = x[i] + s[i]; for (int k = 0; k < 4; k++) { out[4 * i + k] = v >> (8 * k); } }
}
inline Bytes Stream(const uint8_t* key, const uint8_t* nonce, std::string_view s) {
  Bytes o(s);
  uint8_t b[64];
  for (size_t i = 0; i < o.size(); i++) { if (i % 64 == 0) { ChaCha(key, 1 + i / 64, nonce, b); } o[i] ^= b[i % 64]; }
  return o;
}
//The tag of s by a key used once: s as a polynomial mod 2^130 - 5, in five pieces of 26 bits
inline Bytes Poly(const uint8_t key[32], std::string_view s) {
  constexpr uint32_t M = (1 << 26) - 1;
  const uint32_t r[5] = {Le32(key) & 0x3ffffff, (Le32(key + 3) >> 2) & 0x3ffff03, (Le32(key + 6) >> 4) & 0x3ffc0ff, (Le32(key + 9) >> 6) & 0x3f03fff, (Le32(key + 12) >> 8) & 0x00fffff};
  uint32_t h[5] = {};
  for (size_t i = 0; i < s.size(); i += 16) {
    uint8_t b[17] = {};
    const size_t n = std::min<size_t>(16, s.size() - i);
    std::memcpy(b, s.data() + i, n);
    b[n] = 1;
    h[0] += Le32(b) & M; h[1] += (Le32(b + 3) >> 2) & M; h[2] += (Le32(b + 6) >> 4) & M; h[3] += (Le32(b + 9) >> 6) & M; h[4] += (Le32(b + 12) >> 8) | uint32_t(b[16]) << 24;
    uint64_t d[5] = {}, c = 0;
    for (int j = 0; j < 5; j++) { for (int k = 0; k < 5; k++) { d[j] += uint64_t(h[k]) * (k <= j ? r[j - k] : 5 * r[j + 5 - k]); } }
    for (int j = 0; j < 5; j++) { d[j] += c; h[j] = d[j] & M; c = d[j] >> 26; }
    h[0] += uint32_t(c * 5);
    h[1] += h[0] >> 26;
    h[0] &= M;
  }
  uint32_t c = 0;
  for (int k = 0; k < 2; k++) { for (int j = 0; j < 5; j++) { h[j] += c; c = h[j] >> 26; h[j] &= M; } c *= 5; }
  h[0] += c;
  uint32_t g[5];
  c = 5;
  for (int j = 0; j < 5; j++) { g[j] = h[j] + c; c = g[j] >> 26; g[j] &= M; }
  const uint32_t big = 0 - c;  //h >= 2^130 - 5: take it off
  for (int j = 0; j < 5; j++) { h[j] = (h[j] & ~big) | (g[j] & big); }
  unsigned __int128 v = 0;
  for (int j = 4; j >= 0; j--) { v = (v << 26) | h[j]; }
  v += (unsigned __int128)Le64(key + 24) << 64 | Le64(key + 16);
  Bytes o;
  for (int j = 0; j < 16; j++) { o += char(uint8_t(v >> (8 * j))); }
  return o;
}
inline Bytes Tag(const uint8_t* key, const uint8_t* nonce, std::string_view with, std::string_view sealed) {
  uint8_t b[64];
  ChaCha(key, 0, nonce, b);
  Bytes m(with);
  m.resize((m.size() + 15) / 16 * 16);
  m += sealed;
  m.resize((m.size() + 15) / 16 * 16);
  for (uint64_t n : {with.size(), sealed.size()}) { for (int i = 0; i < 8; i++) { m += char(n >> (8 * i)); } }
  return Poly(b, m);
}
//s hidden, its tag after it; with: said in the open, but checked too
inline Bytes Seal(std::string_view key, std::string_view nonce, std::string_view with, std::string_view s) {
  Bytes o = Stream(U8(key), U8(nonce), s);
  return o + Tag(U8(key), U8(nonce), with, o);
}
inline bool Open(std::string_view key, std::string_view nonce, std::string_view with, std::string_view sealed, Bytes& out) {
  if (sealed.size() < 16) { return false; }
  const std::string_view s = sealed.substr(0, sealed.size() - 16);
  if (!Same(Tag(U8(key), U8(nonce), with, s), sealed.substr(s.size()))) { return false; }
  out = Stream(U8(key), U8(nonce), s);
  return true;
}

/******************** A SECRET MADE IN THE OPEN ***********************/
//Numbers mod 2^255 - 19 in five pieces of 51 bits
struct F25519 {
  uint64_t v[5] = {};
  static constexpr uint64_t M = (uint64_t(1) << 51) - 1;
  friend F25519 operator+(const F25519& a, const F25519& b) { F25519 r; for (int i = 0; i < 5; i++) { r.v[i] = a.v[i] + b.v[i]; } return r; }
  friend F25519 operator-(const F25519& a, const F25519& b) {  //4p added first, so nothing goes under 0
    F25519 r;
    for (int i = 0; i < 5; i++) { r.v[i] = a.v[i] + (i ? 4 * M : 4 * (M - 18)) - b.v[i]; }
    return r.Carried();
  }
  F25519 Carried() const {
    F25519 r = *this;
    uint64_t c = 0;
    for (int i = 0; i < 5; i++) { r.v[i] += c; c = r.v[i] >> 51; r.v[i] &= M; }
    r.v[0] += c * 19;
    return r;
  }
  friend F25519 operator*(const F25519& a, const F25519& b) {
    unsigned __int128 d[5] = {}, c = 0;
    for (int i = 0; i < 5; i++) { for (int j = 0; j < 5; j++) { d[(i + j) % 5] += (unsigned __int128)a.v[i] * (i + j < 5 ? b.v[j] : 19 * b.v[j]); } }
    F25519 r;
    for (int i = 0; i < 5; i++) { d[i] += c; r.v[i] = uint64_t(d[i]) & M; c = d[i] >> 51; }
    c = c * 19 + r.v[0];
    r.v[0] = uint64_t(c) & M;
    r.v[1] += uint64_t(c >> 51);
    return r;
  }
  static void Swap(uint64_t yes, F25519& a, F25519& b) { for (int i = 0; i < 5; i++) { const uint64_t t = (0 - yes) & (a.v[i] ^ b.v[i]); a.v[i] ^= t; b.v[i] ^= t; } }
  static F25519 From(const uint8_t* p) {
    F25519 r;
    r.v[0] = Le64(p) & M; r.v[1] = (Le64(p + 6) >> 3) & M; r.v[2] = (Le64(p + 12) >> 6) & M; r.v[3] = (Le64(p + 19) >> 1) & M; r.v[4] = (Le64(p + 24) >> 12) & M;
    return r;
  }
  Bytes Out() const {
    F25519 r = Carried().Carried(), t = r;
    t.v[0] += 19;  //r + 19 at 2^255 or over: r was at least the prime
    uint64_t c = 0;
    for (int i = 0; i < 5; i++) { t.v[i] += c; c = t.v[i] >> 51; t.v[i] &= M; }
    for (int i = 0; i < 5; i++) { r.v[i] = (t.v[i] & (0 - c)) | (r.v[i] & (c - 1)); }
    Bytes o;
    unsigned __int128 a = 0;
    int have = 0, k = 0;
    while (o.size() < 32) { if (have < 8 && k < 5) { a |= (unsigned __int128)r.v[k++] << have; have += 51; } o += char(uint8_t(a)); a >>= 8; have -= 8; }
    return o;
  }
};
//secret times the point u: with 9 what's shown to the other, with what they show the secret both have. "" if they show a bad point
inline Bytes X25519(std::string_view secret, std::string_view point) {
  if (secret.size() != 32 || point.size() != 32) { return ""; }
  uint8_t e[32];
  std::memcpy(e, secret.data(), 32);
  e[0] &= 248; e[31] &= 127; e[31] |= 64;
  F25519 x1 = F25519::From(U8(point)), x2, z2, x3 = x1, z3, a24;
  x2.v[0] = z3.v[0] = 1;
  a24.v[0] = 121665;
  uint64_t was = 0;
  for (int i = 254; i >= 0; i--) {
    const uint64_t bit = (e[i / 8] >> (i % 8)) & 1;
    F25519::Swap(was ^ bit, x2, x3);
    F25519::Swap(was ^ bit, z2, z3);
    was = bit;
    const F25519 a = x2 + z2, aa = a * a, b = x2 - z2, bb = b * b, d = aa - bb, da = (x3 - z3) * a, cb = (x3 + z3) * b, s = da + cb, f = da - cb;
    x3 = s * s;
    z3 = x1 * (f * f);
    x2 = aa * bb;
    z2 = d * (aa + a24 * d);
  }
  F25519::Swap(was, x2, x3);
  F25519::Swap(was, z2, z3);
  F25519 inv;
  inv.v[0] = 1;
  for (int i = 254; i >= 0; i--) { inv = inv * inv; if (i != 2 && i != 4) { inv = inv * z2; } }  //z^(p - 2): all ones but bits 2 and 4
  const Bytes o = (x2 * inv).Out();
  return Same(o, Bytes(32, 0)) ? "" : o;
}
inline Bytes Shown(std::string_view secret) { Bytes nine(32, 0); nine[0] = 9; return X25519(secret, nine); }

/******************** BIG NUMBERS ***********************/
//Whole numbers under an odd m, multiplied Montgomery's way. For what's public only: how long it takes depends on them
struct Big {
  std::vector<uint32_t> d;  //low first, no zeros on top
  Big() = default;
  Big(uint32_t v) { if (v) { d.push_back(v); } }
  static Big From(std::string_view s) {
    Big r;
    r.d.resize((s.size() + 3) / 4);
    for (size_t i = 0; i < s.size(); i++) { r.d[i / 4] |= uint32_t(uint8_t(s[s.size() - 1 - i])) << (8 * (i % 4)); }
    return r.Cut();
  }
  static Big Hex(std::string_view s) {
    Bytes b;
    auto v = [](char c) { return c <= '9' ? c - '0' : (c | 32) - 'a' + 10; };
    for (size_t i = 0; i + 1 < s.size(); i += 2) { b += char(v(s[i]) << 4 | v(s[i + 1])); }
    return From(b);
  }
  Bytes Out(size_t n) const { Bytes o(n, 0); for (size_t i = 0; i < n && i / 4 < d.size(); i++) { o[n - 1 - i] = char(d[i / 4] >> (8 * (i % 4))); } return o; }
  Big& Cut() { while (!d.empty() && !d.back()) { d.pop_back(); } return *this; }
  bool Zero() const { return d.empty(); }
  int Bits() const { return d.empty() ? 0 : int(d.size()) * 32 - std::countl_zero(d.back()); }
  bool Bit(int i) const { return i / 32 < d.size() && (d[i / 32] >> (i % 32)) & 1; }
  static int Cmp(const Big& a, const Big& b) {
    if (a.d.size() != b.d.size()) { return a.d.size() < b.d.size() ? -1 : 1; }
    for (int i = int(a.d.size()) - 1; i >= 0; i--) { if (a.d[i] != b.d[i]) { return a.d[i] < b.d[i] ? -1 : 1; } }
    return 0;
  }
  friend bool operator==(const Big& a, const Big& b) { return a.d == b.d; }
  friend bool operator<(const Big& a, const Big& b) { return Cmp(a, b) < 0; }
  friend Big operator+(const Big& a, const Big& b) {
    Big r;
    uint64_t c = 0;
    for (size_t i = 0; i < std::max(a.d.size(), b.d.size()) || c; i++) { c += uint64_t(i < a.d.size() ? a.d[i] : 0) + (i < b.d.size() ? b.d[i] : 0); r.d.push_back(uint32_t(c)); c >>= 32; }
    return r.Cut();
  }
  friend Big operator-(const Big& a, const Big& b) {  //a >= b
    Big r = a;
    int64_t c = 0;
    for (size_t i = 0; i < r.d.size(); i++) { c += int64_t(r.d[i]) - (i < b.d.size() ? b.d[i] : 0); r.d[i] = uint32_t(c); c >>= 32; }
    return r.Cut();
  }
  Big Shr(int n) const {
    Big r;
    for (int i = n / 32; i < d.size(); i++) { r.d.push_back(n % 32 ? d[i] >> (n % 32) | (i + 1 < d.size() ? d[i + 1] << (32 - n % 32) : 0) : d[i]); }
    return r.Cut();
  }
};
struct Mod {
  Big m, one, two;  //one: R mod m, two: R^2 mod m
  uint32_t inv = 0;
  explicit Mod(const Big& mm) : m(mm) {
    uint32_t x = 1;
    for (int i = 0; i < 5; i++) { x *= 2 - m.d[0] * x; }
    inv = 0 - x;
    Big r = 1;
    for (int i = 0; i < 64 * int(m.d.size()); i++) { if (i == 32 * m.d.size()) { one = r; } r = Add(r, r); }
    two = r;
  }
  Big Add(const Big& a, const Big& b) const { Big r = a + b; return r < m ? r : r - m; }
  Big Sub(const Big& a, const Big& b) const { return a < b ? a + m - b : a - b; }
  Big Mul(const Big& a, const Big& b) const {  //a b / R
    const size_t n = m.d.size();
    std::vector<uint32_t> t(n + 2);
    for (size_t i = 0; i < n; i++) {
      const uint64_t x = i < a.d.size() ? a.d[i] : 0;
      uint64_t c = 0;
      for (size_t j = 0; j < n; j++) { c += t[j] + x * (j < b.d.size() ? b.d[j] : 0); t[j] = uint32_t(c); c >>= 32; }
      c += t[n]; t[n] = uint32_t(c); t[n + 1] = uint32_t(c >> 32);
      const uint64_t q = uint32_t(t[0] * inv);
      c = (t[0] + q * m.d[0]) >> 32;
      for (size_t j = 1; j < n; j++) { c += t[j] + q * m.d[j]; t[j - 1] = uint32_t(c); c >>= 32; }
      c += t[n]; t[n - 1] = uint32_t(c); t[n] = t[n + 1] + uint32_t(c >> 32);
    }
    Big r;
    r.d.assign(t.begin(), t.begin() + n + 1);
    r.Cut();
    return r < m ? r : r - m;
  }
  Big In(const Big& a) const { return Mul(a, two); }  //a < R
  Big Out(const Big& a) const { return Mul(a, 1); }
  Big Pow(const Big& a, const Big& e) const { Big r = one; for (int i = e.Bits() - 1; i >= 0; i--) { r = Mul(r, r); if (e.Bit(i)) { r = Mul(r, a); } } return r; }
  Big Inv(const Big& a) const { return Pow(a, m - 2); }  //m prime
};

/******************** SIGNATURES ***********************/
//The curves y^2 = x^3 - 3x + b of NIST, points as x/z^2, y/z^3
struct Curve {
  Mod p, n;
  Big b, gx, gy;
  size_t size;  //bytes of a number
  Curve(size_t sz, const char* ps, const char* ns, const char* bs, const char* xs, const char* ys) : p(Big::Hex(ps)), n(Big::Hex(ns)), b(p.In(Big::Hex(bs))), gx(p.In(Big::Hex(xs))), gy(p.In(Big::Hex(ys))), size(sz) {}
  static const Curve& P256() {
    static const Curve& c = *new Curve(32, "ffffffff00000001000000000000000000000000ffffffffffffffffffffffff", "ffffffff00000000ffffffffffffffffbce6faada7179e84f3b9cac2fc632551", "5ac635d8aa3a93e7b3ebbd55769886bc651d06b0cc53b0f63bce3c3e27d2604b",
                         "6b17d1f2e12c4247f8bce6e563a440f277037d812deb33a0f4a13945d898c296", "4fe342e2fe1a7f9b8ee7eb4a7c0f9e162bce33576b315ececbb6406837bf51f5");  //never gone (Errand.h)
    return c;
  }
  static const Curve& P384() {
    static const Curve& c = *new Curve(48, "fffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffeffffffff0000000000000000ffffffff", "ffffffffffffffffffffffffffffffffffffffffffffffffc7634d81f4372ddf581a0db248b0a77aecec196accc52973",
                         "b3312fa7e23ee7e4988e056be3f82d19181d9c6efe8141120314088f5013875ac656398d8a2ed19d2a85c8edd3ec2aef", "aa87ca22be8b05378eb1c71ef320ad746e1d3b628ba79b9859f741e082542a385502f25dbf55296c3a545e3872760ab7",
                         "3617de4a96262c6f5d9e98bf9292dc29f8f41dbd289a147ce9da3113b5f0b8c00a60b1ce1d7e819d7a431d7c90ea0e5f");  //never gone (Errand.h)
    return c;
  }
  struct Pt { Big x, y, z; };  //z 0: none
  Pt Twice(const Pt& a) const {
    if (a.z.Zero() || a.y.Zero()) { return {}; }
    const Big zz = p.Mul(a.z, a.z), yy = p.Mul(a.y, a.y), t = p.Mul(p.Sub(a.x, zz), p.Add(a.x, zz)), m = p.Add(p.Add(t, t), t);
    Big s = p.Mul(a.x, yy), e = p.Mul(yy, yy);
    s = p.Add(s, s); s = p.Add(s, s);
    for (int i = 0; i < 3; i++) { e = p.Add(e, e); }
    Pt r;
    r.x = p.Sub(p.Mul(m, m), p.Add(s, s));
    r.y = p.Sub(p.Mul(m, p.Sub(s, r.x)), e);
    r.z = p.Mul(a.y, a.z);
    r.z = p.Add(r.z, r.z);
    return r;
  }
  Pt Plus(const Pt& a, const Pt& c) const {
    if (a.z.Zero()) { return c; }
    if (c.z.Zero()) { return a; }
    const Big za = p.Mul(a.z, a.z), zc = p.Mul(c.z, c.z), ua = p.Mul(a.x, zc), uc = p.Mul(c.x, za), sa = p.Mul(a.y, p.Mul(zc, c.z)), sc = p.Mul(c.y, p.Mul(za, a.z));
    const Big h = p.Sub(uc, ua), r = p.Sub(sc, sa);
    if (h.Zero()) { return r.Zero() ? Twice(a) : Pt{}; }
    const Big hh = p.Mul(h, h), hhh = p.Mul(h, hh), v = p.Mul(ua, hh);
    Pt o;
    o.x = p.Sub(p.Sub(p.Mul(r, r), hhh), p.Add(v, v));
    o.y = p.Sub(p.Mul(r, p.Sub(v, o.x)), p.Mul(sa, hhh));
    o.z = p.Mul(p.Mul(a.z, c.z), h);
    return o;
  }
  //A point as keys write it: 4, x, y; z 0 if it isn't on the curve
  Pt Point(std::string_view s) const {
    if (s.size() != 1 + 2 * size || s[0] != 4) { return {}; }
    const Big x = Big::From(s.substr(1, size)), y = Big::From(s.substr(1 + size));
    if (!(x < p.m) || !(y < p.m)) { return {}; }
    const Pt q{p.In(x), p.In(y), p.one};
    const Big three = p.Add(p.Add(q.x, q.x), q.x);
    return p.Mul(q.y, q.y) == p.Add(p.Sub(p.Mul(p.Mul(q.x, q.x), q.x), three), b) ? q : Pt{};
  }
};
//Is (r, s) key's signature of the text digest is of?
inline bool EcdsaOk(const Curve& c, std::string_view key, std::string_view digest, std::string_view rs, std::string_view ss) {
  const Curve::Pt q = c.Point(key), g{c.gx, c.gy, c.p.one};
  if (q.z.Zero()) { return false; }
  while (!rs.empty() && !rs[0]) { rs.remove_prefix(1); }
  while (!ss.empty() && !ss[0]) { ss.remove_prefix(1); }
  if (rs.size() > c.size || ss.size() > c.size) { return false; }
  const Big r = Big::From(rs), s = Big::From(ss);
  if (r.Zero() || s.Zero() || !(r < c.n.m) || !(s < c.n.m)) { return false; }
  Big e = Big::From(digest.substr(0, std::min(digest.size(), c.size)));
  if (!(e < c.n.m)) { e = e - c.n.m; }
  const Big w = c.n.Inv(c.n.In(s)), u1 = c.n.Mul(e, w), u2 = c.n.Mul(r, w);  //in one, out the other: plain
  const Curve::Pt both = c.Plus(g, q);
  Curve::Pt a;
  for (int i = std::max(u1.Bits(), u2.Bits()) - 1; i >= 0; i--) {
    a = c.Twice(a);
    if (u1.Bit(i) || u2.Bit(i)) { a = c.Plus(a, !u2.Bit(i) ? g : !u1.Bit(i) ? q : both); }
  }
  if (a.z.Zero()) { return false; }
  const Big zi = c.p.Inv(a.z);
  Big x = c.p.Out(c.p.Mul(a.x, c.p.Mul(zi, zi)));
  if (!(x < c.n.m)) { x = x - c.n.m; }
  return x == r;
}
//What an RSA signature says, as long as its key; "" if it can't be one
inline Bytes RsaSaid(std::string_view mod, std::string_view exp, std::string_view sig) {
  while (!mod.empty() && !mod[0]) { mod.remove_prefix(1); }
  const Big m = Big::From(mod), e = Big::From(exp), s = Big::From(sig);
  if (m.Bits() < 2048 || m.Bits() > 8192 || !m.Bit(0) || e.Bits() < 2 || e.Bits() > 33 || !e.Bit(0) || sig.size() != mod.size() || !(s < m)) { return ""; }
  const Mod k(m);
  return k.Out(k.Pow(k.In(s), e)).Out(mod.size());
}
inline bool RsaOk(std::string_view mod, std::string_view exp, Hash h, std::string_view text, std::string_view sig) {  //PKCS #1 1.5
  const Bytes got = RsaSaid(mod, exp, sig), d = Digest(h, text);
  Bytes name("\x30\x00\x30\x0d\x06\x09\x60\x86\x48\x01\x65\x03\x04\x02\x00\x05\x00\x04\x00", 19);  //which hash, as DER
  name[1] = char(17 + d.size());
  name[14] = h == Hash::S256 ? 1 : h == Hash::S384 ? 2 : 3;
  name[18] = char(d.size());
  if (got.size() < name.size() + d.size() + 11) { return false; }
  return got == Bytes("\0\1", 2) + Bytes(got.size() - 3 - name.size() - d.size(), char(0xff)) + Bytes(1, 0) + name + d;  //made whole and compared, never picked apart
}
inline bool PssOk(std::string_view mod, std::string_view exp, Hash h, std::string_view text, std::string_view sig) {  //RSA-PSS, salt as long as the hash
  Bytes em = RsaSaid(mod, exp, sig);
  while (!mod.empty() && !mod[0]) { mod.remove_prefix(1); }
  if (em.empty()) { return false; }
  const int bits = Big::From(mod).Bits() - 1;
  if (bits % 8 == 0) { if (em[0]) { return false; } em.erase(0, 1); }
  const Bytes d = Digest(h, text);
  const size_t hl = d.size(), n = em.size();
  if (n < 2 * hl + 2 || uint8_t(em[n - 1]) != 0xbc) { return false; }
  Bytes db = em.substr(0, n - hl - 1), mask;
  const Bytes H = em.substr(n - hl - 1, hl);
  const uint8_t top = 0xff >> (8 * n - bits);
  if (uint8_t(db[0]) & ~top) { return false; }
  for (uint32_t i = 0; mask.size() < db.size(); i++) { Bytes c; PutBe(c, i, 4); mask += Digest(h, H + c); }
  for (size_t i = 0; i < db.size(); i++) { db[i] ^= mask[i]; }
  db[0] &= top;
  const size_t zeros = db.size() - hl - 1;
  if (db.substr(0, zeros) != Bytes(zeros, 0) || db[zeros] != 1) { return false; }
  return Digest(h, Bytes(8, 0) + d + db.substr(zeros + 1)) == H;
}
}
