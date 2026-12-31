#pragma once
#include "Common.h"
#include <array>
#include <algorithm>
#include <cmath>
#include <functional>
#include <set>
#include <string>
#include <unordered_map>
#include <vector>

/******************** WORDS THAT KEEP COMPANY ***********************/
/* Which words go together, learned from whatever says something in a line (what a dictionary says of one meaning, a sentence): fall and
   drop, arrest and police, toe and foot. Two go together by how much oftener they share a line than words as common would by chance,
   log(n² / (n + FEW) · lines / (a · b)), n shared of a's and b's; 1 at MOST_E or a word with itself. It knows nothing of meanings or the
   tree. Which meaning of a word is meant is told by it (Bear): what one says of itself, against what the word was said with. Words are
   as Base says them (birds: bird), and what Base says nothing for isn't counted */
struct Companions {
  static constexpr float FEW = 1, MOST_E = 9;    //a pair met once is worth half of one; e^9 times chance: as sure as it gets
  static constexpr float RARE_LEAST = 0.5f;      //what a word everything's said with counts, against one hardly anything is
  static constexpr float NEXT = 0.5f;            //a second word of the meaning that goes with the same one, a third
  static constexpr float LONG_W = 0.3f, LONG = 8;  //one that says much finds something to go with anything: 1 / (1 + LONG_W ln(1 + words / LONG))
  std::unordered_map<std::string, uint32_t> ids;
  std::vector<std::vector<uint32_t>> in;  //word: the lines it's in, in order
  uint32_t lines = 0;
  std::vector<std::vector<uint32_t>> holds;  //line: the words in it, once asked for (Nearest)
  std::unordered_map<uint64_t, float> had;
  std::function<std::string(const std::string&)> base;
  std::unordered_map<std::string, std::string> bases;

  const std::string& Base(const std::string& w) {
    const auto it = bases.find(w);
    return it != bases.end() ? it->second : bases[w] = base ? base(w) : w;
  }
  std::set<std::string> Bases(const std::string& text) {
    std::set<std::string> out;
    std::string x;
    for (char c : text + " ") {
      if (std::isalpha((unsigned char)c)) { x += std::tolower((unsigned char)c); continue; }
      if (c == '-' && !x.empty()) { x += c; continue; }  //a cat-o'-nine-tails is no cat
      if (x.contains('-')) { x.clear(); continue; }
      if (x.size() > 1) { if (const std::string& b = Base(x); !b.empty()) { out.insert(b); } }
      x.clear();
    }
    return out;
  }
  void Add(const std::set<std::string>& words) {
    for (const std::string& w : words) {
      const auto [it, fresh] = ids.try_emplace(w, (uint32_t)in.size());
      if (fresh) { in.emplace_back(); }
      in[it->second].push_back(lines);
    }
    lines++;
    holds.clear();
    had.clear();
  }
  size_t Times(const std::string& w) const { const auto it = ids.find(w); return it == ids.end() ? 0 : in[it->second].size(); }
  //How seldom a word is said: 1 never, 0 in every line
  float Rare(const std::string& w) const { return std::log((lines + 1.0f) / (Times(w) + 1.0f)) / std::log(lines + 2.0f); }
  float Go(const std::string& a, const std::string& b) {
    if (a == b) { return 1; }
    const auto i = ids.find(a), j = ids.find(b);
    if (i == ids.end() || j == ids.end()) { return 0; }
    const uint64_t key = (uint64_t)std::min(i->second, j->second) << 32 | std::max(i->second, j->second);
    if (const auto it = had.find(key); it != had.end()) { return it->second; }
    const std::vector<uint32_t>&x = in[i->second], &y = in[j->second];
    float n = 0;
    for (size_t p = 0, q = 0; p < x.size() && q < y.size();) { if (x[p] == y[q]) { n++; p++; q++; } else if (x[p] < y[q]) { p++; } else { q++; } }
    const float g = n > 0 ? std::log(n * n / (n + FEW) * lines / ((float)x.size() * y.size())) / MOST_E : 0;
    return had[key] = std::clamp(g, 0.0f, 1.0f);
  }
  //The words that go best with w, k of them at most
  std::vector<std::string> Nearest(const std::string& w, size_t k) {
    std::vector<std::string> out;
    const auto it = ids.find(w);
    if (it == ids.end()) { return out; }
    //Only the words in its own lines are looked at, and nothing is remembered: with Go, every pair of words would be
    std::vector<uint32_t> mine(in.size(), 0);
    if (holds.empty()) { holds.resize(lines); for (uint32_t x = 0; x < in.size(); x++) { for (uint32_t l : in[x]) { holds[l].push_back(x); } } }
    for (uint32_t l : in[it->second]) { for (uint32_t x : holds[l]) { mine[x]++; } }
    std::vector<std::pair<float, uint32_t>> all;
    for (uint32_t x = 0; x < in.size(); x++) {
      const float n = mine[x];
      if (x != it->second && n > 0) { all.push_back({-std::log(n * n / (n + FEW) * lines / ((float)in[x].size() * in[it->second].size())), x}); }
    }
    std::ranges::sort(all);
    if (all.size() > k) { all.resize(k); }
    std::vector<std::string> names(in.size());
    for (const auto& [x, id] : ids) { names[id] = x; }
    for (const auto& [g, x] : all) { if (g < 0) { out.push_back(names[x]); } }
    return out;
  }
  /* How often word w is said in each of its meanings, by what each says of itself: every line w is in goes to the meaning most of whose words
     are there too, those seldom said counting for more. A line that has none of them is no one's */
  std::vector<float> Shares(const std::string& w, const std::vector<std::set<std::string>>& says) const {
    std::vector<float> out(says.size(), 0.0f);
    const auto it = ids.find(w);
    if (it == ids.end()) { return out; }
    const std::vector<uint32_t>& mine = in[it->second];
    std::vector<std::pair<float, int>> best(mine.size(), {0.0f, -1});
    for (size_t k = 0; k < says.size(); k++) {
      std::vector<float> got(mine.size(), 0.0f);
      for (const std::string& x : says[k]) {
        const auto j = x == w ? ids.end() : ids.find(x);
        if (j == ids.end()) { continue; }
        const std::vector<uint32_t>& its = in[j->second];
        const float r = Rare(x);
        for (size_t p = 0, q = 0; p < mine.size() && q < its.size();) { if (mine[p] == its[q]) { got[p] += r; p++; q++; } else if (mine[p] < its[q]) { p++; } else { q++; } }
      }
      const float many = 1 + LONG_W * std::log(1 + says[k].size() / LONG);
      for (size_t p = 0; p < mine.size(); p++) { if (got[p] / many > best[p].first) { best[p] = {got[p] / many, (int)k}; } }
    }
    for (const auto& [x, k] : best) { if (k >= 0) { out[k]++; } }
    return out;
  }
  //How much what a meaning says (says) goes with the words it was said with; by: which of them told most, with what
  float Bear(const std::set<std::string>& says, const std::set<std::string>& with, std::string* by = nullptr) {
    float all = 0, most = 0;
    for (const std::string& c : with) {
      std::array<float, 3> best{};
      const std::string* what = nullptr;
      for (const std::string& w : says) {
        const float g = Go(c, w) * (RARE_LEAST + (1 - RARE_LEAST) * Rare(w));
        if (g > best[0]) { best = {g, best[0], best[1]}; what = &w; } else if (g > best[1]) { best = {best[0], g, best[1]}; } else if (g > best[2]) { best[2] = g; }
      }
      const float x = (best[0] + NEXT * best[1] + NEXT * NEXT * best[2]) * Rare(c);
      all += x;
      if (by && what && x > most) { most = x; *by = c + "~" + *what; }
    }
    return all / (1 + LONG_W * std::log(1 + says.size() / LONG));
  }
};
