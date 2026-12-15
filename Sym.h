#pragma once
#include <cctype>
#include <cstdint>
#include <string>
#include <unordered_map>
#include <vector>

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
  return s;
}
