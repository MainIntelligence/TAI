#pragma once
#include "Common.h"
#include <algorithm>
#include <cmath>
#include <map>
#include <set>
#include <string>
#include <vector>

using Feats = std::map<std::string, std::string>;  //feature: value; "?" isn't known yet (Learn.h READING)

/******************** SMALL RULES ***********************/
/* One choice a language makes (does the object come before the verb? is the subject said?), learned from times it was
   made: what's mostly done, and the few conditions it's done otherwise under (the object a pronoun: before). A condition
   is kept only if what it explains is worth more than it costs to say, in bits, so one odd lesson makes no rule and a
   word's own way (a feature starting with w) needs more than a wide one's */
struct Choice {
  struct Seen { Feats at; std::string as; };
  struct Node { std::map<std::string, float> n; float all = 0; std::string f, v; int yes = -1, no = -1, up = -1; };
  std::vector<Seen> seen;
  std::vector<Node> nodes;
  static constexpr float COND = 1.6f, OWN = 1, MIXED = 0.4f;  //bits a condition costs, one word's own more; MIXED: how readily a choice is expected to vary
  static float Bits(const std::map<std::string, float>& n, float all, int kinds) {  //to tell each choice made, knowing none beforehand
    float b = std::lgamma(all + MIXED * kinds) - std::lgamma(MIXED * kinds);
    for (auto& [k, c] : n) { b -= std::lgamma(c + MIXED) - std::lgamma(MIXED); }
    return b / std::log(2.0f);
  }
  static const std::string& Of(const Feats& f, const std::string& k) { static const std::string none; auto it = f.find(k); return it == f.end() ? none : it->second; }
  int Grow(const std::vector<int>& of, int kinds, int up) {
    int me = nodes.size();
    nodes.push_back({});
    nodes[me].up = up;
    for (int i : of) { nodes[me].n[seen[i].as]++; }
    nodes[me].all = of.size();
    if (nodes[me].n.size() < 2) { return me; }
    kinds = nodes[me].n.size();  //what's not said here at all isn't paid for by each rule made here (kotoryy or kotorogo: not the other five)
    std::map<std::pair<std::string, std::string>, std::map<std::string, float>> by;
    for (int i : of) { for (auto& [f, v] : seen[i].at) { if (!v.empty()) { by[{f, v}][seen[i].as]++; } } }
    float whole = Bits(nodes[me].n, of.size(), kinds), best = 0;
    for (auto& [t, n] : by) {
      std::map<std::string, float> rest = nodes[me].n;
      float in = 0;
      for (auto& [k, c] : n) { in += c; rest[k] -= c; }
      if (in >= of.size()) { continue; }
      std::erase_if(rest, [](const auto& p) { return p.second <= 0; });
      float gain = whole - Bits(n, in, kinds) - Bits(rest, of.size() - in, kinds) - COND - (t.first[0] == 'w' ? OWN : 0);
      if (gain > best + 1e-4f) { best = gain; nodes[me].f = t.first; nodes[me].v = t.second; }
    }
    if (nodes[me].f.empty()) { return me; }
    std::vector<int> y, n;
    for (int i : of) { (Of(seen[i].at, nodes[me].f) == nodes[me].v ? y : n).push_back(i); }
    int a = Grow(y, kinds, me), b = Grow(n, kinds, me);
    nodes[me].yes = a;
    nodes[me].no = b;
    return me;
  }
  void Fit() {
    nodes.clear();
    std::set<std::string> ks;
    std::vector<int> all;
    for (size_t i = 0; i < seen.size(); i++) { ks.insert(seen[i].as); all.push_back(i); }
    if (!seen.empty()) { Grow(all, std::max<size_t>(2, ks.size()), -1); }
  }
  struct View { const Feats *whole = nullptr, *a = nullptr, *b = nullptr; };  //features kept apart, looked up as one
  static const std::string& Of(const View& f, const std::string& k) {
    for (const Feats* p : {f.a, f.b, f.whole}) { if (p) { if (auto it = p->find(k); it != p->end()) { return it->second; } } }
    static const std::string none;
    return none;
  }
  template<class F> int At(const F& f) const { int i = 0; while (nodes[i].yes >= 0) { i = Of(f, nodes[i].f) == nodes[i].v ? nodes[i].yes : nodes[i].no; } return i; }
  //How likely a choice is there; the few times seen eked out by the wider rule's
  template<class F> float P(const F& f, const std::string& as) const {
    if (nodes.empty()) { return 0; }
    return PAt(f, as, 0);
  }
  //From node i down; what's not known yet (?) is taken whichever way likes it best
  template<class F> float PAt(const F& f, const std::string& as, int i) const {
    while (nodes[i].yes >= 0) {
      const std::string& v = Of(f, nodes[i].f);
      if (v == "?") { return std::max(PAt(f, as, nodes[i].yes), PAt(f, as, nodes[i].no)); }
      i = v == nodes[i].v ? nodes[i].yes : nodes[i].no;
    }
    int path[64], n0 = 0;
    for (; i >= 0 && n0 < 64; i = nodes[i].up) { path[n0++] = i; }
    float p = LEAST;
    for (int k = n0; k-- > 0;) { const Node& n = nodes[path[k]]; auto it = n.n.find(as); p = ((it == n.n.end() ? 0 : it->second) + EKE * p) / (n.all + EKE); }
    return std::max(p, LEAST);
  }
  static constexpr float LEAST = 0.002f, EKE = 0.3f;
  //The least a word among how it's said can cost, wherever it's likeliest
  float Least(const std::string& w) const {
    float p = LEAST;
    for (const Node& n : nodes) {
      if (n.yes >= 0) { continue; }
      float s = EKE;
      for (auto& [how, k] : n.n) { if ((" " + how + " ").contains(" " + w + " ")) { s += k; } }
      p = std::max(p, s / (n.all + EKE));
    }
    return -std::log(p);
  }
  template<class F> std::string Most(const F& f) const {
    if (nodes.empty()) { return ""; }
    const Node& n = nodes[At(f)];
    return std::ranges::max_element(n.n, {}, [](const auto& p) { return p.second; })->first;
  }
  //Said out: "W; ne W if neg = not"
  void Lines(std::vector<std::string>& out, const std::string& name, int i = 0, const std::string& when = "") const {
    if (nodes.empty()) { return; }
    const Node& n = nodes[i];
    if (n.yes < 0) {
      auto m = std::ranges::max_element(n.n, {}, [](const auto& p) { return p.second; });
      out.push_back(name + ": " + (m->first.empty() ? "unsaid" : m->first) + (when.empty() ? "" : "   if " + when) + "   (" + std::to_string((int)m->second) + " of " + std::to_string((int)n.all) + ")");
      return;
    }
    Lines(out, name, n.yes, when + Sep(when, ", ") + n.f + " " + n.v);
    Lines(out, name, n.no, when.empty() ? when : when);
  }
};
