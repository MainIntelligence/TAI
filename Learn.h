#pragma once
#include <climits>
#include <cmath>
#include <functional>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <vector>
#include "Speak.h"

/******************** LEARNING A LANGUAGE ***********************/
/* A language learned by being shown it (todo.txt GRAMMAR LEARNING DESIGN, stage 1): "X means Y", with Y in English, read
   to its meaning. Nothing of the language is given: no grammar files, no word list, no order. What's learned is words,
   and constructions (Construct.h's form and meaning, here any row of parts), and the language is read and said by those
   alone (READING, SAYING): no English order, and none of Parser.h's or Speak.h's rules, gets in.
     WORDS         which word means which part of a meaning, by which are there together and which aren't (Link)
     CONSTRUCTIONS each lesson is cut into the smallest pieces whose words stand together (Rows): what's said by one word
                   of an open class (dog, eat, big, in) is a slot of that class, a tense or a not its own word:
                     event: [b: thing] [c: thing] [a: verb] = a(b, c)       the dog the cat eats
                     statement: [a: event] ta = PAST(a)                     and ta: it's past
                     statement: [a: event] = PRESENT(a)                     and nothing: it's now
     EXCEPTIONS    a class whose words come in two orders: the words only heard in the rarer one keep it as their own
   Every lesson is kept and all is worked out again from them (Fit), so what one lesson got wrong the next puts right.
   Where lessons leave a word open, the reading of them needing the fewest constructions is taken, and the word is Unsure.
   GIVEN, not learned: meanings, and the wide kinds things are of (KindOf)
   PROBLEM: a form is a whole word: an ending or a change inside it is another word (stage 2)
   PROBLEM: what a tense or not breaks apart (the dog did not eat) is learned per number of things said of the verb */
struct Learned {
  struct Lesson { std::string form, means; std::vector<std::string> toks; uint32_t term = 0; };
  struct Part { std::string word, slot, kind; };  //a word as it is, or a slot and what fills it
  struct Row {
    std::string result;
    std::vector<Part> parts;  //in the order said
    uint32_t meaning = 0;     //slots as Constructions::SlotSym
    int n = 0;                //lessons' pieces it explains
    float cost = 0;           //how rare it is among those with its result (READING takes the least)
    bool asks = false;        //only seen with a question word in it (a question no word marks: the dog eats what)
    bool plain = false;       //...and this other way of saying the same never with one (Mandarin's ma): dear with one, ASK_W
    std::map<std::string, std::set<uint32_t>> only, never;  //slot: the words that take this order, or don't (EXCEPTIONS)
  };
  std::vector<Lesson> lessons;
  std::map<std::string, std::map<uint32_t, int>> words;  //word: what it means, times
  std::map<uint32_t, std::map<std::string, int>> saidAs;
  std::vector<Row> rows;
  std::set<std::string> unsure;                          //words the lessons don't settle
  std::map<std::string, int> goals;                      //what whole lessons are: statement, question, thing ...
  bool fitted = false;

  /******************** MEANINGS ***********************/
  static std::vector<std::string> Tokens(const std::string& text) {
    std::vector<std::string> out;
    for (std::string w : SplitTrim(text, ' ')) {
      while (!w.empty() && std::string(".?!,").contains(w.back())) { w.pop_back(); }  //PROBLEM: marks that are part of its writing (¿) stay on
      if (!w.empty()) { out.push_back(w); }
    }
    return out;
  }
  static bool Leaf(uint32_t t) { return terms.Get(t).k == TK::Sym; }
  static bool IsGap(uint32_t t) { Term x = terms.Get(t); return x.k == TK::Sym && x.v == SYM_GAP; }
  static std::string Tag(uint32_t t) {  //PAST, QUESTION ..., "" if t isn't one
    Term x = terms.Get(t);
    std::string n = x.k == TK::Sym && !x.s ? syms.Name(x.v) : "";
    return !n.empty() && std::ranges::all_of(n, [](unsigned char c) { return std::isupper(c); }) ? n : "";
  }
  static bool Name(uint32_t t) { Term x = terms.Get(t); return x.k == TK::Sym && !x.s && x.v != SYM_GAP && Tag(t).empty(); }  //John*, 3
  static std::string Plain(uint32_t t) { std::string n = syms.Name(terms.Get(t).v); while (n.ends_with("*")) { n.pop_back(); } return n; }
  static bool Asks(uint32_t t) {  //is there a question word in t?
    Term x = terms.Get(t);
    if (x.k == TK::Sym) { return x.s && Speaker::IsClass(t, "wh"); }
    return std::ranges::any_of(x.args, [](uint32_t a) { return Asks(a); });
  }
  //The class of words t is one of, as a slot's kind; "" for what's always its own word (a tense, not)
  static std::string ClassOf(uint32_t t) {
    if (IsGap(t) || !Tag(t).empty()) { return ""; }
    if (Name(t)) { return "thing"; }
    uint32_t n = Speaker::NodeOf(t);
    if (!n || n == CORE(not_)) { return ""; }
    if (Speaker::IsClass(t, "modal")) { return "modal"; }
    std::string b = Speaker::Branch(t);
    static const std::map<std::string, std::string> kinds = {{"noun", "kind"}, {"pronoun", "thing"}, {"adjective", "quality"}, {"action", "verb"}};
    auto it = kinds.find(b);
    return it == kinds.end() ? b : it->second;
  }
  /* What t is: thing, kind (a noun with nothing said of which), quality, event (what happens, no when), statement (an
     event with its time, or that it can be), question, command, phrase (to the dog) */
  static std::string KindOf(uint32_t t) {
    Term x = terms.Get(t);
    if (x.k != TK::App) { return ClassOf(t); }
    uint32_t h = x.args[0], a = x.args.size() > 1 ? x.args[1] : 0;
    std::string g = Tag(h), c = Leaf(h) ? ClassOf(h) : KindOf(h);
    if (g == "QUESTION") { return "question"; }
    if (g == "COMMAND") { return "command"; }
    if (g == "PRESENT" || g == "PAST" || g == "FUTURE") { return "statement"; }
    if (g == "PLURAL" || g == "GERUND") { return "kind"; }
    if (g == "POSSESSIVE") { return "thing"; }
    if (c == "modal") { return "statement"; }
    if (c == "verb") { return "event"; }
    if (c == "determiner") { return "thing"; }
    if (c == "quality") { std::string k = KindOf(a); return k == "kind" ? "kind" : "quality"; }
    if (c == "preposition" && x.args.size() == 2) { return "phrase"; }
    return a ? KindOf(a) : "event";
  }
  //What the i-th argument of head h is asked to be: a verb's and a preposition's are things, a bare noun among them (dogs)
  static std::string Wanted(uint32_t h, uint32_t arg) {
    std::string k = KindOf(arg), c = Leaf(h) ? ClassOf(h) : "";
    return k == "kind" && (c == "verb" || c == "preposition" || c == "conjunction") ? "thing" : k;
  }
  static bool Fits(const std::string& k, const std::string& want) { return k == want || (want == "thing" && k == "kind"); }

  /******************** WORDS ***********************/
  /* Word w means m if m is there (nearly) whenever w is, and mostly w when m is: 2 x together / (times w + times m), by
     the share of w's times it's together, the best pair first, each taking its share of the lessons with it, so what's left is judged without them (a second word for the
     same thing, or a word with two meanings). A tie is tried each way; the best is the way with the least to learn */
  using Bag = std::map<uint32_t, int>;
  using Links = std::map<uint32_t, std::set<std::string>>;  //meaning: its words
  static constexpr float LINK_MIN = 0.5f, WRONG = 0.25f, SURE = 0.9f;  //WRONG: how much of what's heard of a word may be mistaken
  static constexpr int WAYS = 200, OFF = 3;  //ways tried at most, and how many of their choices aren't the likeliest
  static void Atoms(uint32_t t, Bag& out) {
    Term x = terms.Get(t);
    if (x.k == TK::Sym) { if (!IsGap(t)) { out[t]++; } return; }
    for (uint32_t a : x.args) { Atoms(a, out); }
  }
  struct Left { std::map<std::string, int> w; Bag m; };  //of a lesson, not linked yet
  struct Way { Links links; std::vector<Row> rows; float cost = 1e9; std::map<std::string, std::map<uint32_t, int>> words; };
  std::vector<Way> best;  //the ways that cost the least
  int tried = 0;

  void Link(std::vector<Left> left, Links links, int off) {  //off: choices to make against the likeliest, exactly
    if (tried >= WAYS) { return; }
    std::map<std::string, int> nw;
    std::map<uint32_t, int> nm;
    std::map<std::pair<std::string, uint32_t>, int> both;
    for (const Left& l : left) {
      for (auto& [w, a] : l.w) { nw[w] += a; }
      for (auto& [m, b] : l.m) { nm[m] += b; }
      for (auto& [w, a] : l.w) { for (auto& [m, b] : l.m) { both[{w, m}] += std::min(a, b); } }
    }
    float top = 0;
    auto score = [&](const std::string& w, uint32_t m, int c) {
      bool most = c >= nw[w] * (1 - WRONG), one = c == nm[m] && c > 1;  //one: of the meanings w has, every time m is meant
      return most || one ? 2.0f * c / (nw[w] + nm[m]) * c / nw[w] : 0;
    };
    for (auto& [p, c] : both) { top = std::max(top, score(p.first, p.second, c)); }
    if (top < LINK_MIN) {  //nothing more to say
      if (off) { return; }  //tried with fewer
      tried++;
      Way way{links};
      Rows(way);
      if (best.empty() || way.cost < best[0].cost - 1e-3) { best = {way}; }
      else if (way.cost < best[0].cost + 1e-3) { best.push_back(way); }
      return;
    }
    std::vector<std::pair<std::string, uint32_t>> ties;
    for (auto& [p, c] : both) {
      if (score(p.first, p.second, c) < top - 1e-6) { continue; }
      if (ties.empty() || p.first == ties[0].first || p.second == ties[0].second) { ties.push_back(p); }  //rivals of the first; others wait their turn
    }
    for (size_t i = 0; i < ties.size() && (!i || off); i++) {
      auto [w, m] = ties[i];
      std::vector<Left> l = left;
      for (Left& x : l) {
        auto a = x.w.find(w);
        auto b = x.m.find(m);
        if (a == x.w.end() || b == x.m.end()) { continue; }
        int c = std::min(a->second, b->second);
        if (!(a->second -= c)) { x.w.erase(a); }
        if (!(b->second -= c)) { x.m.erase(b); }
      }
      Links k = links;
      k[m].insert(w);
      Link(l, k, off - (i > 0));
    }
    auto [w, m] = ties[0];
    if (off && top < SURE) {  //not each time one is, the other: or it means nothing by itself (zop's o, mostly there with the)
      for (Left& x : left) { x.w.erase(w); }
      Link(left, links, off - 1);
    }
  }

  /******************** CONSTRUCTIONS ***********************/
  struct Node { uint32_t t = 0; std::vector<int> kids; int tok = -1; unsigned long long span = 0; };
  struct Tree { std::vector<Node> n; std::vector<int> leaves; };
  static int Grow(uint32_t t, Tree& tr) {
    int me = tr.n.size();
    tr.n.push_back({t});
    Term x = terms.Get(t);
    if (x.k != TK::App) { tr.leaves.push_back(me); return me; }
    for (uint32_t a : x.args) { int k = Grow(a, tr); tr.n[me].kids.push_back(k); }
    return me;
  }
  static unsigned long long Span(Tree& tr, int i) {
    Node& n = tr.n[i];
    unsigned long long s = n.tok >= 0 ? 1ull << n.tok : 0;
    for (int k : std::vector<int>(n.kids)) { s |= Span(tr, k); }
    return tr.n[i].span = s;
  }
  static int Lo(unsigned long long s) { return std::countr_zero(s); }
  static int Hi(unsigned long long s) { return 64 - std::countl_zero(s); }
  static unsigned long long Range(unsigned long long s) { return s ? (Hi(s) == 64 ? ~0ull : (1ull << Hi(s)) - 1) & ~((1ull << Lo(s)) - 1) : 0; }
  //Do node i's words stand together, with none of another part's among them?
  static bool Together(const Tree& tr, int i) { unsigned long long s = tr.n[i].span; return s && !(Range(s) & tr.n[0].span & ~s); }
  static int Broken(const Tree& tr) {
    int b = 0;
    for (size_t i = 0; i < tr.n.size(); i++) { if (!tr.n[i].kids.empty() && tr.n[i].span && !Together(tr, i)) { b++; } }
    return b;
  }
  //Which token says which leaf: as many as can be, their parts broken up the least
  static void Align(const Lesson& l, const Links& links, Tree& tr) {
    std::vector<int> cur(tr.leaves.size(), -1), got;
    int bestn = -1, bestb = 0, steps = 0;
    unsigned long long used = 0;
    std::function<void(size_t, int)> go = [&](size_t i, int n) {
      if (++steps > 20000 || n + (int)(tr.leaves.size() - i) < bestn) { return; }
      if (i == tr.leaves.size()) {
        for (size_t k = 0; k < cur.size(); k++) { tr.n[tr.leaves[k]].tok = cur[k]; }
        Span(tr, 0);
        int b = Broken(tr);
        if (n > bestn || (n == bestn && b < bestb)) { bestn = n; bestb = b; got = cur; }
        return;
      }
      uint32_t t = tr.n[tr.leaves[i]].t;
      auto it = links.find(t);
      for (size_t k = 0; k < l.toks.size(); k++) {
        if (used >> k & 1) { continue; }
        if (!(it != links.end() && it->second.contains(Lower(l.toks[k]))) && !(Name(t) && Lower(Plain(t)) == Lower(l.toks[k]))) { continue; }
        used |= 1ull << k;
        cur[i] = k;
        go(i + 1, n + 1);
        used &= ~(1ull << k);
        cur[i] = -1;
      }
      go(i + 1, n);
    };
    go(0, 0);
    for (size_t k = 0; k < got.size(); k++) { tr.n[tr.leaves[k]].tok = got[k]; }
    Span(tr, 0);
  }
  struct Piece { Row row; std::map<std::string, uint32_t> fill; };  //fill: the word in each slot of a class
  //The smallest piece whose top is node i, and those under it
  static void Cut(const Lesson& l, const Tree& tr, int i, std::vector<Piece>& out) {
    const Node& n = tr.n[i];
    if (n.kids.empty()) { return; }
    Piece p;
    p.row.result = KindOf(n.t);
    p.row.asks = Asks(n.t);
    unsigned long long mine = i ? Range(n.span) : (l.toks.size() >= 64 ? ~0ull : (1ull << l.toks.size()) - 1);
    std::vector<std::pair<int, Part>> parts;
    std::vector<int> under;
    int slots = 0;
    std::function<uint32_t(int, const std::string&)> put = [&](int k, const std::string& want) -> uint32_t {
      const Node& c = tr.n[k];
      if (!c.span) { return c.t; }  //not said
      bool leaf = c.kids.empty();
      if (leaf && ClassOf(c.t).empty()) { parts.push_back({c.tok, {Lower(l.toks[c.tok]), "", ""}}); return c.t; }
      if (k != i && (leaf || Together(tr, k))) {
        std::string s(1, 'a' + slots++ % 26);
        parts.push_back({Lo(c.span), {"", s, want}});
        if (want == "thing" && KindOf(c.t) == "kind") {  //a bare noun as a thing (dogs sleep): seen, so not rare
          Piece b;
          b.row.result = "thing";
          b.row.parts = {{"", "a", "kind"}};
          b.row.meaning = Constructions::SlotSym("a");
          out.push_back(b);
        }
        mine &= ~Range(c.span);
        if (leaf) { p.fill[s] = c.t; } else { under.push_back(k); }
        return Constructions::SlotSym(s);
      }
      std::vector<uint32_t> a;
      uint32_t h = tr.n[c.kids[0]].t;
      uint32_t head = put(c.kids[0], Leaf(h) ? ClassOf(h) : KindOf(h));
      for (size_t j = 1; j < c.kids.size(); j++) { a.push_back(put(c.kids[j], Wanted(h, tr.n[c.kids[j]].t))); }
      return MkApp(head, a);
    };
    p.row.meaning = put(i, "");
    for (auto& [at, q] : parts) { if (!q.word.empty()) { mine &= ~(1ull << at); } }
    for (size_t k = 0; k < l.toks.size(); k++) { if (mine >> k & 1) { parts.push_back({(int)k, {Lower(l.toks[k]), "", ""}}); } }  //a word meaning nothing by itself: part of saying this
    std::ranges::stable_sort(parts, {}, [](const auto& x) { return x.first; });
    for (auto& [at, q] : parts) { p.row.parts.push_back(q); }
    out.push_back(p);
    for (int k : under) { Cut(l, tr, k, out); }
  }
  static std::string Shape(const Row& r) {  //its parts in order
    std::string s;
    for (const Part& p : r.parts) { s += (s.empty() ? "" : " ") + (p.slot.empty() ? p.word : "[" + p.slot + ": " + p.kind + "]"); }
    return s;
  }
  static std::string Means(const Row& r) {  //what it says, whatever the order
    std::vector<std::string> ks;
    for (const Part& p : r.parts) { if (!p.slot.empty()) { ks.push_back(p.slot + ":" + p.kind); } }
    std::ranges::sort(ks);
    std::string s = r.result + " " + std::to_string(r.meaning);
    for (const std::string& k : ks) { s += " " + k; }
    return s;
  }
  static bool Silent(const Row& r) { return r.parts.size() == 1 && !r.parts[0].slot.empty(); }
  //What a way of linking words makes of the lessons, and what it costs: parts to learn, words and meanings left over
  void Rows(Way& way) const {
    std::map<std::string, std::map<std::string, std::vector<Piece>>> by;  //meaning: order: pieces
    float cost = 0;
    std::set<std::string> idle;  //words meaning nothing by themselves: their rows cost, not their times
    for (const Lesson& l : lessons) {
      Tree tr;
      Grow(l.term, tr);
      Align(l, way.links, tr);
      std::set<int> said;
      for (int k : tr.leaves) {
        const Node& n = tr.n[k];
        if (n.tok >= 0) { said.insert(n.tok); if (!Name(n.t)) { way.words[Lower(l.toks[n.tok])][n.t]++; } }
        else if (std::string c = ClassOf(n.t); c == "kind" || c == "verb" || c == "quality") { cost += 0.5f; }  //what's talked of is mostly said; a the, a tense needn't be
      }
      for (size_t k = 0; k < l.toks.size(); k++) { if (!said.contains(k)) { idle.insert(Lower(l.toks[k])); } }
      std::vector<Piece> ps;
      Cut(l, tr, 0, ps);
      for (const Piece& p : ps) { by[Means(p.row)][Shape(p.row)].push_back(p); }
    }
    std::map<std::string, int> total;
    for (auto& [m, orders] : by) {
      std::string most;  //the order more words take, not the one heard more (small, said often, is still one word)
      std::pair<size_t, size_t> mostn;
      for (auto& [s, ps] : orders) {
        std::set<uint32_t> ws;
        for (const Piece& p : ps) { if (auto it = p.fill.find("a"); it != p.fill.end()) { ws.insert(it->second); } }  //a: the word it's built on
        if (std::pair n{ws.size(), ps.size()}; n > mostn) { mostn = n; most = s; }
      }
      std::vector<Row> made;
      for (auto& [s, ps] : orders) {
        Row r = ps[0].row;
        r.n = ps.size();
        for (const Piece& p : ps) { r.asks = r.asks && p.row.asks; }
        r.asks = r.asks && Silent(r);
        r.plain = std::ranges::none_of(ps, [](const Piece& p) { return p.row.asks; });
        made.push_back(r);
      }
      bool other = std::ranges::any_of(made, [](const Row& r) { return r.asks; });
      for (Row& r : made) { r.plain = r.plain && other; }
      size_t mi = std::distance(orders.begin(), orders.find(most)), i = 0;
      for (auto& [s, ps] : orders) {  //EXCEPTIONS: the words only ever in the rarer order
        size_t me = i++;
        if (me == mi) { continue; }
        for (auto& [slot, x] : ps[0].fill) {
          std::set<uint32_t> here, there;
          for (const Piece& p : ps) { here.insert(p.fill.at(slot)); }
          for (const Piece& p : orders[most]) { if (p.fill.contains(slot)) { there.insert(p.fill.at(slot)); } }
          if (there.empty() || std::ranges::any_of(here, [&](uint32_t h) { return there.contains(h); })) { continue; }
          made[me].only[slot] = here;
          made[mi].never[slot].insert(here.begin(), here.end());
          break;
        }
      }
      for (const Row& r : made) {
        cost += 1 + r.parts.size();
        for (auto& [slot, o] : r.only) { cost += o.size(); }
        total[r.result] += r.n;
        way.rows.push_back(r);
      }
    }
    for (Row& r : way.rows) { r.cost = -std::log((float)r.n / total[r.result]); }
    way.cost = cost + idle.size();
  }
  //All worked out again from the lessons
  void Fit() {
    if (fitted) { return; }
    fitted = true;
    best.clear();
    tried = 0;
    words.clear();
    saidAs.clear();
    rows.clear();
    unsure.clear();
    goals.clear();
    if (lessons.empty()) { return; }
    std::vector<Left> left;
    for (const Lesson& l : lessons) {
      Left x;
      Atoms(l.term, x.m);
      for (const std::string& w : l.toks) { x.w[Lower(w)]++; }
      for (auto it = x.m.begin(); it != x.m.end();) {  //a name is said as it is
        auto w = Name(it->first) ? x.w.find(Lower(Plain(it->first))) : x.w.end();
        if (w == x.w.end()) { ++it; continue; }
        if (!--w->second) { x.w.erase(w); }
        it = x.m.erase(it);
      }
      left.push_back(x);
      goals[KindOf(l.term)]++;
    }
    for (int off = 0; off <= OFF; off++) { Link(left, {}, off); }  //the likeliest first
    words = best[0].words;
    rows = best[0].rows;
    for (const Way& w : best) {
      for (auto& [k, m] : best[0].words) {
        auto it = w.words.find(k);
        if (it == w.words.end() || it->second != m) { unsure.insert(k); }
      }
      for (auto& [k, m] : w.words) { if (!words.contains(k)) { unsure.insert(k); } }
    }
    for (auto& [w, ms] : words) { for (auto& [m, n] : ms) { saidAs[m][w] += n; } }
    best.clear();
  }
  //A lesson; false if it's one already had
  bool Add(const std::string& form, const std::string& means, uint32_t term) {
    std::vector<std::string> ts = Tokens(form);
    if (ts.empty() || ts.size() > 60) { return false; }
    for (const Lesson& l : lessons) { if (l.toks == ts && l.term == term) { return false; } }
    lessons.push_back({form, means, ts, term});
    fitted = false;
    return true;
  }
  //Its constructions as rows, the most used first
  std::vector<std::string> Grammar() {
    Fit();
    std::vector<Row> rs = rows;
    std::ranges::stable_sort(rs, [](const Row& a, const Row& b) { return a.n > b.n; });
    std::vector<std::string> out;
    for (const Row& r : rs) {
      std::string m = TermStr(Constructions::Map(r.meaning, [](uint32_t s) -> uint32_t { std::string n = Constructions::SlotOf(s); return n.empty() ? 0 : MkSym(syms.Get(n)); }));
      std::string s = r.result + ": " + Shape(r) + " = " + m + (r.asks ? "   (with a question word)" : "");
      auto list = [&](const auto& by, const char* how) {
        for (auto& [slot, ws] : by) {
          s += "   (" + slot + how;
          for (uint32_t w : ws) { s += " " + Lower(TermStr(w)); }
          s += ")";
        }
      };
      list(r.only, " only");
      list(r.never, " not");
      out.push_back(s);
    }
    return out;
  }

  /******************** READING ***********************/
  /* The least costly way constructions make one meaning of all the words (rarer ones cost more). A word not known is taken
     for any class at GUESS_W: zog*. A bare noun is a thing where one is wanted, dearly
     unless the lessons had one. What nothing marks (a language with no
     the, no plural) reads as what the lessons said most */
  static constexpr float GUESS_W = 6, BARE_W = 4, NAME_W = 2, ASK_W = 4;
  static constexpr int KEEP = 4;  //readings kept of a span
  struct Got { float cost = 1e9; uint32_t term = 0; };
  using Gots = std::vector<Got>;
  struct Chart { std::vector<std::string> toks; std::map<std::tuple<std::string, int, int, bool>, Gots> had; };
  static void Keep(Gots& g, Got x) {
    for (Got& y : g) { if (y.term == x.term) { y.cost = std::min(y.cost, x.cost); return; } }
    g.push_back(x);
    std::ranges::sort(g, {}, &Got::cost);
    if (g.size() > KEEP) { g.pop_back(); }
  }
  static bool Allowed(const Row& r, const std::string& slot, uint32_t t) {
    if (auto it = r.only.find(slot); it != r.only.end() && !it->second.contains(t)) { return false; }
    if (auto it = r.never.find(slot); it != r.never.end() && it->second.contains(t)) { return false; }
    return true;
  }
  static uint32_t Fill(uint32_t m, const std::map<std::string, uint32_t>& f) {
    return Constructions::Map(m, [&](uint32_t s) -> uint32_t { std::string n = Constructions::SlotOf(s); return n.empty() ? 0 : f.at(n); });
  }
  //Readings of words i..j as a kind; twice: this kind was just marked by nothing (a kind that's plural, unsaid: once)
  const Gots& Span(Chart& c, const std::string& kind, int i, int j, bool twice = false) const {
    auto key = std::make_tuple(kind, i, j, twice);
    if (auto it = c.had.find(key); it != c.had.end()) { return it->second; }
    c.had[key] = {};  //in progress: nothing yet
    Gots out;
    if (j == i + 1) {
      std::string w = Lower(c.toks[i]);
      auto it = words.find(w);
      if (it != words.end()) {
        int all = 0;
        for (auto& [m, n] : it->second) { all += n; }
        for (auto& [m, n] : it->second) { if (ClassOf(m) == kind) { Keep(out, {-std::log((float)n / all), m}); } }
      } else if (kind == "thing" && std::isupper((unsigned char)c.toks[i][0])) { Keep(out, {NAME_W, MkSym(syms.Get(c.toks[i] + "*"))}); }
      else if (kind == "kind" || kind == "verb" || kind == "quality") { Keep(out, {GUESS_W, MkSym(syms.Get(w + "*"))}); }
    }
    if (kind == "thing") { for (const Got& g : Gots(Span(c, "kind", i, j))) { Keep(out, {g.cost + BARE_W, g.term}); } }
    for (const Row& r : rows) {
      if (r.result != kind || (int)r.parts.size() > j - i) { continue; }
      bool loop = Silent(r) && r.parts[0].kind == kind;
      if (loop && twice) { continue; }
      std::map<std::string, uint32_t> f;
      std::function<void(size_t, int, float)> go = [&](size_t p, int at, float cost) {
        if (p == r.parts.size()) {
          if (at != j) { return; }
          uint32_t t = Fill(r.meaning, f);
          bool ask = (r.asks || r.plain) && Asks(t);
          if (!r.asks || ask) { Keep(out, {cost + (r.plain && ask ? ASK_W : 0), t}); }
          return;
        }
        const Part& q = r.parts[p];
        int rest = r.parts.size() - p - 1;
        if (q.slot.empty()) { if (at < j && Lower(c.toks[at]) == q.word) { go(p + 1, at + 1, cost); } return; }
        for (int e = rest ? at + 1 : j; e <= j - rest; e++) {
          for (const Got& g : Gots(Span(c, q.kind, at, e, loop))) {
            if (Leaf(g.term) && !Allowed(r, q.slot, g.term)) { continue; }
            f[q.slot] = g.term;
            go(p + 1, e, cost + g.cost);
          }
        }
      };
      go(0, i, r.cost);
    }
    return c.had[key] = out;
  }
  //What a sentence means, 0 if nothing the lessons showed makes one of it
  uint32_t Read(const std::string& text) {
    Fit();
    Chart c{Tokens(text)};
    if (c.toks.empty()) { return 0; }
    Got top;
    int all = 0;
    for (auto& [k, n] : goals) { all += n; }
    for (auto& [k, n] : goals) {
      for (const Got& g : Span(c, k, 0, c.toks.size())) {
        float cost = g.cost - std::log((float)n / all) + (k == "statement" && Asks(g.term) ? ASK_W : 0);
        if (cost < top.cost) { top = {cost, g.term}; }
      }
    }
    return top.term;
  }

  /******************** SAYING ***********************/
  /* The same constructions the other way: one whose meaning t is, its slots said the same way, the least costly. A concept
     it has no word for is left as its key, starred (house*), and noted in lacks */
  struct Out { float cost = 1e9; std::string s; };
  std::set<uint32_t> lacks;
  static bool Match(uint32_t p, uint32_t t, std::map<std::string, uint32_t>& f) {
    if (std::string s = Constructions::SlotOf(p); !s.empty()) { return f.insert({s, t}).second; }
    if (p == t) { return true; }
    Term x = terms.Get(p), y = terms.Get(t);
    if (x.k != TK::App || y.k != TK::App || x.args.size() != y.args.size()) { return false; }
    for (size_t i = 0; i < x.args.size(); i++) { if (!Match(x.args[i], y.args[i], f)) { return false; } }
    return true;
  }
  Out Put(uint32_t t, const std::string& kind, std::map<std::pair<uint32_t, std::string>, Out>& had) const {
    auto key = std::make_pair(t, kind);
    if (auto it = had.find(key); it != had.end()) { return it->second; }
    had[key] = {};
    Out best;
    if (Leaf(t)) {
      if (!Fits(ClassOf(t), kind)) { return best; }
      if (Name(t)) { return had[key] = {0, Plain(t)}; }
      auto it = saidAs.find(t);
      if (it == saidAs.end()) { return had[key] = {GUESS_W, TermStr(t) + "*"}; }
      int all = 0, most = 0;
      for (auto& [w, n] : it->second) { all += n; if (n > most) { most = n; best.s = w; } }
      best.cost = -std::log((float)most / all);
      return had[key] = best;
    }
    for (const Row& r : rows) {
      if (!Fits(r.result, kind) || (r.asks && !Asks(t))) { continue; }
      std::map<std::string, uint32_t> f;
      if (!Match(r.meaning, t, f)) { continue; }
      Out o{r.cost + (r.plain && Asks(t) ? ASK_W : 0), ""};
      for (const Part& p : r.parts) {
        std::string w = p.word;
        if (!p.slot.empty()) {
          uint32_t x = f.at(p.slot);
          if (Leaf(x) && !Allowed(r, p.slot, x)) { o.cost = 1e9; break; }
          Out in = Put(x, p.kind, had);
          if (in.cost >= 1e8) { o.cost = 1e9; break; }
          o.cost += in.cost;
          w = in.s;
        }
        o.s += (o.s.empty() ? "" : " ") + w;
      }
      if (o.cost < best.cost) { best = o; }
    }
    return had[key] = best;
  }
  //Meaning t (as CanonTerm puts it) said, "" if its constructions can't
  std::string Say(uint32_t t) {
    Fit();
    std::map<std::pair<uint32_t, std::string>, Out> had;
    Out o = Put(t, KindOf(t), had);
    lacks.clear();
    if (o.cost >= 1e8) { return ""; }
    Bag m;
    Atoms(t, m);
    for (auto& [a, n] : m) { if (!ClassOf(a).empty() && !Name(a) && !saidAs.contains(a) && o.s.find(TermStr(a) + "*") != std::string::npos) { lacks.insert(a); } }
    return o.s;
  }
};
