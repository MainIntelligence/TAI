#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <functional>
#include <limits>
#include <map>
#include <set>
#include <vector>

/******************** ORDER ***********************/
/* More and less along a line: age, size, time. On a line are points (Tom, Ann, two years old), and what's known is how far apart two of them
   are, as a range:
     Tom is older than Ann                 Tom - Ann   more than 0
     Ann is two years older than Sue       Ann - Sue   2 years
     Sue is six                            Sue - 0     6 years
   What's asked of any two is added up along the ways between them, the tightest way counting: Tom is more than 8. Each range is kept as its two
   ends, b - a <= hi and a - b <= -lo, so the furthest b can be from a is the shortest way from a to b by such ends; and ends round a loop
   that come to less than nothing can't all be true (Loop).
     Knows nothing of words or facts: a point is a number whoever asks chose, as is what a range is from (why). Not known is an answer */
namespace order {
  constexpr double FAR = std::numeric_limits<double>::infinity();
  constexpr int POINTS_MAX = 400;  //looked at for one question: past that, it's not known
  //At most by, and under it if under: more than 0 and at least 0 aren't the same
  struct End {
    double by = FAR;
    bool under = false;
    bool Known() const { return by < FAR; }
    //Ends that differ by no more than what adding them up loses are the same
    static bool Same(double a, double b) { return a == b || std::abs(a - b) <= 1e-9 * (std::abs(a) + std::abs(b)); }
    bool operator<(const End& o) const { return Same(by, o.by) ? under && !o.under : by < o.by; }
    End operator+(const End& o) const { return {by + o.by, under || o.under}; }
  };
  //How far apart two are: lo..hi, and the ranges it comes from
  struct Span {
    End lo{FAR, false}, hi;  //lo: as how far the other way (at most -lo)
    std::vector<uint32_t> why, whyLo, whyHi;
    bool Known() const { return lo.Known() || hi.Known(); }
    double Lo() const { return -lo.by; }
    double Hi() const { return hi.by; }
    bool More() const { return lo.Known() && (lo.by < 0 || (lo.by == 0 && lo.under)); }    //the second is more than the first, for sure
    bool Less() const { return hi.Known() && (hi.by < 0 || (hi.by == 0 && hi.under)); }
    bool Same() const { return lo.Known() && hi.Known() && lo.by == 0 && hi.by == 0 && !lo.under && !hi.under; }
    bool NotMore() const { return hi.Known() && hi.by <= 0; }
    bool NotLess() const { return lo.Known() && lo.by <= 0; }
    bool Exact() const { return lo.Known() && hi.Known() && End::Same(-lo.by, hi.by); }
  };
  struct Line {
    struct Way { uint32_t to; End end; uint32_t why; };
    std::map<uint32_t, std::vector<Way>> ways;
    bool Has(uint32_t p) const { return ways.contains(p); }
    //b is lo..hi more than a (over: more than lo, not just at least; under: less than hi)
    void Add(uint32_t a, uint32_t b, double lo, double hi, uint32_t why, bool over = false, bool under = false) {
      ways[a]; ways[b];
      if (hi < FAR) { ways[a].push_back({b, {hi, under}, why}); }
      if (lo > -FAR) { ways[b].push_back({a, {-lo, over}, why}); }
    }
    void More(uint32_t a, uint32_t b, uint32_t why) { Add(a, b, 0, FAR, why, true); }  //b is more than a
    void Same(uint32_t a, uint32_t b, uint32_t why) { Add(a, b, 0, 0, why); }
    struct Found { End end; uint32_t from = 0, why = 0; };
    //The shortest ways from a, by at most n points: false past POINTS_MAX. loop: why of the ways round one that comes to less than nothing
    bool From(uint32_t a, std::map<uint32_t, Found>& got, std::vector<uint32_t>* loop = nullptr) const {
      got[a] = {{0, false}, a, 0};
      std::set<uint32_t> now{a};
      for (size_t round = 0; !now.empty(); round++) {
        std::set<uint32_t> next;
        for (uint32_t p : now) {
          const auto it = ways.find(p);
          if (it == ways.end()) { continue; }
          for (const Way& w : it->second) {
            const End e = got[p].end + w.end;
            const auto had = got.find(w.to);
            if (had != got.end() && !(e < had->second.end)) { continue; }
            if (had == got.end() && got.size() >= POINTS_MAX) { return false; }
            got[w.to] = {e, p, w.why};
            if (w.to == a) { if (loop) { *loop = Round(got, a); } return false; }  //back where it began, and less than nothing
            next.insert(w.to);
          }
        }
        if (round > got.size()) {  //still getting shorter: there's a loop, behind any of those
          if (loop) { *loop = Round(got, *now.begin()); }
          return false;
        }
        now = next;
      }
      return true;
    }
    static std::vector<uint32_t> Round(const std::map<uint32_t, Found>& got, uint32_t p) {
      for (size_t i = 0; i < got.size(); i++) { p = got.at(p).from; }  //onto the loop itself
      std::vector<uint32_t> out;
      uint32_t q = p;
      do { if (std::ranges::find(out, got.at(q).why) == out.end()) { out.push_back(got.at(q).why); } q = got.at(q).from; } while (q != p && out.size() < got.size());
      return out;
    }
    static std::vector<uint32_t> Back(const std::map<uint32_t, Found>& got, uint32_t a, uint32_t b) {
      std::vector<uint32_t> out;
      for (uint32_t p = b; p != a; p = got.at(p).from) { if (std::ranges::find(out, got.at(p).why) == out.end()) { out.push_back(got.at(p).why); } }
      std::ranges::reverse(out);
      return out;
    }
    //How much more b is than a. Known() false: nothing says, or what's told can't all be true (loop: which)
    Span Between(uint32_t a, uint32_t b, std::vector<uint32_t>* loop = nullptr) const {
      Span s;
      if (!Has(a) || !Has(b)) { return s; }
      std::map<uint32_t, Found> up, down;
      if (!From(a, up, loop) || !From(b, down, loop)) { return s; }
      if (const auto it = up.find(b); it != up.end()) { s.hi = it->second.end; s.whyHi = Back(up, a, b); }
      if (const auto it = down.find(a); it != down.end()) { s.lo = it->second.end; s.whyLo = Back(down, b, a); }
      s.why = s.whyLo;
      for (uint32_t w : s.whyHi) { if (std::ranges::find(s.why, w) == s.why.end()) { s.why.push_back(w); } }
      return s;
    }
    //What can't all be true, wherever it is: none if it all can
    std::vector<uint32_t> Loop() const {
      std::vector<uint32_t> loop;
      for (const auto& [p, w] : ways) { std::map<uint32_t, Found> got; if (!From(p, got, &loop) && !loop.empty()) { return loop; } }
      return loop;
    }
  };
}
