#pragma once
#include <algorithm>
#include <cstdint>
#include <string>
#include <utility>

/******************** SMALL THINGS EVERYTHING USES ***********************/
//Is x one of v?
template <class V, class X> inline bool IsIn(const X& x, const V& v) { return std::ranges::find(v, x) != v.end(); }
//x put at the end of v, unless it's there; false if it was
template <class V, class X> inline bool AddNew(V& v, X&& x) {
  if (IsIn(x, v)) { return false; }
  v.push_back(std::forward<X>(x));
  return true;
}
//What goes before the next piece added to s: nothing if it's the first
inline const char* Sep(const std::string& s, const char* with = " ") { return s.empty() ? "" : with; }
//w without the stars of a guessed word: zorp* => zorp
inline void Unstar(std::string& w) { while (w.ends_with("*")) { w.pop_back(); } }
//s with letter c after it, as UTF-8
inline void AddLetter(std::string& s, uint32_t c) {
  if (c < 0x80) { s += char(c); }
  else if (c < 0x800) { s += char(0xC0 | c >> 6); s += char(0x80 | (c & 63)); }
  else if (c < 0x10000) { s += char(0xE0 | c >> 12); s += char(0x80 | (c >> 6 & 63)); s += char(0x80 | (c & 63)); }
  else { s += char(0xF0 | c >> 18); s += char(0x80 | (c >> 12 & 63)); s += char(0x80 | (c >> 6 & 63)); s += char(0x80 | (c & 63)); }
}
//The commonest or likeliest first: by the number beside each, those alike left in the order they were
template <class V> inline void MostFirst(V& v) { std::ranges::stable_sort(v, [](const auto& a, const auto& b) { return a.second > b.second; }); }
