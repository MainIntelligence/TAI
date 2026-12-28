#pragma once
#include <cctype>
#include <cstdint>
#include <string>
#include <unordered_map>
#include <vector>
#include "Common.h"

/******************** SYMBOLS ***********************/
//Every word, inflection tag (PAST) and category atom (NP) gets a uint32_t ID. ID 0 = none
struct SymMap {
  std::vector<std::string> names{""};
  std::unordered_map<std::string, uint32_t> ids;

  uint32_t Get(const std::string& s) {
    auto it = ids.find(s);
    if (it != ids.end()) { return it->second; }
    names.push_back(s);
    ids[s] = names.size() - 1;
    return names.size() - 1;
  }
  uint32_t Find(const std::string& s) const { auto it = ids.find(s); return it == ids.end() ? 0 : it->second; }
  const std::string& Name(uint32_t id) const { return names[id]; }
};

inline SymMap syms;

inline std::string Lower(std::string s) {
  for (int i = 0; i < s.size(); i++) { s[i] = std::tolower((unsigned char)s[i]); }
  for (int i = 0; i + 1 < s.size(); i++) {  //É À Ç (UTF-8 C3 80..9E, but × C3 97) => é à ç; Œ (C5 92) => œ
    unsigned char a = s[i], b = s[i + 1];
    if (a == 0xC3 && b >= 0x80 && b <= 0x9E && b != 0x97) { s[i + 1] = b + 0x20; }
    if (a == 0xC5 && b == 0x92) { s[i + 1] = 0x93; }
  }
  return s;
}
//s with its first letter a capital (é => É too), from byte i
inline void Capital(std::string& s, size_t i = 0) {
  if (i >= s.size()) { return; }
  unsigned char a = s[i], b = i + 1 < s.size() ? s[i + 1] : 0;
  if (a == 0xC3 && b >= 0xA0 && b != 0xB7) { s[i + 1] = b - 0x20; }
  else if (a == 0xC5 && b == 0x93) { s[i + 1] = 0x92; }
  else { s[i] = std::toupper(a); }
}
