#pragma once
#include <algorithm>
#include <cmath>
#include <functional>
#include <map>
#include <set>
#include <string>
#include <vector>

/******************** FORMS OF WORDS ***********************/
/* How a language's words change (todo.txt GRAMMAR LEARNING DESIGN, stage 2), learned from forms seen (Learn.h): each is a
   word (its meaning) in a cell, what's true where it stands: tense=PAST num=PLURAL. Nothing is given but the forms.
     CHANGES     one form to another of the same word as a pattern with holes: "1" => "1li" (kato, katoli), "1a2a3a" =>
                 "ya12u3u" (kataba, yaktubu), so an ending, a beginning and a change inside are one kind of thing. A hole
                 is what both forms share; which letters those are is tried each way, and the way that makes the most
                 words' forms is kept
     CELLS       only what the forms differ by is looked at (Pick): a language whose verbs don't change by who does it
                 has no such feature
     EXCEPTIONS  a form heard is used as heard. For a word not heard so, the change most words take, unless words ending
                 (or beginning) as it does take their own (box: boxes). A change is a rule while what doesn't follow it is
                 at most N / ln N of N words (Yang's tolerance principle), else a list: Rule.ok
   Letters are characters (UTF-8), not sounds */
using Feats = std::map<std::string, std::string>;  //feature: value; "?" isn't known yet (Learn.h READING)

struct Forms {
  using Word = std::vector<std::string>;  //letters
  static Word Letters(const std::string& s) {
    Word out;
    for (size_t i = 0; i < s.size();) {
      size_t n = 1;
      while (i + n < s.size() && ((unsigned char)s[i + n] & 0xC0) == 0x80) { n++; }
      out.push_back(s.substr(i, n));
      i += n;
    }
    return out;
  }
  static std::string Join(const Word& w) { std::string s; for (const std::string& c : w) { s += c; } return s; }

  /******************** CHANGES ***********************/
  static bool Hole(const std::string& l) { return (unsigned char)l[0] < 32; }
  struct Change {  //patterns: letters, and holes as one character \x01 ... each
    Word from, to;
    bool late = false;  //of the ways its holes fit, the later
    auto operator<=>(const Change&) const = default;
    std::string Str() const {
      auto show = [](const Word& w) { std::string s; for (const std::string& c : w) { s += Hole(c) ? std::to_string((int)c[0]) : c; } return s; };
      return show(from) + " => " + show(to);
    }
  };
  static constexpr int ALIGNS = 60;
  //The letters two forms share, in order, as many as can be, each way (up to ALIGNS)
  static void Shared(const Word& a, const Word& b, std::vector<std::vector<std::pair<int, int>>>& out) {
    int n = a.size(), m = b.size();
    std::vector<std::vector<int>> l(n + 1, std::vector<int>(m + 1));
    for (int i = n - 1; i >= 0; i--) { for (int j = m - 1; j >= 0; j--) { l[i][j] = a[i] == b[j] ? 1 + l[i + 1][j + 1] : std::max(l[i + 1][j], l[i][j + 1]); } }
    std::vector<std::pair<int, int>> cur;
    std::function<void(int, int)> go = [&](int i, int j) {
      if (out.size() >= ALIGNS) { return; }
      if (!l[i][j]) { out.push_back(cur); return; }
      for (int x = i; x < n; x++) {
        for (int y = j; y < m; y++) {
          if (a[x] != b[y] || 1 + l[x + 1][y + 1] != l[i][j]) { continue; }
          cur.push_back({x, y});
          go(x + 1, y + 1);
          cur.pop_back();
          break;  //the first such y does for this x: a later one only moves a letter past its like
        }
      }
    };
    go(0, 0);
  }
  static std::set<Change> Changes(const std::string& sa, const std::string& sb) {
    Word a = Letters(sa), b = Letters(sb);
    std::vector<std::vector<std::pair<int, int>>> ways;
    Shared(a, b, ways);
    std::set<Change> out;
    for (const auto& w : ways) {
      std::vector<int> ha(a.size(), 0), hb(b.size(), 0);  //which hole a letter is in
      int hole = 0;
      for (size_t k = 0; k < w.size(); k++) {
        if (!k || w[k].first != w[k - 1].first + 1 || w[k].second != w[k - 1].second + 1) { hole++; }
        if (hole > 25) { break; }
        ha[w[k].first] = hb[w[k].second] = hole;
      }
      if (!hole || hole > 25) { continue; }
      auto pat = [](const Word& x, const std::vector<int>& h) {
        Word p;
        for (size_t i = 0; i < x.size(); i++) { if (!h[i]) { p.push_back(x[i]); } else if (!i || h[i] != h[i - 1]) { p.push_back(std::string(1, (char)h[i])); } }
        return p;
      };
      out.insert({pat(a, ha), pat(b, hb)});
    }
    return out;
  }
  //Word w put through a change, "" if it isn't such a word. Holes take as little as they can, the last what's left
  static std::string Put(const Change& c, const std::string& w) {  //late: where a hole could end sooner or later, later: aimeraient aimerions is of the last a, so chasserions
    Word x = Letters(w);
    std::map<char, std::string> hole;
    std::function<bool(size_t, size_t)> fit = [&](size_t p, size_t i) {
      if (p == c.from.size()) { return i == x.size(); }
      if (!Hole(c.from[p])) { return i < x.size() && x[i] == c.from[p] && fit(p + 1, i + 1); }
      std::string s;
      if (c.late) {
        for (size_t e = x.size(); e > i; e--) {
          if (hole[c.from[p][0]] = Join({x.begin() + i, x.begin() + e}); fit(p + 1, e)) { hole[c.from[p][0]] = Join({x.begin() + i, x.begin() + e}); return true; }
        }
        return false;
      }
      for (size_t e = i; e < x.size(); e++) {
        s += x[e];
        if (hole[c.from[p][0]] = s; fit(p + 1, e + 1)) { return true; }
        hole[c.from[p][0]] = s;
      }
      return false;
    };
    if (!fit(0, 0)) { return ""; }
    std::string out;
    for (const std::string& l : c.to) { out += Hole(l) ? hole[l[0]] : l; }
    return out;
  }
  /* How alike two words are: the letters they share of the shorter's; of the longer's for a short word (le is in belle
     and allé, and is neither), where half is as good (le, la: ALIKE is 0.6) */
  static float Alike(const std::string& sa, const std::string& sb) {
    Word a = Letters(sa), b = Letters(sb);
    if (a.empty() || b.empty()) { return 0; }
    std::vector<std::vector<int>> l(a.size() + 1, std::vector<int>(b.size() + 1));
    for (int i = (int)a.size() - 1; i >= 0; i--) { for (int j = (int)b.size() - 1; j >= 0; j--) { l[i][j] = a[i] == b[j] ? 1 + l[i + 1][j + 1] : std::max(l[i + 1][j], l[i][j + 1]); } }
    //return (float)l[0][0] / std::min(a.size(), b.size());
    size_t few = std::min(a.size(), b.size()), many = std::max(a.size(), b.size());
    return few < 3 ? 1.2f * l[0][0] / many : (float)l[0][0] / few;
  }

  /******************** CELLS ***********************/
  using Cell = std::vector<std::string>;  //the values of what's looked at (feats), in its order
  struct Seen { uint32_t word; std::string form; Feats at; };
  std::vector<Seen> seen;
  std::vector<std::string> feats;                                       //what its forms go by
  std::map<uint32_t, std::map<Cell, std::map<std::string, int>>> had;   //word: cell: forms, times
  std::vector<std::set<std::string>> values;                            //of each of feats
  Cell Whole(const Feats& at) const {
    Cell c;
    for (const std::string& f : feats) { auto it = at.find(f); c.push_back(it == at.end() ? "" : it->second); }
    return c;
  }
  Cell CellOf(const Feats& at) const { return Idled(Whole(at)); }
  Cell Idled(const Cell& c) const {
    Cell d = c;
    for (const Idle& x : idle) { if (c[x.when] == x.is) { d[x.feat] = ANY; } }
    return d;
  }
  inline static const std::string ANY = "*";  //a feature that doesn't matter there
  static bool Unlike(const std::string& a, const std::string& b) { return a != b && a != ANY && b != ANY; }
  Cell Step(Cell a, size_t i, const Cell& c) const {  //a with its ith as c's; what mattered not and may now, as c's too
    a[i] = c[i];
    for (size_t k = 0; k < a.size(); k++) { if (a[k] == ANY) { a[k] = c[k]; } }
    return Idled(a);
  }
  /* What a form goes by in one place it may not in another: a participle has a gender, the present none. A feature that
     never changes a word's form where another has some value, over IDLE_SEEN words heard with it both ways, isn't looked
     at there: so what's heard of les filles nettoient is known of les loups aboient */
  struct Idle { size_t feat, when; std::string is; int seen = 0; };
  std::vector<Idle> idle;
  static constexpr int IDLE_SEEN = 3;
  void Idles() {
    idle.clear();
    std::map<uint32_t, std::map<Cell, std::map<std::string, int>>> by;
    for (const Seen& s : seen) { by[s.word][Whole(s.at)][s.form]++; }
    for (size_t i = 0; i < feats.size(); i++) {
      if (must.contains(feats[i]) || std::ranges::any_of(ends, [&](const End& e) { return e.feat == feats[i]; })) { continue; }  //told to matter
      for (size_t j = 0; j < feats.size(); j++) {
        if (i == j) { continue; }
        std::map<std::string, std::set<uint32_t>> same;  //j's value: the words that are the same whatever i is
        std::map<std::string, std::set<uint32_t>> tells;
        for (auto& [w, cs] : by) {
          for (auto a = cs.begin(); a != cs.end(); ++a) {
            for (auto b = std::next(a); b != cs.end(); ++b) {
              const Cell &x = a->first, &y = b->first;
              if (x[i] == y[i] || x[j] != y[j]) { continue; }
              bool all = true;
              for (size_t k = 0; k < x.size(); k++) { all = all && (k == i || x[k] == y[k]); }
              if (!all) { continue; }
              if (Most(a->second) != Most(b->second)) { tells[x[j]].insert(w); } else { same[x[j]].insert(w); }
            }
          }
        }
        for (auto& [v, ws] : same) { if (!tells.contains(v) && (int)ws.size() >= IDLE_SEEN) { idle.push_back({i, j, v, (int)ws.size()}); } }
      }
    }
    /* Each alone may seem so where they aren't together: je voulais, il voulait differ in person and in gender (je has
       none), so neither was seen to tell alone. Of those that together make two forms one cell, the one without which
       most are told apart goes; of two as good, the least seen */
    while (true) {
      std::map<size_t, int> blame, solves;
      for (auto& [w, cs] : by) {
        std::map<Cell, std::vector<const Cell*>> to;
        for (auto& [c, fs] : cs) { to[Idled(c)].push_back(&c); }
        for (auto& [d, from] : to) {
          for (size_t x = 1; x < from.size(); x++) {
            if (Most(cs.at(*from[0])) == Most(cs.at(*from[x]))) { continue; }
            const Cell &p = *from[0], &q = *from[x];
            std::map<size_t, std::vector<size_t>> hid;  //a feature they differ in: what hides it
            for (size_t k = 0; k < idle.size(); k++) { const Idle& z = idle[k]; if (p[z.when] == z.is && q[z.when] == z.is && p[z.feat] != q[z.feat]) { blame[k]++; hid[z.feat].push_back(k); } }
            for (auto& [f, ks] : hid) { if (ks.size() == 1) { solves[ks[0]]++; } }
          }
        }
      }
      if (blame.empty()) { break; }
      auto least = std::ranges::min_element(blame, {}, [&](const auto& b) { return std::pair(-solves[b.first], idle[b.first].seen); });
      idle.erase(idle.begin() + least->first);
    }
  }
  //Forms not told apart by the features in fs, and by how many words
  std::pair<int, int> Mixed(const std::vector<std::string>& fs, std::map<uint32_t, int>* each = nullptr) const {
    std::map<std::pair<uint32_t, Cell>, std::map<std::string, int>> g;
    for (const Seen& s : seen) {
      Cell c;
      for (const std::string& f : fs) { auto it = s.at.find(f); c.push_back(it == s.at.end() ? "" : it->second); }
      g[{s.word, c}][s.form]++;
    }
    int n = 0;
    std::set<uint32_t> ws;
    for (auto& [k, forms] : g) {
      int all = 0, most = 0;
      for (auto& [f, c] : forms) { all += c; most = std::max(most, c); }
      n += all - most;
      if (all > most) { ws.insert(k.first); if (each) { (*each)[k.first] += all - most; } }
    }
    return {n, (int)ws.size()};
  }
  /* The features the forms go by: each time the one that tells most forms apart, if it does for more than one word or for
     nearly all there is to tell (one word's two forms may be two words; a lesson may be wrong), or for a good part of it time
     and again (the, the only article heard to change); then any the others made needless goes. order: which to prefer when
     two do as well */
  std::set<std::string> must;  //told to matter (Learn.h USES)
  void Pick(const std::vector<std::string>& order) {
    feats.assign(must.begin(), must.end());
    while (true) {
      std::map<uint32_t, int> was;
      int now = Mixed(feats, &was).first, best = now;
      std::string pick;
      for (const std::string& f : order) {
        if (std::ranges::find(feats, f) != feats.end()) { continue; }
        std::vector<std::string> fs = feats;
        fs.push_back(f);
        std::map<uint32_t, int> then;
        int n = Mixed(fs, &then).first, helped = 0;
        for (auto& [w, k] : was) { helped += then[w] < k; }
        if (n < best && (helped > 1 || n * 4 <= now || (now - n >= 3 && (now - n) * 4 >= now))) { best = n; pick = f; }
      }
      if (pick.empty()) { break; }
      feats.push_back(pick);
    }
    for (size_t i = 0; i < feats.size();) {
      std::vector<std::string> fs = feats;
      fs.erase(fs.begin() + i);
      if (!must.contains(feats[i]) && Mixed(fs).first <= Mixed(feats).first) { feats = fs; } else { i++; }
    }
  }
  void Fit(const std::vector<std::string>& order) {
    Pick(order);
    Idles();
    Weigh();
    had.clear();
    rules.clear();
    guessed.clear();
    maybe.clear();
    stills.clear();
    values.assign(feats.size(), {});
    for (const Seen& s : seen) {
      Cell c = CellOf(s.at);
      had[s.word][c][s.form]++;
      for (size_t i = 0; i < c.size(); i++) { if (c[i] != ANY) { values[i].insert(c[i]); } }
    }
    for (const End& e : ends) { for (size_t i = 0; i < feats.size(); i++) { if (feats[i] == e.feat) { values[i].insert(e.value); } } }
  }
  static std::string Most(const std::map<std::string, int>& fs) { std::string b; int n = 0; for (auto& [f, k] : fs) { if (k > n) { n = k; b = f; } } return b; }

  /******************** RULES ***********************/
  struct Rule {
    Change c;
    std::string end, begin;  //only for words so ending or beginning
    int hits = 0, n = 0;     //words it makes the form of, of those it's for
    bool ok = false;         //few enough exceptions
  };
  using Pairs = std::map<uint32_t, std::pair<std::string, std::string>>;  //word: its two forms
  std::map<std::pair<Cell, Cell>, std::vector<Rule>> rules;               //the first is the most words', then those for some words only
  static std::string Last(const std::string& w, size_t n) { Word x = Letters(w); return x.size() < n ? "" : Join({x.end() - n, x.end()}); }
  static std::string First(const std::string& w) { Word x = Letters(w); return x.empty() ? "" : x[0]; }
  static bool For(const Rule& r, const std::string& w) { return w.size() > r.end.size() && w.ends_with(r.end) && w.starts_with(r.begin); }
  static size_t Bulk(const Change& c) { return c.from.size() + c.to.size() + HOLES * std::ranges::count_if(c.from, Hole); }  //holes and letters of its own
  static constexpr size_t HOLES = 4;  //a change in one place is likelier than one here and there: chasserions, not chssoraiens
  static constexpr size_t ENDING = 5;  //letters of a word's end a rule may be for: voient voyons, nettoient nettoyons (-oient)
  static std::vector<Rule> RulesOf(const Pairs& ps) {
    std::set<Change> cs;
    for (auto& [w, p] : ps) { for (const Change& c : Changes(p.first, p.second)) { cs.insert(c); } }
    std::vector<Rule> all;
    auto count = [&](Rule r) {
      for (auto& [w, p] : ps) {
        if (!For(r, p.first)) { continue; }
        std::string got = Put(r.c, p.first);
        if (got.empty()) { continue; }
        r.n++;
        r.hits += got == p.second;
      }
      r.ok = r.n > 1 && r.n - r.hits <= r.n / std::log((float)r.n) && r.hits * 2 > r.n;
      return r;
    };
    //The change most words take, the one with the fewest holes and letters of its own if two do
    for (const Change& c : cs) { Change l = c; l.late = true; all.push_back(count({l})); all.push_back(count({c})); }
    std::ranges::stable_sort(all, [](const Rule& a, const Rule& b) {
      if (a.hits != b.hits) { return a.hits > b.hits; }
      if (a.n != b.n) { return a.n < b.n; }
      return Bulk(a.c) < Bulk(b.c);
    });
    std::vector<Rule> out;
    for (const Rule& r : all) {  //the general ones, each for what those before it can't change
      if (out.empty() || (r.hits > 1 && r.hits * 2 > r.n)) { out.push_back(r); }
    }
    if (out.empty()) { return out; }
    //Those for some words' endings (or beginnings), where the general one is always wrong
    std::vector<Rule> own;
    const Change top = out[0].c;
    for (auto& [w, p] : ps) {
      if (Put(top, p.first) == p.second) { continue; }
      for (const Change& c : Changes(p.first, p.second)) {
        std::vector<Rule> tried = {Rule{c, "", First(p.first)}};
        for (size_t k = 1; k <= ENDING; k++) { tried.push_back({c, Last(p.first, k), ""}); }
        for (Rule r : tried) {
          if (r.end.empty() && r.begin.empty()) { continue; }
          if (std::ranges::any_of(own, [&](const Rule& o) { return o.c.from == r.c.from && o.c.to == r.c.to && o.end == r.end && o.begin == r.begin; })) { continue; }
          r.c.late = true;
          if (Rule l = count(r); l.hits != l.n) { r.c.late = false; r = count(r); } else { r = l; }
          bool wrong = true;
          for (auto& [w2, p2] : ps) { if (For(r, p2.first) && Put(top, p2.first) == p2.second) { wrong = false; } }
          if (r.hits > 1 && r.hits == r.n && wrong) { own.push_back(r); }
        }
      }
    }
    std::ranges::stable_sort(own, [](const Rule& a, const Rule& b) { return a.hits > b.hits; });
    out.insert(out.begin(), own.begin(), own.end());
    return out;
  }
  //Words heard in both cells; if none (a cell's other values never met), in two cells that differ just so
  Pairs Both(const Cell& a, const Cell& b) const {
    Pairs ps;
    for (auto& [w, cells] : had) {
      auto x = cells.find(a), y = cells.find(b);
      if (x != cells.end() && y != cells.end()) { ps[w] = {Most(x->second), Most(y->second)}; }
    }
    int at = -1, k = 0;
    for (size_t i = 0; i < a.size(); i++) { if (Unlike(a[i], b[i])) { at = i; k++; } }
    if (!ps.empty() || k != 1) { return ps; }
    for (auto& [w, cells] : had) {
      for (auto& [c, forms] : cells) {
        if (c[at] != a[at]) { continue; }
        Cell d = c;
        d[at] = b[at];
        auto y = cells.find(d);
        if (y == cells.end() && idle.size()) { y = std::ranges::find_if(cells, [&](const auto& p) { for (size_t i = 0; i < d.size(); i++) { if (Unlike(p.first[i], d[i])) { return false; } } return true; }); }
        if (y != cells.end()) { ps[w] = {Most(forms), Most(y->second)}; break; }
      }
    }
    return ps;
  }
  const std::vector<Rule>& RulesFor(const Cell& a, const Cell& b) {
    auto it = rules.find({a, b});
    return it != rules.end() ? it->second : rules[{a, b}] = RulesOf(Both(a, b));
  }
  /* Told in words (Learn.h KINDS OF WORDS), for what lessons don't make a rule of: what a cell's words end in (the plural
     ends in s: none put on what ends so already, taken off going back; rojo, roja: one for the other), and how letters are written before others (g
     becomes ge before o: nageons), where a change brings them together */
  struct End { std::string feat, value, end; };
  struct Spell { std::string from, to, before; };
  std::vector<End> ends;
  std::vector<Spell> spells;
  std::string Ended(const std::string& f, const Cell& a, const Cell& b) const {  //"" if nothing told says
    if (ends.empty() || Differ(a, b) != 1) { return ""; }
    for (const End& e : ends) {
      for (size_t i = 0; i < feats.size(); i++) {
        if (feats[i] != e.feat || a[i] == b[i]) { continue; }
        std::string s = f;  //the one it had taken off (o, a: rojo, roja), the other put on
        for (const End& o : ends) { if (o.feat == e.feat && o.value == a[i] && s.size() > o.end.size() && s.ends_with(o.end)) { s.resize(s.size() - o.end.size()); break; } }
        for (const End& o : ends) { if (o.feat == e.feat && o.value == b[i] && !s.ends_with(o.end)) { s += o.end; break; } }
        if (a[i] == e.value || b[i] == e.value) { return s; }
      }
    }
    return "";
  }
  std::string Spelled(std::string s, const std::string& was) const {
    for (const Spell& p : spells) {
      const std::string met = p.from + p.before;
      if (size_t at = s.rfind(met); at != std::string::npos && !was.contains(met)) { s.replace(at, p.from.size(), p.to); }
    }
    return s;
  }
  //Two cells unlike in one feature: of the words heard with it both ways, how many didn't change (nous voulaient: who's wanted). 0 if few were
  std::map<std::tuple<size_t, std::string, std::string>, float> stills;
  float Still(const Cell& a, const Cell& b) {
    if (Differ(a, b) != 1) { return 0; }
    size_t i = 0;
    while (!Unlike(a[i], b[i])) { i++; }
    auto [it, fresh] = stills.insert({{i, a[i], b[i]}, 0.0f});
    if (!fresh) { return it->second; }
    int n = 0, same = 0;
    for (auto& [w, cells] : had) {
      for (auto& [c, forms] : cells) {
        if (c[i] != a[i]) { continue; }
        Cell d = c;
        d[i] = b[i];
        if (auto y = cells.find(Idled(d)); y != cells.end()) { n++; same += Most(forms) == Most(y->second); }
      }
    }
    return it->second = n < 3 ? 0 : (same + 0.5f) / (n + 1);
  }
  //Form f of cell a changed to cell b's, "" if nothing says how
  std::string Changed(const std::string& f, const Cell& a, const Cell& b, float* sure = nullptr) {
    const std::string told = Ended(f, a, b);
    const float still = Still(a, b);
    for (const Rule& r : RulesFor(a, b)) {
      if (r.hits <= 1 && told.empty() && still > 0.5f) { if (sure) { *sure = still; } return f; }  //one word changed so, where most don't
      if (!r.hits || !For(r, f) || (!told.empty() && !r.ok)) { continue; }
      if (std::string s = Put(r.c, f); !s.empty()) { if (sure) { *sure = (r.hits + (r.c.from == r.c.to ? 0.5f : 0)) / (r.n + 1); } return Spelled(s, f); }  //no change, of two seen as little, is the likelier
    }
    if (sure && !told.empty()) { *sure = 0.5f; }
    //return "";
    return Spelled(told, f);
  }

  /******************** THE FORM ***********************/
  std::map<std::pair<uint32_t, Cell>, std::string> guessed;
  std::map<std::pair<uint32_t, Cell>, std::set<std::string>> maybe;  //what else it might be there, understood though not said: dormira, though dortra seemed likelier
  static constexpr float MAYBE = 0.2f;                               //of the likeliest's votes
  bool Maybe(uint32_t w, const Cell& c, const std::string& f) { if (Form(w, c) == f) { return true; } auto it = maybe.find({w, c}); return it != maybe.end() && it->second.contains(f); }
  static constexpr float STEPPED = 0.25f, SAME_FORM = 2;  //what a change by steps counts beside one straight there; how fast one form's further cells count less
  static int Differ(const Cell& a, const Cell& b) { int n = 0; for (size_t i = 0; i < a.size(); i++) { n += Unlike(a[i], b[i]); } return n; }
  //How far apart two cells are: a feature that tells many forms apart (past or present) counts more than one that tells few
  std::vector<float> weigh;  //of each of feats, 1 .. 5
  void Weigh() {
    weigh.clear();
    float most = 1;
    int all = Mixed(feats).first;
    for (size_t i = 0; i < feats.size(); i++) {
      std::vector<std::string> fs = feats;
      fs.erase(fs.begin() + i);
      weigh.push_back(Mixed(fs).first - all);
      most = std::max(most, weigh.back());
    }
    for (float& w : weigh) { w = 1 + 4 * w / most; }
    auto aux = std::ranges::find(feats, "aux"), tense = std::ranges::find(feats, "tense");  //va venir's is another tense's form than viendra
    if (aux != feats.end() && tense != feats.end()) { float& w = weigh[aux - feats.begin()]; w = std::max(w, weigh[tense - feats.begin()]); }
  }
  float Apart(const Cell& a, const Cell& b) const { float n = 0; for (size_t i = 0; i < a.size(); i++) { n += Unlike(a[i], b[i]) ? weigh[i] : 0; } return std::max(n, 0.5f); }
  std::vector<size_t> Steps() const {  //gender's change is nearer the word than how many: petit, petite, petites
    std::vector<size_t> by;
    for (size_t i = 0; i < feats.size(); i++) { if (feats[i] == "gen") { by.insert(by.begin(), i); } else { by.push_back(i); } }
    return by;
  }
  //Cell a's form f as c's, a feature at a time, as sure as all the steps are; "" if one isn't known
  std::string Stepped(std::string f, Cell a, const Cell& c, float& sure) {
    const std::vector<size_t> by = Steps();
    sure = 1;
    for (bool any = true; any && Differ(a, c);) {
      any = false;
      for (size_t i : by) {
        if (!Unlike(a[i], c[i])) { continue; }
        Cell b = Step(a, i, c);
        float one = 0;
        if (std::string s = Changed(f, a, b, &one); !s.empty()) { f = s; a = b; sure *= one; any = true; }
      }
    }
    return !Differ(a, c) ? f : "";
  }
  /* Word w's form in cell c: heard, else worked out from its others, each having its say, the nearer and the surer its
     rule the more: straight, by what most words do; else a
     feature at a time (a plural's object from its plural and what an object does), what nothing is known of left be */
  std::string Form(uint32_t w, const Cell& c) {
    auto it = had.find(w);
    if (it == had.end()) { return ""; }
    if (auto x = it->second.find(c); x != it->second.end()) { return Most(x->second); }
    if (auto g = guessed.find({w, c}); g != guessed.end()) { return g->second; }
    std::string best;
    std::map<std::string, float> say;
    std::map<std::string, std::map<std::string, std::vector<float>>> by;  //what it might be: by which of its forms, each time
    for (auto& [a, forms] : it->second) {
      float sure = 0;
      std::string s = Changed(Most(forms), a, c, &sure);
      float worth = 1;
      if (s.empty() && Differ(a, c) > 1) { s = Stepped(Most(forms), a, c, sure); worth = STEPPED; }
      //if (!s.empty()) { say[s] += sure / Apart(a, c); }
      if (!s.empty()) { by[s][Most(forms)].push_back(worth * std::pow(sure, 4.0f) / Apart(a, c)); }  //one sure rule over many doubtful ones: vouloir, not voulr
    }
    for (auto& [s, fs] : by) {  //a form heard in many cells is still one: venir isn't ten reasons for venira, each counting less than the last
      for (auto& [f, vs] : fs) { std::ranges::sort(vs, std::greater<>()); for (size_t i = 0; i < vs.size(); i++) { say[s] += vs[i] / std::pow((float)(i + 1), SAME_FORM); } }
    }
    float top = 0;
    for (auto& [s, k] : say) { if (k > top) { top = k; best = s; } }
    for (auto& [s, k] : say) { if (k >= top * MAYBE && s != best) { maybe[{w, c}].insert(s); } }
    if (best.empty()) {  //a step at a time, from the nearest
      const Cell* from = nullptr;
      for (auto& [a, forms] : it->second) { if (!from || Apart(a, c) < Apart(*from, c)) { from = &a; } }
      Cell a = *from;
      best = Most(it->second.at(a));
      const std::vector<size_t> by = Steps();
      for (bool any = true; any;) {
        any = false;
        for (size_t i : by) {
          if (!Unlike(a[i], c[i])) { continue; }
          Cell b = Step(a, i, c);
          if (std::string s = Changed(best, a, b); !s.empty()) { best = s; a = b; any = true; }
        }
      }
    }
    return guessed[{w, c}] = best;
  }
  //How sure Form is of w in cell c: 1 heard there, else its rule's share of right, less if its forms disagree; 0 nothing says
  float Sure(uint32_t w, const Cell& c) {
    auto it = had.find(w);
    if (it == had.end()) { return 0; }
    if (it->second.contains(c)) { return 1; }
    std::string f = Form(w, c);
    float yes = 0, all = 0, best = 0;
    for (auto& [a, forms] : it->second) {
      float sure = 0;
      std::string s = Changed(Most(forms), a, c, &sure);
      if (s.empty()) { continue; }
      all += sure;
      if (s == f) { yes += sure; best = std::max(best, sure); }
    }
    return all > 0 ? best * yes / all : 0;
  }
  //Could form f be word w's where c holds ("?" anything)? A form heard there, or worked out for it
  static constexpr int RARE = 10;
  bool Could(uint32_t w, const std::string& f, const Feats& at) {
    auto it = had.find(w);
    if (it == had.end()) { return true; }
    Cell c = CellOf(at);
    for (auto& [a, forms] : it->second) {
      auto n = forms.find(f);
      if (n == forms.end() || n->second * RARE < std::ranges::max_element(forms, {}, [](const auto& p) { return p.second; })->second) { continue; }  //once in twenty: another word, or a slip
      bool fits = true;
      for (size_t i = 0; i < c.size(); i++) { fits = fits && (c[i] == "?" || c[i] == a[i]); }
      if (fits) { return true; }
    }
    //its forms in every cell c allows
    std::function<bool(size_t)> go = [&](size_t i) {
      if (i == c.size()) { return Maybe(w, c, f); }
      if (c[i] != "?") { return go(i + 1); }
      for (const std::string& v : values[i]) { c[i] = v; if (go(i + 1)) { c[i] = "?"; return true; } }
      c[i] = "?";
      return false;
    };
    return go(0);
  }
  //Every form each word could have: form => words
  std::map<std::string, std::set<uint32_t>> All() {
    std::map<std::string, std::set<uint32_t>> out;
    std::set<Cell> cells;
    Cell c(feats.size());
    std::function<void(size_t)> go = [&](size_t i) {
      if (cells.size() > 400) { return; }  //PROBLEM: a language with more cells has forms not known when met
      if (i == feats.size()) { cells.insert(Idled(c)); return; }
      for (const std::string& v : values[i]) { c[i] = v; go(i + 1); }
    };
    go(0);
    for (auto& [w, cs] : had) {
      for (auto& [a, forms] : cs) { for (auto& [f, n] : forms) { out[f].insert(w); } }
      if (!feats.empty()) { for (const Cell& x : cells) { out[Form(w, x)].insert(w); if (auto m = maybe.find({w, x}); m != maybe.end()) { for (const std::string& f : m->second) { out[f].insert(w); } } } }
    }
    out.erase("");
    return out;
  }
  //What it learned, as lines: what a class of words changes by, and each change of one value (num "" to PLURAL: 1 => 1li)
  std::vector<std::string> Lines(const std::string& cls) {
    std::vector<std::string> out;
    if (feats.empty()) { return out; }
    std::string by;
    for (const std::string& f : feats) { by += " " + f; }
    out.push_back(cls + " changes by" + by);
    std::set<std::string> said;
    std::set<Cell> cells;
    for (auto& [w, cs] : had) { for (auto& [c, f] : cs) { cells.insert(c); } }
    for (const Cell& a : cells) {
      for (const Cell& b : cells) {
        if (Differ(a, b) != 1 || !(a < b)) { continue; }
        for (const Rule& r : RulesFor(a, b)) {
          std::string s = "  ";
          for (size_t i = 0; i < a.size(); i++) { if (Unlike(a[i], b[i])) { s += feats[i] + " " + (a[i].empty() ? "none" : a[i]) + " to " + (b[i].empty() ? "none" : b[i]) + ": " + r.c.Str(); } }
          if (!r.end.empty()) { s += " after " + r.end; }
          if (!r.begin.empty()) { s += " before " + r.begin; }
          if (said.insert(s).second) { out.push_back(s + "   (" + std::to_string(r.hits) + " of " + std::to_string(r.n) + (r.ok ? "" : ", not a rule yet") + ")"); }
        }
      }
    }
    return out;
  }
};
