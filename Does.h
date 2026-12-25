#pragma once
#include "Values.h"

/******************** WHAT THE MACHINE CAN DO ***********************/
/* Built-in functions, methods and properties, each by a name of its own; which of them a language has and what it calls them
   is told by its library file (Data/code/<language> library.txt: len is how-many-in, and so is .length).
   In a lenient language what isn't given is undefined. None of these can do anything but give a value back, change one it's
   given, or print */
namespace dyn {

inline bool Given(const Args& a, int i) { return i < int(a.a.size()) && a.a[i].k > UNDEFINED; }
inline V At(const Args& a, int i) { return i < int(a.a.size()) ? a.a[i] : V(); }
inline V By(const Args& a, const char* n) { for (const auto& [k, v] : a.named) { if (k == n) { return v; } } return V(); }
inline V Nowt(VM& m) { return V::Make(m.names.lenient ? UNDEFINED : NOTHING); }
inline V Whole(VM& m, double d) { return m.names.decimals ? V::Dec(d) : V::Int(int64_t(d)); }
inline V Yes(bool b) { return V::Of(b); }
//A place told: from the end when below 0, kept within 0 to n
inline int64_t Place(VM& m, const V& v, int64_t n, int64_t none, bool ends = true) {
  if (v.k == UNSET || v.k == UNDEFINED || (v.k == NOTHING && !m.names.lenient)) { return none; }
  if (!m.names.lenient && v.k != WHOLE && v.k != TRUTH) { m.Wrong("not a whole number", {m.KindName(v)}); return none; }
  double d = std::trunc(m.ToNum(v));
  if (std::isnan(d)) { d = 0; }
  if (d < 0) { d = ends ? std::max(0.0, d + n) : 0; }
  return int64_t(std::min(d, double(n)));
}
inline bool TextGiven(VM& m, const V& v) { if (v.k == TEXT) { return true; } m.Wrong("a text it must be", {m.KindName(v)}); return false; }
inline bool NumGiven(VM& m, const V& v) { if (v.Num()) { return true; } m.Wrong("a number it must be", {m.KindName(v)}); return false; }

/******************** ORDER ***********************/
//Merging, by less(b, a): what a program's own function says is never trusted to make sense
template <typename F> void Sort(VM& m, Vec& v, F less) {
  const size_t n = v.size();
  if (!m.Room(n * 16.0)) { return; }
  Vec w(n);
  for (size_t step = 1; step < n && !m.Bad(); step *= 2) {
    for (size_t a = 0; a < n && !m.Bad(); a += step * 2) {
      const size_t b = std::min(a + step, n), e = std::min(b + step, n);
      size_t i = a, j = b, k = a;
      while (i < b && j < e && m.Tick() && !m.Bad()) { if (less(v[j], v[i])) { w[k++] = std::move(v[j++]); } else { w[k++] = std::move(v[i++]); } }
      while (i < b) { w[k++] = std::move(v[i++]); }
      while (j < e) { w[k++] = std::move(v[j++]); }
    }
    v.swap(w);
  }
}
inline void Sorted(VM& m, Vec& v, const V& key, bool back) {
  if (key.k == BOUND && static_cast<Bound*>(key.o)->compares) {  //functools.cmp_to_key: by a function of two
    const V f = static_cast<Bound*>(key.o)->f;
    if (back) { std::ranges::reverse(v); }
    Sort(m, v, [&](const V& x, const V& y) { const V r = m.Call(f, {x, y}); return !m.Bad() && m.Less(r, V::Int(0)); });
    if (back) { std::ranges::reverse(v); }
    return;
  }
  if (key.k > NOTHING) {  //by what key gives of each
    Vec by;
    for (const V& x : v) { const V p = NewList(); L(p).push_back(m.Call(key, {x})); L(p).push_back(x); by.push_back(p); if (m.Bad()) { return; } }
    if (back) { std::ranges::reverse(by); }
    Sort(m, by, [&](const V& a, const V& b) { return m.Less(L(a)[0], L(b)[0]); });
    if (back) { std::ranges::reverse(by); }
    if (m.Bad()) { return; }
    for (size_t i = 0; i < v.size() && i < by.size(); i++) { v[i] = L(by[i])[1]; }
    return;
  }
  if (back) { std::ranges::reverse(v); }
  Sort(m, v, [&](const V& a, const V& b) { return m.Less(a, b); });
  if (back) { std::ranges::reverse(v); }
}
inline V Extreme(VM& m, Args& a, bool most) {  //the most or least of what's given, or of what's in the one given
  V l = NewList();
  if (a.a.size() == 1) { if (!m.Spread(a.a[0], L(l))) { return V(); } } else { L(l) = a.a; }
  const V key = By(a, "key"), none = By(a, "default");
  if (L(l).empty()) { return none.k != UNSET ? none : m.Wrong("the most of none", {most ? "max" : "min"}); }
  V best, by;
  for (const V& x : L(l)) {
    const V k = key.k > NOTHING ? m.Call(key, {x}) : x;
    if (m.Bad()) { return V(); }
    if (best.k == UNSET || (most ? m.Truth(m.Two(B_GT, k, by)) : m.Less(k, by))) { best = x; by = k; }
    if (m.Bad()) { return V(); }
  }
  return best;
}

/******************** LETTERS ***********************/
inline uint32_t Upper(uint32_t c) {
  if (c < 128) { return c >= 'a' && c <= 'z' ? c - 32 : c; }
  if ((c >= 0xE0 && c <= 0xFE && c != 0xF7) || (c >= 0x3B1 && c <= 0x3C9 && c != 0x3C2) || (c >= 0x430 && c <= 0x44F)) { return c - 32; }
  if (c >= 0x450 && c <= 0x45F) { return c - 80; }
  if (c == 0xFF) { return 0x178; }
  if ((c >= 0x100 && c <= 0x137) || (c >= 0x14A && c <= 0x177) || (c >= 0x460 && c <= 0x4FF && !(c >= 0x482 && c <= 0x4CF && c < 0x48A))) { return c & ~1u; }
  if ((c >= 0x139 && c <= 0x148) || (c >= 0x179 && c <= 0x17E)) { return c % 2 ? c : c - 1; }
  return c;
}
inline uint32_t Lower(uint32_t c) {
  if (c < 128) { return c >= 'A' && c <= 'Z' ? c + 32 : c; }
  if ((c >= 0xC0 && c <= 0xDE && c != 0xD7) || (c >= 0x391 && c <= 0x3A9) || (c >= 0x410 && c <= 0x42F)) { return c + 32; }
  if (c >= 0x400 && c <= 0x40F) { return c + 80; }
  if (c == 0x178) { return 0xFF; }
  if ((c >= 0x100 && c <= 0x137) || (c >= 0x14A && c <= 0x177) || (c >= 0x460 && c <= 0x4FF && !(c >= 0x482 && c <= 0x4CF && c < 0x48A))) { return c | 1u; }
  if ((c >= 0x139 && c <= 0x148) || (c >= 0x179 && c <= 0x17E)) { return c % 2 ? c + 1 : c; }
  return c;
}
inline bool Cased(uint32_t c) { return Upper(c) != c || Lower(c) != c || c == 0xDF; }
inline bool Letter(uint32_t c) { return Cased(c) || c == 0xAA || c == 0xBA || (c >= 0x370 && c != 0x37E && !(c >= 0x2000 && c < 0x3005) && !(c >= 0xE000 && c < 0xF900) && !(c >= 0xFF00 && c < 0xFF21) && c < 0x1F000) || (c >= 0x100 && c < 0x250); }  //PROBLEM: about right beyond Latin, Greek and Cyrillic
inline bool Digit(uint32_t c) { return c >= '0' && c <= '9'; }
inline bool Space(uint32_t c) { return (c >= 9 && c <= 13) || c == 32 || (c >= 28 && c <= 31) || c == 0x85 || c == 0xA0 || (c >= 0x2000 && c <= 0x200A) || c == 0x2028 || c == 0x2029 || c == 0x3000 || c == 0xFEFF; }
template <typename F> V Each(const std::string& s, F f) { std::string o; for (size_t i = 0; i < s.size();) { const uint32_t c = LetterAt(s, i); if (c == 0xDF && f(uint32_t('a')) == 'A') { o += "SS"; } else { PutLetter(o, f(c)); } } return NewText(o); }
template <typename F> V AllOf(const std::string& s, F f) { if (s.empty()) { return Yes(false); } for (size_t i = 0; i < s.size();) { if (!f(LetterAt(s, i))) { return Yes(false); } } return Yes(true); }
inline V Stripped(VM& m, const std::string& s, const V& of, bool left, bool right) {
  const auto w = Letters(s, false), c = of.k == TEXT ? Letters(S(of), false) : std::vector<uint32_t>();
  auto off = [&](uint32_t x) { return of.k == TEXT ? std::ranges::find(c, x) != c.end() : Space(x); };
  size_t a = 0, b = w.size();
  while (left && a < b && off(w[a])) { a++; }
  while (right && b > a && off(w[b - 1])) { b--; }
  return NewText(Joined(w, a, b));
}
//Where in s (counted in letters) t is found from a on, up to b; -1 if it isn't
inline int64_t Find(VM& m, const V& s, const V& t, int64_t a, int64_t b, bool last) {
  const std::string &x = S(s), &y = S(t);
  m.ran.steps += x.size() / 16;
  if (static_cast<Text*>(s.o)->ascii) {
    if (a > b || int64_t(y.size()) > b - a) { return -1; }
    const size_t at = last ? x.rfind(y, b - y.size()) : x.find(y, a);
    return at == std::string::npos || int64_t(at) < a || int64_t(at + y.size()) > b ? -1 : int64_t(at);
  }
  const auto p = Letters(x, m.names.units), q = Letters(y, m.names.units);
  const int64_t n = q.size();
  for (int64_t i = last ? b - n : a; last ? i >= a : i + n <= b; i += last ? -1 : 1) { if (i >= 0 && std::equal(q.begin(), q.end(), p.begin() + i)) { return i; } }
  return -1;
}
inline std::vector<std::string> Split(const std::string& s, const std::string& by, int64_t most) {
  std::vector<std::string> o;
  size_t a = 0;
  for (size_t e; (most < 0 || int64_t(o.size()) < most) && (e = s.find(by, a)) != std::string::npos; a = e + by.size()) { o.push_back(s.substr(a, e - a)); }
  o.push_back(s.substr(a));
  return o;
}
inline V Texts(const std::vector<std::string>& v, K k = LIST) { V l = NewList(k); for (const std::string& s : v) { L(l).push_back(NewText(s)); } return l; }
inline V Replaced(VM& m, const std::string& s, const std::string& from, const std::string& to, int64_t most) {
  std::string o;
  size_t a = 0;
  int64_t n = 0;
  if (from.empty()) {  //between all letters
    for (size_t i = 0; i < s.size() && (most < 0 || n < most) && m.Room(o.size() / 64.0); n++) { const size_t was = i; LetterAt(s, i); o += to + s.substr(was, i - was); a = i; }
    return NewText(o + (most < 0 || n < most ? to : s.substr(a)));
  }
  for (size_t e; (most < 0 || n < most) && (e = s.find(from, a)) != std::string::npos; a = e + from.size(), n++) { o += s.substr(a, e - a) + to; if (!(n % 256) && !m.Room(o.size())) { return V(); } }
  return NewText(o + s.substr(a));
}
inline V Padded(VM& m, const V& s, double to, const std::string& with, int side) {  //side: 0 before, 1 after, 2 both
  const auto w = Letters(S(s), m.names.units), f = Letters(with, m.names.units);
  const double n = to - w.size();
  if (!(n > 0) || f.empty()) { return s; }
  if (!m.Room(n * 4)) { return V(); }
  auto fill = [&](size_t n) { std::vector<uint32_t> o(n); for (size_t i = 0; i < n; i++) { o[i] = f[i % f.size()]; } return Joined(o, 0, n); };
  const size_t p = size_t(n), a = side == 0 ? p : side == 1 ? 0 : p / 2 + (p & size_t(to) & 1);
  return NewText(fill(a) + S(s) + fill(p - a));
}

/******************** NUMBERS AS TEXT ***********************/
inline V ReadWhole(VM& m, const std::string& was, int base, bool strict) {  //UNSET when it's none
  size_t a = 0, b = was.size();
  while (a < b && std::isspace((unsigned char)was[a])) { a++; }
  while (b > a && std::isspace((unsigned char)was[b - 1])) { b--; }
  std::string s = was.substr(a, b - a), sign;
  if (!s.empty() && (s[0] == '-' || s[0] == '+')) { sign = s[0] == '-' ? "-" : ""; s = s.substr(1); }
  const char p = s.size() > 1 && s[0] == '0' ? s[1] | 32 : 0;
  if ((p == 'x' && (base == 16 || !base)) || (strict && ((p == 'b' && (base == 2 || !base)) || (p == 'o' && (base == 8 || !base))))) { base = p == 'x' ? 16 : p == 'b' ? 2 : 8; s = s.substr(2); if (strict && s.starts_with("_")) { s = s.substr(1); } }
  if (!base) { base = 10; }
  std::string d;
  for (size_t i = 0; i < s.size(); i++) {
    if (strict && s[i] == '_' && i && i + 1 < s.size() && s[i - 1] != '_') { continue; }
    const char c = s[i] | 32;
    if ((s[i] >= '0' && s[i] <= '9' ? s[i] - '0' : c >= 'a' && c <= 'z' ? c - 'a' + 10 : 99) >= base) { if (strict) { return V(); } break; }
    d += s[i];
  }
  m.ran.steps += d.size() * d.size() / 64;
  Big n;
  if (d.empty() || !m.Tick() || !Big::Read(sign + d, base, n)) { return V(); }
  return NewBig(n);
}
//d with n digits after the point, a tie away from zero (all its own digits written out, then rounded here)
inline std::string FixedUp(double d, int n) {
  std::string s = Fixed(std::fabs(d), 1080);
  const size_t dot = s.find('.');
  const bool up = s[dot + 1 + n] >= '5';
  s.resize(dot + 1 + n);
  if (up) { int i = s.size() - 1; for (; i >= 0; i--) { if (s[i] == '.') { continue; } if (s[i] == '9') { s[i] = '0'; continue; } s[i]++; break; } if (i < 0) { s = "1" + s; } }
  if (!n) { s.pop_back(); }
  return (d < 0 && s.find_first_not_of("0.") != std::string::npos ? "-" : d < 0 ? "-" : "") + s;
}
inline std::string InBase(double v, int base) {
  const bool neg = v < 0;
  v = std::fabs(v);
  double whole = std::floor(v), part = v - whole, by = std::max(0.5 * (std::nextafter(v, INFINITY) - v), std::nextafter(0.0, 1.0));
  const char* D = "0123456789abcdefghijklmnopqrstuvwxyz";
  std::string f;
  if (part >= by) {
    do {
      part *= base; by *= base;
      const int g = int(part);
      f += D[g];
      part -= g;
      if ((part > 0.5 || (part == 0.5 && (g & 1))) && part + by > 1) {
        while (true) { if (f.empty()) { whole += 1; break; } const char c = f.back(); f.pop_back(); const int g = c > '9' ? c - 'a' + 10 : c - '0'; if (g + 1 < base) { f += D[g + 1]; break; } }
        break;
      }
    } while (part >= by);
  }
  std::string s;
  int e = 0;
  for (std::frexp(whole, &e); e > 53; std::frexp(whole, &e)) { whole /= base; s += '0'; }
  whole = std::floor(whole);
  do { const double r = std::fmod(whole, base); s += D[int(r)]; whole = (whole - r) / base; } while (whole > 0);
  if (neg) { s += '-'; }
  std::ranges::reverse(s);
  return s + (f.empty() ? "" : "." + f);
}

/******************** DATA AS TEXT ***********************/
struct Json {
  VM& m;
  std::string step;
  V fn;
  std::string Quoted(const std::string& s) const {
    std::string o = "\"";
    char b[8];
    for (size_t i = 0; i < s.size();) {
      const size_t was = i;
      const uint32_t c = LetterAt(s, i);
      if (c == '"' || c == '\\') { o += '\\'; o += char(c); }
      else if (const char* p = c && c < 32 ? std::strchr("\bb\ff\nn\rr\tt", int(c)) : nullptr) { o += '\\'; o += p[1]; }
      else if (!m.names.lenient && c >= 0x10000) { std::snprintf(b, 8, "\\u%04x", 0xD800 + ((c - 0x10000) >> 10)); o += b; std::snprintf(b, 8, "\\u%04x", 0xDC00 + (c & 0x3FF)); o += b; }
      else if (c < 32 || (c >= 0xD800 && c < 0xE000) || (!m.names.lenient && c >= 127)) { std::snprintf(b, 8, "\\u%04x", c); o += b; }
      else { o += s.substr(was, i - was); }
    }
    return o + "\"";
  }
  bool Put(const V& at, V v, const std::string& in, std::string& o) {  //false: nothing to write (undefined, a function)
    if (m.Bad() || !m.Tick()) { return false; }
    if (v.k == THING || v.k == MAP) { const V f = m.Member(v, NewText("toJSON"), false); if (f.k == FUNC || f.k == BOUND) { Args a; a.self = v; a.a.push_back(at); v = m.CallWith(f, a); } }
    if (fn.k == FUNC) { v = m.Call(fn, {at, v}); }
    if (m.Bad() || v.k == UNSET || v.k == UNDEFINED || v.k == FUNC || v.k == NATIVE || v.k == BOUND || v.k == KIND) { return false; }
    if (v.k == TEXT) { o += Quoted(S(v)); return true; }
    if (v.k == NOTHING || v.k == TRUTH) { o += v.k == NOTHING ? "null" : v.i ? "true" : "false"; return true; }
    if (!m.names.lenient && v.k == DECIMAL && !std::isfinite(v.d)) { o += std::isnan(v.d) ? "NaN" : v.d < 0 ? "-Infinity" : "Infinity"; return true; }
    if (!m.names.lenient && v.k > TEXT && v.k != LIST && v.k != FIXED && v.k != MAP) { m.Wrong("no data of it", {m.KindName(v)}); return false; }
    if (v.k < TEXT) { o += v.k == DECIMAL && !std::isfinite(v.d) ? "null" : m.Str_(v); return true; }
    if (!m.showing.insert(v.o).second || m.showing.size() > 900) { m.Wrong("holds itself"); return false; }
    const std::string deep = in + step, sep = step.empty() ? m.names.lenient ? "," : ", " : ",\n" + deep, open = step.empty() ? "" : "\n" + deep, end = step.empty() ? "" : "\n" + in;
    bool any = false;
    const bool list = v.k == LIST || v.k == FIXED;
    std::string s;
    if (list) { for (size_t i = 0; i < L(v).size() && !m.Bad(); i++) { const V x = L(v)[i]; s += any ? sep : open; any = true; if (!Put(NewText(std::to_string(i)), x, deep, s)) { s += "null"; } if (!m.Room(s.size() / 64.0)) { break; } } }
    else if (v.k == THING || (v.k == MAP && M(v).style != Table::MAPPED)) {
      const Table& t = v.k == THING ? *TH(v).members : M(v);
      for (int i : m.RowsOf(t)) { const V k = t.rows[i].key, x = t.rows[i].val; std::string y; if (!Put(k, x, deep, y)) { if (m.Bad()) { break; } continue; } s += (any ? sep : open) + (k.k == NOTHING ? "\"null\"" : k.k == TRUTH ? k.i ? "\"true\"" : "\"false\"" : Quoted(m.Str_(k))) + (step.empty() && m.names.lenient ? ":" : ": ") + y; any = true; }
    }
    m.showing.erase(v.o);
    o += (list ? "[" : "{") + s + (any ? end : "") + (list ? "]" : "}");
    return !m.Bad();
  }
  V Read(const std::string& s, size_t& i, int deep) {
    auto space = [&]() { while (i < s.size() && std::strchr(" \t\n\r", s[i])) { i++; } };
    auto bad = [&]() { return m.Wrong("not such data", i < s.size() ? std::vector<std::string>{s.substr(i, 1), std::to_string(i)} : std::vector<std::string>{"end", std::to_string(i)}); };
    space();
    if (i >= s.size() || deep > 500 || !m.Tick()) { return bad(); }
    for (const auto& [w, v] : std::vector<std::pair<std::string, V>>{{"true", Yes(true)}, {"false", Yes(false)}, {"null", V::Make(NOTHING)}}) { if (!s.compare(i, w.size(), w)) { i += w.size(); return v; } }
    if (s[i] == '"') {
      std::string o;
      for (i++; i < s.size() && s[i] != '"'; ) {
        if ((unsigned char)s[i] < 32) { return bad(); }
        if (s[i] != '\\') { o += s[i++]; continue; }
        if (++i >= s.size()) { return bad(); }
        const char c = s[i++];
        if (c == 'u') { uint32_t u = 0; for (int k = 0; k < 4; k++, i++) { if (i >= s.size() || !std::isxdigit((unsigned char)s[i])) { return bad(); } u = u * 16 + (s[i] <= '9' ? s[i] - '0' : (s[i] | 32) - 'a' + 10); } PutLetter(o, u); }
        else if (const char* p = std::strchr("b\bf\fn\nr\rt\t", c); p && c) { o += p[1]; }
        else if (c == '"' || c == '\\' || c == '/') { o += c; } else { i--; return bad(); }
      }
      if (i >= s.size()) { return bad(); }
      i++;
      return NewText(o);
    }
    if (s[i] == '-' || Digit(s[i])) {
      const size_t a = i;
      while (i < s.size() && (Digit(s[i]) || std::strchr("+-.eE", s[i]))) { i++; }
      bool ok;
      const double d = VM::ReadNum(s.substr(a, i - a), ok);
      if (!ok) { i = a; return bad(); }
      if (Big b; !m.names.decimals && s.substr(a, i - a).find_first_of(".eE") == std::string::npos && Big::Read(s.substr(a, i - a), 10, b)) { return NewBig(b); }
      return V::Dec(d);
    }
    if (s[i] == '[' || s[i] == '{') {
      const bool list = s[i++] == '[';
      V o = list ? NewList() : m.names.lenient ? NewMap(MAP, true, Table::OBJECT) : NewMap(MAP, false);
      space();
      if (i < s.size() && s[i] == (list ? ']' : '}')) { i++; return o; }
      while (true) {
        V k;
        space();
        if (!list) { if (i >= s.size() || s[i] != '"') { return bad(); } k = Read(s, i, deep + 1); space(); if (m.Bad()) { return V(); } if (i >= s.size() || s[i++] != ':') { return bad(); } }
        const V x = Read(s, i, deep + 1);
        if (m.Bad()) { return V(); }
        if (list) { L(o).push_back(x); } else { M(o).Put(k, x); }
        space();
        if (i >= s.size()) { return bad(); }
        if (s[i] == ',') { i++; continue; }
        if (s[i] != (list ? ']' : '}')) { return bad(); }
        i++;
        return o;
      }
    }
    return bad();
  }
};
//"{} and {1:>5} of {name.x[0]}"
inline V Filled(VM& m, const std::string& f, const Args& a) {
  std::string o;
  size_t next = 0;
  for (size_t i = 0; i < f.size(); i++) {
    if ((f[i] == '{' || f[i] == '}') && i + 1 < f.size() && f[i + 1] == f[i]) { o += f[i++]; continue; }
    if (f[i] == '}') { return m.Wrong("half a form"); }
    if (f[i] != '{') { o += f[i]; continue; }
    int deep = 1;
    size_t e = i + 1;
    for (; e < f.size(); e++) { deep += f[e] == '{' ? 1 : f[e] == '}' ? -1 : 0; if (!deep) { break; } }
    if (deep) { return m.Wrong("half a form"); }
    std::string w = f.substr(i + 1, e - i - 1), form;
    i = e;
    if (const size_t c = w.find(':'); c != std::string::npos) { form = w.substr(c + 1); w = w.substr(0, c); }
    char as = 0;
    if (const size_t c = w.find('!'); c != std::string::npos && c + 1 < w.size()) { as = w[c + 1]; w = w.substr(0, c); }
    const size_t n = std::min(w.find_first_of(".["), w.size());
    const std::string who = w.substr(0, n);
    V v;
    if (who.empty() || std::ranges::all_of(who, [](char c) { return Digit(c); })) { const size_t k = who.empty() ? next++ : std::strtoul(who.c_str(), nullptr, 10); if (k >= a.a.size()) { return m.Wrong("no such place given", {std::to_string(k)}); } v = a.a[k]; }
    else { v = By(a, who.c_str()); if (v.k == UNSET) { return m.Wrong("no such key", {m.Quote(who)}); } }
    for (size_t k = n; k < w.size() && !m.Bad();) {
      if (w[k] == '.') { const size_t e = std::min(w.find_first_of(".[", k + 1), w.size()); v = m.Member(v, NewText(w.substr(k + 1, e - k - 1))); k = e; }
      else { const size_t e = w.find(']', k); if (e == std::string::npos) { return m.Wrong("half a form"); } const std::string x = w.substr(k + 1, e - k - 1); v = m.Item(v, !x.empty() && std::ranges::all_of(x, [](char c) { return Digit(c); }) ? V::Int(std::strtol(x.c_str(), nullptr, 10)) : NewText(x)); k = e + 1; }
    }
    if (m.Bad()) { return V(); }
    if (as) { v = as == 'r' ? NewText(m.Shown(v)) : m.Str(v); }
    if (form.find('{') != std::string::npos) { const V g = Filled(m, form, a); if (m.Bad()) { return V(); } form = S(g); }
    const V s = m.Formed(v, form);
    if (m.Bad()) { return V(); }
    o += S(s);
  }
  return NewText(o);
}

/******************** THE DOINGS ***********************/
template <double (*F)(double)> V Dec1(VM& m, Args& a) {
  if (!m.names.lenient && !NumGiven(m, a.a[0])) { return V(); }
  const double x = m.ToNum(a.a[0]), r = F(x);
  if (!m.names.lenient && std::isnan(r) && !std::isnan(x)) { return m.Wrong("outside where it's told", {DecStr(x, false)}); }
  if (!m.names.lenient && std::isinf(r) && !std::isinf(x)) { return m.Wrong("too large"); }
  return V::Dec(r);
}
inline V Along1(VM& m, const V& of) { return m.Iterate(of); }
inline V Rounded(VM& m, const V& v, double (*f)(double)) {  //to a whole number
  if (v.k == WHOLE || v.k == BIG || v.k == TRUTH) { return v.k == TRUTH ? V::Int(v.i) : v; }
  if (m.names.lenient) { return V::Dec(f(m.ToNum(v))); }
  if (!NumGiven(m, v)) { return V(); }
  if (!std::isfinite(v.d)) { return m.Wrong(std::isnan(v.d) ? "no whole of nan" : "no whole of infinity"); }
  return NewBig(Big::From(f(v.d)));
}
inline V MapOver(VM& m, Args& a, int how) {  //how: 0 for each, 1 what it gives, 2 those it's so of, 3 all, 4 any, 5 the first, 6 its place, 7 the last, 8 its place
  const V l = a.self, f = a.a[0];
  if (f.k < FUNC || f.k > KIND) { return m.Wrong("not a function", {m.Shown(f)}); }
  V o = how == 1 || how == 2 ? NewList() : V();
  const bool back = how >= 7;
  const int64_t n = L(l).size();
  for (int64_t j = 0; j < n && j < int64_t(back ? n : L(l).size()); j++) {
    const int64_t i = back ? n - 1 - j : j;
    if (i >= int64_t(L(l).size())) { continue; }
    const V x = L(l)[i], r = m.Call(f, {x, V::Dec(i), l});
    if (m.Bad()) { return V(); }
    if (how == 1) { L(o).push_back(r); continue; }
    if (!how) { continue; }
    const bool so = m.Truth(r);
    if (how == 2 && so) { L(o).push_back(x); }
    if (how == 3 && !so) { return Yes(false); }
    if (how == 4 && so) { return Yes(true); }
    if (how >= 5 && so) { return how % 2 ? x : V::Dec(i); }
  }
  return how == 1 || how == 2 ? o : how == 3 ? Yes(true) : how == 4 ? Yes(false) : how == 6 || how == 8 ? V::Dec(-1) : V::Make(UNDEFINED);
}
inline V Reduced(VM& m, Args& a, bool back) {
  const V l = a.self, f = a.a[0];
  int64_t n = L(l).size(), j = 0;
  V r = At(a, 1);
  if (a.a.size() < 2) { if (!n) { return m.Wrong("the most of none", {"reduce"}); } r = L(l)[back ? n - 1 : 0]; j = 1; }
  for (; j < n && !m.Bad(); j++) { const int64_t i = back ? n - 1 - j : j; if (i < int64_t(L(l).size())) { const V x = L(l)[i]; r = m.Call(f, {r, x, V::Dec(i), l}); } }
  return r;
}
inline void Flat(VM& m, const V& l, double deep, Vec& out) { for (size_t i = 0; i < L(l).size() && m.Tick(); i++) { const V x = L(l)[i]; if (x.k == LIST && deep >= 1 && m.within < 900) { m.within++; Flat(m, x, deep - 1, out); m.within--; } else { out.push_back(x); } } }
inline V Seeing(const V& of, View::What w) { View* v = new View; v->of = of; v->what = w; return V(VIEW, v); }
inline V SetOf(VM& m, const V& from) { V s = NewMap(SET, m.names.lenient), l = NewList(); if (from.k > NOTHING && !m.Spread(from, L(l))) { return V(); } for (const V& x : L(l)) { if (!m.Hashable(x)) { return V(); } M(s).Put(m.KeyOf(x), V()); } return s; }
inline V Going(const V& l) { Iter* i = new Iter; i->of = l; return V(ITER, i); }
inline bool Fill(VM& m, const V& to, const V& from) {  //a map with what's in another, or pairs
  if (from.k == MAP) { for (const auto& r : M(V(from)).rows) { if (r.key.k != UNSET) { M(to).Put(r.key, r.val); } } return true; }
  V l = NewList();
  if (!m.Spread(from, L(l))) { return false; }
  for (const V& p : L(l)) {
    V q = NewList();
    if (m.names.lenient) { const V k = m.Item(p, V::Dec(0)), x = m.Item(p, V::Dec(1)); if (m.Bad()) { return false; } M(to).Put(m.KeyOf(k), x); continue; }
    if (!m.Spread(p, L(q))) { return false; }
    if (L(q).size() != 2) { m.Wrong("not pairs", {std::to_string(L(q).size())}); return false; }
    if (!m.Hashable(L(q)[0])) { return false; }
    M(to).Put(L(q)[0], L(q)[1]);
  }
  return true;
}
inline V Powered(VM& m, const V& a, const V& b, const V& by) {  //its remainder by by
  if (by.k == UNSET || by.k == NOTHING) { return m.Two(B_POW, a, b); }
  Big x = B(a), n = B(b), q, r, o(1);
  const Big d = B(by);
  if (d.Zero() || n.neg) { return m.Wrong("remainder of dividing by zero"); }
  Big::DivDown(o, d, q, r);
  o = r;
  Big::DivDown(x, d, q, x);
  for (size_t i = 0; i < n.Bits() && m.Tick(); i++) { if (n.d[i / 32] >> (i % 32) & 1) { Big::DivDown(Big::Mul(o, x), d, q, o); } Big::DivDown(Big::Mul(x, x), d, q, x); m.ran.steps += d.d.size() * d.d.size() / 2; }
  return NewBig(o);
}
inline Big Gcd(Big a, Big b) { a.neg = b.neg = false; Big q, r; while (!b.Zero()) { Big::DivDown(a, b, q, r); a = b; b = r; } return a; }
inline V Object(const V& v, bool& ok) { ok = v.k == THING || (v.k == MAP && M(v).style == Table::OBJECT); return v; }
inline V Entries(VM& m, const V& v, int what) {  //0 names, 1 values, 2 both
  V o = NewList();
  auto put = [&](const V& k, const V& x) { if (what == 2) { V p = NewList(); L(p).push_back(k); L(p).push_back(x); L(o).push_back(p); } else { L(o).push_back(what ? x : k); } };
  if (v.k == LIST) { for (size_t i = 0; i < L(v).size(); i++) { put(NewText(std::to_string(i)), L(v)[i]); } return o; }
  if (v.k == TEXT) { for (size_t i = 0; i < m.Count(v); i++) { put(NewText(std::to_string(i)), m.LetterOf(v, i)); } return o; }
  if (v.k <= NOTHING) { return m.Wrong("no parts of nothing", {m.Str_(v)}); }
  bool ok;
  Object(v, ok);
  if (ok) { const Table& t = v.k == THING ? *TH(v).members : M(v); for (int i : m.RowsOf(t)) { put(t.rows[i].key, t.rows[i].val); } }
  return o;
}
inline V KeysIn(VM& m, const V& v, int what) {  //a map's or set's or list's own going through: 0 keys, 1 values, 2 both
  V o = NewList();
  auto put = [&](const V& k, const V& x) { if (what == 2) { V p = NewList(); L(p).push_back(k); L(p).push_back(x); L(o).push_back(p); } else { L(o).push_back(what ? x : k); } };
  if (v.k == LIST) { for (size_t i = 0; i < L(v).size(); i++) { put(V::Dec(i), L(v)[i]); } }
  else { for (const auto& r : M(v).rows) { if (r.key.k != UNSET) { put(r.key, v.k == SET ? r.key : r.val); } } }
  return Going(o);
}
inline bool KindOk(VM& m, const V& v, const V& k) {
  if (k.k == FIXED) { for (const V& x : L(k)) { if (KindOk(m, v, x)) { return true; } } return false; }
  if (k.k != KIND) { m.Wrong("not a kind"); return false; }
  return m.IsA(v, k);
}

#define FN1(lo, hi, ...) {[](VM& m, Args& a) -> V { (void)m; (void)a; __VA_ARGS__ }, lo, hi}
#define FNN(lo, hi, named, ...) {[](VM& m, Args& a) -> V { (void)m; (void)a; __VA_ARGS__ }, lo, hi, named}
inline const std::map<std::string, Does>& Doings() {
  static const std::map<std::string, Does> all = {
    /******************** SAYING ***********************/
    {"show-line", FNN(0, -1, "sep end flush", {
      const V sep = By(a, "sep"), end = By(a, "end");
      std::string s;
      size_t first = 0;
      if (m.names.laid && a.a.size() > 1 && a.a[0].k == TEXT && S(a.a[0]).find('%') != std::string::npos) {  //console.log("%d", x)
        const std::string& f = S(a.a[0]);
        size_t n = 1;
        for (size_t i = 0; i < f.size(); i++) {
          if (f[i] != '%' || i + 1 >= f.size()) { s += f[i]; continue; }
          const char c = f[i + 1];
          if (c == '%') { s += '%'; i++; continue; }
          if (n >= a.a.size() || !std::strchr("sdifjoO", c)) { s += f[i]; continue; }
          const V& v = a.a[n++];
          s += c == 's' ? (v.k == TEXT || v.k < TEXT ? v.k == DECIMAL && v.d == 0 && std::signbit(v.d) ? "-0" : m.Str_(v) : m.Laid(v, 0)) : c == 'd' ? (v.Held() && v.k != TEXT ? "NaN" : DecStr(m.ToNum(v), true)) : c == 'i' ? DecStr(std::trunc(m.ToNum(v)), true) : c == 'f' ? DecStr(m.ToNum(v), true) : m.Laid(v, 0);
          i++;
        }
        first = n;
      }
      for (size_t i = first; i < a.a.size() && !m.Bad(); i++) { s += (i ? sep.k == TEXT ? S(sep) : " " : "") + (m.names.laid && a.a[i].k != TEXT ? m.Laid(a.a[i], 0) : m.Str_(a.a[i])); }
      if (!m.Bad()) { m.Print(s + (end.k == TEXT ? S(end) : "\n")); }
      return Nowt(m);
    })},
    {"show-text", FN1(1, 1, { const V t = m.names.lenient ? m.Str(a.a[0]) : a.a[0]; if (m.Bad() || !TextGiven(m, t)) { return V(); } m.Print(S(t)); return m.names.lenient ? Yes(true) : V::Int(int64_t(m.Count(t))); })},  //with no line's end after it
    {"text-of", FN1(0, 1, return !a.n ? NewText("") : m.Str(a.a[0]);)},
    {"text-as-code", FN1(1, 1, return NewText(m.Shown(a.a[0]));)},
    {"text-by-form", FN1(1, 2, return m.Formed(a.a[0], Given(a, 1) ? S(a.a[1]) : "");)},
    {"form-filled", {[](VM& m, Args& a) -> V { return Filled(m, S(a.self), a); }, 0, -1, "*"}},
    {"letter-of-code", FN1(1, -1, {
      std::string s;
      for (const V& v : a.a) { const double d = m.ToNum(v); if (!m.names.lenient && (v.k != WHOLE || d < 0 || d > 0x10FFFF)) { return m.Wrong("no such letter"); } PutLetter(s, m.names.lenient ? uint32_t(m.To32(v)) & 0xFFFF : uint32_t(d)); }
      return NewText(s);
    })},
    {"code-of-letter", FN1(1, 1, { if (!TextGiven(m, a.a[0])) { return V(); } if (m.Count(a.a[0]) != 1) { return m.Wrong("one letter it must be", {std::to_string(m.Count(a.a[0]))}); } size_t i = 0; return V::Int(LetterAt(S(a.a[0]), i)); })},
    {"code-at", FN1(0, 1, { const auto w = Letters(S(a.self), true); const double i = Given(a, 0) ? std::trunc(m.ToNum(a.a[0])) : 0; return V::Dec(i >= 0 && i < w.size() ? w[size_t(i)] : NAN); })},
    {"full-code-at", FN1(0, 1, { const auto w = Letters(S(a.self), true); const double i = Given(a, 0) ? std::trunc(m.ToNum(a.a[0])) : 0; if (!(i >= 0 && i < w.size())) { return V::Make(UNDEFINED); } const std::string s = Joined(w, i, std::min<size_t>(w.size(), i + 2)); size_t k = 0; return V::Dec(LetterAt(s, k)); })},
    {"in-base-16", FN1(1, 1, if (a.a[0].k != WHOLE && a.a[0].k != BIG && a.a[0].k != TRUTH) { return m.Wrong("not a whole number", {m.KindName(a.a[0])}); } return m.Formed(a.a[0], "#x");)},
    {"in-base-8", FN1(1, 1, if (a.a[0].k != WHOLE && a.a[0].k != BIG && a.a[0].k != TRUTH) { return m.Wrong("not a whole number", {m.KindName(a.a[0])}); } return m.Formed(a.a[0], "#o");)},
    {"in-base-2", FN1(1, 1, if (a.a[0].k != WHOLE && a.a[0].k != BIG && a.a[0].k != TRUTH) { return m.Wrong("not a whole number", {m.KindName(a.a[0])}); } return m.Formed(a.a[0], "#b");)},
    /******************** NUMBERS ***********************/
    {"whole-of", FNN(0, 2, "base", {
      if (a.a.empty()) { return V::Int(0); }
      const V v = a.a[0], base = Given(a, 1) ? a.a[1] : By(a, "base");
      if (v.k == TEXT) { const int b = base.k == WHOLE ? int(base.i) : 10; const V r = b == 0 || (b > 1 && b < 37) ? ReadWhole(m, S(v), b, true) : V(); return r.k == UNSET ? m.Wrong("no whole number", {std::to_string(b), m.Quote(S(v))}) : r; }
      if (V f; m.Own(v, "whole", f)) { Args x; return m.CallWith(f, x); }
      if (!v.Num()) { return m.Wrong("no whole of this", {m.KindName(v)}); }
      return Rounded(m, v, std::trunc);
    })},
    {"decimal-of", FN1(0, 1, {
      if (a.a.empty()) { return V::Dec(0); }
      const V v = a.a[0];
      if (v.k == TEXT) {
        std::string s = S(Stripped(m, S(v), V(), true, true)), t = S(Each(s, Lower));
        for (size_t i = 1; i + 1 < s.size(); i++) { if (s[i] == '_' && Digit(s[i - 1]) && Digit(s[i + 1])) { s.erase(i, 1); } }
        if (t == "inf" || t == "+inf" || t == "infinity" || t == "-inf" || t == "-infinity") { return V::Dec(t[0] == '-' ? -INFINITY : INFINITY); }
        if (t == "nan") { return V::Dec(NAN); }
        bool ok;
        const double d = VM::ReadNum(s, ok);
        return ok ? V::Dec(d) : m.Wrong("no decimal", {m.Quote(S(v))});
      }
      if (V f; m.Own(v, "decimal", f)) { Args x; return m.CallWith(f, x); }
      if (!v.Num()) { return m.Wrong("no decimal of this", {m.KindName(v)}); }
      const double d = Num(v);
      return std::isinf(d) && v.k == BIG ? m.Wrong("too large for a decimal") : V::Dec(d);
    })},
    {"number-of", FN1(0, 1, return V::Dec(At(a, 0).k == UNDEFINED ? 0 : m.ToNum(At(a, 0)));)},  //PROBLEM: undefined given is taken as nothing given
    {"truth-of", FN1(0, 1, return Yes(!a.a.empty() && m.Truth(a.a[0]));)},
    {"whole-read", FN1(1, 2, { const std::string s = m.Str_(a.a[0]); const int b = Given(a, 1) ? m.To32(a.a[1]) : 0; if (b && (b < 2 || b > 36)) { return V::Dec(NAN); } const V r = ReadWhole(m, s, b, false); return V::Dec(r.k == UNSET ? NAN : Num(r)); })},
    {"decimal-read", FN1(1, 1, {
      const std::string s = S(Stripped(m, m.Str_(a.a[0]), V(), true, false));
      size_t i = !s.empty() && (s[0] == '-' || s[0] == '+');
      if (!s.compare(i, 8, "Infinity")) { return V::Dec(s[0] == '-' ? -INFINITY : INFINITY); }
      double d = NAN;
      if (i < s.size() && (Digit(s[i]) || (s[i] == '.' && i + 1 < s.size() && Digit(s[i + 1])))) { std::from_chars(s.data() + i, s.data() + s.size(), d); if (s[0] == '-') { d = -d; } }
      return V::Dec(d);
    })},
    {"is-nan", FN1(1, 1, return Yes(std::isnan(m.ToNum(a.a[0])));)},
    {"is-infinite", FN1(1, 1, return Yes(std::isinf(m.ToNum(a.a[0])));)},
    {"is-finite", FN1(1, 1, return Yes(std::isfinite(m.ToNum(a.a[0])));)},
    {"is-nan-itself", FN1(1, 1, return Yes(a.a[0].k == DECIMAL && std::isnan(a.a[0].d));)},
    {"is-finite-itself", FN1(1, 1, return Yes(a.a[0].k == DECIMAL && std::isfinite(a.a[0].d));)},
    {"is-whole-itself", FN1(0, 0, return Yes(std::isfinite(a.self.d) && a.self.d == std::floor(a.self.d));)},
    {"is-whole", FN1(1, 1, return Yes(a.a[0].k == DECIMAL && std::isfinite(a.a[0].d) && a.a[0].d == std::floor(a.a[0].d));)},
    {"is-safely-whole", FN1(1, 1, return Yes(a.a[0].k == DECIMAL && a.a[0].d == std::floor(a.a[0].d) && std::fabs(a.a[0].d) <= 9007199254740991.0);)},
    {"distance-from-zero", FN1(1, 1, { const V v = a.a[0]; if (m.names.lenient) { return V::Dec(std::fabs(m.ToNum(v))); } if (V f; m.Own(v, "absolute", f)) { Args x; return m.CallWith(f, x); } if (!NumGiven(m, v)) { return V(); } return v.k == DECIMAL ? V::Dec(std::fabs(v.d)) : CmpNum(v, V::Int(0)) < 0 ? m.One(U_NEG, v) : m.One(U_POS, v); })},
    {"nearest-whole", FN1(1, 1, { const double x = m.ToNum(a.a[0]), f = std::floor(x), r = x - f >= 0.5 ? f + 1 : f; return V::Dec(r == 0 && (x < 0 || std::signbit(x)) ? -0.0 : r); })},
    {"rounded", FNN(1, 2, "ndigits", {  //a tie to the even one
      const V v = a.a[0], n = Given(a, 1) ? a.a[1] : By(a, "ndigits");
      if (V f; m.Own(v, "rounded", f)) { Args x; if (n.k > NOTHING) { x.a.push_back(n); } return m.CallWith(f, x); }
      if (!NumGiven(m, v)) { return V(); }
      if (n.k <= NOTHING) { return Rounded(m, v, std::nearbyint); }
      if (n.k != WHOLE) { return m.Wrong("not a whole number", {m.KindName(n)}); }
      if (v.k == DECIMAL) {
        if (!std::isfinite(v.d) || n.i > 330) { return v; }
        if (n.i >= 0) { return V::Dec(std::strtod(Fixed(v.d, int(n.i)).c_str(), nullptr)); }
        const double p = std::pow(10.0, double(-n.i));
        return V::Dec(std::nearbyint(v.d / p) * p);
      }
      if (n.i >= 0) { return m.One(U_POS, v); }
      if (n.i < -10000) { return V::Int(0); }
      const Big p = Big::Power(Big(10), -n.i), x = B(v);
      Big q, r;
      Big::DivDown(x, p, q, r);
      const int c = Big::Cmp(Big::Add(r, r), p);
      if (c > 0 || (!c && !q.Zero() && (q.d[0] & 1))) { q = Big::Add(q, Big(1)); }
      return NewBig(Big::Mul(q, p));
    })},
    {"whole-below", FN1(1, 1, return Rounded(m, a.a[0], std::floor);)},
    {"whole-above", FN1(1, 1, return Rounded(m, a.a[0], std::ceil);)},
    {"whole-part-of", FN1(1, 1, return Rounded(m, a.a[0], std::trunc);)},
    {"sign-of", FN1(1, 1, { const double x = m.ToNum(a.a[0]); return V::Dec(std::isnan(x) || x == 0 ? x : x < 0 ? -1 : 1); })},
    {"square-root-of", FN1(1, 1, {
      if (!m.names.lenient && !NumGiven(m, a.a[0])) { return V(); }
      const double x = m.ToNum(a.a[0]);
      return x < 0 && !m.names.lenient ? m.Wrong("no root of less than zero", {DecStr(x, false)}) : V::Dec(std::sqrt(x));
    })},
    {"cube-root-of", FN1(1, 1, { const double x = m.ToNum(a.a[0]); return V::Dec(m.names.lenient ? double(cbrtl(x)) : std::cbrt(x)); })}, {"exponential-of", {Dec1<std::exp>, 1, 1}}, {"exponential-less-1", {Dec1<std::expm1>, 1, 1}},
    {"logarithm-of", {[](VM& m, Args& a) -> V {
      if (!m.names.lenient && (!NumGiven(m, a.a[0]) || (Given(a, 1) && !NumGiven(m, a.a[1])))) { return V(); }
      const double x = m.ToNum(a.a[0]);
      if (!m.names.lenient && !(x > 0) && !std::isnan(x)) { return m.Wrong("no logarithm", {DecStr(x, false)}); }
      const double y = Given(a, 1) && !m.names.lenient ? m.ToNum(a.a[1]) : 0;
      if (a.a[0].k == BIG && std::isinf(x)) { const Big& b = B(a.a[0]); const size_t by = b.Bits() - 64; Big q; Big r; Big::DivDown(b, Big::Up(Big(1), by), q, r); const double l = std::log(q.Double()) + double(by) * M_LN2; return V::Dec(y ? l / std::log(y) : l); }
      if (y == 0 && !(Given(a, 1) && !m.names.lenient)) { return V::Dec(std::log(x)); }
      if (std::log(y) == 0) { return m.Wrong("divided by zero"); }
      return V::Dec(std::log(x) / std::log(y));
    }, 1, 2}},
    {"logarithm-2-of", FN1(1, 1, { const double x = m.ToNum(a.a[0]); return !m.names.lenient && !(x > 0) && !std::isnan(x) ? m.Wrong("no logarithm", {DecStr(x, false)}) : V::Dec(std::log2(x)); })},
    {"logarithm-10-of", FN1(1, 1, { const double x = m.ToNum(a.a[0]); return !m.names.lenient && !(x > 0) && !std::isnan(x) ? m.Wrong("no logarithm", {DecStr(x, false)}) : V::Dec(std::log10(x)); })},
    {"logarithm-of-1-more", {Dec1<std::log1p>, 1, 1}},
    {"sine-of", {Dec1<std::sin>, 1, 1}}, {"cosine-of", {Dec1<std::cos>, 1, 1}}, {"tangent-of", {Dec1<std::tan>, 1, 1}},
    {"arcsine-of", {Dec1<std::asin>, 1, 1}}, {"arccosine-of", {Dec1<std::acos>, 1, 1}}, {"arctangent-of", {Dec1<std::atan>, 1, 1}},
    {"hyperbolic-sine-of", {Dec1<std::sinh>, 1, 1}}, {"hyperbolic-cosine-of", {Dec1<std::cosh>, 1, 1}}, {"hyperbolic-tangent-of", {Dec1<std::tanh>, 1, 1}},
    {"decimal-distance", {Dec1<std::fabs>, 1, 1}},
    {"angle-of", FN1(2, 2, return V::Dec(std::atan2(m.ToNum(a.a[0]), m.ToNum(a.a[1])));)},
    {"decimal-power-of", FN1(2, 2, {
      const double x = m.ToNum(a.a[0]), y = m.ToNum(a.a[1]);
      if (m.names.lenient) { return m.Loose(B_LPOW, V::Dec(x), V::Dec(y)); }
      const double r = std::pow(x, y);
      if (std::isfinite(x) && std::isfinite(y)) { if (std::isnan(r) || (x == 0 && y < 0)) { return m.Wrong("outside where it's told", {DecStr(x, false)}); } if (std::isinf(r)) { return m.Wrong("too large"); } }
      return V::Dec(r);
    })},
    {"decimal-remainder-of", FN1(2, 2, { const double x = m.ToNum(a.a[0]), y = m.ToNum(a.a[1]); return !m.names.lenient && (y == 0 || std::isinf(x)) ? m.Wrong("outside where it's told", {DecStr(x, false)}) : V::Dec(std::fmod(x, y)); })},
    {"longest-side-of", FN1(0, -1, { double big = 0, s = 0; if (a.a.size() == 2) { return V::Dec(std::hypot(m.ToNum(a.a[0]), m.ToNum(a.a[1]))); } for (const V& v : a.a) { big = std::max(big, std::fabs(m.ToNum(v))); } if (big == 0) { return V::Dec(0); } for (const V& v : a.a) { const double x = m.ToNum(v) / big; s += x * x; } return V::Dec(std::sqrt(s) * big); })},
    {"with-sign-of", FN1(2, 2, return V::Dec(std::copysign(m.ToNum(a.a[0]), m.ToNum(a.a[1])));)},
    {"in-degrees", FN1(1, 1, return V::Dec(m.ToNum(a.a[0]) * (180.0 / M_PI));)},
    {"in-radians", FN1(1, 1, return V::Dec(m.ToNum(a.a[0]) * (M_PI / 180.0));)},
    {"product-in-32-bits", FN1(2, 2, return V::Dec(int32_t(uint32_t(m.To32(a.a[0])) * uint32_t(m.To32(a.a[1]))));)},
    {"empty-bits-before", FN1(1, 1, { const uint32_t x = m.To32(a.a[0]); return V::Dec(x ? __builtin_clz(x) : 32); })},
    {"greatest-common-divisor-of", FN1(0, -1, { Big g; for (const V& v : a.a) { if (v.k != WHOLE && v.k != BIG && v.k != TRUTH) { return m.Wrong("not a whole number", {m.KindName(v)}); } g = Gcd(g, B(v)); m.ran.steps += g.d.size() * 64; } return NewBig(g); })},
    {"least-common-multiple-of", FN1(0, -1, { Big l(1), q, r; for (const V& v : a.a) { if (v.k != WHOLE && v.k != BIG && v.k != TRUTH) { return m.Wrong("not a whole number", {m.KindName(v)}); } const Big x = B(v).Abs(); if (x.Zero()) { return V::Int(0); } Big::DivDown(l, Gcd(l, x), q, r); l = Big::Mul(q, x); } return NewBig(l); })},
    {"factorial-of", FN1(1, 1, {
      const V v = a.a[0];
      if (v.k != WHOLE && v.k != TRUTH) { return m.Wrong("not a whole number", {m.KindName(v)}); }
      if (v.i < 0) { return m.Wrong("no factorial"); }
      if (!m.Room(v.i * std::log2(v.i + 2.0) / 8)) { return V(); }
      Big r(1);
      for (int64_t i = 2; i <= v.i && m.Tick(); i++) { r = Big::Mul(r, Big(i)); m.ran.steps += r.d.size() / 4; }
      return NewBig(r);
    })},
    {"whole-square-root-of", FN1(1, 1, {
      const V v = a.a[0];
      if (v.k != WHOLE && v.k != BIG && v.k != TRUTH) { return m.Wrong("not a whole number", {m.KindName(v)}); }
      const Big n = B(v);
      if (n.neg) { return m.Wrong("no whole root"); }
      if (n.Zero()) { return V::Int(0); }
      Big x = Big::Up(Big(1), (n.Bits() + 1) / 2), q, r;
      while (m.Tick()) { Big::DivDown(n, x, q, r); const Big y = Big::Down(Big::Add(x, q), 1); if (Big::Cmp(y, x) >= 0) { break; } x = y; m.ran.steps += n.d.size() * n.d.size() / 4; }
      return NewBig(x);
    })},
    {"ways-to-choose", FN1(2, 2, {
      const V n = a.a[0], k = a.a[1];
      if (n.k != WHOLE || k.k != WHOLE) { return m.Wrong("not a whole number", {m.KindName(n.k != WHOLE ? n : k)}); }
      if (n.i < 0 || k.i < 0) { return m.Wrong("no such ways"); }
      if (k.i > n.i) { return V::Int(0); }
      Big r(1), q, z;
      for (int64_t i = 1, e = std::min(k.i, n.i - k.i); i <= e && m.Tick(); i++) { Big::DivDown(Big::Mul(r, Big(n.i - e + i)), Big(i), q, z); r = q; m.ran.steps += r.d.size(); if (!m.Room(r.d.size() / 16.0)) { return V(); } }
      return NewBig(r);
    })},
    {"ways-to-order", FN1(1, 2, {
      const V n = a.a[0], k = Given(a, 1) ? a.a[1] : a.a[0];
      if (n.k != WHOLE || k.k != WHOLE) { return m.Wrong("not a whole number", {m.KindName(n.k != WHOLE ? n : k)}); }
      if (n.i < 0 || k.i < 0) { return m.Wrong("no such ways"); }
      if (k.i > n.i) { return V::Int(0); }
      Big r(1);
      for (int64_t i = 0; i < k.i && m.Tick(); i++) { r = Big::Mul(r, Big(n.i - i)); m.ran.steps += r.d.size(); if (!m.Room(r.d.size() / 16.0)) { return V(); } }
      return NewBig(r);
    })},
    {"is-close-to", FNN(2, 2, "rel_tol abs_tol", { const double x = m.ToNum(a.a[0]), y = m.ToNum(a.a[1]), r = By(a, "rel_tol").k ? m.ToNum(By(a, "rel_tol")) : 1e-9, t = By(a, "abs_tol").k ? m.ToNum(By(a, "abs_tol")) : 0; return Yes(x == y || (std::isfinite(x) && std::isfinite(y) && std::fabs(x - y) <= std::max(r * std::max(std::fabs(x), std::fabs(y)), t))); })},
    {"power-of", FN1(2, 3, return Powered(m, a.a[0], a.a[1], At(a, 2));)},
    {"quotient-and-remainder", FN1(2, 2, { const V q = m.Two(B_FLOOR, a.a[0], a.a[1]); if (m.Bad()) { return V(); } V o = NewList(FIXED); L(o).push_back(q); L(o).push_back(m.Two(B_MOD, a.a[0], a.a[1])); return o; })},
    {"bits-needed", FN1(0, 0, return V::Int(B(a.self).Bits());)},
    {"with-digits", FN1(0, 1, { const double d = m.ToNum(a.self), n = Given(a, 0) ? std::trunc(m.ToNum(a.a[0])) : 0; if (!(n >= 0 && n <= 100)) { return m.Wrong("digits out of range", {"toFixed() digits"}); } return NewText(!std::isfinite(d) || std::fabs(d) >= 1e21 ? DecStr(d, true) : FixedUp(d == 0 ? 0.0 : d, int(n))); })},
    {"with-precision", FN1(0, 1, {
      const double d = m.ToNum(a.self);
      if (!Given(a, 0) || !std::isfinite(d)) { return NewText(DecStr(d, true)); }
      const double p = std::trunc(m.ToNum(a.a[0]));
      if (!(p >= 1 && p <= 100)) { return m.Wrong("digits out of range", {"toPrecision() argument"}); }
      std::string s(130, 0);
      s.resize(std::snprintf(s.data(), s.size(), "%.*e", int(p) - 1, d));
      const int e = std::atoi(s.c_str() + s.find('e') + 1);
      if (e >= -6 && e < p) { return NewText(FixedUp(d == 0 ? 0.0 : d, int(p) - 1 - e)); }
      return NewText(s.substr(0, s.find('e')) + "e" + (e < 0 ? "-" : "+") + std::to_string(std::abs(e)));
    })},
    {"text-in-base", FN1(0, 1, { const double d = m.ToNum(a.self), b = Given(a, 0) ? std::trunc(m.ToNum(a.a[0])) : 10; if (!(b >= 2 && b <= 36)) { return m.Wrong("digits out of range", {"toString() radix"}); } return NewText(b == 10 || !std::isfinite(d) ? DecStr(d, true) : InBase(d, int(b))); })},
    /******************** THINGS IN A ROW ***********************/
    {"how-many-in", FN1(0, 1, {
      const V v = !a.n ? a.self : a.a[0];
      if ((v.k >= TEXT && v.k <= VIEW && !(v.k == MAP && M(v).style == Table::OBJECT))) { return Whole(m, m.Count(v)); }
      if (V f; m.Own(v, "count", f)) { Args x; const V r = m.CallWith(f, x); if (!m.Bad() && r.k != WHOLE) { return m.Wrong("not a whole number", {m.KindName(r)}); } return r; }
      return m.Wrong("no counting", {m.KindName(v)});
    })},
    {"range-of", FN1(1, 3, {
      for (const V& v : a.a) { if (v.k != WHOLE && v.k != TRUTH) { return v.k == BIG ? m.Stop("so long a range isn't one it can hold") : m.Wrong("not a whole number", {m.KindName(v)}); } }
      Range* r = new Range;
      const V o(RANGE, r);
      if (a.a.size() == 1) { r->b = a.a[0].i; } else { r->a = a.a[0].i; r->b = a.a[1].i; if (a.a.size() > 2) { r->by = a.a[2].i; } }
      return r->by ? o : m.Wrong("no step of a range");
    })},
    {"list-from", FN1(0, 1, { V l = NewList(); if (!a.a.empty() && !m.Spread(a.a[0], L(l))) { return V(); } return l; })},
    {"fixed-list-from", FN1(0, 1, { if (!a.a.empty() && a.a[0].k == FIXED) { return a.a[0]; } V l = NewList(FIXED); if (!a.a.empty() && !m.Spread(a.a[0], L(l))) { return V(); } return l; })},
    {"list-of", FN1(0, -1, { V l = NewList(); L(l) = a.a; return l; })},
    {"list-so-long", FN1(0, -1, { V l = NewList(); if (a.a.size() != 1 || !a.a[0].Num()) { L(l) = a.a; return l; } const double n = Num(a.a[0]); if (!(n >= 0 && n == std::floor(n) && n < 4294967296.0)) { return m.Wrong("no such length"); } if (m.Room(n * 16)) { L(l).resize(size_t(n), V::Make(UNDEFINED)); } return l; })},
    {"list-made-from", FN1(1, 2, {
      V l = NewList();
      const V v = a.a[0];
      if (v.k == MAP && M(v).style == Table::OBJECT) { const double n = std::trunc(m.ToNum(m.Member(v, NewText("length")))); if (n > 0) { if (!m.Room(n * 16)) { return V(); } for (double i = 0; i < n; i++) { L(l).push_back(m.Item(v, V::Dec(i))); } } }
      else if (v.Num()) { return l; }
      else if (!m.Spread(v, L(l))) { return V(); }
      if (a.a[1].k == UNDEFINED) { return l; }
      V o = NewList();
      for (size_t i = 0; i < L(l).size() && !m.Bad(); i++) { L(o).push_back(m.Call(a.a[1], {L(l)[i], V::Dec(i)})); }
      return o;
    })},
    {"is-list", FN1(1, 1, return Yes(a.a[0].k == LIST);)},
    {"add-last", FN1(0, -1, { for (const V& v : a.a) { L(a.self).push_back(v); } return m.names.lenient ? V::Dec(L(a.self).size()) : V::Make(NOTHING); })},
    {"add-all", FN1(1, 1, { V l = NewList(); if (!m.Spread(a.a[0], L(l))) { return V(); } L(a.self).insert(L(a.self).end(), L(l).begin(), L(l).end()); return V::Make(NOTHING); })},
    {"take-last", FN1(0, 1, {
      Vec& l = L(a.self);
      if (l.empty()) { return m.names.lenient ? V::Make(UNDEFINED) : m.Wrong("taken from none", {"list"}); }
      if (!m.names.lenient && !a.a.empty()) {
        const V k = a.a[0];
        if (k.k != WHOLE && k.k != TRUTH) { return m.Wrong("not a whole number", {m.KindName(k)}); }
        const int64_t i = k.i < 0 ? k.i + int64_t(l.size()) : k.i;
        if (i < 0 || i >= int64_t(l.size())) { return m.Wrong("no place to take", {"pop"}); }
        const V v = l[i];
        l.erase(l.begin() + i);
        m.ran.steps += l.size() / 8;
        return v;
      }
      const V v = l.back();
      l.pop_back();
      return v;
    })},
    {"take-first", FN1(0, 0, { Vec& l = L(a.self); if (l.empty()) { return V::Make(UNDEFINED); } const V v = l[0]; l.erase(l.begin()); m.ran.steps += l.size() / 8; return v; })},
    {"add-first", FN1(0, -1, { Vec& l = L(a.self); l.insert(l.begin(), a.a.begin(), a.a.end()); m.ran.steps += l.size() / 8; return V::Dec(l.size()); })},
    {"put-at", FN1(2, 2, { Vec& l = L(a.self); const int64_t i = Place(m, a.a[0], l.size(), 0); if (m.Bad()) { return V(); } l.insert(l.begin() + i, a.a[1]); m.ran.steps += l.size() / 8; return V::Make(NOTHING); })},
    {"take-out", FN1(1, 1, { const V l = a.self; for (size_t i = 0; i < L(l).size(); i++) { const V x = L(l)[i]; if (m.Equal(x, a.a[0]) && i < L(l).size()) { L(l).erase(L(l).begin() + i); return V::Make(NOTHING); } if (m.Bad()) { return V(); } } return m.Wrong("nothing to take out"); })},
    {"cut-and-put", FN1(0, -1, {
      Vec& l = L(a.self);
      const int64_t n = l.size(), i = a.a.empty() ? 0 : Place(m, a.a[0], n, 0), c = a.a.empty() ? 0 : a.a.size() < 2 ? n - i : int64_t(std::clamp(std::trunc(std::isnan(m.ToNum(a.a[1])) ? 0 : m.ToNum(a.a[1])), 0.0, double(n - i)));
      V o = NewList();
      L(o).assign(l.begin() + i, l.begin() + i + c);
      l.erase(l.begin() + i, l.begin() + i + c);
      if (a.a.size() > 2) { l.insert(l.begin() + i, a.a.begin() + 2, a.a.end()); }
      m.ran.steps += n / 8;
      return o;
    })},
    {"part-from-to", FN1(0, 2, {
      const int64_t n = m.Count(a.self), i = Place(m, a.a[0], n, 0), j = Place(m, a.a[1], n, n);
      m.ran.steps += n / 16;
      if (a.self.k == TEXT) { if (static_cast<Text*>(a.self.o)->ascii) { return NewText(i < j ? S(a.self).substr(i, j - i) : ""); } return NewText(i < j ? Joined(Letters(S(a.self), true), i, j) : ""); }
      V o = NewList();
      if (i < j) { L(o).assign(L(a.self).begin() + i, L(a.self).begin() + j); }
      return o;
    })},
    {"part-between", FN1(0, 2, { const int64_t n = m.Count(a.self), i = Place(m, At(a, 0), n, 0, false), j = Place(m, At(a, 1), n, n, false); return NewText(Joined(Letters(S(a.self), true), std::min(i, j), std::max(i, j))); })},
    {"part-so-long", FN1(0, 2, { const int64_t n = m.Count(a.self), i = Place(m, At(a, 0), n, 0), c = Place(m, At(a, 1), n - i, n - i, false); return NewText(Joined(Letters(S(a.self), true), i, i + c)); })},
    {"joined-lists", FN1(0, -1, { V o = NewList(); L(o) = L(a.self); for (const V& v : a.a) { if (v.k == LIST) { L(o).insert(L(o).end(), L(v).begin(), L(v).end()); } else { L(o).push_back(v); } } return o; })},
    {"joined-by", FN1(0, 1, {
      const std::string by = a.a[0].k == UNDEFINED ? "," : m.Str_(a.a[0]);
      if (!m.showing.insert(a.self.o).second) { return NewText(""); }
      std::string s;
      for (size_t i = 0; i < L(a.self).size() && !m.Bad(); i++) { const V x = L(a.self)[i]; s += (i ? by : "") + (x.k == UNDEFINED || x.k == NOTHING ? "" : m.Str_(x)); if (!(i % 64) && !m.Room(s.size() / 8.0)) { break; } }
      m.showing.erase(a.self.o);
      return NewText(s);
    })},
    {"join-them", FN1(1, 1, {
      V l = NewList();
      if (!m.Spread(a.a[0], L(l))) { return V(); }
      std::string s;
      for (size_t i = 0; i < L(l).size(); i++) { const V& x = L(l)[i]; if (x.k != TEXT) { return m.Wrong("not all texts", {std::to_string(i), m.KindName(x)}); } s += (i ? S(a.self) : "") + S(x); if (!(i % 64) && !m.Room(s.size() / 8.0)) { return V(); } }
      return NewText(s);
    })},
    {"turn-round", FN1(0, 0, std::ranges::reverse(L(a.self)); m.ran.steps += L(a.self).size() / 8; return m.names.lenient ? a.self : V::Make(NOTHING);)},
    {"put-in-order", FNN(0, 0, "key reverse", { V l = NewList(); L(l) = L(a.self); Sorted(m, L(l), By(a, "key"), m.Truth(By(a, "reverse"))); if (!m.Bad()) { L(a.self).swap(L(l)); } return V::Make(NOTHING); })},
    {"in-order", FNN(1, 1, "key reverse", { V l = NewList(); if (!m.Spread(a.a[0], L(l))) { return V(); } Sorted(m, L(l), By(a, "key"), m.Truth(By(a, "reverse"))); return l; })},
    {"by-comparing", FN1(1, 1, { Bound* b = new Bound; b->f = a.a[0]; b->compares = true; return V(BOUND, b); })},
    {"put-in-order-by", FN1(0, 1, {  //by a function of two, else as texts; what's undefined last
      V l = NewList();
      size_t none = 0;
      for (const V& x : L(a.self)) { if (x.k == UNDEFINED) { none++; } else { L(l).push_back(x); } }
      const V f = a.a[0];
      if (f.k != UNDEFINED) { Sort(m, L(l), [&](const V& x, const V& y) { const V r = m.Call(f, {y, x}); return !m.Bad() && m.ToNum(r) > 0; }); }
      else {
        Vec t;
        for (const V& x : L(l)) { V p = NewList(); L(p).push_back(m.Str(x)); L(p).push_back(x); t.push_back(p); if (m.Bad()) { return V(); } }
        Sort(m, t, [&](const V& x, const V& y) { return m.Truth(m.Loose(B_LLT, L(x)[0], L(y)[0])); });
        if (m.Bad()) { return V(); }
        for (size_t i = 0; i < t.size(); i++) { L(l)[i] = L(t[i])[1]; }
      }
      if (m.Bad()) { return V(); }
      L(l).resize(L(l).size() + none, V::Make(UNDEFINED));
      L(a.self).swap(L(l));
      return a.self;
    })},
    {"backwards", FN1(1, 1, { const V v = a.a[0]; if (v.k != LIST && v.k != FIXED && v.k != TEXT && v.k != RANGE) { V l = NewList(); if (v.k == SET || !m.Spread(v, L(l))) { return m.Wrong("not to be gone through", {m.KindName(v)}); } Iter* i = new Iter; i->how = Iter::BACK; i->of = l; return V(ITER, i); } Iter* i = new Iter; i->how = Iter::BACK; i->of = v; return V(ITER, i); })},
    {"numbered", FNN(1, 2, "start", { const V of = m.Iterate(a.a[0]), s = Given(a, 1) ? a.a[1] : By(a, "start"); if (m.Bad()) { return V(); } Iter* i = new Iter; i->how = Iter::NUMBERED; i->of = of; i->i = s.k == WHOLE ? s.i : 0; return V(ITER, i); })},
    {"side-by-side", FNN(0, -1, "strict", { Iter* i = new Iter; const V r(ITER, i); i->how = Iter::TOGETHER; for (const V& v : a.a) { i->from.push_back(m.Iterate(v)); } return r; })},
    {"each-through", FN1(2, -1, { Iter* i = new Iter; const V r(ITER, i); i->how = Iter::EACH; i->f = a.a[0]; for (size_t k = 1; k < a.a.size() && !m.Bad(); k++) { i->from.push_back(m.Iterate(a.a[k])); } return r; })},
    {"those-kept", FN1(2, 2, { Iter* i = new Iter; const V r(ITER, i); i->how = Iter::KEEP; i->f = a.a[0]; i->of = m.Iterate(a.a[1]); return r; })},
    {"sum-over", FNN(1, 2, "start", {
      const V it = m.Iterate(a.a[0]), start = Given(a, 1) ? a.a[1] : By(a, "start");
      V r = start.k == UNSET ? V::Int(0) : start;
      if (r.k == TEXT) { return m.Wrong("no sum of texts"); }
      double lo = 0;  //what adding decimals loses, put back at the end
      for (V x; !m.Bad() && m.Next(it, x);) {
        if (r.k == DECIMAL && x.Num() && x.k != BIG) { const double h = r.d, y = Num(x), t = h + y; lo += std::fabs(h) >= std::fabs(y) ? (h - t) + y : (y - t) + h; r = V::Dec(t); continue; }
        if (lo != 0 && r.k == DECIMAL && std::isfinite(lo)) { r = V::Dec(r.d + lo); lo = 0; }
        r = m.Two(B_ADD, r, x);
      }
      return m.Bad() ? V() : r.k == DECIMAL && lo != 0 && std::isfinite(lo) ? V::Dec(r.d + lo) : r;
    })},
    {"product-over", FNN(1, 1, "start", { const V it = m.Iterate(a.a[0]); V r = By(a, "start"); if (r.k == UNSET) { r = V::Int(1); } for (V x; !m.Bad() && m.Next(it, x);) { r = m.Two(B_MUL, r, x); } return r; })},
    {"most-of", FNN(1, -1, "key default", return Extreme(m, a, true);)},
    {"least-of", FNN(1, -1, "key default", return Extreme(m, a, false);)},
    {"most-of-numbers", FN1(0, -1, { double r = -INFINITY; for (const V& v : a.a) { const double x = m.ToNum(v); if (std::isnan(x) || std::isnan(r)) { r = NAN; } else if (x > r || (x == 0 && r == 0 && !std::signbit(x))) { r = x; } } return V::Dec(r); })},
    {"least-of-numbers", FN1(0, -1, { double r = INFINITY; for (const V& v : a.a) { const double x = m.ToNum(v); if (std::isnan(x) || std::isnan(r)) { r = NAN; } else if (x < r || (x == 0 && r == 0 && std::signbit(x))) { r = x; } } return V::Dec(r); })},
    {"all-so", FN1(1, 1, { const V it = m.Iterate(a.a[0]); for (V x; !m.Bad() && m.Next(it, x);) { if (!m.Truth(x)) { return Yes(false); } } return Yes(true); })},
    {"any-so", FN1(1, 1, { const V it = m.Iterate(a.a[0]); for (V x; !m.Bad() && m.Next(it, x);) { if (m.Truth(x)) { return Yes(true); } } return Yes(false); })},
    {"place-in", FN1(1, 3, {
      const int64_t n = m.Count(a.self), i = Place(m, At(a, 1), n, 0), j = Place(m, At(a, 2), n, n);
      if (a.self.k == TEXT) { if (!TextGiven(m, a.a[0])) { return V(); } const int64_t r = Find(m, a.self, a.a[0], i, j, false); return r < 0 ? m.Wrong("no such part") : V::Int(r); }
      for (int64_t k = i; k < j && k < int64_t(L(a.self).size()) && m.Tick(); k++) { const V x = L(a.self)[k]; if (m.Equal(x, a.a[0])) { return V::Int(k); } if (m.Bad()) { return V(); } }
      return m.Wrong("not in the list", {m.Shown(a.a[0]), a.self.k == LIST ? "list" : "tuple"});
    })},
    {"place-in-or-none", FN1(1, 3, {  //-1 when it isn't there
      const int64_t n = m.Count(a.self);
      if (a.self.k == TEXT) { const V t = m.names.lenient ? m.Str(a.a[0]) : a.a[0]; if (m.Bad() || !TextGiven(m, t)) { return V(); } if (S(t).empty() && m.names.lenient) { return V::Dec(Place(m, a.a[1], n, 0, false)); } return Whole(m, Find(m, a.self, t, Place(m, At(a, 1), n, 0, !m.names.lenient), m.names.lenient ? n : Place(m, At(a, 2), n, n), false)); }
      for (int64_t k = Place(m, At(a, 1), n, 0); k < n && m.Tick(); k++) { if (VM::Strict(L(a.self)[k], a.a[0])) { return V::Dec(k); } }
      return V::Dec(-1);
    })},
    {"last-place-in-or-none", FN1(1, 3, {
      const int64_t n = m.Count(a.self);
      if (a.self.k == TEXT) { const V t = m.names.lenient ? m.Str(a.a[0]) : a.a[0]; if (m.Bad() || !TextGiven(m, t)) { return V(); } return m.names.lenient ? V::Dec(Find(m, a.self, t, 0, std::min<int64_t>(n, Given(a, 1) ? Place(m, a.a[1], n, n, false) + m.Count(t) : n), true)) : V::Int(Find(m, a.self, t, Place(m, At(a, 1), n, 0), Place(m, At(a, 2), n, n), true)); }
      for (int64_t k = n - 1; k >= 0 && m.Tick(); k--) { if (VM::Strict(L(a.self)[k], a.a[0])) { return V::Dec(k); } }
      return V::Dec(-1);
    })},
    {"count-in", FN1(1, 3, {
      if (a.self.k == TEXT) { if (!TextGiven(m, a.a[0])) { return V(); } const std::string &s = S(a.self), &t = S(a.a[0]); if (t.empty()) { return V::Int(m.Count(a.self) + 1); } int64_t n = 0; for (size_t i = s.find(t); i != std::string::npos; i = s.find(t, i + t.size())) { n++; } return V::Int(n); }
      int64_t n = 0;
      for (size_t i = 0; i < L(a.self).size() && m.Tick(); i++) { const V x = L(a.self)[i]; n += m.Equal(x, a.a[0]); if (m.Bad()) { return V(); } }
      return V::Int(n);
    })},
    {"has-in", FN1(1, 2, {
      if (a.self.k == TEXT) { const V t = m.Str(a.a[0]); return m.Bad() ? V() : Yes(Find(m, a.self, t, Place(m, a.a[1], m.Count(a.self), 0, false), m.Count(a.self), false) >= 0 || S(t).empty()); }
      for (const V& x : L(a.self)) { if (KeySame(x, a.a[0], true)) { return Yes(true); } }
      return Yes(false);
    })},
    {"at-place", FN1(1, 1, { const double n = m.Count(a.self); double i = std::trunc(m.ToNum(a.a[0])); if (std::isnan(i)) { i = 0; } if (i < 0) { i += n; } return m.Item(a.self, V::Dec(i < 0 ? NAN : i)); })},
    {"letter-at", FN1(0, 1, { double i = std::trunc(m.ToNum(At(a, 0))); if (std::isnan(i)) { i = 0; } return i >= 0 && i < m.Count(a.self) ? m.LetterOf(a.self, i) : NewText(""); })},
    {"do-for-each", FN1(1, 2, {
      if (a.self.k == LIST) { return MapOver(m, a, 0); }
      const V it = m.Iterate(a.self), f = a.a[0];
      for (V x; !m.Bad() && m.Next(it, x);) { if (a.self.k == SET) { m.Call(f, {x, x, a.self}); } else { m.Call(f, {L(x)[1], L(x)[0], a.self}); } }
      return V::Make(UNDEFINED);
    })},
    {"each-changed", FN1(1, 2, return MapOver(m, a, 1);)}, {"those-where", FN1(1, 2, return MapOver(m, a, 2);)},
    {"all-where", FN1(1, 2, return MapOver(m, a, 3);)}, {"any-where", FN1(1, 2, return MapOver(m, a, 4);)},
    {"first-where", FN1(1, 2, return MapOver(m, a, 5);)}, {"first-place-where", FN1(1, 2, return MapOver(m, a, 6);)},
    {"last-where", FN1(1, 2, return MapOver(m, a, 7);)}, {"last-place-where", FN1(1, 2, return MapOver(m, a, 8);)},
    {"all-into-one", FN1(1, -1, return Reduced(m, a, false);)}, {"all-into-one-backwards", FN1(1, -1, return Reduced(m, a, true);)},
    {"flattened", FN1(0, 1, { V o = NewList(); Flat(m, a.self, Given(a, 0) ? m.ToNum(a.a[0]) : 1, L(o)); return o; })},
    {"each-changed-flattened", FN1(1, 2, { const V l = MapOver(m, a, 1); if (m.Bad()) { return V(); } V o = NewList(); Flat(m, l, 1, L(o)); return o; })},
    {"fill-with", FN1(1, 3, { const int64_t n = L(a.self).size(); for (int64_t i = Place(m, a.a[1], n, 0), j = Place(m, a.a[2], n, n); i < j; i++) { L(a.self)[i] = a.a[0]; } m.ran.steps += n / 8; return a.self; })},
    {"copy-of", FN1(0, 0, { if (a.self.k == LIST) { V l = NewList(); L(l) = L(a.self); return l; } V o = NewMap(a.self.k, M(a.self).strict, M(a.self).style); for (const auto& r : M(a.self).rows) { if (r.key.k != UNSET) { M(o).Put(r.key, r.val); } } return o; })},
    {"empty-it", FN1(0, 0, if (a.self.k == LIST) { Vec w; w.swap(L(a.self)); } else { M(a.self).Clear(); } return Nowt(m);)},
    {"go-through", FN1(1, 1, return m.Iterate(a.a[0]);)},
    {"next-of", FN1(1, 2, {
      const V it = a.a[0];
      if (V f; m.Own(it, "next", f)) { Args x; const V r = m.CallWith(f, x); if (m.thrown.k == THING && a.a.size() > 1 && m.IsA(m.thrown, m.kindat[m.names.errors.at("no more").first])) { m.thrown = V(); return a.a[1]; } return r; }
      if (it.k != ITER) { return m.Wrong("no next", {m.KindName(it)}); }
      V x;
      if (m.Next(it, x)) { return x; }
      return m.Bad() ? V() : a.a.size() > 1 ? a.a[1] : m.Wrong("no more");
    })},
    {"step-on", FN1(0, 1, {  //{value, done}
      V x;
      Iter& it = IT(a.self);
      if (it.how == Iter::RUNNING && it.i && !it.done) { it.f = a.a[0]; }
      const bool more = !it.done && m.Next(a.self, x);
      if (m.Bad()) { return V(); }
      V o = NewMap(MAP, true, Table::OBJECT);
      M(o).Put(NewText("value"), more ? x : it.how == Iter::RUNNING && it.of.k != UNSET ? it.of : V::Make(UNDEFINED));
      if (!more && it.how == Iter::RUNNING) { it.of = V(); }
      M(o).Put(NewText("done"), Yes(!more));
      return o;
    })},
    {"send-in", FN1(1, 1, { Iter& it = IT(a.self); if (it.i && !it.done) { it.f = a.a[0]; } V x; if (m.Next(a.self, x)) { return x; } return m.Bad() ? V() : m.Wrong("no more"); })},
    /******************** TEXTS ***********************/
    {"in-capitals", FN1(0, 0, return Each(S(a.self), Upper);)}, {"in-small-letters", FN1(0, 0, return Each(S(a.self), Lower);)},
    {"with-cases-swapped", FN1(0, 0, return Each(S(a.self), [](uint32_t c) { return Upper(c) != c ? Upper(c) : Lower(c); });)},
    {"with-a-capital", FN1(0, 0, { std::string o; const std::string& s = S(a.self); for (size_t i = 0; i < s.size();) { const bool first = !i; const uint32_t c = LetterAt(s, i); PutLetter(o, first ? Upper(c) : Lower(c)); } return NewText(o); })},
    {"with-capitals", FN1(0, 0, { std::string o; bool in = false; const std::string& s = S(a.self); for (size_t i = 0; i < s.size();) { const uint32_t c = LetterAt(s, i); PutLetter(o, in ? Lower(c) : Upper(c)); in = Cased(c); } return NewText(o); })},
    {"stripped", FN1(0, 1, return Stripped(m, S(a.self), At(a, 0), true, true);)}, {"stripped-before", FN1(0, 1, return Stripped(m, S(a.self), At(a, 0), true, false);)}, {"stripped-after", FN1(0, 1, return Stripped(m, S(a.self), At(a, 0), false, true);)},
    {"words-of", FNN(0, 2, "sep maxsplit", {
      const V by = Given(a, 0) ? a.a[0] : By(a, "sep"), most = Given(a, 1) ? a.a[1] : By(a, "maxsplit");
      const int64_t n = most.k == WHOLE ? most.i : -1;
      m.ran.steps += S(a.self).size() / 8;
      if (by.k > NOTHING) { if (!TextGiven(m, by)) { return V(); } return S(by).empty() ? m.Wrong("nothing to split by") : Texts(Split(S(a.self), S(by), n)); }
      std::vector<std::string> o;
      const auto w = Letters(S(a.self), false);
      for (size_t i = 0;;) { while (i < w.size() && Space(w[i])) { i++; } if (i >= w.size()) { break; } if (n >= 0 && int64_t(o.size()) >= n) { size_t e = w.size(); while (Space(w[e - 1])) { e--; } o.push_back(Joined(w, i, w.size() > e && n == 0 ? w.size() : w.size())); break; } const size_t b = i; while (i < w.size() && !Space(w[i])) { i++; } o.push_back(Joined(w, b, i)); }
      return Texts(o);
    })},
    {"split-by", FN1(0, 2, {
      const double lim = Given(a, 1) ? m.ToNum(a.a[1]) : 4294967295.0;
      std::vector<std::string> o;
      m.ran.steps += S(a.self).size() / 4;
      if (a.a[0].k == UNDEFINED) { o = {S(a.self)}; }
      else { const std::string by = m.Str_(a.a[0]); if (by.empty()) { const auto w = Letters(S(a.self), true); for (size_t i = 0; i < w.size(); i++) { o.push_back(Joined(w, i, i + 1)); } } else { o = Split(S(a.self), by, -1); } }
      if (o.size() > lim) { o.resize(size_t(lim)); }
      return Texts(o);
    })},
    {"lines-of", FN1(0, 1, { std::vector<std::string> o = Split(S(Replaced(m, S(a.self), "\r\n", "\n", -1)), "\n", -1); if (o.back().empty()) { o.pop_back(); } return Texts(o); })},
    {"parted-at", FN1(1, 1, { if (!TextGiven(m, a.a[0])) { return V(); } const std::string &s = S(a.self), &t = S(a.a[0]); const size_t i = s.find(t); return Texts(i == std::string::npos ? std::vector<std::string>{s, "", ""} : std::vector<std::string>{s.substr(0, i), t, s.substr(i + t.size())}, FIXED); })},
    {"with-all-changed", FN1(2, 3, { if (!m.names.lenient && (!TextGiven(m, a.a[0]) || !TextGiven(m, a.a[1]))) { return V(); } const V f = m.Str(a.a[0]); if (m.names.lenient && a.a[1].k >= FUNC) { std::string o; const std::vector<std::string> p = Split(S(a.self), S(f), -1); for (size_t i = 0; i < p.size() && !m.Bad(); i++) { o += (i ? m.Str_(m.Call(a.a[1], {f})) : "") + p[i]; } return NewText(o); } const V t = m.Str(a.a[1]); return m.Bad() ? V() : Replaced(m, S(a.self), S(f), S(t), !m.names.lenient && Given(a, 2) ? a.a[2].i : -1); })},
    {"with-first-changed", FN1(2, 2, { const V f = m.Str(a.a[0]); if (m.Bad()) { return V(); } const size_t i = S(a.self).find(S(f)); if (i == std::string::npos) { return a.self; } const V t = m.Str(a.a[1].k >= FUNC ? m.Call(a.a[1], {f, V::Dec(i), a.self}) : a.a[1]); if (m.Bad()) { return V(); } std::string to = S(t); if (a.a[1].k == TEXT) { for (size_t k = 0; k + 1 < to.size(); k++) { if (to[k] == '$' && (to[k + 1] == '$' || to[k + 1] == '&')) { const std::string w = to[k + 1] == '$' ? "$" : S(f); to.replace(k, 2, w); k += w.size() - (w.size() ? 1 : 0); } } } return NewText(S(a.self).substr(0, i) + to + S(a.self).substr(i + S(f).size())); })},
    {"starts-with", FN1(1, 2, { const V p = a.a[0]; if (p.k == FIXED) { for (const V& x : L(p)) { if (x.k == TEXT && S(a.self).starts_with(S(x))) { return Yes(true); } } return Yes(false); } if (!m.names.lenient && !TextGiven(m, p)) { return V(); } const V t = m.Str(p); if (m.Bad()) { return V(); } if (Given(a, 1)) { const V s = m.names.lenient ? V::Dec(m.ToNum(a.a[1])) : a.a[1]; const int64_t n = m.Count(a.self), i = Place(m, s, n, 0, !m.names.lenient); return Yes(Find(m, a.self, t, i, std::min<int64_t>(n, i + m.Count(t)), false) == i); } return Yes(S(a.self).starts_with(S(t))); })},
    {"ends-with", FN1(1, 1, { const V p = a.a[0]; if (p.k == FIXED) { for (const V& x : L(p)) { if (x.k == TEXT && S(a.self).ends_with(S(x))) { return Yes(true); } } return Yes(false); } if (!m.names.lenient && !TextGiven(m, p)) { return V(); } const V t = m.Str(p); return m.Bad() ? V() : Yes(S(a.self).ends_with(S(t))); })},
    {"padded-before", FN1(1, 2, return Padded(m, a.self, m.ToNum(a.a[0]), Given(a, 1) ? m.Str_(a.a[1]) : " ", 0);)},
    {"padded-after", FN1(1, 2, return Padded(m, a.self, m.ToNum(a.a[0]), Given(a, 1) ? m.Str_(a.a[1]) : " ", 1);)},
    {"padded-both", FN1(1, 2, return Padded(m, a.self, m.ToNum(a.a[0]), Given(a, 1) ? m.Str_(a.a[1]) : " ", 2);)},
    {"padded-with-zeros", FN1(1, 1, { const std::string& s = S(a.self); const bool sign = !s.empty() && (s[0] == '-' || s[0] == '+'); const V p = Padded(m, NewText(sign ? s.substr(1) : s), m.ToNum(a.a[0]) - sign, "0", 0); return m.Bad() ? V() : NewText((sign ? s.substr(0, 1) : "") + S(p)); })},
    {"repeated", FN1(1, 1, { const double n = std::trunc(m.ToNum(a.a[0])); if (n < 0 || std::isinf(n)) { return m.Wrong("no such count", {m.Str_(a.a[0])}); } std::string o; if (S(a.self).empty() || std::isnan(n)) { return NewText(""); } if (!m.Room(n * S(a.self).size())) { return V(); } for (double i = 0; i < n; i++) { o += S(a.self); } return NewText(o); })},
    {"joined-texts", FN1(0, -1, { std::string s = S(a.self); for (const V& v : a.a) { s += m.Str_(v); } return NewText(s); })},
    {"which-comes-first", FN1(1, 1, { const V t = m.Str(a.a[0]); if (m.Bad()) { return V(); } auto low = [](const std::string& s) { return S(Each(s, Lower)); }; const std::string x = low(S(a.self)), y = low(S(t)); const int c = x.compare(y); return V::Dec(c ? (c < 0 ? -1 : 1) : S(a.self) == S(t) ? 0 : S(a.self) > S(t) ? -1 : 1); })},  //PROBLEM: only as letters' numbers go, small before large
    {"is-digits", FN1(0, 0, return AllOf(S(a.self), Digit);)}, {"is-letters", FN1(0, 0, return AllOf(S(a.self), Letter);)}, {"is-letters-or-digits", FN1(0, 0, return AllOf(S(a.self), [](uint32_t c) { return Letter(c) || Digit(c); });)}, {"is-spaces", FN1(0, 0, return AllOf(S(a.self), Space);)},
    {"is-capitals", FN1(0, 0, { bool any = false; const std::string& s = S(a.self); for (size_t i = 0; i < s.size();) { const uint32_t c = LetterAt(s, i); if (Lower(c) != c) { any = true; } else if (Cased(c)) { return Yes(false); } } return Yes(any); })},
    {"is-small-letters", FN1(0, 0, { bool any = false; const std::string& s = S(a.self); for (size_t i = 0; i < s.size();) { const uint32_t c = LetterAt(s, i); if (Upper(c) != c) { any = true; } else if (Cased(c)) { return Yes(false); } } return Yes(any); })},
    /******************** MAPS AND SETS ***********************/
    {"map-from", {[](VM& m, Args& a) -> V { V o = NewMap(MAP, false); if (!a.a.empty() && !Fill(m, o, a.a[0])) { return V(); } for (const auto& [k, v] : a.named) { M(o).Put(NewText(k), v); } return o; }, 0, 1, "*"}},
    {"keyed-map-from", FN1(0, 1, { V o = NewMap(MAP, true, Table::MAPPED); return Given(a, 0) && a.a[0].k > NOTHING && !Fill(m, o, a.a[0]) ? V() : o; })},
    {"map-of-keys", FN1(1, 2, { V o = NewMap(MAP, false), l = NewList(); if (!m.Spread(a.a[0], L(l))) { return V(); } for (const V& k : L(l)) { if (!m.Hashable(k)) { return V(); } M(o).Put(k, a.a.size() > 1 ? a.a[1] : V::Make(NOTHING)); } return o; })},
    {"set-from", FN1(0, 1, return SetOf(m, At(a, 0));)},
    {"value-for", FN1(1, 2, { if (!m.Hashable(a.a[0])) { return V(); } V* v = M(a.self).Get(m.KeyOf(a.a[0])); return v ? *v : a.a.size() > 1 ? a.a[1] : Nowt(m); })},
    {"value-for-or-put", FN1(1, 2, { if (!m.Hashable(a.a[0])) { return V(); } if (V* v = M(a.self).Get(a.a[0])) { return *v; } const V x = a.a.size() > 1 ? a.a[1] : V::Make(NOTHING); M(a.self).Put(a.a[0], x); return x; })},
    {"put-for", FN1(2, 2, M(a.self).Put(m.KeyOf(a.a[0]), a.a[1]); return a.self;)},
    {"has-key", FN1(1, 1, return Yes(M(a.self).Get(m.KeyOf(a.a[0])) != nullptr);)},
    {"take-key", FN1(1, 1, return Yes(M(a.self).Take(m.KeyOf(a.a[0])));)},
    {"take-value-for", FN1(1, 2, { if (!m.Hashable(a.a[0])) { return V(); } V* v = M(a.self).Get(a.a[0]); if (!v) { return a.a.size() > 1 ? a.a[1] : m.NoKey(a.a[0]); } const V x = *v; M(a.self).Take(a.a[0]); return x; })},
    {"take-last-pair", FN1(0, 0, { Table& t = M(a.self); for (int i = int(t.rows.size()) - 1; i >= 0; i--) { if (t.rows[i].key.k == UNSET) { continue; } V p = NewList(FIXED); const V k = t.rows[i].key; L(p).push_back(k); L(p).push_back(t.rows[i].val); t.Take(k); return p; } return m.Wrong("no such key", {"'popitem(): dictionary is empty'"}); })},
    {"put-all-in", {[](VM& m, Args& a) -> V { if (!a.a.empty() && !Fill(m, a.self, a.a[0])) { return V(); } for (const auto& [k, v] : a.named) { M(a.self).Put(NewText(k), v); } return V::Make(NOTHING); }, 0, 1, "*"}},
    {"keys-of", FN1(0, 0, return Seeing(a.self, View::KEYS);)}, {"values-of", FN1(0, 0, return Seeing(a.self, View::VALS);)}, {"pairs-of", FN1(0, 0, return Seeing(a.self, View::ROWS);)},
    {"through-keys", FN1(0, 0, return KeysIn(m, a.self, 0);)}, {"through-values", FN1(0, 0, return KeysIn(m, a.self, 1);)}, {"through-pairs", FN1(0, 0, return KeysIn(m, a.self, 2);)},
    {"add-in", FN1(1, 1, { if (!m.Hashable(a.a[0])) { return V(); } M(a.self).Put(m.KeyOf(a.a[0]), V()); return m.names.lenient ? a.self : V::Make(NOTHING); })},
    {"take-from-set", FN1(1, 1, { if (!m.Hashable(a.a[0])) { return V(); } return M(a.self).Take(a.a[0]) ? V::Make(NOTHING) : m.NoKey(a.a[0]); })},
    {"take-from-set-if-there", FN1(1, 1, { if (!m.Hashable(a.a[0])) { return V(); } M(a.self).Take(a.a[0]); return V::Make(NOTHING); })},
    {"take-any", FN1(0, 0, { const auto is = m.SetOrder(M(a.self)); if (is.empty()) { return m.Wrong("no such key", {"'pop from an empty set'"}); } const V k = M(a.self).rows[is[0]].key; M(a.self).Take(k); return k; })},
    {"set-with-all", FN1(0, -1, { V r = SetOf(m, a.self); for (const V& v : a.a) { const V s = SetOf(m, v); if (m.Bad()) { return V(); } r = m.Two(B_OR, r, s); } return r; })},
    {"set-in-both", FN1(0, -1, { V r = SetOf(m, a.self); for (const V& v : a.a) { const V s = SetOf(m, v); if (m.Bad()) { return V(); } r = m.Two(B_AND, r, s); } return r; })},
    {"set-without", FN1(0, -1, { V r = SetOf(m, a.self); for (const V& v : a.a) { const V s = SetOf(m, v); if (m.Bad()) { return V(); } r = m.Two(B_SUB, r, s); } return r; })},
    {"set-in-one", FN1(1, 1, { const V s = SetOf(m, a.a[0]); return m.Bad() ? V() : m.Two(B_XOR, a.self, s); })},
    {"put-all-in-set", FN1(0, -1, { for (const V& v : a.a) { const V s = SetOf(m, v); if (m.Bad()) { return V(); } for (const auto& r : M(s).rows) { if (r.key.k != UNSET) { M(a.self).Put(r.key, V()); } } } return V::Make(NOTHING); })},
    {"is-all-in", FN1(1, 1, { const V s = SetOf(m, a.a[0]); return m.Bad() ? V() : m.Two(B_LE, a.self, s); })},
    {"holds-all-of", FN1(1, 1, { const V s = SetOf(m, a.a[0]); return m.Bad() ? V() : m.Two(B_GE, a.self, s); })},
    {"shares-nothing-with", FN1(1, 1, { const V s = SetOf(m, a.a[0]); if (m.Bad()) { return V(); } return Yes(!M(m.Two(B_AND, a.self, s)).count); })},
    /******************** THINGS AND KINDS ***********************/
    {"kind-of", FN1(0, 1, return m.KindFor(a.a.empty() ? a.self : a.a[0]);)},
    {"is-of-kind", FN1(2, 2, { const bool b = KindOk(m, a.a[0], a.a[1]); return m.Bad() ? V() : Yes(b); })},
    {"is-under-kind", FN1(2, 2, { if (a.a[0].k != KIND || a.a[1].k != KIND) { return m.Wrong("not a kind"); } return Yes(VM::Below(a.a[0], a.a[1])); })},
    {"can-be-called", FN1(1, 1, { V f; return Yes((a.a[0].k >= FUNC && a.a[0].k <= KIND) || m.Own(a.a[0], "call", f)); })},
    {"kind-name-of", FN1(0, 0, return NewText(KD(TH(a.self).kind).name);)},
    {"name-of", FN1(0, 0, { const V v = a.self; if (v.k == NATIVE) { return NewText(m.names.lenient ? m.BuiltName(v) : VM::CalledName(v)); } return NewText(v.k == THING ? m.ErrorName(v) : VM::CalledName(v)); })},
    {"parameters-of", FN1(0, 0, return V::Dec(a.self.k == FUNC ? FN(a.self).p->needed : 0);)},
    {"members-of", FN1(0, 1, { const V v = a.a.empty() ? a.self : a.a[0]; if (v.k != THING) { return m.Wrong("no member", {m.KindName(v), "__dict__"}); } V o = NewMap(MAP, false); for (const auto& r : TH(v).members->rows) { if (r.key.k != UNSET) { M(o).Put(r.key, r.val); } } return o; })},
    {"member-named", FN1(2, 3, { if (!TextGiven(m, a.a[1])) { return V(); } const V v = m.Member(a.a[0], a.a[1], a.a.size() < 3); return v.k == UNSET && a.a.size() > 2 ? a.a[2] : v; })},
    {"has-member", FN1(2, 2, { if (!TextGiven(m, a.a[1])) { return V(); } return Yes(m.Member(a.a[0], a.a[1], false).k != UNSET); })},
    {"set-member-named", FN1(3, 3, if (!TextGiven(m, a.a[1])) { return V(); } m.SetMember(a.a[0], a.a[1], a.a[2]); return V::Make(NOTHING);)},
    {"names-in", FN1(1, 1, return Entries(m, a.a[0], 0);)}, {"values-in", FN1(1, 1, return Entries(m, a.a[0], 1);)}, {"entries-in", FN1(1, 1, return Entries(m, a.a[0], 2);)},
    {"object-from-entries", FN1(1, 1, { V l = NewList(), o = NewMap(MAP, true, Table::OBJECT); if (!m.Spread(a.a[0], L(l))) { return V(); } for (const V& p : L(l)) { const V k = m.Str(m.Item(p, V::Dec(0))), x = m.Item(p, V::Dec(1)); if (m.Bad()) { return V(); } M(o).Put(k, x); } return o; })},
    {"put-members-in", FN1(1, -1, { for (size_t i = 1; i < a.a.size(); i++) { const V e = a.a[i].k <= NOTHING ? NewList() : Entries(m, a.a[i], 2); for (const V& p : L(e)) { m.SetMember(a.a[0], L(p)[0], L(p)[1]); } } return a.a[0]; })},
    {"has-own-member", FN1(1, 1, { const V k = m.Str(a.a[0]); if (m.Bad()) { return V(); } if (a.self.k == LIST) { return Yes(m.Truth(m.Loose(B_LIN, a.a[0], a.self))); } bool ok; Object(a.self, ok); return Yes(ok && (a.self.k == THING ? TH(a.self).members->Get(k) : M(a.self).Get(k))); })},
    {"has-own-member-of", FN1(2, 2, { const V k = m.Str(a.a[1]); bool ok; Object(a.a[0], ok); return Yes(ok && !m.Bad() && (a.a[0].k == THING ? TH(a.a[0]).members->Get(k) : M(a.a[0]).Get(k))); })},
    {"itself", FN1(0, 1, return !a.n ? a.self : a.a[0];)},  //PROBLEM: a frozen object isn't kept from changing
    {"same-value", FN1(2, 2, return Yes(KeySame(a.a[0], a.a[1], true) && !(a.a[0].k == DECIMAL && a.a[1].k == DECIMAL && a.a[0].d == 0 && std::signbit(a.a[0].d) != std::signbit(a.a[1].d)));)},
    {"object-made", FN1(0, 1, { bool ok; if (Given(a, 0)) { Object(a.a[0], ok); if (ok || a.a[0].k > TEXT) { return a.a[0]; } } return NewMap(MAP, true, Table::OBJECT); })},
    {"text-of-itself", FN1(0, 0, return m.Str(a.self);)},
    {"called-with", FN1(0, -1, { Args x; x.self = At(a, 0); if (!a.a.empty()) { x.a.assign(a.a.begin() + 1, a.a.end()); } return m.CallWith(a.self, x); })},
    {"called-with-list", FN1(0, 2, { Args x; x.self = a.a[0]; if (Given(a, 1) && a.a[1].k > NOTHING && !m.Spread(a.a[1], x.a)) { return V(); } return m.CallWith(a.self, x); })},
    {"bound-to", FN1(0, -1, { const V b = VM::Bind(a.self, a.a.empty() ? V::Make(UNDEFINED) : a.a[0]); if (b.k == BOUND) { for (size_t i = 1; i < a.a.size(); i++) { static_cast<Bound*>(b.o)->first.push_back(a.a[i]); } } return b; })},
    {"data-as-text", FNN(1, 3, "indent", { const V by = m.names.lenient ? a.a[2] : By(a, "indent"); Json j{m, "", m.names.lenient ? a.a[1] : V()}; if (by.Num()) { j.step = std::string(size_t(std::clamp(m.ToNum(by), 0.0, 10.0)), ' '); } else if (by.k == TEXT) { j.step = S(by).substr(0, 10); } std::string o; const bool any = j.Put(NewText(""), a.a[0], "", o); return m.Bad() ? V() : any ? NewText(o) : V::Make(UNDEFINED); })},
    {"text-as-data", FN1(1, 1, { Json j{m, "", V()}; const V t = m.Str(a.a[0]); if (m.Bad()) { return V(); } size_t i = 0; const V v = j.Read(S(t), i, 0); if (m.Bad()) { return V(); } while (i < S(t).size() && std::strchr(" \t\n\r", S(t)[i])) { i++; } return i < S(t).size() ? m.Wrong("not such data", {S(t).substr(i, 1), std::to_string(i)}) : v; })},
  };
  return all;
}
#undef FN1
#undef FNN
}
