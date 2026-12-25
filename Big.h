#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <string>
#include <vector>

/******************** WHOLE NUMBERS WITHOUT END ***********************/
/* A sign and 32-bit digits, the lowest first, no 0s at the top (zero has none). Division goes down (-7 / 2 is -4, its
   remainder 1), and bits are those of two's complement with its sign going on for ever, as Python has them */
struct Big {
  bool neg = false;
  std::vector<uint32_t> d;

  Big() {}
  Big(int64_t v) : neg(v < 0) { for (uint64_t u = neg ? 0 - uint64_t(v) : uint64_t(v); u; u >>= 32) { d.push_back(uint32_t(u)); } }
  bool Zero() const { return d.empty(); }
  Big& Trim() { while (!d.empty() && !d.back()) { d.pop_back(); } if (d.empty()) { neg = false; } return *this; }
  bool Fits(int64_t& v) const {  //in 64 bits
    if (d.size() > 2) { return false; }
    const uint64_t u = (d.size() > 1 ? uint64_t(d[1]) << 32 : 0) | (d.empty() ? 0 : d[0]);
    if (u > (neg ? uint64_t(1) << 63 : uint64_t(INT64_MAX))) { return false; }
    v = neg ? int64_t(0 - u) : int64_t(u);
    return true;
  }
  size_t Bits() const { return d.empty() ? 0 : d.size() * 32 - __builtin_clz(d.back()); }

  static int CmpAbs(const Big& a, const Big& b) {
    if (a.d.size() != b.d.size()) { return a.d.size() < b.d.size() ? -1 : 1; }
    for (int i = int(a.d.size()) - 1; i >= 0; i--) { if (a.d[i] != b.d[i]) { return a.d[i] < b.d[i] ? -1 : 1; } }
    return 0;
  }
  static int Cmp(const Big& a, const Big& b) { return a.neg != b.neg ? (a.neg ? -1 : 1) : a.neg ? CmpAbs(b, a) : CmpAbs(a, b); }
  static Big AddAbs(const Big& a, const Big& b) {
    Big r;
    uint64_t c = 0;
    for (size_t i = 0; i < std::max(a.d.size(), b.d.size()) || c; i++) {
      c += (i < a.d.size() ? uint64_t(a.d[i]) : 0) + (i < b.d.size() ? b.d[i] : 0);
      r.d.push_back(uint32_t(c));
      c >>= 32;
    }
    return r;
  }
  static Big SubAbs(const Big& a, const Big& b) {  //a at least b
    Big r;
    int64_t c = 0;
    for (size_t i = 0; i < a.d.size(); i++) {
      c += int64_t(a.d[i]) - (i < b.d.size() ? int64_t(b.d[i]) : 0);
      r.d.push_back(uint32_t(c));
      c = c < 0 ? -1 : 0;
    }
    return r.Trim();
  }
  static Big Add(const Big& a, const Big& b) {
    if (a.neg == b.neg) { Big r = AddAbs(a, b); r.neg = a.neg; return r.Trim(); }
    const int c = CmpAbs(a, b);
    if (!c) { return {}; }
    Big r = c > 0 ? SubAbs(a, b) : SubAbs(b, a);
    r.neg = c > 0 ? a.neg : b.neg;
    return r;
  }
  static Big Neg(Big a) { if (!a.Zero()) { a.neg = !a.neg; } return a; }
  static Big Sub(const Big& a, const Big& b) { return Add(a, Neg(b)); }
  static Big Mul(const Big& a, const Big& b) {
    Big r;
    r.d.assign(a.d.size() + b.d.size(), 0);
    for (size_t i = 0; i < a.d.size(); i++) {
      uint64_t c = 0;
      for (size_t j = 0; j < b.d.size() || c; j++) {
        c += r.d[i + j] + (j < b.d.size() ? uint64_t(a.d[i]) * b.d[j] : 0);
        r.d[i + j] = uint32_t(c);
        c >>= 32;
      }
    }
    r.neg = a.neg != b.neg;
    return r.Trim();
  }
  //Long division, both without signs (Knuth's D): q and r. b isn't 0
  static void DivAbs(const Big& a, const Big& b, Big& q, Big& r) {
    q = r = {};
    if (CmpAbs(a, b) < 0) { r.d = a.d; return; }
    if (b.d.size() == 1) {
      uint64_t c = 0;
      q.d.resize(a.d.size());
      for (int i = int(a.d.size()) - 1; i >= 0; i--) { c = c << 32 | a.d[i]; q.d[i] = uint32_t(c / b.d[0]); c %= b.d[0]; }
      q.Trim();
      r = Big(int64_t(c));
      return;
    }
    const int s = __builtin_clz(b.d.back());
    const std::vector<uint32_t> v = Up(b, s).d;
    std::vector<uint32_t> u = Up(a, s).d;
    u.resize(a.d.size() + 1);
    const size_t n = v.size(), m = a.d.size() - n;
    q.d.resize(m + 1);
    for (int j = int(m); j >= 0; j--) {
      const uint64_t top = uint64_t(u[j + n]) << 32 | u[j + n - 1];
      uint64_t g = top / v[n - 1], left = top % v[n - 1];
      while (g >> 32 || uint64_t(uint32_t(g)) * v[n - 2] > (left << 32 | u[j + n - 2])) { g--; left += v[n - 1]; if (left >> 32) { break; } }
      int64_t c = 0;
      uint64_t k = 0;
      for (size_t i = 0; i < n; i++) {
        k += g * v[i];
        c += int64_t(u[i + j]) - int64_t(uint32_t(k));
        u[i + j] = uint32_t(c);
        k >>= 32;
        c >>= 32;
      }
      c += int64_t(u[j + n]) - int64_t(k);
      u[j + n] = uint32_t(c);
      if (c < 0) {  //one too many
        g--;
        uint64_t e = 0;
        for (size_t i = 0; i < n; i++) { e += uint64_t(u[i + j]) + v[i]; u[i + j] = uint32_t(e); e >>= 32; }
        u[j + n] += uint32_t(e);
      }
      q.d[j] = uint32_t(g);
    }
    q.Trim();
    Big w;
    w.d.assign(u.begin(), u.begin() + n);
    r = DownAbs(w.Trim(), s);
  }
  static void DivDown(const Big& a, const Big& b, Big& q, Big& r) {  //the remainder has b's sign
    if (&q == &a || &q == &b || &r == &a || &r == &b) { Big x, y; DivDown(a, b, x, y); q = std::move(x); r = std::move(y); return; }
    DivAbs(a, b, q, r);
    q.neg = a.neg != b.neg && !q.Zero();
    r.neg = a.neg && !r.Zero();
    if (!r.Zero() && r.neg != b.neg) { q = Sub(q, Big(1)); r = Add(r, b); }
  }
  static Big Up(const Big& a, size_t by) {  //times 2 to the by
    if (a.Zero()) { return {}; }
    Big r;
    r.neg = a.neg;
    r.d.assign(by / 32, 0);
    const int s = by % 32;
    uint64_t c = 0;
    for (uint32_t x : a.d) { c |= uint64_t(x) << s; r.d.push_back(uint32_t(c)); c >>= 32; }
    r.d.push_back(uint32_t(c));
    return r.Trim();
  }
  static Big DownAbs(const Big& a, size_t by) {
    Big r;
    const size_t w = by / 32;
    const int s = by % 32;
    for (size_t i = w; i < a.d.size(); i++) { r.d.push_back(uint32_t((uint64_t(i + 1 < a.d.size() ? a.d[i + 1] : 0) << 32 | a.d[i]) >> s)); }
    return r.Trim();
  }
  static Big Down(const Big& a, size_t by) {  //-1 >> 5 is -1
    if (!a.neg) { return DownAbs(a, by); }
    Big r = Add(DownAbs(Sub(Neg(a), Big(1)), by), Big(1));
    return Neg(r);
  }
  template <typename F> static Big Bitwise(const Big& a, const Big& b, F f) {
    const size_t n = std::max(a.d.size(), b.d.size()) + 1;
    auto word = [](const Big& x, size_t n) {  //two's complement
      std::vector<uint32_t> v = x.d;
      v.resize(n);
      if (x.neg) { uint64_t c = 1; for (uint32_t& y : v) { c += uint32_t(~y); y = uint32_t(c); c >>= 32; } }
      return v;
    };
    const std::vector<uint32_t> x = word(a, n), y = word(b, n);
    Big r;
    for (size_t i = 0; i < n; i++) { r.d.push_back(f(x[i], y[i])); }
    if (r.d.back() >> 31) { uint64_t c = 1; for (uint32_t& z : r.d) { c += uint32_t(~z); z = uint32_t(c); c >>= 32; } r.neg = true; }
    return r.Trim();
  }

  std::string Str(uint32_t base = 10) const {
    if (d.empty()) { return "0"; }
    uint32_t chunk = base, n = 1;  //as many digits at once as fit
    while (uint64_t(chunk) * base <= UINT32_MAX) { chunk *= base; n++; }
    std::string s;
    for (Big a = *this; !a.d.empty();) {
      uint64_t c = 0;
      for (int i = int(a.d.size()) - 1; i >= 0; i--) { c = c << 32 | a.d[i]; a.d[i] = uint32_t(c / chunk); c %= chunk; }
      while (!a.d.empty() && !a.d.back()) { a.d.pop_back(); }
      for (uint32_t i = 0; i < n && (c || !a.d.empty()); i++) { s += "0123456789abcdefghijklmnopqrstuvwxyz"[c % base]; c /= base; }
    }
    if (neg) { s += '-'; }
    std::ranges::reverse(s);
    return s;
  }
  static bool Read(const std::string& s, int base, Big& r) {  //digits, a sign before; false if they aren't
    r = {};
    size_t i = !s.empty() && (s[0] == '-' || s[0] == '+');
    if (i >= s.size()) { return false; }
    for (; i < s.size(); i++) {
      const char c = s[i] >= 'A' && s[i] <= 'Z' ? s[i] + 32 : s[i];
      uint64_t v = c >= '0' && c <= '9' ? c - '0' : c >= 'a' && c <= 'z' ? c - 'a' + 10 : 99;
      if (v >= uint64_t(base)) { return false; }
      for (uint32_t& x : r.d) { v += uint64_t(x) * base; x = uint32_t(v); v >>= 32; }
      if (v) { r.d.push_back(uint32_t(v)); }
    }
    r.neg = s[0] == '-' && !r.Zero();
    return true;
  }
  double Double() const {  //the nearest, a tie to the even one
    const size_t n = Bits();
    if (n > 1100) { return neg ? -INFINITY : INFINITY; }
    const size_t by = n > 64 ? n - 64 : 0;
    const Big t = DownAbs(*this, by);
    uint64_t u = (t.d.size() > 1 ? uint64_t(t.d[1]) << 32 : 0) | (t.d.empty() ? 0 : t.d[0]);
    if (by && CmpAbs(Up(t, by), Abs()) != 0) { u |= 1; }  //something below: not a tie
    const double v = std::ldexp(double(u), int(by));
    return neg ? -v : v;
  }
  Big Abs() const { Big r = *this; r.neg = false; return r; }
  static Big From(double v) {  //v is whole
    int e = 0;
    const double m = std::frexp(std::fabs(v), &e);
    Big r = e > 63 ? Up(Big(int64_t(std::ldexp(m, 63))), e - 63) : Big(int64_t(std::fabs(v)));
    r.neg = v < 0 && !r.Zero();
    return r;
  }
  //a / b as the nearest decimal, with nothing lost on the way
  static double Ratio(const Big& a, const Big& b) {
    const long s = 66 - (long(a.Bits()) - long(b.Bits()));
    Big q, r;
    DivAbs(s > 0 ? Up(a.Abs(), s) : a.Abs(), s > 0 ? b.Abs() : Up(b.Abs(), -s), q, r);
    if (!r.Zero() && !q.Zero()) { q.d[0] |= 1; }
    //PROBLEM: below the smallest usual decimal (2^-1022) it's rounded twice
    const double v = std::ldexp(q.Double(), int(std::clamp(-s, -5000L, 5000L)));
    return a.neg != b.neg ? -v : v;
  }
  static Big Power(Big a, uint64_t n) {
    Big r(1);
    for (; n; n >>= 1) { if (n & 1) { r = Mul(r, a); } if (n > 1) { a = Mul(a, a); } }
    return r;
  }
};
