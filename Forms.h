#pragma once
#include <algorithm>
#include <cmath>
#include <functional>
#include <map>
#include <memory>
#include <set>
#include <string>
#include <unordered_map>
#include <vector>
#include "Parts.h"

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

/******************** LETTERS THAT MATCH ***********************/
/* An ending's letter may go by one before it: Turkish ev-ler, at-lar; gör-dü, aç-tı. Then ler and lar are one ending, and
   what's learned of one is known of the other. Which letters do is found out (Learn), never given: of the forms of words
   that go on from another form, a place where the endings alike but for one vowel have the vowel told by the one before
   it. A form is kept (Deep) with each letter the one before foretells as its group's mark, and said (Surface) with the
   letter that comes there. A language where nothing's foretold so has no groups, and its forms are kept as they are */
struct Matching {
  using Word = std::vector<std::string>;
  std::map<std::string, int> group;                         //a letter: its group, 1 ..; vowels go by the vowel before, others by the letter before
  std::map<std::pair<int, std::string>, std::string> as;    //a group, the one before: which of it
  static constexpr int NEAR = 32;                           //groups from this on go by the letter before
  static constexpr int FEW = 5, ENOUGH = 12;                //times a place is seen to tell; a group, in all
  static constexpr float PURE = 0.93f;                      //of the times, as the one before foretells
  bool On() const { return !group.empty(); }
  static bool Vowel(const std::string& l) {
    static const std::string vowels = " a e i o u y ı à â ä á ã å ā æ è é ê ë ē ì í î ï ī ò ó ô ö õ ō œ ù ú û ü ū а е ё и о у ы э ю я ";
    return vowels.contains(" " + l + " ");
  }
  static std::string Mark(int g) { return {(char)0xEE, (char)0x80, (char)(0x80 + g)}; }  //U+E000 + g: no language's letter
  static int GroupOf(const std::string& l) { return l.size() == 3 && l[0] == (char)0xEE && l[1] == (char)0x80 ? (unsigned char)l[2] - 0x80 : 0; }
  template<class F> std::string Each(const Word& w, const F& f) const {
    std::string out, vowel, last;
    for (const std::string& c : w) {
      const std::string real = f(out, c, vowel, last);
      if (Vowel(real)) { vowel = real; }
      last = real;
    }
    return out;
  }
  const std::string& Next(int g, const std::string& vowel, const std::string& last) const { static const std::string none; auto it = as.find({g, g >= NEAR ? last : vowel}); return it == as.end() ? none : it->second; }
  std::vector<std::string> Lines() const {  //a after a ı o u, e after e i ö ü
    std::map<int, std::map<std::string, std::string>> by;
    for (auto& [k, l] : as) { by[k.first][l] += " " + k.second; }
    std::vector<std::string> out;
    for (auto& [g, ls] : by) {
      std::string s = "letters that match:";
      for (auto& [l, after] : ls) { s += (s.ends_with(":") ? " " : ", ") + l + " after" + after; }
      out.push_back(s);
    }
    return out;
  }
  std::string Deep(const std::string& s) const;
  std::string Surface(const std::string& s) const;
  void Learn(const std::map<std::pair<std::string, uint32_t>, std::set<std::string>>& forms);  //by what kind of word, and the word
};

struct Forms {
  using Word = std::vector<std::string>;  //letters
  Matching match;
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
    std::pair<uint32_t, uint32_t> hole[32] = {};
    if (!Fits(c, w, 0, 0, hole)) { return ""; }
    std::string out;
    for (const std::string& l : c.to) { if (Hole(l)) { auto [b, e] = hole[(int)l[0]]; out.append(w, b, e - b); } else { out += l; } }
    return out;
  }
  static bool Fits(const Change& c, const std::string& w, size_t p, uint32_t i, std::pair<uint32_t, uint32_t>* hole) {  //the rest of c, from letter p, the rest of w, from byte i
    if (p == c.from.size()) { return i == w.size(); }
    const std::string& l = c.from[p];
    if (!Hole(l)) { return i < w.size() && w.compare(i, l.size(), l) == 0 && Fits(c, w, p + 1, i + l.size(), hole); }
    auto letter = [&](uint32_t e) { return e == w.size() || ((unsigned char)w[e] & 0xC0) != 0x80; };
    if (c.late) { for (uint32_t e = w.size(); e > i; e--) { if (letter(e) && Fits(c, w, p + 1, e, hole)) { hole[(int)l[0]] = {i, e}; return true; } } return false; }
    for (uint32_t e = i + 1; e <= w.size(); e++) { if (letter(e) && Fits(c, w, p + 1, e, hole)) { hole[(int)l[0]] = {i, e}; return true; } }
    return false;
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
    for (const std::string& f : feats) { if (f[0] == '@') { c.push_back(Whole1(at, f)); continue; } auto it = at.find(f); c.push_back(it == at.end() ? "" : it->second); }
    return c;
  }
  //Who does it, whom it's done to, when: each one thing, whatever tells it (Parts.h)
  static std::string Whole1(const Feats& at, const std::string& f) {
    auto of = [&](const char* k) -> const std::string& { return Choice::Of(at, k); };
    auto any = [&](std::initializer_list<const char*> ks) { return std::ranges::any_of(ks, [&](const char* k) { return of(k) == "?"; }); };
    switch (f[1]) {
      case 'S':
        if (any({"person", "gen", "num", "who"})) { return "?"; }
        if (!of("person").empty()) { return of("person") + (of("num").empty() ? "" : "+"); }
        if (of("who") == "pair") { return "pair"; }
        return of("gen").empty() && of("num").empty() ? "" : "~" + of("gen") + (of("num").empty() ? "" : "+");
      case 'O': return of("onto").empty() ? of("obj") : of("onto");
      case 'I': return of("unto");
      case 'T': return any({"tense", "asp"}) ? "?" : of("tense") + (of("asp").empty() ? "" : " " + of("asp"));
      case 'N': return of("neg");
      case 'R': return of("inrel");
      case 'M': return of("mood");
      case 'V': return of("inside");
    }
    return "";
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
        /* Known to matter with some of j's values and not with others, it isn't thought to where it was hardly ever
           heard both ways: alive or not tells a Russian adjective's object forms apart and not what it's said to be, so not its
           subject's either (belaya kniga, though only belaya koshka was heard) */
        std::set<uint32_t> most, few;  //the words it's nothing to, and those it's something to
        for (auto& [v, ws] : same) { if (!tells.contains(v) && (int)ws.size() >= IDLE_SEEN) { most.insert(ws.begin(), ws.end()); } }
        for (auto& [v, ws] : tells) { few.insert(ws.begin(), ws.end()); }
        //By j indeed, and not one word's own way: half those it's something to are ones it's nothing to elsewhere (not nyumba, nyumbani: in it, whenever)
        if (few.size() >= 2 && most.size() > few.size() && 2 * std::ranges::count_if(few, [&](uint32_t w) { return most.contains(w); }) >= (long)few.size() && !idle.empty() && idle.back().feat == i && idle.back().when == j) {
          std::set<std::string> rest;
          for (auto& [w, cs] : by) { for (auto& [c, fs] : cs) { if (!tells.contains(c[j]) && (!same.contains(c[j]) || (int)same.at(c[j]).size() < IDLE_SEEN)) { rest.insert(c[j]); } } }
          for (const std::string& v : rest) { idle.push_back({i, j, v, 0}); }
        }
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
  static constexpr int PAIRED = 4;  //forms not told apart yet, to look for two features at once
  std::set<std::string> must;  //told to matter (Learn.h USES)
  bool alone = false;                //one word, all of whose ways are its own (to be)
  static constexpr int ALONE = 12;   //then of what's left untold, a feature is to tell one in so many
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
        if (n < best && (helped > 1 || (alone && now - n >= 3 && (now - n) * ALONE >= now) || n * 4 <= now || (now - n >= 3 && (now - n) * 4 >= now))) { best = n; pick = f; }
      }
      if (pick.empty() && now >= PAIRED) {  //büyüktü: past, and what's said of it; past alone (büyük kız uyudu) or said of it alone tells nothing
        std::string two;
        for (size_t i = 0; i < order.size(); i++) {
          for (size_t j = i + 1; j < order.size(); j++) {
            if (std::ranges::contains(feats, order[i]) || std::ranges::contains(feats, order[j])) { continue; }
            std::vector<std::string> fs = feats;
            fs.push_back(order[i]);
            fs.push_back(order[j]);
            std::map<uint32_t, int> then;
            int n = Mixed(fs, &then).first, helped = 0;
            for (auto& [w, k] : was) { helped += then[w] < k; }
            //One word's alone, but nearly all of it: ang or ng, the, by who does it and whether to a known thing
            if (n < best && ((helped > 1 && n * 2 <= now) || n * 4 <= now)) { best = n; pick = order[i]; two = order[j]; }
          }
        }
        if (!pick.empty()) { feats.push_back(two); }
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
  Parts parts;
  static constexpr size_t MANY = 120;  //cells heard of one kind of word: more than can be known one by one
  bool Parted() {  //is it a word made of parts?
    static const std::vector<std::string> by = {"@S", "@O", "@I", "@T", "@N", "@R", "@M", "@V"};
    parts = {};
    const std::vector<std::string> was = feats;
    feats = by;
    idle.clear();
    std::map<std::pair<uint32_t, Cell>, std::map<std::string, int>> g;
    std::set<Cell> cells;
    for (const Seen& s : seen) { Cell c = Whole(s.at); cells.insert(c); g[{s.word, c}][match.Deep(s.form)]++; }
    if (cells.size() >= MANY) {
      std::vector<Parts::Item> items;
      for (auto& [k, fs] : g) {
        Feats f;
        for (size_t i = 0; i < by.size(); i++) { f[by[i]] = k.second[i]; }
        for (auto& [s, n] : fs) { items.push_back({k.first, Parts::To(s), f, n}); }
      }
      parts.Learn(items);
    }
    if (!parts.on) { feats = was; }
    return parts.on;
  }
  /* Parts or tables of changes: whichever says better the forms of cells kept from it (one in KEPT of those heard), the
     tables if as well: Turkish and Russian verbs, too, are nearly all right by parts, but what's odd in them isn't lost */
  static constexpr size_t KEPT = 5;
  bool PartsBetter(const std::vector<std::string>& order) {
    if (!Parted()) { return false; }
    std::map<std::pair<uint32_t, Cell>, size_t> which;
    Forms a, b;
    a.match = b.match = match;
    a.must = b.must = must;
    std::vector<const Seen*> kept;
    for (const Seen& s : seen) {
      if (parts.odd.contains(s.word)) { continue; }
      const size_t k = which.insert({{s.word, Whole(s.at)}, which.size()}).first->second;
      if (k % KEPT == KEPT - 1) { kept.push_back(&s); } else { a.seen.push_back(s); }
    }
    b.seen = a.seen;
    b.Fit(order);
    int pa = 0, pb = 0;
    if (a.Parted()) { a.Fit0(); } else { return false; }
    for (const Seen* s : kept) { pa += a.Form(s->word, a.CellOf(s->at)) == s->form; pb += b.Form(s->word, b.CellOf(s->at)) == s->form; }
    return pa > pb;
  }
  void Fit(const std::vector<std::string>& order, bool last = false) {
    if (!last || !PartsBetter(order)) {
      parts.on = false;
      Pick(order);
      Idles();
    }
    Fit0();
  }
  void Fit0() {  //what it goes by known
    Weigh();
    had.clear();
    rules.clear();
    guessed.clear();
    maybe.clear();
    stills.clear();
    against.clear();
    spread.clear();
    places.clear();
    spreads.clear();
    values.assign(feats.size(), {});
    for (const Seen& s : seen) {
      Cell c = CellOf(s.at);
      had[s.word][c][match.Deep(s.form)]++;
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
  using Ruled = std::shared_ptr<const std::vector<Rule>>;                 //the first is the most words', then those for some words only
  std::map<std::pair<Cell, Cell>, Ruled> rules;
  /* The same words' same forms make the same rules whichever cells they're of, and most cells share them: worked out and
     kept once (300 cells are 90,000 pairs), forgotten all together when they're many */
  inline static std::map<Pairs, Ruled> ruled;
  static constexpr size_t RULED = 20000;
  static std::string Last(const std::string& w, size_t n) { Word x = Letters(w); return x.size() < n ? "" : Join({x.end() - n, x.end()}); }
  static std::string First(const std::string& w) { Word x = Letters(w); return x.empty() ? "" : x[0]; }
  inline static const std::string VOWEL = "\x1e", OTHER = "\x1f";  //for words ending in any vowel, or in none (kedi-yle, köpek-le)
  static bool EndsVowel(const std::string& w) { const std::string l = Last(w, 1); const int g = Matching::GroupOf(l); return g ? g < Matching::NEAR : Matching::Vowel(l); }
  static bool For(const Rule& r, const std::string& w) { if (r.end == VOWEL || r.end == OTHER) { return EndsVowel(w) == (r.end == VOWEL); } return w.size() > r.end.size() && w.ends_with(r.end) && w.starts_with(r.begin); }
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
        tried.push_back({c, EndsVowel(p.first) ? VOWEL : OTHER, ""});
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
    if (it != rules.end()) { return *it->second; }
    Pairs ps = Both(a, b);
    if (ruled.size() > RULED) { ruled.clear(); }
    auto r = ruled.find(ps);
    if (r == ruled.end()) { Ruled made = std::make_shared<const std::vector<Rule>>(RulesOf(ps)); r = ruled.insert({std::move(ps), made}).first; }
    return *(rules[{a, b}] = r->second);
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
  /* What most words do that this one doesn't, known by its own forms: mutil is mutila with the, but neska is neska, so no
     -a is put on it elsewhere. A change that, from the same form, makes one of its cells other than was heard */
  std::map<uint32_t, std::set<std::pair<Change, std::string>>> against;
  const std::set<std::pair<Change, std::string>>& Against(uint32_t w) {
    auto [it, fresh] = against.insert({w, {}});
    if (!fresh) { return it->second; }
    const auto& cells = had.at(w);
    if (cells.size() > AGAINST) { return it->second; }
    std::map<std::pair<Change, std::string>, std::pair<int, int>> n;  //right, wrong
    for (auto& [a, fa] : cells) {
      const std::string f = Most(fa);
      for (auto& [b, fb] : cells) {
        if (a == b) { continue; }
        for (const Rule& r : RulesFor(a, b)) {
          if (r.hits < 2 || !For(r, f)) { continue; }
          if (std::string s = Put(r.c, f); !s.empty()) { auto& k = n[{r.c, f}]; (s == Most(fb) ? k.first : k.second)++; break; }
        }
      }
    }
    for (auto& [k, x] : n) { if (x.second > x.first) { it->second.insert(k); } }
    return it->second;
  }
  static constexpr size_t AGAINST = 60;  //cells
  std::string Changed(const std::string& f, const Cell& a, const Cell& b, float* sure = nullptr, const std::set<std::pair<Change, std::string>>* no = nullptr) {
    const std::string told = Ended(f, a, b);
    const float still = Still(a, b);
    for (const Rule& r : RulesFor(a, b)) {
      if (r.hits <= 1 && told.empty() && still > 0.5f) { if (sure) { *sure = still; } return f; }  //one word changed so, where most don't
      if (!r.hits || !For(r, f) || (!told.empty() && !r.ok)) { continue; }
      if (no && no->contains({r.c, f})) { continue; }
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
  bool Maybe(uint32_t w, const Cell& c, const std::string& f) { if (Form0(w, c) == f) { return true; } auto it = maybe.find({w, c}); return it != maybe.end() && it->second.contains(f); }
  static constexpr float STEPPED = 0.25f, SAME_FORM = 2;  //what a change by steps counts beside one straight there; how fast one form's further cells count less
  static constexpr float HEARD = 1.5f;  //after a tense's own word, a form of its own heard elsewhere, over one never heard: va aller, not va ir (ira less what a future ends in)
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
  std::string Stepped(std::string f, Cell a, const Cell& c, float& sure, const std::set<std::pair<Change, std::string>>* no = nullptr) {
    const std::vector<size_t> by = Steps();
    sure = 1;
    for (bool any = true; any && Differ(a, c);) {
      any = false;
      for (size_t i : by) {
        if (!Unlike(a[i], c[i])) { continue; }
        Cell b = Step(a, i, c);
        float one = 0;
        if (std::string s = Changed(f, a, b, &one, no); !s.empty()) { f = s; a = b; sure *= one; any = true; }
      }
    }
    return !Differ(a, c) ? f : "";
  }
  /* Word w's form in cell c: heard, else worked out from its others, each having its say, the nearer and the surer its
     rule the more: straight, by what most words do; else a
     feature at a time (a plural's object from its plural and what an object does), what nothing is known of left be */
  std::string Form(uint32_t w, const Cell& c) { return match.Surface(Form0(w, c)); }
  std::string Form0(uint32_t w, const Cell& c) {  //as kept (LETTERS THAT MATCH)
    auto it = had.find(w);
    if (it == had.end()) { return ""; }
    if (auto x = it->second.find(c); x != it->second.end()) { return Most(x->second); }
    if (auto g = guessed.find({w, c}); g != guessed.end()) { return g->second; }
    if (parts.on && !parts.odd.contains(w)) { Feats f; for (size_t i = 0; i < feats.size(); i++) { f[feats[i]] = c[i]; } return guessed[{w, c}] = Parts::From(parts.Form(w, f)); }
    const auto* no = &Against(w);
    std::string best;
    std::map<std::string, float> say;
    std::map<std::string, std::map<std::string, std::vector<float>>> by;  //what it might be: by which of its forms, each time
    for (auto& [a, forms] : it->second) {
      float sure = 0;
      std::string s = Changed(Most(forms), a, c, &sure, no);
      float worth = 1;
      if (s.empty() && Differ(a, c) > 1) { s = Stepped(Most(forms), a, c, sure, no); worth = STEPPED; }
      //if (!s.empty()) { say[s] += sure / Apart(a, c); }
      if (!s.empty()) { by[s][Most(forms)].push_back(worth * std::pow(sure, 4.0f) / Apart(a, c)); }  //one sure rule over many doubtful ones: vouloir, not voulr
    }
    for (auto& [s, fs] : by) {  //a form heard in many cells is still one: venir isn't ten reasons for venira, each counting less than the last
      for (auto& [f, vs] : fs) { std::ranges::sort(vs, std::greater<>()); for (size_t i = 0; i < vs.size(); i++) { say[s] += vs[i] / std::pow((float)(i + 1), SAME_FORM); } }
    }
    const auto helped = std::ranges::find(feats, "aux");
    if (helped != feats.end() && c[helped - feats.begin()] == "aux") {
      for (auto& [s, k] : say) { if (std::ranges::any_of(it->second, [&](const auto& x) { return x.second.contains(s); })) { k *= HEARD; } }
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
    if (parts.on && !parts.odd.contains(w)) { return parts.right; }
    std::string f = Form0(w, c);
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
  bool Could(uint32_t w, const std::string& f0, const Feats& at) {
    const std::string f = match.Deep(f0);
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
    if (parts.on && !parts.odd.contains(w) && std::ranges::contains(c, "?")) {  //made of parts: by the form, which cells it's of
      const auto& of = Spread(w);
      auto x = of.find(f);
      return x != of.end() && std::ranges::any_of(x->second, [&](uint32_t k) { for (size_t i = 0; i < c.size(); i++) { if (c[i] != "?" && c[i] != spread[k][i]) { return false; } } return true; });
    }
    if (std::ranges::contains(c, "?")) {  //of the places words like it are heard in, if c is one of those: not one nothing's said in (surusirnik: never the boy, whatever is done)
      if (places.empty()) { for (auto& [v, cs] : had) { for (auto& [a, forms] : cs) { places.insert(a); } } }
      bool any = false;
      for (const Cell& a : places) {
        bool fits = true;
        for (size_t i = 0; i < c.size() && fits; i++) { fits = c[i] == "?" || !Unlike(c[i], a[i]); }
        if (!fits) { continue; }
        any = true;
        if (Maybe(w, a, f)) { return true; }
      }
      if (any) { return false; }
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
  //Every cell a word made of parts may be in, and each word's forms: which of those they're of
  std::vector<Cell> spread;
  std::set<std::pair<std::string, std::string>> met;  //who and whom heard together, where one part says both
  std::set<Cell> places;  //every cell some word is heard in
  std::map<uint32_t, std::unordered_map<std::string, std::vector<uint32_t>>> spreads;
  static constexpr size_t SPREAD = 20000;  //PROBLEM: a language with more cells has forms not known when met
  const std::unordered_map<std::string, std::vector<uint32_t>>& Spread(uint32_t w) {
    if (spread.empty()) {
      std::set<Cell> all;
      //Who and whom go with anything; when, a not, asking, wanting and being about someone only as heard together
      std::set<std::tuple<size_t, std::string, size_t, std::string>> pairs;
      const bool fused = parts.on && parts.who.contains('A');  //who with whom one part: known only of those heard together
      for (auto& [v, cs] : had) { for (auto& [a, forms] : cs) { all.insert(a); if (fused) { pairs.insert({1, a[1], 0, a[0]}); } for (size_t i = 2; i < a.size(); i++) { for (size_t j = 2; j < i; j++) { pairs.insert({i, a[i], j, a[j]}); } } } }
      Cell c(feats.size());
      std::function<void(size_t)> go = [&](size_t i) {
        if (all.size() > SPREAD) { return; }
        if (i == feats.size()) { all.insert(c); return; }
        for (const std::string& v : values[i]) {
          c[i] = v;
          bool with = i != 1 || !fused || pairs.contains({1, v, 0, c[0]});
          for (size_t j = 2; j < i && with; j++) { with = pairs.contains({i, v, j, c[j]}); }
          if (with) { go(i + 1); }
        }
      };
      go(0);
      met.clear();
      if (fused) { for (auto& [i, v, j, o] : pairs) { if (i == 1) { met.insert({o, v}); } } }
      spread.assign(all.begin(), all.end());
    }
    auto [it, fresh] = spreads.insert({w, {}});
    if (fresh) {
      Feats f;
      for (size_t k = 0; k < spread.size(); k++) {
        for (size_t i = 0; i < feats.size(); i++) { f[feats[i]] = spread[k][i]; }
        it->second[Parts::From(parts.Form(w, f))].push_back(k);
      }
    }
    return it->second;
  }
  //Every form each word could have: form => words
  std::map<std::string, std::set<uint32_t>> All() {
    std::map<std::string, std::set<uint32_t>> out;
    if (parts.on) {  //each quickly said
      for (auto& [w, cs] : had) {
        for (auto& [a, forms] : cs) { for (auto& [f, n] : forms) { out[match.Surface(f)].insert(w); } }
        if (!parts.odd.contains(w)) { for (auto& [f, ks] : Spread(w)) { out[match.Surface(f)].insert(w); } }
      }
      out.erase("");
      return out;
    }
    std::set<Cell> cells;
    size_t most = 400;
    Cell c(feats.size());
    std::function<void(size_t)> go = [&](size_t i) {
      if (cells.size() > most) { return; }  //PROBLEM: a language with more cells has forms not known when met
      if (i == feats.size()) { cells.insert(Idled(c)); return; }
      for (const std::string& v : values[i]) { c[i] = v; go(i + 1); }
    };
    for (auto& [w, cs] : had) { for (auto& [a, forms] : cs) { cells.insert(a); } }  //those heard, of any word, first: what others are said in
    const std::set<Cell> heard = cells;
    go(0);
    for (auto& [w, cs] : had) {
      for (auto& [a, forms] : cs) { for (auto& [f, n] : forms) { out[match.Surface(f)].insert(w); } }
      if (!feats.empty()) { for (const Cell& x : parts.on && parts.odd.contains(w) ? heard : cells) { out[Form(w, x)].insert(w); if (auto m = maybe.find({w, x}); m != maybe.end()) { for (const std::string& f : m->second) { out[match.Surface(f)].insert(w); } } } }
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
    if (parts.on) { parts.Lines(out); return out; }
    std::set<std::string> said;
    std::set<Cell> cells;
    for (auto& [w, cs] : had) { for (auto& [c, f] : cs) { cells.insert(c); } }
    for (const Cell& a : cells) {
      for (const Cell& b : cells) {
        if (Differ(a, b) != 1 || !(a < b)) { continue; }
        for (const Rule& r : RulesFor(a, b)) {
          std::string s = "  ";
          for (size_t i = 0; i < a.size(); i++) { if (Unlike(a[i], b[i])) { s += feats[i] + " " + (a[i].empty() ? "none" : a[i]) + " to " + (b[i].empty() ? "none" : b[i]) + ": " + r.c.Str(); } }
          if (!r.end.empty()) { s += " after " + (r.end == VOWEL ? "a vowel" : r.end == OTHER ? "no vowel" : r.end); }
          if (!r.begin.empty()) { s += " before " + r.begin; }
          for (int g = 1; g <= Matching::NEAR && match.On(); g++) {  //l{a e}r
            std::string of;
            for (auto& [l, k] : match.group) { if (k == g) { of += (of.empty() ? "" : " ") + l; } }
            for (size_t p; (p = s.find(Matching::Mark(g))) != std::string::npos;) { s.replace(p, 3, "{" + of + "}"); }
          }
          if (said.insert(s).second) { out.push_back(s + "   (" + std::to_string(r.hits) + " of " + std::to_string(r.n) + (r.ok ? "" : ", not a rule yet") + ")"); }
        }
      }
    }
    return out;
  }
};

inline std::string Matching::Deep(const std::string& s) const {
  if (!On()) { return s; }
  return Each(Forms::Letters(s), [&](std::string& out, const std::string& c, const std::string& vowel, const std::string& last) {
    auto g = group.find(c);
    out += g != group.end() && Next(g->second, vowel, last) == c ? Mark(g->second) : c;
    return c;
  });
}
inline std::string Matching::Surface(const std::string& s) const {
  if (!On()) { return s; }
  return Each(Forms::Letters(s), [&](std::string& out, const std::string& c, const std::string& vowel, const std::string& last) {
    const int g = GroupOf(c);
    std::string is = g ? Next(g, vowel, last) : c;
    if (g && is.empty()) { for (auto& [l, k] : group) { if (k == g) { is = l; break; } } }  //none heard after that
    out += is;
    return is;
  });
}
inline void Matching::Learn(const std::map<std::pair<std::string, uint32_t>, std::set<std::string>>& forms) {
  group.clear();
  as.clear();
  struct Ending { Word stem, end; std::string kind; };
  std::vector<Ending> es;
  for (auto& [w, fs] : forms) {
    for (const std::string& a : fs) {
      for (const std::string& b : fs) {
        if (a.size() >= b.size() || !b.starts_with(a)) { continue; }
        Word x = Forms::Letters(a), y = Forms::Letters(b);
        if (x.size() < 2 || std::ranges::none_of(x, Vowel)) { continue; }
        es.push_back({x, {y.begin() + x.size(), y.end()}, w.first});
      }
    }
  }
  using Tell = std::map<std::string, std::map<std::string, int>>;  //the one before: which letter, times
  auto pure = [](const Tell& t) { int all = 0, most = 0; for (auto& [p, vs] : t) { int m = 0; for (auto& [v, n] : vs) { all += n; m = std::max(m, n); } most += m; } return std::pair{all, most}; };
  auto kinds = [](const Tell& t) { std::map<std::string, int> out; for (auto& [p, vs] : t) { for (auto& [v, n] : vs) { out[v] += n; } } return out; };
  //Vowels: endings alike but for their vowels, a place at a time
  std::map<std::string, Tell> places;
  for (const Ending& e : es) {
    std::string bones, before;
    for (const std::string& l : e.stem) { if (Vowel(l)) { before = l; } }
    for (const std::string& l : e.end) { bones += Vowel(l) ? "_" : l; }
    int k = 0;
    for (const std::string& l : e.end) { if (Vowel(l)) { places[bones + std::to_string(k++)][before][l]++; before = l; } }
  }
  std::vector<std::pair<int, Tell>> good;
  for (auto& [b, t] : places) { auto [all, most] = pure(t); if (all >= FEW && most >= all * PURE && kinds(t).size() > 1) { good.push_back({all, t}); } }
  std::ranges::stable_sort(good, [](const auto& a, const auto& b) { return a.first > b.first; });
  std::vector<Tell> gs;
  for (auto& [n, t] : good) {
    auto ks = kinds(t);
    std::vector<size_t> meets;
    for (size_t g = 0; g < gs.size(); g++) { auto gk = kinds(gs[g]); if (std::ranges::any_of(ks, [&](const auto& k) { return gk.contains(k.first); })) { meets.push_back(g); } }
    Tell sum = t;
    for (size_t g : meets) { for (auto& [p, vs] : gs[g]) { for (auto& [v, c] : vs) { sum[p][v] += c; } } }
    if (auto [all, most] = pure(sum); most < all * PURE) { continue; }
    for (size_t i = meets.size(); i-- > 0;) { gs.erase(gs.begin() + meets[i]); }
    gs.push_back(sum);
  }
  int id = 0;
  auto keep = [&](const Tell& t) { id++; for (auto& [l, n] : kinds(t)) { group[l] = id; } for (auto& [p, vs] : t) { as[{id, p}] = std::ranges::max_element(vs, {}, [](const auto& v) { return v.second; })->first; } };
  for (const Tell& t : gs) {
    if (pure(t).first < ENOUGH || t.size() < 3) { continue; }
    const auto ks = kinds(t);
    Tell all;  //its letters wherever they are in an ending: foretold there too, else it's chance (French: aima, aimé)
    for (auto& [b, u] : places) { for (auto& [p, vs] : u) { for (auto& [v, n] : vs) { if (ks.contains(v)) { all[p][v] += n; } } } }
    int n = 0, right = 0;
    for (auto& [p, vs] : all) { auto said = t.find(p); for (auto& [v, c] : vs) { n += c; if (said != t.end()) { right += v == std::ranges::max_element(said->second, {}, [](const auto& x) { return x.second; })->first ? c : 0; } else { n -= c; } } }
    if (right >= n * PURE) { keep(t); }
  }
  if (group.empty()) { return; }
  std::map<std::pair<int, std::string>, std::map<std::string, int>> any;  //after a vowel no such place told of, by any there is: kapı-yı
  for (auto& [b, t] : places) { for (auto& [p, vs] : t) { for (auto& [v, n] : vs) { if (auto g = group.find(v); g != group.end()) { any[{g->second, p}][v] += n; } } } }
  for (auto& [k, vs] : any) { if (!as.contains(k)) { as[k] = std::ranges::max_element(vs, {}, [](const auto& v) { return v.second; })->first; } }
  //Others: an ending's first letter, one of two by the letter before (gör-dü, aç-tı), where one or the other always is
  std::map<std::string, Tell> firsts;  //what's after it: the letter before: it
  for (const Ending& e : es) {
    if (e.end.size() < 2 || Vowel(e.end[0])) { continue; }
    Word rest(e.end.begin() + 1, e.end.end());
    std::string d = e.kind + " ";  //of one kind of word: ev-ler and gel-me are no one ending
    for (const std::string& l : rest) { d += group.contains(l) ? Mark(group.at(l)) : l; }
    firsts[d][e.stem.back()][e.end[0]]++;
  }
  std::map<std::pair<std::string, std::string>, Tell> pairs;
  std::map<std::string, int> total;
  for (auto& [d, t] : firsts) {
    auto ks = kinds(t);
    for (auto& [x, n] : ks) { total[x] += n; for (auto& [y, m] : ks) { if (x < y) { for (auto& [p, vs] : t) { for (auto& [v, c] : vs) { if (v == x || v == y) { pairs[{x, y}][p][v] += c; } } } } } }
  }
  int most = 0;
  const Tell* top = nullptr;
  for (auto& [xy, t] : pairs) {
    auto [all, right] = pure(t);
    std::map<std::string, std::set<std::string>> after;
    for (auto& [p, vs] : t) { for (auto& [v, n] : vs) { after[v].insert(p); } }
    if (all < ENOUGH || right < all * PURE || after.size() < 2 || std::ranges::any_of(after, [](const auto& a) { return a.second.size() < 3; })) { continue; }
    const int wide = t.size() * 1000 + all;  //told after the most letters
    if (wide > most) { most = wide; top = &t; }
  }
  if (top) { id = NEAR - 1; keep(*top); }
}
