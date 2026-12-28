#pragma once
#include <climits>
#include <cmath>
#include <functional>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <vector>
#include "Forms.h"
#include "Choice.h"
#include "Speak.h"

/******************** LEARNING A LANGUAGE ***********************/
/* A language learned by being shown it (todo.txt GRAMMAR LEARNING DESIGN, stage 1): "X means Y", with Y in English, read
   to its meaning. Nothing of the language is given: no grammar files, no word list, no order. What's learned is words,
   and constructions (Construct.h's form and meaning, here any row of parts), and the language is read and said by those
   alone (READING, SAYING): no English order, and none of Parser.h's or Speak.h's rules, gets in.
     WORDS         which word means which part of a meaning, by which are there together and which aren't (Link)
     COMPOSING     what the language is read and said by: the order of two parts, how a part is said, set phrases by their
                   words (COMPOSING, SET PHRASES). CONSTRUCTIONS below is the way before it, now only used to choose
                   between doubtful words
     CONSTRUCTIONS each lesson is cut into the smallest pieces whose words stand together (Rows): what's said by one word
                   of an open class (dog, eat, big, in) is a slot of that class, a tense or a not its own word:
                     event: [b: thing] [c: thing] [a: verb] = a(b, c)       the dog the cat eats
                     statement: [a: event] ta = PAST(a)                     and ta: it's past
                     statement: [a: event] = PRESENT(a)                     and nothing: it's now
     EXCEPTIONS    a class whose words come in two orders: the words only heard in the rarer one keep it as their own
   Every lesson is kept and all is worked out again from them (Fit), so what one lesson got wrong the next puts right.
   Where lessons leave a word open, the reading of them needing the fewest constructions is taken, and the word is Unsure.
     FORMS         a word's forms are one word to all this (sleeps, slept: found as one by their likeness, Family); which
                   form it takes is learned apart (Forms.h), by where it stands (FEATURES), and checked when reading: a
                   past no word marks is read where the verb has its past form
   GIVEN, not learned: meanings, and the wide kinds things are of (KindOf)
   PROBLEM: a form is a whole word: an ending or a change inside it is another word (stage 2) (done: Forms.h)
   PROBLEM: what a tense or not breaks apart (the dog did not eat) is learned per number of things said of the verb */
struct Learned {
  //told: in words (TOLD), kept as the sentence that said it. by: the lesson program it came in (Lesson.h), given: its meaning is that program's, English's words for it being read otherwise here
  struct Lesson { std::string form, means; std::vector<std::string> toks; uint32_t term = 0; bool told = false; std::vector<std::string> heard; std::string by; bool given = false; };
  struct Part { std::string word, slot, kind; };  //a word as it is, or a slot and what fills it
  struct Row {
    std::string result;
    std::vector<Part> parts;  //in the order said
    uint32_t meaning = 0;     //slots as Constructions::SlotSym
    int n = 0;                //lessons' pieces it explains
    float cost = 0;           //how rare it is among those with its result (READING takes the least)
    bool asks = false;        //only seen with a question word in it (a question no word marks: the dog eats what)
    bool plain = false;       //...and this other way of saying the same never with one (Mandarin's ma): dear with one, ASK_W
    std::set<std::string> nums;  //one kind made something of: the numbers it was seen with (a with one, never with many)
    bool guess = false;       //no lesson showed it: worked out from orders heard or told (TOLD)
    std::map<std::string, std::set<uint32_t>> only, never;  //slot: the words that take this order, or don't (EXCEPTIONS)
  };
  using Bag = std::map<uint32_t, int>;
  using Links = std::map<uint32_t, std::set<std::string>>;  //meaning: its words
  std::vector<Lesson> lessons;
  std::map<std::string, std::map<uint32_t, int>> words;  //word: what it means, times
  std::map<uint32_t, std::map<std::string, int>> saidAs;
  std::vector<Row> rows;
  std::set<std::string> unsure;                          //words the lessons don't settle
  std::map<std::string, int> goals;                      //what whole lessons are: statement, question, thing ...
  bool fitted = false;
  int tries = OFF;  //doubtful pairs tried the other way (Link)

  /******************** MEANINGS ***********************/
  inline static const std::vector<const char*> MARKS = {"؟", "،", "؛", "。", "？", "！", "，", "、", "…", "»"};  //other scripts' stops
  static std::vector<std::string> Tokens(const std::string& text) {
    std::vector<std::string> out;
    for (std::string w : SplitTrim(text, ' ')) {
      while (true) {
        if (!w.empty() && std::string(".?!,").contains(w.back())) { w.pop_back(); continue; }
        auto m = std::ranges::find_if(MARKS, [&](const char* k) { return w.ends_with(k); });
        if (m == MARKS.end()) { break; }
        w.resize(w.size() - std::string(*m).size());
      }  //PROBLEM: marks that are part of its writing (¿) stay on
      //if (!w.empty()) { out.push_back(w); }
      std::string p;  //words written together: l'homme: l' homme; es-tu: es -tu (JOINED WORDS)
      for (size_t i = 0; i < w.size(); i++) {
        if (w[i] == '-' && !p.empty() && i + 1 < w.size()) { out.push_back(p); p.clear(); }
        p += w[i];
        if (w[i] == '\'' && i + 1 < w.size()) { out.push_back(p); p.clear(); }
      }
      if (!p.empty()) { out.push_back(p); }
    }
    return out;
  }
  /******************** WORDS WITHOUT SPACES ***********************/
  /* A language written with nothing between its words (nanren chi le pingguo, as one: Chinese, Thai): known by its lessons,
     most of which say several things in one piece (unspaced). A piece is cut into words by those taught alone, each
     letter none of them has left over by itself; two of those are a word where one is always followed by the other
     (shen me, na li). Of ways to cut it, the one of fewest words, the more heard first (Cuts); the few best are all
     read, and the one that makes most sense is taken (Literal), so the parse decides what the letters alone don't.
     PROBLEM: taught no words alone, nothing tells where they are; a new word is only known if it's by itself in a cut */
  bool unspaced = false;
  std::map<std::string, float> cuts;  //the words it's cut by: what each costs
  size_t longest = 0;                 //letters in the longest
  static constexpr float LETTER_W = 14, MORE_W = 10, WORD_W = 1;  //a letter of no known word, one more after it (dearer than most words known), any word
  static constexpr size_t CUTS = 4;       //ways to cut a sentence read, at most
  static constexpr float CUT_W = 8;       //and how much dearer than the best
  static constexpr int BIND = 3;          //times two letters are heard together, to be a word
  static std::vector<std::string> Letters(const std::string& w) { std::vector<std::string> out; for (size_t i = 0; i < w.size();) { out.push_back(Initial(w.substr(i, 4))); i += out.back().size(); } return out; }
  std::vector<std::pair<float, std::vector<std::string>>> Cuts(const std::string& piece, size_t most) const {
    if (cuts.contains(Lower(piece))) { return {{0, {piece}}}; }
    const std::vector<std::string> ls = Letters(piece);
    struct Way2 { float cost = 0; std::vector<std::string> ws; bool open = false; };  //open: ends in letters of no word
    std::vector<std::vector<Way2>> at(ls.size() + 1);
    at[0] = {{}};
    auto put = [&](size_t i, Way2 w) {
      if (std::ranges::any_of(at[i], [&](const Way2& x) { return x.ws == w.ws; })) { return; }
      at[i].insert(std::ranges::upper_bound(at[i], w.cost, {}, &Way2::cost), w);
      if (at[i].size() > most) { at[i].pop_back(); }
    };
    for (size_t i = 0; i < ls.size(); i++) {
      for (const Way2& x : std::vector<Way2>(at[i])) {
        std::string w;
        for (size_t k = i; k < ls.size() && k - i < longest; k++) {
          w += ls[k];
          if (auto c = cuts.find(Lower(w)); c != cuts.end()) { Way2 y = x; y.open = false; y.cost += c->second; y.ws.push_back(w); put(k + 1, y); }
        }
        Way2 y = x;  //a letter of no word: with those before it, one new word
        if (x.open) { y.ws.back() += ls[i]; y.cost += MORE_W; } else { y.ws.push_back(ls[i]); y.cost += LETTER_W; }
        y.open = true;
        put(i + 1, y);
      }
    }
    std::vector<std::pair<float, std::vector<std::string>>> out;
    for (Way2& w : at.back()) { if (w.cost <= at.back()[0].cost + CUT_W) { out.push_back({w.cost - at.back()[0].cost, w.ws}); } }
    return out;
  }
  std::vector<std::pair<float, std::vector<std::string>>> Cut(const std::string& text, size_t most = 1) const {  //its words, the likeliest way first, and what others cost beside it
    std::vector<std::pair<float, std::vector<std::string>>> out = {{0, {}}};
    for (const std::string& t : Tokens(text)) {
      if (!unspaced) { out[0].second.push_back(t); continue; }
      std::vector<std::pair<float, std::vector<std::string>>> next;
      for (auto& [c, ws] : out) { for (auto& [c2, more] : Cuts(t, most)) { std::vector<std::string> all = ws; all.insert(all.end(), more.begin(), more.end()); next.push_back({c + c2, all}); } }
      std::ranges::stable_sort(next, {}, [](const auto& p) { return p.first; });
      if (next.size() > most) { next.resize(most); }
      out = next;
    }
    return out;
  }
  std::vector<std::string> Pieced(const std::string& text) const { return unspaced ? Cut(text)[0].second : Tokens(text); }
  void Spaces() {  //is it written so, and by which words is it cut?
    int one = 0, all = 0;
    std::map<std::string, int> n;
    unspaced = false;
    cuts.clear();
    longest = 0;
    for (const Lesson& l : lessons) {
      const std::vector<std::string> ts = Tokens(l.form);
      if (Leaf(l.term)) { if (ts.size() == 1) { n[Lower(ts[0])] = 1; } continue; }
      all++;
      one += ts.size() == 1;
    }
    if (n.empty() || one * 2 <= all) { return; }
    unspaced = true;
    for (int round = 0; round < 3; round++) {  //by how often each is cut out, which the cutting then goes by
      int sum = 0;
      for (auto& [w, k] : n) { sum += k; longest = std::max(longest, Letters(w).size()); }
      cuts.clear();
      for (auto& [w, k] : n) { cuts[w] = WORD_W + std::log((float)sum / k); }
      std::map<std::string, int> times, loose;                      //loose: letters of no word taught
      std::map<std::string, std::map<std::string, int>> next, last;
      for (const Lesson& l : lessons) {
        if (Leaf(l.term)) { continue; }
        std::vector<std::string> ws;
        for (const std::string& w : Cut(l.form)[0].second) { if (cuts.contains(Lower(w))) { ws.push_back(Lower(w)); } else { for (const std::string& c : Letters(Lower(w))) { ws.push_back(c); loose[c]++; } } }
        for (size_t i = 0; i < ws.size(); i++) { times[ws[i]]++; next[ws[i]][i + 1 < ws.size() ? ws[i + 1] : ""]++; }
      }
      for (auto& [w, k] : times) { if (n.contains(w)) { n[w] = k + 1; } }
      for (auto& [a, k] : loose) {
        auto b = std::ranges::max_element(next[a], {}, [](const auto& p) { return p.second; });
        if (k >= BIND && b != next[a].end() && b->second * 20 >= k * 19 && loose.contains(b->first)) { n[a + b->first] = b->second; } else { n[a] = k; }
      }
    }
  }
  /******************** JOINED WORDS ***********************/
  /* How words are written together, learned from the lessons: a word cut short before another (l' for le or la, n' for ne:
     those it begins, a letter longer, that never stand before the letters it does: shorts), and one hung on by a hyphen
     (es-tu: tu). Each is taken for the word it is, the first of several (le), as heard kept beside it to check what it
     could be; and said again by the same rule. PROBLEM: only cut at the end, by one letter (bel, vieil are other forms) */
  std::map<std::string, std::vector<std::string>> shorts;     //l': le, la, the most used first
  std::map<std::string, std::set<std::string>> cutBefore;     //l': the letters it stands before
  std::set<std::pair<std::string, std::string>> glued;        //est, -ce
  std::vector<std::string> Glue(const std::vector<std::string>& ts) const {
    std::vector<std::string> out;
    for (const std::string& w : ts) {
      if (!out.empty() && glued.contains({Lower(out.back()), Lower(w)})) { out.back() += w; continue; }
      if (std::string p = Hung(Lower(w)); !p.empty()) { out.push_back(w.substr(0, p.size())); out.push_back(w.substr(p.size())); continue; }
      if (auto [k, stem] = Tailed(Lower(w)); !k.empty()) { out.push_back(w.substr(0, stem.size())); out.push_back(k); continue; }
      out.push_back(w);
    }
    return out;
  }
  /* A small word written onto the next with nothing to show it (Arabic's wa, and: walbint): the first letters of words
     whose rest is heard by itself, in lessons that all have what it means, which few others do; a joining word or a
     preposition only, as what else is put on a word is a form of it (Forms.h). onto: it, and what it means */
  std::map<std::string, uint32_t> onto;
  std::set<std::string> uncut, alone;  //words that only begin like one (walad, boy); words heard
  static constexpr int ONTO_SEEN = 3;  //words it's heard on, at least
  std::string Hung(const std::string& w) const {
    if (onto.empty() || uncut.contains(w)) { return ""; }
    for (auto& [p, m] : onto) { if (w.size() > p.size() && w.starts_with(p) && (alone.contains(w.substr(p.size())) || sayable.contains(w.substr(p.size())))) { return p; } }
    return "";
  }
  void Onto() {
    onto.clear();
    uncut.clear();
    alone.clear();
    std::map<std::string, std::vector<int>> in;
    std::vector<Bag> means(lessons.size());
    std::map<uint32_t, int> n;
    for (size_t i = 0; i < lessons.size(); i++) {
      for (const std::string& t : Pieced(lessons[i].form)) { in[Lower(t)].push_back(i); }
      Atoms(lessons[i].term, means[i]);
      for (auto& [m, k] : means[i]) { n[m]++; }
    }
    std::map<std::string, std::vector<std::string>> with;  //first letters: the words
    for (auto& [w, at] : in) {
      alone.insert(w);
      std::string p;
      for (int k = 0; k < 3; k++) {
        p += Initial(w.substr(p.size()));
        if (p.size() >= w.size()) { break; }
        if (in.contains(w.substr(p.size()))) { with[p].push_back(w); }
      }
    }
    for (auto& [p, ws] : with) {
      if (!std::isalpha((unsigned char)p[0]) && (unsigned char)p[0] < 0x80) { continue; }
      std::map<uint32_t, int> by;
      for (const std::string& w : ws) { std::set<uint32_t> all; for (auto& [m, k] : means[in[w][0]]) { all.insert(m); } for (int i : in[w]) { std::erase_if(all, [&](uint32_t m) { return !means[i].contains(m); }); } for (uint32_t m : all) { by[m]++; } }
      for (auto& [m, k] : by) {
        std::string c = ClassOf(m);
        if ((c != "conjunction" && c != "preposition") || k < ONTO_SEEN || n[m] * 4 > (int)lessons.size()) { continue; }
        int own = 0;  //of the lessons with m, those with a word so begun
        std::set<int> there;
        for (const std::string& w : ws) { for (int i : in[w]) { if (means[i].contains(m)) { there.insert(i); } } }
        own = there.size();
        if (own * 2 < n[m]) { continue; }
        onto[p] = m;
        break;
      }
    }
    for (auto& [p, m] : onto) { for (auto& [w, at] : in) { if (w.starts_with(p) && w != p && std::ranges::any_of(at, [&, m = m](int i) { return !means[i].contains(m); })) { uncut.insert(w); } } }
  }
  /* A small word written onto the one before it, in a shape its last letter picks (Tagalog's na: puting aso is puti na
     aso, kaibigang iyon is kaibigan na iyon, but malaki at maliit na aso): endings heard on words that are heard without
     them too, never last, said before what the word by itself is said before, and after other letters than it is. Each is
     taken for the word, and the word written so again (Joined) */
  struct Tail { std::string end; std::set<std::string> after; };  //ng: a e i o
  std::map<std::string, std::vector<Tail>> tails;                 //na: ng, g
  static constexpr int TAIL_STEMS = 3;                            //words an ending is heard on, at least
  static constexpr int TAIL_RARE = 30;                            //one lesson in so many has the small word, at least: umearekin is no such word
  static constexpr float TAIL_LIKE = 0.5f;                        //of its times, those before words the small word is said before
  static bool Vowel(const std::string& l) { static const std::string vowels = " a e i o u y à â ä á ã å ā æ è é ê ë ē ì í î ï ī ò ó ô ö õ ō œ ù ú û ü ū "; return vowels.contains(" " + l + " "); }
  static std::string Last(const std::string& w) { auto ls = Letters(w); return ls.empty() ? "" : ls.back(); }
  static std::string TailFor(const std::vector<Tail>& ts, const std::string& stem) {  //the ending w is after that word, "" if it's by itself
    const std::string l = Last(Lower(stem));
    for (const Tail& t : ts) { if (t.after.contains(l)) { return t.end; } }
    for (const Tail& t : ts) { if (!t.end.empty() && Vowel(l) && std::ranges::all_of(t.after, Vowel)) { return t.end; } }  //u, not heard yet
    return "";
  }
  std::pair<std::string, std::string> Tailed(const std::string& w) const {  //batang: na, and how much of the word is its own (bata)
    for (auto& [k, ts] : tails) {
      for (const Tail& t : ts) {
        if (t.end.empty() || w.size() <= t.end.size() || !w.ends_with(t.end)) { continue; }
        const std::string stem = w.substr(0, w.size() - t.end.size());
        if (alone.contains(stem) && TailFor(ts, stem) == t.end) { return {k, stem}; }
      }
    }
    return {"", w};
  }
  void Tails() {
    tails.clear();
    if (unspaced) { return; }
    struct At { std::map<std::string, int> next, before; int n = 0, last = 0, first = 0; };  //next: words after it; before: last letters of those before it
    std::map<std::string, At> at;
    for (const Lesson& l : lessons) {
      const std::vector<std::string> ts = Tokens(l.form);
      for (size_t i = 0; i < ts.size(); i++) {
        const std::string w = Lower(ts[i]);
        At& a = at[w];
        if (ts.size() == 1) { continue; }
        a.n++;
        if (i + 1 < ts.size()) { a.next[Lower(ts[i + 1])]++; } else { a.last++; }
        if (i) { a.before[Last(Lower(ts[i - 1]))]++; } else { a.first++; }
      }
    }
    struct End { std::map<std::string, int> next; std::set<std::string> after, stems; int n = 0, last = 0; };
    std::map<std::string, End> ends;
    for (auto& [w, a] : at) {
      const std::vector<std::string> ls = Letters(w);
      std::string e;
      for (size_t k = 1; k <= 2 && k < ls.size(); k++) {
        e = ls[ls.size() - k] + e;
        const std::string stem = w.substr(0, w.size() - e.size());
        if (!a.n || !at.contains(stem)) { continue; }
        End& x = ends[e];
        x.stems.insert(stem);
        x.after.insert(Last(stem));
        x.n += a.n;
        x.last += a.last;
        for (auto& [y, k2] : a.next) { x.next[y] += k2; }
      }
    }
    for (auto& [w, a] : at) {
      if (a.n < 2 * TAIL_STEMS || a.n * TAIL_RARE < (int)lessons.size() || a.last || a.first || a.before.size() < 2) { continue; }
      if (std::ranges::any_of(ends, [&](const auto& e) { return (int)e.second.stems.size() >= TAIL_STEMS && e.second.stems.contains(w.substr(0, w.size() - std::min(w.size(), e.first.size()))) && w.ends_with(e.first); })) { continue; }  //batang: has one on it itself
      std::vector<Tail> ts = {{"", {}}};  //by itself, first
      for (auto& [l, k] : a.before) { ts[0].after.insert(l); }
      for (auto& [e, x] : ends) {
        if ((int)x.stems.size() < TAIL_STEMS || x.last * 20 > x.n) { continue; }
        if (std::ranges::any_of(x.after, [&](const std::string& l) { return a.before.contains(l); })) { continue; }
        int like = 0;
        for (auto& [y, k] : x.next) { like += a.next.contains(y) ? k : 0; }
        if (like < x.n * TAIL_LIKE) { continue; }
        ts.push_back({e, x.after});
      }
      if (ts.size() < 2) { continue; }
      tails[w] = ts;
    }
  }
  std::set<std::pair<std::string, std::string>> dashed;       //est, elle: joined by a hyphen
  std::set<std::string> whole;                                //words that stand by themselves
  //What a word begins with, for the one before it: vowel, else nothing. h is one if the language cuts words short before it (l'homme)
  std::string Next(const std::vector<std::string>& ts, size_t i) const {
    if (i + 1 >= ts.size() || ts[i + 1].empty()) { return ""; }
    static const std::string vowels = " a e i o u y à â ä á ã å ā æ è é ê ë ē ì í î ï ī ò ó ô ö õ ō œ ù ú û ü ū ";
    std::string a = Initial(Lower(ts[i + 1]));
    return vowels.contains(" " + a + " ") || (a == "h" && std::ranges::any_of(cutBefore, [](const auto& p) { return p.second.contains("h"); })) ? "vowel" : "";
  }
  //The last vowel of the word before (geldi mi, uyudu mu), where a word's letters go by those before (Forms.h LETTERS THAT MATCH)
  static std::string After(const std::vector<std::string>& ts, size_t i) {
    std::string v;
    if (i && i <= ts.size()) { for (const std::string& l : Forms::Letters(Lower(ts[i - 1]))) { if (Matching::Vowel(l)) { v = l; } } }
    return v;
  }
  static std::string Initial(const std::string& w) { size_t n = 1; while (n < w.size() && ((unsigned char)w[n] & 0xC0) == 0x80) { n++; } return w.substr(0, n); }
  void Sounds() {
    Spaces();
    Onto();
    Tails();
    shorts.clear();
    cutBefore.clear();
    dashed.clear();
    whole.clear();
    std::map<std::string, int> times;
    std::map<std::string, std::map<std::string, int>> next;
    //A hyphened word only ever after one word and before one (est-ce que): no word of its own there, the two are one
    std::map<std::string, std::pair<std::map<std::string, int>, std::map<std::string, int>>> round;
    for (Lesson& l : lessons) {
      std::vector<std::string> ts = Pieced(l.form);
      for (size_t i = 1; i < ts.size(); i++) { if (ts[i].size() > 1 && ts[i][0] == '-') { auto& r = round[Lower(ts[i])]; r.first[Lower(ts[i - 1])]++; if (i + 1 < ts.size()) { r.second[Lower(ts[i + 1])]++; } } }
    }
    glued.clear();
    for (auto& [w, r] : round) {
      int n = 0, after = 0;
      for (auto& [x, k] : r.first) { n += k; }
      for (auto& [x, k] : r.second) { std::string y = x.ends_with("'") ? x.substr(0, x.size() - 1) : x; int all = 0; for (auto& [z, m] : r.second) { all += z.starts_with(y) ? m : 0; } after = std::max(after, all); }
      if (n > 2 && r.first.size() == 1 && after * 10 >= n * 9) { glued.insert({r.first.begin()->first, w}); }
    }
    for (Lesson& l : lessons) {
      l.heard = Apart(Glue(Pieced(l.form)));
      for (size_t i = 0; i < l.heard.size(); i++) {
        std::string w = Lower(l.heard[i]);
        times[w]++;
        if (!w.starts_with("-") && !w.ends_with("'")) { whole.insert(w); }
        if (i + 1 < l.heard.size()) { next[w][Initial(Lower(l.heard[i + 1]))]++; }
      }
    }
    for (auto& [w, n] : times) {
      if (!w.ends_with("'")) { continue; }
      std::string stem = w.substr(0, w.size() - 1);
      for (auto& [a, k] : next[w]) { cutBefore[w].insert(a); }
      std::vector<std::pair<int, std::string>> by;
      for (const std::string& y : whole) {
        if (!y.starts_with(stem) || Initial(y.substr(stem.size())).size() != y.size() - stem.size() || y == stem) { continue; }
        int all = 0, there = 0;
        for (auto& [a, k] : next[y]) { all += k; there += cutBefore[w].contains(a) ? k : 0; }
        if (all && there * 10 <= all) { by.push_back({-(int)next[y].size() * 1000 - times[y], y}); }
      }
      //Seen before one letter only (ma sœur), it says nothing of the others: not where another is known better (me)
      if (std::ranges::any_of(by, [&](const auto& b) { return next[b.second].size() > 1; })) { std::erase_if(by, [&](const auto& b) { return next[b.second].size() < 2; }); }
      std::ranges::sort(by);
      for (auto& [k, y] : by) { shorts[w].push_back(y); }
    }
    std::set<std::string> cut;  //a language cuts words before the same sounds: n'était, so j'étais, unless je is heard whole there
    for (auto& [w, as] : cutBefore) { if (as.size() > 1) { cut.insert(as.begin(), as.end()); } }
    for (auto& [w, as] : cutBefore) {
      if (std::ranges::none_of(as, [&](const std::string& a) { return cut.contains(a); })) { continue; }
      for (const std::string& a : cut) { if (std::ranges::none_of(shorts[w], [&](const std::string& y) { return next[y].contains(a); })) { as.insert(a); } }
    }
    for (Lesson& l : lessons) {
      l.toks = Plainly(l.heard);
      for (size_t i = 1; i < l.toks.size(); i++) { if (l.heard[i].starts_with("-") && !l.toks[i].starts_with("-")) { dashed.insert({Lower(l.toks[i - 1]), Lower(l.toks[i])}); } }
    }
  }
  /* A word that is two (du: de le, au: à le): said where both are meant and neither is said, two words that each go with
     others (de la, à la, avec le) but are never said together. Found once words have meanings (Fit), then every one is
     taken for its two, and the two said as it */
  std::map<std::string, std::pair<std::string, std::string>> two;  //du: de, le
  std::map<std::string, std::pair<std::string, std::string>> toldTwo;  //du = de + le: a word lesson
  bool Twos() {
    std::map<std::string, std::pair<std::string, std::string>> was = two;
    std::set<std::pair<std::string, std::string>> beside;
    std::map<std::string, std::vector<const Lesson*>> in;
    for (const Lesson& l : lessons) {
      for (size_t i = 0; i < l.toks.size(); i++) {
        std::string w = Lower(l.toks[i]);
        if (in[w].empty() || in[w].back() != &l) { in[w].push_back(&l); }
        if (i) { beside.insert({Lower(l.toks[i - 1]), w}); }
      }
    }
    std::vector<std::pair<std::string, uint32_t>> ps, ds;  //words before a thing, and words of a thing
    for (auto& [w, ms] : words) {
      if (two.contains(w)) { continue; }
      uint32_t m = std::ranges::max_element(ms, {}, [](const auto& p) { return p.second; })->first;
      if (ClassOf(m) == "preposition" || Tag(m) == "POSSESSIVE") { ps.push_back({w, m}); }
      if (ClassOf(m) == "determiner") { ds.push_back({w, m}); }
    }
    for (auto& [w, ls] : in) {
      if (ls.size() < 3 || two.contains(w) || std::ranges::any_of(two, [&](const auto& p) { return p.second.first == w || p.second.second == w; })) { continue; }  //half of another
      float top = 0;
      std::pair<std::string, std::string> pick;
      for (auto& [p, pm] : ps) {
        for (auto& [d, dm] : ds) {
          if (p == w || d == w || two.contains(p) || two.contains(d) || beside.contains({p, d})) { continue; }
          if (auto o = words.find(w); o != words.end() && std::ranges::any_of(o->second, [&](const auto& x) { return x.first != pm && x.first != dm; })) { continue; }  //it means something itself
          bool like = std::ranges::any_of(ds, [&](const auto& o) { return o.second == dm && o.first != d && beside.contains({p, o.first}); });  //de la
          if (!like) { continue; }
          int n = 0;
          for (const Lesson* l : ls) {
            Bag m;
            Atoms(l->term, m);
            int a = m.contains(pm) ? m[pm] : 0, b = m.contains(dm) ? m[dm] : 0;
            for (const std::string& x : l->toks) {
              auto it = words.find(Lower(x));
              if (it == words.end() || Lower(x) == w) { continue; }
              a -= it->second.contains(pm);
              b -= it->second.contains(dm);
            }
            n += a > 0 && b > 0 ? 5 : a > 0 ? 4 : 0;  //le livre du cochon: another le there
          }
          float s = n / 5.0f / ls.size() + 1e-4f * in[d].size() / lessons.size();
          if (s > top) { top = s; pick = {p, d}; }
        }
      }
      if (top >= 0.35f) { two[w] = pick; }  //du lait: de le there too, meaning nothing of their own
    }
    return two != was;
  }
  std::vector<std::string> Apart(const std::vector<std::string>& ts) const {
    std::vector<std::string> out;
    for (const std::string& w : ts) { if (auto it = two.find(Lower(w)); it != two.end()) { out.push_back(it->second.first); out.push_back(it->second.second); } else { out.push_back(w); } }
    return out;
  }
  std::vector<std::string> Plainly(std::vector<std::string> ts) const {  //each word as it is by itself
    for (std::string& w : ts) {
      if (auto it = shorts.find(Lower(w)); it != shorts.end() && !it->second.empty()) { w = it->second[0]; }
      else if (w.size() > 1 && w[0] == '-' && whole.contains(Lower(w.substr(1)))) { w = w.substr(1); }
    }
    return ts;
  }
  std::string Joined(const std::string& s) const {  //words said, written as the language does
    std::vector<std::string> ts = SplitTrim(s, ' ');
    std::string out;
    for (size_t i = 0; i + 1 < ts.size(); i++) {
      if (std::ranges::any_of(shorts, [&](const auto& x) { return IsIn(ts[i + 1], x.second) && i + 2 < ts.size() && cutBefore.at(x.first).contains(Initial(Lower(ts[i + 2]))); })) { continue; }  //de l'homme
      for (auto& [w, p] : two) { if (p.first == ts[i] && p.second == ts[i + 1]) { ts[i] = w; ts.erase(ts.begin() + i + 1); break; } }
    }
    for (size_t i = 0; i < ts.size(); i++) {
      std::string w = ts[i];
      if (i + 1 < ts.size()) {
        for (auto& [x, ys] : shorts) { if (IsIn(Lower(w), ys) && cutBefore.at(x).contains(Initial(Lower(ts[i + 1])))) { w = x; break; } }
      }
      if (auto t = tails.find(Lower(w)); i && t != tails.end()) { if (std::string e = TailFor(t->second, ts[i - 1]); !e.empty()) { out += e; continue; } }  //puti na: puting
      bool on = out.empty() || out.back() == '\'' || w[0] == '-' || (i && onto.contains(Lower(ts[i - 1])));
      if (i && !on && dashed.contains({Lower(ts[i - 1]), Lower(ts[i])})) { out += "-"; on = true; }
      if (unspaced && !out.empty() && !(std::isalnum((unsigned char)out.back()) && std::isalnum((unsigned char)w[0]))) { on = true; }
      out += (on ? "" : " ") + w;
    }
    return out;
  }
  /* A word's place in a meaning, not just the word: while reading and saying, leaf i stands as \x04i, a symbol of its own,
     so two dogs are told apart (which token, which form); Bare is the word itself */
  inline static const std::vector<uint32_t>* places = nullptr;
  struct Placing { const std::vector<uint32_t>* was = places; Placing(const std::vector<uint32_t>& p) { places = &p; } ~Placing() { places = was; } };
  static uint32_t PlaceSym(int i) { return MkTag("\x04" + std::to_string(i)); }
  static inline std::vector<int> placeOf;  //by term: 0 not looked at, 1 no place, else its number + 2
  static inline std::map<uint32_t, uint32_t> ownerOf;
  static inline std::map<uint32_t, std::string> sortOf;
  static inline const bool FORGETS = (terms.forgets.push_back([](uint32_t at) {  //Term.h LETTING TERMS GO
    if (placeOf.size() > at) { placeOf.resize(at); }
    ForgetFrom(ownerOf, at, true);
    ForgetFrom(sortOf, at);
  }), true);
  static int PlaceOf(uint32_t t) {
    t = First(t);
    if (!places) { return -1; }
    //static std::vector<int> known;  //by term, which never changes: 0 not looked at, 1 no place, else its number + 2
    std::vector<int>& known = placeOf;
    if (t < known.size() && known[t]) { return known[t] - 2; }
    const Term& x = terms.Get(t);
    const std::string& n = syms.Name(x.v);
    int i = x.k == TK::Sym && !x.s && n.starts_with("\x04") ? std::stoi(n.substr(1)) : -1;
    if (t >= known.size()) { known.resize(t + t / 2 + 1024); }
    known[t] = i + 2;
    return i;
  }
  static uint32_t Bare(uint32_t t) { int i = PlaceOf(t); return i < 0 ? First(t) : (*places)[i]; }
  static uint32_t BareAll(uint32_t t) { return Constructions::Map(t, [](uint32_t s) { return AsMany(Bare(s), s); }); }  //another girl stays another (Term.h SECOND REFERENTS)
  static uint32_t Placed(uint32_t t, std::vector<uint32_t>& at) {  //t with its words as places; at: which word each is (every leaf counts one)
    const Term& x = terms.Get(t);
    if (x.k != TK::App) { at.push_back(First(t)); return ClassOf(t).empty() ? t : AsMany(PlaceSym(at.size() - 1), t); }
    std::vector<uint32_t> a;
    for (uint32_t k : x.args) { a.push_back(Placed(k, at)); }
    return MkApp(a[0], std::vector<uint32_t>(a.begin() + 1, a.end()));
  }
  static uint32_t Head(uint32_t t) { const Term& x = terms.Get(t); return x.k == TK::App ? x.args[0] : t; }
  static bool Leaf(uint32_t t) { return terms.Get(t).k == TK::Sym; }
  static bool IsGap(uint32_t t) { t = Bare(t); const Term& x = terms.Get(t); return x.k == TK::Sym && x.v == SYM_GAP; }
  static std::string Tag(uint32_t t) {  //PAST, QUESTION ..., "" if t isn't one
    t = Bare(t);
    const Term& x = terms.Get(t);
    std::string n = x.k == TK::Sym && !x.s ? syms.Name(x.v) : "";
    return !n.empty() && std::ranges::all_of(n, [](unsigned char c) { return std::isupper(c); }) ? n : "";
  }
  static bool Name(uint32_t t) { t = Bare(t); const Term& x = terms.Get(t); return x.k == TK::Sym && !x.s && x.v != SYM_GAP && Tag(t).empty(); }  //John*, 3
  static std::string Plain(uint32_t t) { t = Bare(t); std::string n = syms.Name(terms.Get(t).v); Unstar(n); return n; }
  static bool Asks(uint32_t t) {  //is there a question word in t?
    t = Bare(t);
    if (t == ABOUT || t == WHO) { return false; }
    const Term& x = terms.Get(t);
    if (x.k == TK::Sym) { return x.s && (Speaker::IsClass(t, "wh") || Speaker::HasType(t, "adverb.wh")); }
    return std::ranges::any_of(x.args, [](uint32_t a) { return Asks(a); });
  }
  static bool AsksHere(uint32_t t) {  //not in a clause within it (the wolf that sang)
    const Term& x = terms.Get(t);
    if (x.k == TK::Sym) { return Asks(t); }
    return std::ranges::any_of(x.args, [](uint32_t a) { return !Clausal(a) && AsksHere(a); });
  }
  static bool Clausal(uint32_t t) { std::string k = KindOf(t); return k == "event" || k == "statement" || k == "question" || k == "command"; }
  /* Tags said by several words are words that change too (a, ont, ai: past; est, sont: with going): their class is their
     own, =PAST. Which are, is each language's (Formed) */
  inline static const std::set<std::string>* formed = nullptr;
  struct Forming { const std::set<std::string>* was = formed; Forming(const std::set<std::string>& f) { formed = &f; } ~Forming() { formed = was; } };
  struct Form1 { std::string word; Feats at; std::string form; };  //the third person future of aller is ira: aller, {tense FUTURE}, ira
  //struct Form1 { std::string word, feat, value, form; };
  std::set<std::string> formedTags;
  inline static const std::string HELPS = "\x06";  //among a tense's words: they're its clause's helper (HELPERS)
  static bool When(const std::string& g) { return g == "PAST" || g == "PRESENT" || g == "FUTURE"; }
  static bool Helped() { return formed && formed->contains("TENSE"); }
  //The word whose forms t's are: of a helper one, whatever the tense (du: sees, and with ikusiko will see)
  static uint32_t FormWord(uint32_t t) { return Helped() && When(Tag(t)) ? MkTag("PRESENT") : Bare(t); }
  static constexpr size_t MANY_ONE = 4;  //so many words for a tag are one's forms
  inline static const std::string ONE = "\x05";  //among a tag's words in Links: they're one that changes (found as a family), not each its own (le, mei: past, not past)
  static std::set<std::string> FormedOf(const Links& links) {
    std::set<std::string> out;
    for (auto& [m, ws] : links) { if (ws.contains(ONE) && !Tag(m).empty()) { out.insert(Tag(m)); } }
    for (auto& [m, ws] : links) { if (ws.contains(HELPS)) { out.insert("TENSE"); } }  //one word for them all (HELPERS)
    return out;
  }
  //The class of words t is one of, as a slot's kind; "" for what's always its own word (a tense, not)
  /* The class of a word is asked for over and over while fitting and reading, when the dictionary stays as it is: kept
     for as long as one of these is there */
  struct Keeping { static inline int deep = 0; static inline const std::set<std::string>* of = nullptr; static inline std::unordered_map<uint32_t, std::string> had; Keeping() { if (!deep++) { had.clear(); } } ~Keeping() { deep--; } };
  static inline const bool FORGET_HAD = (terms.forgets.push_back([](uint32_t at) { ForgetFrom(Keeping::had, at); }), true);
  static std::string ClassOf(uint32_t t) {
    t = Bare(t);
    if (!Keeping::deep) { return ClassOnce(t); }
    if (Keeping::of != formed) { Keeping::had.clear(); Keeping::of = formed; }
    auto it = Keeping::had.find(t);
    return it != Keeping::had.end() ? it->second : Keeping::had[t] = ClassOnce(t);
  }
  static std::string ClassOnce(uint32_t t) {
    if (formed) { if (std::string g = Tag(t); !g.empty() && formed->contains(g)) { return Helped() && When(g) ? "=TENSE" : "=" + g; } }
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
    const Term& x = terms.Get(t);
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

  /******************** FEATURES ***********************/
  /* What's true where a word stands, for its form to go by (Forms.h picks which matter): GIVEN, as meanings are, and wide
     enough for the changes languages make:
       num, det    a noun's: PLURAL, the, a ("" none); its adjectives' and determiner's too
       role        what it is in what happens: subj, obj, obj2, pred, owner, or the preposition it's under
       tense, neg, mood    a verb's: PRESENT, PAST, COMMAND ...; not; QUESTION
       person, num, ctrl   a verb's subject: 1, 2 (3 is ""), its number, and its noun
       who                 person, where that noun is one (Arabic's plurals of things go as one she)
       obj                 a pronoun a verb is done to
       ctrl                the noun an adjective or determiner goes with; gen is the class that noun is found to be of (GENDER)
     open: t is a part of something not known yet: what's outside it is "?" */
  struct Noun { uint32_t word = 0; std::string num; };
  static Noun HeadNoun(uint32_t t) {
    const Term& x = terms.Get(t);
    if (x.k != TK::App) { return {Bare(t), ClassOf(t) == "thing" ? Person(t).second : ""}; }
    uint32_t h = x.args[0];
    std::string g = Tag(h), c = Leaf(h) ? ClassOf(h) : KindOf(h);
    if (g == "PLURAL") { return {HeadNoun(x.args[1]).word, "PLURAL"}; }
    if (g == "POSSESSIVE" && x.args.size() == 3) { return HeadNoun(x.args[2]); }
    if (c == "conjunction") { return {x.args.size() > 1 ? HeadNoun(x.args[1]).word : 0, "PLURAL"}; }  //PROBLEM: by the first of them (nama alwalad walbint); French has masculine if any is
    return x.args.size() > 1 ? HeadNoun(x.args[1]) : Noun{};
  }
  //A pronoun's person (1, 2, "" the third or none) and number
  static std::pair<std::string, std::string> Person(uint32_t t) {
    uint32_t n = Speaker::NodeOf(Bare(t));
    if (!n) { return {"", ""}; }
    static const std::map<std::string, std::pair<std::string, std::string>> of = {{"me", {"1", ""}}, {"you", {"2", ""}}, {"us", {"1", "PLURAL"}}, {"them", {"", "PLURAL"}}};
    for (auto& [k, p] : of) { if (Core::Find(tree, k, "") == n) { return p; } }
    return {"", ""};
  }
  static uint32_t OwnerOf(uint32_t t) {  //his: him, 0 if it's no such word
    std::map<uint32_t, uint32_t>& of = ownerOf;
    uint32_t w = Bare(t);
    if (auto it = of.find(w); it != of.end()) { return it->second; }
    uint32_t n = Leaf(w) && ClassOf(w) == "determiner" ? Speaker::NodeOf(w) : 0, is = 0;
    if (const Prop* o = n ? tree.PropOf(n, "owner") : nullptr; o && !o->words.empty()) { if (uint32_t p = Core::Find(tree, o->words[0], "")) { is = Parser::WordOfNode(p); } }
    return of[w] = is;
  }
  static bool Pronoun(uint32_t t) { return Leaf(t) && Speaker::NodeOf(Bare(t)) && IsPronoun(Speaker::NodeOf(Bare(t))); }
  static uint32_t SubjectOf(uint32_t t) {  //who does what t says is done
    const Term& x = terms.Get(t);
    if (x.k != TK::App || x.args.size() < 2) { return 0; }
    return Leaf(x.args[0]) && ClassOf(x.args[0]) == "verb" ? x.args[1] : SubjectOf(x.args[1]);
  }
  static uint32_t VerbOf(uint32_t t) {  //what t says is done
    const Term& x = terms.Get(t);
    if (x.k != TK::App || x.args.size() < 2) { return 0; }
    return Leaf(x.args[0]) && ClassOf(x.args[0]) == "verb" ? Bare(x.args[0]) : VerbOf(x.args[1]);
  }
  static uint32_t VerbIn(uint32_t t) {  //the verb of the clause in t's: I want to see: seeing
    const Term& x = terms.Get(t);
    if (x.k != TK::App) { return 0; }
    if (Leaf(x.args[0]) && ClassOf(x.args[0]) == "verb") { return x.args.size() > 2 ? VerbOf(x.args[2]) : 0; }
    return x.args.size() > 1 ? VerbIn(x.args[1]) : 0;
  }
  /* Verbs that take other words for a tense than most do (est allé, a couru): those none of whose words are any most verbs
     take. The feature verb is then 1 for them */
  std::map<std::string, std::set<uint32_t>> apart;  //=PAST: going, coming
  void VerbsApart(const std::string& cls, const Forms& fm) {
    std::map<uint32_t, std::set<std::string>> by;
    std::map<std::string, std::set<uint32_t>> with;
    for (const Forms::Seen& s : fm.seen) { const std::string& v = s.at.at("verb"); if (v.size() > 1) { uint32_t id = std::stoul(v.substr(1)); by[id].insert(s.form); with[s.form].insert(id); } }
    apart[cls].clear();
    if (with.empty()) { return; }
    std::set<std::string> most = {std::ranges::max_element(with, {}, [](const auto& p) { return p.second.size(); })->first};
    for (bool more = true; more;) {  //what those verbs take too
      more = false;
      for (auto& [w, vs] : with) {
        if (most.contains(w)) { continue; }
        int in = 0;
        for (uint32_t v : vs) { in += std::ranges::any_of(by[v], [&](const std::string& x) { return most.contains(x); }); }
        if (in * 2 > (int)vs.size()) { most.insert(w); more = true; }
      }
    }
    for (auto& [v, ws] : by) { if (std::ranges::none_of(ws, [&](const std::string& w) { return most.contains(w); })) { apart[cls].insert(v); } }
  }
  void Object(Feats& f) const {
    for (auto [of, to] : {std::pair{"onoun", "onto"}, std::pair{"inoun", "unto"}}) {  //alikisoma kitabu: the book, by its class, in the verb
      auto n = f.find(of);
      if (n == f.end()) { continue; }
      const bool more = n->second.ends_with("+");
      f[to] = n->second.empty() || n->second == "?" ? n->second : "~" + GenderOf(more ? n->second.substr(0, n->second.size() - 1) : n->second) + (more ? "+" : "");
    }  //the pomme que j'ai mangée: what's done to, said before its verb, by its gender and how many
    auto c = f.find("octrl");
    if (c == f.end() || c->second.empty()) { return; }
    bool many = c->second.back() == '+';
    f["obj"] = c->second == "?" ? "?" : "~" + GenderOf(many ? c->second.substr(0, c->second.size() - 1) : c->second) + (many ? "+" : "");
  }
  void Settle(Feats& f, uint32_t w) {  //the noun it goes with as its gender, its verb as whether it's one apart
    if (auto c = f.find("ctrl"); c != f.end()) { f["gen"] = GenderOf(c->second); }
    if (std::string& v = f["verb"]; v.starts_with("v")) { auto a = apart.find(Helped() ? "=TENSE" : ClassOf(w) == "verb" ? "=PAST" : ClassOf(w)); v = a != apart.end() && a->second.contains(std::stoul(v.substr(1))) ? "1" : ""; }
    Object(f);
  }
  /* A word said of someone may take a verb's endings, where no word says is: angilauqtuq, was big; illumiinngittut, are not
     in the house; and may be what a verb no word says is done to: puusiqaqtunga, I have a cat; imiqtunga, I drink water.
     Then it goes with the verbs (built), by who it's said of and when; a thing in a place, as a verb of that
     place. Taken so only if the verbs' parts say it (Change) */
  bool built = false;
  std::map<std::string, std::set<uint32_t>> builts;  //a form with a verb's endings: the words it's built on
  static uint32_t BuiltWord(uint32_t w, const Feats& f) {
    if (ClassOf(w) == "quality") { return Bare(w); }
    return MkApp(Bare(w), {MkTag(Choice::Of(f, "role") + "/" + Choice::Of(f, "num") + "/" + Choice::Of(f, "does"))});
  }
  static bool Builds(uint32_t w, const Feats& f) {  //could it be, here?
    if (Choice::Of(f, "isa") != "isa" || Number_(w)) { return false; }
    const std::string c = ClassOf(w);
    return c == "quality" ? Choice::Of(f, "role") == "pred" : c == "kind" && !Name(w);
  }
  Feats BuiltAt(Feats f) const {  //as a verb said of who it is
    for (const char* k : {"person", "num", "who"}) { f[k] = Choice::Of(f, "s" + std::string(k)); }
    f["gen"] = GenderOf(Choice::Of(f, "sctrl"));
    for (const char* k : {"obj", "onto", "unto", "onoun", "inoun", "octrl", "with", "acts", "verb"}) { f[k] = ""; }
    return f;
  }
  //Word w's forms where f holds, w and f as they know it; none if nothing's known of its forms
  Forms* FormsOf(uint32_t& w, Feats& f) {
    const bool b = built && Builds(w, f);
    if (b) { w = BuiltWord(w, f); f = BuiltAt(f); }
    auto fm = forms.find(b ? (own_.contains(w) ? "verb of its own" : "verb") : FormsAs(w));
    if (!b) { w = FormWord(w); }
    return fm == forms.end() || fm->second.feats.empty() || !fm->second.had.contains(w) ? nullptr : &fm->second;
  }
  std::set<uint32_t> own_;  //verbs not made of parts as the others are (Parts.h: ni, yuko, alikuwa): what tells their forms apart is their own
  std::string FormsAs(uint32_t t) const { return Number_(t) ? "number" : own_.contains(t) && ClassOf(t) == "verb" ? "verb of its own" : ClassOf(t); }  //whose forms go together: dva, dve go by the noun, on, yego by what he does
  static bool Live(uint32_t noun) { uint32_t n = noun ? Speaker::NodeOf(noun) : 0; return n && (Pronoun(noun) || tree.IsAnc(n, CORE(person)) || tree.IsAnc(n, CORE(animal))); }  //a person or an animal
  static bool Number_(uint32_t t) { return Leaf(t) && Name(t) && std::isdigit((unsigned char)Plain(t)[0]); }
  /* What sort of helper a verb takes, by the verb and whether it's going on: irakurri du, he read it, with who does it in
     one form (mutilak); etorri da and irakurtzen ari da, he came, he's reading, in another (mutila) (VerbsApart) */
  static std::string Doing(uint32_t v, const std::string& asp) { return asp == "?" ? "?" : "v" + std::to_string(v * 2 + !asp.empty()); }
  static std::string WhomOf(uint32_t o) {  //me: 1, the dogs: 3+
    if (BareAll(o) == ABOUT) { return "?"; }
    auto [p, n] = Leaf(o) ? Person(o) : std::pair<std::string, std::string>();
    if (n.empty() && p.empty()) { n = HeadNoun(o).num; }
    return (p.empty() ? "3" : p) + (n == "PLURAL" ? "+" : n == "?" ? "?" : "");
  }
  //Whom it's done to and to whom, by person and number: a helper may go by all of them (Basque dizkidate: they, them, to me)
  static void Whom(uint32_t t, Feats& f) {
    const Term& x = terms.Get(t);
    if (x.k != TK::App) { return; }
    if (!Leaf(x.args[0]) || ClassOf(x.args[0]) != "verb") { if (Tag(x.args[0]) == "PROGRESSIVE") { f["asp"] = "PROGRESSIVE"; } if (x.args.size() > 1) { Whom(x.args[1], f); } return; }
    const std::string k = x.args.size() > 2 ? KindOf(x.args[2]) : "";
    const bool being = Speaker::NodeOf(Bare(x.args[0])) == CORE(being);
    if (being) { f["with"] = k == "phrase" || (x.args.size() > 2 && IsGap(x.args[2])) ? "phrase" : ""; return; }  //dago, daude: is somewhere
    if (x.args.size() > 2 && k != "event" && k != "phrase") { f["whom"] = WhomOf(x.args[2]); }
    for (size_t i = 2; i < x.args.size(); i++) { if (KindOf(x.args[i]) == "phrase" && terms.Get(x.args[i]).args.size() == 2) { f["tow"] = WhomOf(terms.Get(x.args[i]).args[1]); } }
  }
  /* What's done, for who does it and to what: to a thing that's known (angutiup qimmiq takujanga: the man, the dog), to
     one that isn't (angut qimmirmik takujuq), given to someone; each may have the others in a form of their own */
  static std::string Acts(const Term& x) {
    if (x.args.size() < 3 || Speaker::NodeOf(Bare(x.args[0])) == CORE(being)) { return ""; }
    const std::string k = KindOf(x.args[2]);
    if (k == "quality" || k == "event" || k == "phrase") { return ""; }
    if (x.args.size() > 3) { const Term& to = terms.Get(x.args[3]); if (to.k == TK::App && to.args.size() == 2) { return "gives"; } }
    if (Leaf(x.args[2]) && Asks(x.args[2])) { return "what"; }  //ano ang binili ng guro: as of a known thing there, as of any in Inuktitut
    if (IsGap(x.args[2]) || BareAll(x.args[2]) == ABOUT || Definite(x.args[2]) == "def" || (Leaf(x.args[2]) && Pronoun(x.args[2]))) { return "known"; }
    const std::string own = "some " + std::to_string(Bare(x.args[0]));
    return formed && formed->contains(own) ? own : "some";
  }
  static void Walk(uint32_t t, Feats f, std::map<int, Feats>& out) {
    const Term& x = terms.Get(t);
    auto noun = [](Feats& f, uint32_t of) {  //an adjective or determiner goes with a noun
      Noun n = HeadNoun(of);
      f["who"] = n.word && Speaker::NodeOf(n.word) && (Pronoun(n.word) || tree.IsAnc(Speaker::NodeOf(n.word), CORE(person))) ? "person" : "";
      f["live"] = Live(n.word) ? "live" : "";
      f["ctrl"] = n.word && (!Pronoun(n.word) || Person(n.word).first.empty()) ? std::to_string(n.word) : "";
      return n;
    };
    auto agree = [&](Feats& f, uint32_t s) {  //a verb with its subject
      if (!s) { return; }
      f["num"] = noun(f, s).num;
      f["person"] = Leaf(s) ? Person(s).first : "";
      if (s == WHO && f["role"] == "?") { f["num"] = f["person"] = f["who"] = "?"; }  //who wants to, not known yet
      if (const Term& y = terms.Get(s); y.k == TK::App && Leaf(y.args[0]) && ClassOf(y.args[0]) == "conjunction") { f["who"] = "pair"; }  //the dog and the cat: more than one, but not as the dogs are
      f["pro"] = (Leaf(s) && Pronoun(s)) || s == ABOUT || std::to_string(BareAll(s)) == f["of"] ? "pro" : "";  //they ran, the men that ran: some verbs agree more with those than with the men
    };
    if (x.k != TK::App) {
      if (int i = PlaceOf(t); i >= 0) { out[i] = f; }
      return;
    }
    uint32_t h = x.args[0], a = x.args.size() > 1 ? x.args[1] : 0;
    std::string g = Tag(h), c = Leaf(h) ? ClassOf(h) : KindOf(h);
    auto thing = [&](uint32_t s, const std::string& role) { Feats n = f; if (role == "owner") { n["isa"] = ""; } n["role"] = role; n["num"] = n["det"] = n["count"] = n["few"] = n["adj"] = ""; Walk(s, n, out); };
    if (!g.empty() && Leaf(h) && !ClassOf(h).empty()) {  //=PAST: ont, by its subject; est, by its verb
      Feats m = f;
      uint32_t s = SubjectOf(a);
      agree(m, s);
      if (g == "POSSESSIVE" && x.args.size() == 3) { m["person"] = m["pro"] = ""; m["num"] = noun(m, x.args[2]).num; }  //kitabu cha, miti ya: of, by what's owned
      if (Tag(Head(a)) == "PERFECT") { m["mood"] = "PERFECT"; }  //avait mangé
      if (uint32_t v = VerbOf(a)) { m["verb"] = "v" + std::to_string(v); }
      if (Helped() && When(g)) {
        m["tense"] = g;
        Whom(a, m);
        if (uint32_t v = VerbOf(a)) { m["verb"] = Doing(v, m["asp"]); }
      }
      Walk(h, m, out);
    }
    if (g == "QUESTION") { f["mood"] = g; }
    else if (g == "COMMAND" || g == "PRESENT" || g == "PAST" || g == "FUTURE") { f["tense"] = g; f["aux"] = PlaceOf(h) >= 0 ? "aux" : ""; }  //a couru, courait: is a word of its own saying the past?
    else if (g == "PLURAL") { f["num"] = g; }
    else if (g == "PROSPECTIVE") { if (PlaceOf(h) >= 0) { f["tense"] = "modal"; f["aux"] = ""; } else { f["asp"] = g; } }  //va manger, is going to eat: eat as after a modal
    else if (g == "PROGRESSIVE") { f["asp"] = g; }  //yel, was eating; syel, ate
    else if (g == "PERFECT" && f["tense"] == "modal") { f["tense"] = "PAST"; f["aux"] = "aux"; }  //would have eaten: eaten as in has eaten
    else if (g == "POSSESSIVE" && x.args.size() == 3) {
      thing(a, "owner");
      f["det"] = HeadNoun(a).num.empty() ? "of" : "of+";  //surusinga, surusingat: his boy, their boy
      Walk(x.args[2], f, out);
      return;
    }
    else if (Leaf(h) && Speaker::NodeOf(Bare(h)) == CORE(not_)) { f["neg"] = "not"; }
    else if (c == "modal") {
      Feats m = f;
      agree(m, SubjectOf(a));
      Walk(h, m, out);
      f["tense"] = PlaceOf(h) >= 0 ? "modal" : TermStr(Bare(h));  //mangerait: by the verb alone
      f["aux"] = "";
    } else if (c == "verb") {
      Feats v = f;
      agree(v, a);
      v["obj"] = x.args.size() > 2 && Pronoun(x.args[2]) ? TermStr(Bare(x.args[2])) : "";
      if (x.args.size() > 2 && !IsGap(x.args[2])) { std::string k = KindOf(x.args[2]); v["with"] = k == "quality" ? "quality " + (Leaf(x.args[2]) ? Sort(x.args[2]) : "") : k == "phrase" ? k : "thing"; }  //hen da, shi hei de, shi yi ge nanren: is, by what it's said to be
      v["onoun"] = v["inoun"] = "";
      auto known = [&](uint32_t o) -> std::string { Noun n = HeadNoun(o); return n.word && !IsGap(o) && !(Leaf(o) && Pronoun(o)) && BareAll(o) != ABOUT && Definite(o) == "def" ? std::to_string(n.word) + (n.num == "PLURAL" ? "+" : "") : ""; };
      if (x.args.size() > 2 && KindOf(x.args[2]) != "quality" && KindOf(x.args[2]) != "event" && KindOf(x.args[2]) != "phrase") { v["onoun"] = known(x.args[2]); }
      if (x.args.size() > 3) { const Term& to = terms.Get(x.args[3]); if (to.k == TK::App && to.args.size() == 2) { v["inoun"] = known(to.args[1]); } }  //alimpa msichana kitabu: to her
      if (f["aux"] == "aux") {  //est allée, que j'ai vue: what goes with a tense's own word agrees too, as its verb has it
        if (f["tense"] == "PAST") { v["verb"] = "v" + std::to_string(Bare(h)); }
      }
      {  //the house that he saw (it): as gender has it, whatever says the tense
        if (uint32_t o = x.args.size() > 2 ? BareAll(x.args[2]) : 0; o && (o == ABOUT || std::to_string(o) == f["of"])) { Noun n = HeadNoun(o); v["octrl"] = o == ABOUT ? "?" : n.word ? std::to_string(n.word) + (n.num == "PLURAL" ? "+" : "") : ""; }
      }
      Walk(h, v, out);
      if (!Helped()) { f["acts"] = Acts(x); }
      f["isa"] = "";
      auto of = [&](Feats& q) {  //said of a: whoever that is
        Feats s = f;
        agree(s, a);
        for (const char* k : {"person", "num", "who", "ctrl"}) { q["s" + std::string(k)] = s[k]; }
        q["isa"] = "isa";
        q["does"] = Speaker::NodeOf(Bare(h)) == CORE(being) ? "" : TermStr(Bare(h));
      };
      for (size_t i = 1; i < x.args.size(); i++) {
        if (i == 2 && KindOf(x.args[i]) == "quality") {  //the dog is big: big goes with the dog
          Feats q = f;
          q["num"] = noun(q, a).num;
          q["role"] = "pred";
          q["det"] = "";
          if (Speaker::NodeOf(Bare(h)) == CORE(being)) { of(q); }
          Walk(x.args[i], q, out);
        } else if (KindOf(x.args[i]) == "event") {  //I want to see: when is wanting's, not seeing's
          Feats e = f;
          if (PlaceOf(h) < 0 && Leaf(h) && x.args.size() > 2) {  //nirijumalauqtuq: no word says wanting, so eating says it, and when, and who
            e["inside"] = TermStr(Bare(h));
            Walk(x.args[i], e, out);
            continue;
          }
          e["tense"] = "modal";
          e["neg"] = e["mood"] = e["aux"] = "";
          Walk(x.args[i], e, out);
        } else {
          f["said"] = i > 1 && Speaker::NodeOf(Bare(h)) == CORE(being) ? "said" : "";  //evdeydi: was in the house, the was on what's said of who's there
          if (Helped()) { f["verb"] = i == 1 ? Doing(Bare(h), f["asp"]) : ""; }  //mutilak ikusi du, mutila etorri da: who does it, by what sort of verb
          f["isa"] = "";
          if (i == 2 && (Speaker::NodeOf(Bare(h)) == CORE(being) || PlaceOf(h) < 0)) { of(f); }
          thing(x.args[i], i == 1 ? "subj" : Speaker::NodeOf(Bare(h)) == CORE(being) ? "pred" : i == 2 ? "obj" : "obj2");
        }
      }
      return;
    } else if (c == "preposition") {
      Walk(h, f, out);
      if (x.args.size() == 3) { Walk(a, f, out); thing(x.args[2], TermStr(Bare(h))); } else { thing(a, TermStr(Bare(h))); }
      return;
    } else if (c == "determiner" || c == "quality") {
      if (c == "determiner") { f["det"] = TermStr(Bare(h)); }
      if (f["num"] != "?" || HeadNoun(a).num == "PLURAL") { std::string n = HeadNoun(a).num; f["num"] = n.empty() ? f["num"] : n; }
      if (c == "determiner" && f["num"] == "?") { f["num"] = ""; }
      Feats d = f;
      noun(d, a);
      Walk(h, d, out);
      if (c == "quality" && Helped()) { f["adj"] = "adj"; }  //gizon handiak: its ending is on what's last
      if (c == "determiner") { f["num"] = ""; }  //PLURAL in it says so again
      Walk(a, f, out);
      return;
    }
    if (x.args.size() == 2 && Number_(h)) {  //two dogs: kalban, in a form of its own; three goes with its noun as a quality does (thalath qitat)
      Feats d = f;
      noun(d, a);
      Walk(h, d, out);
      f["count"] = Plain(h) == "2" ? "2" : "more";
      f["few"] = Plain(h).size() == 1 && Plain(h)[0] < '5' ? "few" : "many";  //dve koshki, pyat' koshek
      Walk(a, f, out);
      return;
    }
    if (x.args.size() == 3 && Clausal(x.args[2])) {  //that(the flower, I saw it)
      Feats r = f;
      r["of"] = std::to_string(BareAll(a));
      const uint32_t sb = SubjectOf(x.args[2]);
      r["inrel"] = !sb ? "" : sb == ABOUT || BareAll(sb) == BareAll(a) ? "S" : "O";  //uyuyan köpek; kadının gördüğü köpek: what's missing in it
      Walk(h, f, out);
      Walk(a, f, out);
      Walk(x.args[2], r, out);
      return;
    }
    bool own = !g.empty() && Leaf(h) && !ClassOf(h).empty();  //walked above, with its subject
    for (size_t i = own || c == "modal"; i < x.args.size(); i++) { Walk(x.args[i], f, out); }
  }
  static std::map<int, Feats> Around(uint32_t t, bool open) {
    std::map<int, Feats> out;
    Feats f;
    for (const char* k : {"num", "det", "role", "tense", "neg", "mood", "person", "obj", "pro", "count", "asp", "few", "inrel", "said", "acts", "isa", "inside"}) { f[k] = open ? "?" : ""; }
    f["verb"] = f["aux"] = "";
    if (Helped()) { for (const char* k : {"whom", "tow", "with", "adj"}) { f[k] = ""; } if (open) { f["verb"] = "?"; } }
    Walk(t, f, out);
    return out;
  }

  /******************** GENDER ***********************/
  /* Classes of nouns, by the forms of what goes with them: two nouns are of one class where the same word takes the same
     form for both in the same cell, and of two where it takes another (le chien noir, la maison noire). What the classes
     are called, or that he and she are of some, isn't known: only which go together. A noun no lesson tells of is put
     with those that end as it does (-a), else with the most */
  std::map<std::string, Forms> forms;  //class of words: how they change
  std::map<uint32_t, int> gender;      //noun: 1, 2, ...; empty: the language has none
  std::map<std::string, std::map<int, int>> endings;  //a noun's last letter: classes
  std::string GenderOf(const std::string& ctrl) const {
    if (gender.empty() || ctrl.empty()) { return ""; }
    uint32_t n = std::stoul(ctrl);
    if (auto it = gender.find(n); it != gender.end()) { return std::to_string(it->second); }
    std::map<int, int> all;
    for (auto& [w, g] : gender) { all[g]++; }
    if (auto it = saidAs.find(n); it != saidAs.end()) {
      if (auto e = endings.find(Forms::Last(it->second.begin()->first, 1)); e != endings.end()) {
        int sum = 0, best = 0, g = 0;
        for (auto& [k, c] : e->second) { sum += c; if (c > best) { best = c; g = k; } }
        if (best > 1 && best * 3 >= sum * 2) { return std::to_string(g); }
      }
    }
    return std::to_string(std::ranges::max_element(all, {}, [](const auto& p) { return p.second; })->first);
  }
  //Each noun's gender as its ending says, told one gender's the rest being the other's
  std::map<uint32_t, std::string> ByEnd() const {
    std::map<uint32_t, std::string> out;
    std::set<std::string> named;
    for (auto& [e, g] : nounEnds) { named.insert(g); }
    for (auto& [m, ws] : saidAs) {
      if (ClassOf(m) != "kind" || Name(m) || ws.empty()) { continue; }
      const std::string w = std::ranges::max_element(ws, {}, [](const auto& p) { return p.second; })->first;
      std::string g;
      size_t most = 0;
      for (auto& [e, is] : nounEnds) { if (w.size() > e.size() && w.ends_with(e) && e.size() > most) { most = e.size(); g = is; } }
      if (g.empty() && named.size() == 1) { g = *named.begin() == "feminine" ? "masculine" : "feminine"; }
      if (!g.empty()) { out[m] = g; }
    }
    return out;
  }
  static constexpr int ALONE = 40;  //verbs seen done to no one, to go by those only
  void Genders() {
    std::map<std::pair<uint32_t, uint32_t>, std::pair<int, int>> tell;  //two nouns: times the same, times not
    for (auto& [cls, fm] : forms) {
      //A verb may go by what it's done to as well (alikisoma, aliisoma), whose class isn't known yet: those done to no one tell best
      auto alone = [&](const Forms::Seen& x) { return Choice::Of(x.at, "with").empty() || Choice::Of(x.at, "with") == "phrase"; };
      bool some = cls == "verb" && std::ranges::count_if(fm.seen, alone) >= ALONE;
      if (some) {  //does it? One verb said of one noun, all else alike, in more forms than one
        std::map<std::tuple<uint32_t, std::string, Forms::Cell>, std::map<std::string, int>> each;
        for (const Forms::Seen& s : fm.seen) { if (!alone(s)) { Forms::Cell cell = fm.Whole(s.at); for (const char* k : {"num", "tense", "asp", "neg"}) { cell.push_back(Choice::Of(s.at, k)); } each[{s.word, s.at.at("ctrl"), cell}][s.form]++; } }
        int all = 0, off = 0;
        for (auto& [k, fs] : each) { int n = 0, most = 0; for (auto& [f, c] : fs) { n += c; most = std::max(most, c); } if (n > 1) { all += n; off += n - most; } }
        some = off * 8 > all;
      }
      std::map<std::pair<uint32_t, Forms::Cell>, std::map<std::string, std::set<uint32_t>>> g;
      for (const Forms::Seen& s : fm.seen) {
        const std::string& c = s.at.at("ctrl");
        if (c.empty() || (some && !alone(s))) { continue; }
        Feats at = s.at;
        bool one = at["num"].empty();
        if (one) { at["who"] = ""; }  //one noun shows its gender plainest: many may all go alike, or as people or things
        Forms::Cell cell = fm.CellOf(at);
        cell.push_back(at["num"]);
        g[{s.word, cell}][fm.match.Deep(s.form)].insert(std::stoul(c));
      }
      std::set<uint32_t> tells;  //words that change so
      for (auto& [k, fs] : g) { if (fs.size() > 1) { tells.insert(k.first); } }
      for (auto& [k, fs] : g) {
        if (!tells.contains(k.first)) { continue; }
        for (auto& [f1, n1] : fs) { for (auto& [f2, n2] : fs) { for (uint32_t a : n1) { for (uint32_t b : n2) { if (a != b) { (f1 == f2 ? tell[{a, b}].first : tell[{a, b}].second) += k.second.back().empty() ? 3 : 1; } } } } }
      }
    }
    if (!nounEnds.empty()) {  //nouns that end in a are feminine: of those no lesson tells of
      std::set<uint32_t> shown;
      for (auto& [p, n] : tell) { shown.insert(p.first); }
      const std::map<uint32_t, std::string> by = ByEnd();
      for (auto& [a, g1] : by) {
        for (auto& [b, g2] : by) {
          if (a == b || (shown.contains(a) && shown.contains(b))) { continue; }
          auto& t = tell[{a, b}];
          (g1 == g2 ? t.first : t.second)++;
        }
      }
    }
    for (auto& [w1, g1] : toldGender) {  //gata is feminine
      for (auto& [w2, g2] : toldGender) {
        auto a = words.find(w1), b = words.find(w2);
        if (w1 == w2 || a == words.end() || b == words.end() || a->second.empty() || b->second.empty()) { continue; }
        auto& t = tell[{a->second.begin()->first, b->second.begin()->first}];
        (g1 == g2 ? t.first : t.second) += 5;
      }
      auto a = words.find(w1);  //and likely as those for people of one sex are
      if (a == words.end() || a->second.empty()) { continue; }
      for (auto& [m, ws] : saidAs) {
        uint32_t n = ClassOf(m) == "kind" ? Speaker::NodeOf(m) : 0, me = a->second.begin()->first;
        bool f = n && tree.Is(n, CORE(female)), man = n && tree.Is(n, CORE(male));
        if (m == me || f == man) { continue; }
        for (auto k : {std::pair{me, m}, std::pair{m, me}}) { (f == (g1 == "feminine") ? tell[k].first : tell[k].second) += 2; }
      }
    }
    gender.clear();
    endings.clear();
    std::set<uint32_t> left;
    for (auto& [p, n] : tell) { left.insert(p.first); }
    int classes = 0;
    while (!left.empty()) {
      uint32_t next = 0;
      int most = -1;
      for (uint32_t n : left) {  //the one most is known of, by those already placed first
        int k = 0;
        for (auto it = tell.lower_bound({n, 0}); it != tell.end() && it->first.first == n; ++it) { k += (it->second.first + it->second.second) * (gender.contains(it->first.second) ? 100 : 1); }
        if (k > most) { most = k; next = n; }
      }
      left.erase(next);
      std::map<int, std::pair<int, int>> by;
      for (auto it = tell.lower_bound({next, 0}); it != tell.end() && it->first.first == next; ++it) {
        if (auto g = gender.find(it->first.second); g != gender.end()) { by[g->second].first += it->second.first; by[g->second].second += it->second.second; }
      }
      int best = 0, top = -1;
      for (int c = 1; c <= classes; c++) {
        auto [same, not_] = by[c];
        if (not_ * 3 > same && not_) { continue; }
        if (same - not_ > top) { top = same - not_; best = c; }
      }
      gender[next] = best ? best : ++classes;
    }
    std::map<int, int> size;
    for (auto& [n, g] : gender) { size[g]++; }
    for (auto& [n, g] : gender) {  //a class of one, beside real ones, is a mistake in some lesson: the noun goes where it fits best
      if (size[g] > 1 || std::ranges::count_if(size, [](const auto& p) { return p.second > 2; }) < 2) { continue; }
      std::map<int, int> by;
      for (auto it = tell.lower_bound({n, 0}); it != tell.end() && it->first.first == n; ++it) { if (int k = gender[it->first.second]; size[k] > 1) { by[k] += it->second.first - it->second.second; } }
      if (!by.empty()) { g = std::ranges::max_element(by, {}, [](const auto& p) { return p.second; })->first; }
    }
    if (classes < 2 || (classes > 4 && classes * 2 > (int)gender.size())) { gender.clear(); }  //each its own: none
    for (auto& [n, g] : gender) { if (auto it = saidAs.find(n); it != saidAs.end() && !Pronoun(n)) { endings[Forms::Last(it->second.begin()->first, 1)][g]++; } }
  }
  //How words change, from the lessons as the way chosen reads them
  std::map<std::pair<std::string, uint32_t>, std::pair<int, int>> saidBy;  //a tense, a verb: times a word said it, times the verb alone (il a mangé, il voulait)
  static std::string TenseOf(uint32_t t) {  //the first tag of a statement said in or by itself: PAST
    const Term& x = terms.Get(t);
    if (x.k != TK::App) { return ""; }
    std::string g = Leaf(x.args[0]) ? Tag(x.args[0]) : "";
    return g.empty() || g == "QUESTION" ? (x.args.size() > 1 ? TenseOf(x.args[1]) : "") : g;
  }
  static bool HasPlace(uint32_t t, const std::string& g) {  //is tag g in t a place (a word)?
    const Term& x = terms.Get(t);
    if (x.k != TK::App) { return PlaceOf(t) >= 0 && Tag(t) == g; }
    return std::ranges::any_of(x.args, [&](uint32_t a) { return HasPlace(a, g); });
  }
  /* To be, whose now is all its own (ni, yuko), may be as the others are in the past (alikuwa, vilikuwa): where so is
     learned from what's heard of it, and its forms there, whoever it's said of, are made as theirs are */
  void Regular(const Forms& fm, Forms& odd) const {
    static const std::vector<std::string> by = {"@S", "@O", "@I", "@T", "@N", "@R", "@M", "@V"};
    auto of = [](const Feats& at) { Feats f; for (const std::string& k : by) { f[k] = Forms::Whole1(at, k); } return f; };
    std::map<uint32_t, Choice> as;
    for (const Forms::Seen& s : odd.seen) {
      Feats f = of(s.at);
      const bool y = Parts::From(fm.parts.Form(s.word, f)) == fm.match.Deep(s.form);
      std::erase_if(f, [](const auto& p) { return p.first != "@T" && p.first != "@N"; });
      as[s.word].seen.push_back({f, y ? "yes" : "no"});
    }
    std::vector<Forms::Seen> more;
    for (auto& [w, c] : as) {
      c.Fit();
      std::map<std::string, const Feats*> who, when;  //whoever it's said of, in each time it's said in
      for (const Forms::Seen& s : odd.seen) {
        if (s.word != w) { continue; }
        Feats f = of(s.at);
        who.insert({f["@S"], &s.at});
        when.insert({f["@T"] + "|" + f["@N"], &s.at});
      }
      for (auto& [x, a] : who) {
        for (auto& [y, b] : when) {
          Feats at = *a;
          for (const char* k : {"tense", "asp", "neg", "mood", "aux"}) { at[k] = Choice::Of(*b, k); }
          const Feats f = of(at);
          if (c.P(f, "yes") < SO) { continue; }
          for (const char* what : {"", "phrase", "quality ", "quality color", "quality relative"}) {
            at["with"] = what;
            more.push_back({w, fm.match.Surface(Parts::From(fm.parts.Form(w, f))), at});
          }
        }
      }
    }
    odd.seen.insert(odd.seen.end(), more.begin(), more.end());
  }
  static constexpr float SO = 0.85f;
  Matching matching;  //letters that go by those before
  void Change(const Links& links, bool last = true) {  //last: not one more time, once what's doubtful is settled
    static const std::vector<std::string> every = {"num", "tense", "aux", "verb", "person", "gen", "who", "det", "role", "neg", "obj", "mood", "next", "pro", "count", "with", "asp", "few", "live", "inrel", "said", "acts"};
    static const std::vector<std::string> helper = {"tense", "num", "person", "whom", "tow", "verb", "with", "asp", "inrel", "neg"};
    own_.clear();
    gender.clear();
    std::erase_if(formedTags, [](const std::string& g) { return g.starts_with("some "); });
    std::map<uint32_t, std::map<uint32_t, std::map<std::string, int>>> doer;  //I, by the verb: ako, but wanting's ko (gusto ko ng libro, bumili ako ng libro)
    for (int pass = 0; pass < 2; pass++) {
    forms.clear();
    saidBy.clear();
    for (const Lesson& l : lessons) {
      if (aside.contains(&l)) { continue; }
      if (auto c = chosen.find(&l); c != chosen.end() && c->second.empty()) { continue; }  //DOUBTFUL
      Tree tr;
      Grow(l.term, tr);
      Align(l, links, tr);
      std::vector<uint32_t> at;
      uint32_t t = Placed(l.term, at);
      Placing p(at);
      t = Constructions::Map(t, [&](uint32_t s) -> uint32_t { int i = PlaceOf(s); return i >= 0 && (ClassOf(at[i])[0] == '=' || ClassOf(at[i]) == "modal" || ClassOf(at[i]) == "verb") && tr.n[tr.leaves[i]].tok < 0 ? at[i] : 0; });  //a tense no word says
      if (std::string g = TenseOf(t); formedTags.contains(g)) { if (uint32_t v = VerbOf(t)) { auto& n = saidBy[{g, v}]; (HasPlace(t, g) ? n.first : n.second)++; } }
      bool bare = false;  //its verb is said by no word
      for (size_t k = 0; k < at.size(); k++) { bare = bare || (at[k] == VerbOf(t) && links.contains(at[k]) && tr.n[tr.leaves[k]].tok < 0); }  //byl bol'shim: being has no word of its own at all, so byl is the past's
      for (auto& [i, f] : Around(t, false)) {
        if (Leaf(l.term) && ClassOf(l.term) == "verb") { f["tense"] = "modal"; }  //manger, to eat: as after a modal
        int tok = tr.n[tr.leaves[i]].tok;
        if (tok < 0 || (Name(at[i]) && !Number_(at[i]))) { continue; }
        if (ClassOf(at[i])[0] == '=' && bare) { continue; }  //j'avais deux chats: no word for having but avais, so it isn't only the past
        if (auto s = shorts.find(Lower(l.heard[tok])); s != shorts.end() && s->second.size() > 1) { continue; }  //l': le or la, not known which
        f.insert({"ctrl", ""});
        f["next"] = Next(l.heard, tok);
        f["after"] = After(l.heard, tok);
        if (!pass && f["acts"] == "some" && f["role"] == "subj" && Pronoun(at[i])) { doer[Bare(at[i])][Bare(VerbOf(t))][Lower(l.toks[tok])]++; }
        forms[FormsAs(at[i])].seen.push_back({FormWord(at[i]), Lower(l.toks[tok]), f});
      }
    }
    if (pass || Helped()) { break; }
    std::map<uint32_t, std::pair<int, int>> odd;  //a verb: times its doer is in another form than with most, times in all
    for (auto& [who, vs] : doer) {
      std::map<std::string, int> all;  //a form: the verbs it's mostly with
      auto top = [](const std::map<std::string, int>& m) { return std::ranges::max_element(m, {}, [](const auto& p) { return p.second; })->first; };
      for (auto& [v, m] : vs) { all[top(m)]++; }
      if (all.size() < 2) { continue; }
      const std::string usual = top(all);
      for (auto& [v, m] : vs) { for (auto& [w, n] : m) { odd[v].second += n; odd[v].first += w != usual ? n : 0; } }
    }
    bool any = false;
    for (auto& [v, n] : odd) { if (n.first >= OWN && n.first * 10 >= n.second * 8) { formedTags.insert("some " + std::to_string(v)); any = true; } }
    if (!any) { break; }
    }
    std::map<uint32_t, Feats> byOwn;  //what a noun's own forms go by besides: which it is, living or not
    for (auto& [cls, fm] : forms) { if (cls == "kind") { for (const Forms::Seen& s : fm.seen) { byOwn.insert({s.word, s.at}); } } }
    for (const Form1& t : toldForms) {  //the plural of omo is omini
      auto w = words.find(Lower(t.word));
      if (w == words.end() || w->second.empty()) { continue; }
      const uint32_t m = ToldOf(t);
      Feats f;
      for (const char* k : {"num", "det", "role", "tense", "neg", "mood", "person", "obj", "who", "ctrl", "verb", "aux", "pro", "count", "with", "asp", "few", "live", "inrel", "said", "acts", "after"}) { f[k] = ""; }
      if (ClassOf(m) == "verb") { f["tense"] = "PRESENT"; }
      std::vector<Forms::Seen>& seen = forms[FormsAs(m)].seen;
      if (!std::ranges::any_of(seen, [&](const Forms::Seen& s) { return s.word == m && s.form == Lower(t.word); })) { seen.push_back({m, Lower(t.word), f}); }  //aller = to go: what form it is, it knows
      //f[t.feat] = t.value;
      for (auto& [k, v] : t.at) { f[k] = v; }
      if (auto it = byOwn.find(m); it != byOwn.end()) { for (const char* k : {"ctrl", "live"}) { f[k] = it->second[k]; } }
      seen.push_back({m, Lower(t.form), f});
    }
    Paradigms();
    FormsTold();
    for (auto& [cls, fm] : forms) {
      if (!cls.starts_with("=")) { continue; }
      VerbsApart(cls, fm);
      if (cls == "=TENSE") { for (auto& [c2, f2] : forms) { if (c2[0] != '=') { for (Forms::Seen& s : f2.seen) { std::string& v = s.at["verb"]; v = v.size() > 1 && apart[cls].contains(std::stoul(v.substr(1))) ? "1" : ""; } } } }
      for (Forms::Seen& s : fm.seen) { std::string& v = s.at["verb"]; v = v.size() > 1 && apart[cls].contains(std::stoul(v.substr(1))) ? "1" : ""; }
    }
    if (auto fm = forms.find("verb"); !Helped() && fm != forms.end()) {  //est allée as est partie, not as a mangé
      const std::set<uint32_t>& those = apart["=PAST"];
      for (Forms::Seen& s : fm->second.seen) { std::string& v = s.at["verb"]; v = v.size() > 1 && those.contains(std::stoul(v.substr(1))) ? "1" : ""; }
      if (!those.empty()) { fm->second.must.insert("verb"); }
    }
    std::map<std::pair<std::string, uint32_t>, std::set<std::string>> of;
    for (auto& [cls, fm] : forms) { if (cls[0] != '=') { for (const Forms::Seen& s : fm.seen) { of[{cls, s.word}].insert(s.form); } } }
    matching.Learn(of);
    for (auto& [cls, fm] : forms) { fm.match = matching; fm.alone = cls == "=TENSE"; }
    std::vector<std::string> order = every, tags = every;
    if (matching.On()) { tags.push_back("after"); }  //mi, mu: a tense's or question's own word, short, goes by the word before
    if (Helped()) { order.push_back("adj"); }
    std::vector<std::string> first = order;  //the genders are looked for before animals are told from things, else that takes the blame: la maison, le chien
    std::erase(first, "live");
    Build(order);
    for (int pass = 0; pass < 3; pass++) {  //what's left untold by the rest tells the genders, which then tell what the rest seemed to
      for (auto& [cls, fm] : forms) {
        for (Forms::Seen& s : fm.seen) { if (built && cls == "verb" && Choice::Of(s.at, "isa") == "isa") { continue; } s.at["gen"] = GenderOf(s.at["ctrl"]); Object(s.at); }
        KindTold(cls, fm);
        fm.Fit(still.contains(cls) ? std::vector<std::string>() : cls == "=TENSE" ? helper : cls[0] == '=' ? tags : pass ? order : first, pass == 2);
        if (auto g = std::ranges::find(fm.feats, "gen"); g != fm.feats.end() && pass < 2) { fm.feats.erase(g); fm.idle.clear(); }
      }
      if (pass < 2) { Genders(); if (!Gendered(order)) { gender.clear(); } }
    }
    if (auto fm = forms.find("verb"); fm != forms.end() && fm->second.parts.on && !fm->second.parts.odd.empty()) {
      own_ = fm->second.parts.odd;
      Forms odd;
      odd.match = matching;
      odd.alone = true;
      for (const Forms::Seen& s : fm->second.seen) { if (own_.contains(s.word)) { odd.seen.push_back(s); } }
      Regular(fm->second, odd);
      std::erase_if(fm->second.seen, [&](const Forms::Seen& s) { return own_.contains(s.word); });
      fm->second.Fit(order, true);
      if (!fm->second.parts.on) { own_.clear(); fm->second.seen.insert(fm->second.seen.end(), odd.seen.begin(), odd.seen.end()); fm->second.Fit(order); }
      else { odd.Fit(order); forms["verb of its own"] = odd; }
    }
    sayable.clear();
    could.clear();
    helps.clear();
    if (auto fm = forms.find("=TENSE"); fm != forms.end()) {
      for (const Forms::Seen& s : fm->second.seen) { Help& h = helps[s.form]; h.who.insert(s.at.at("person") + (s.at.at("num").empty() ? "" : "+")); h.whom.insert(s.at.at("whom")); h.tow.insert(s.at.at("tow")); }
    }
    if (!last) { return; }
    builts.clear();
    for (auto& [cls, fm] : forms) {
      for (auto& [f, ws] : fm.All()) {
        for (uint32_t w : ws) {
          const bool b = IsApp(w);
          sayable[f].insert(b ? Head(w) : w);
          if (b || (built && cls.starts_with("verb") && ClassOf(w) == "quality")) { builts[f].insert(b ? Head(w) : w); }
        }
      }
    }
  }
  //Do words said of someone take the verbs' endings? If their forms go by when or a not, and the verbs with them are made of parts that say them
  static constexpr int BUILT = 12;  //forms heard so, at least
  void Build(const std::vector<std::string>& order) {
    built = false;
    auto v = forms.find("verb");
    if (Helped() || v == forms.end()) { return; }
    Forms of;
    std::vector<Forms::Seen> more;
    for (const char* cls : {"kind", "quality"}) {
      auto fm = forms.find(cls);
      if (fm == forms.end()) { continue; }
      for (const Forms::Seen& s : fm->second.seen) { if (Builds(s.word, s.at)) { more.push_back({BuiltWord(s.word, s.at), s.form, BuiltAt(s.at)}); } }
    }
    of.seen = more;
    if ((int)more.size() < BUILT || of.Mixed({"num", "person", "tense", "neg"}).first * 2 > of.Mixed({"num", "person"}).first) { return; }
    of = v->second;
    of.seen.insert(of.seen.end(), more.begin(), more.end());
    for (Forms::Seen& s : of.seen) { Object(s.at); }
    if (!of.PartsBetter(order)) { return; }
    int odd = 0;
    for (const Forms::Seen& s : more) { odd += of.parts.odd.contains(s.word); }
    if (odd * 4 > (int)more.size()) { return; }
    built = true;
    v->second.seen.insert(v->second.seen.end(), more.begin(), more.end());
    for (const char* cls : {"kind", "quality"}) { if (auto fm = forms.find(cls); fm != forms.end()) { std::erase_if(fm->second.seen, [](const Forms::Seen& s) { return Builds(s.word, s.at); }); } }
    std::erase_if(forms, [](const auto& p) { return p.second.seen.empty(); });
  }
  /* Are there genders? Only if they tell forms apart that nothing else does: le chat, la maison are alike in all but
     that. Else what seemed to be one is something else its forms go by, not looked at yet */
  static constexpr int GENDERED = 5, GENDERED_OF = 200;  //forms only they tell, at least, and of so many heard one
  bool Gendered(const std::vector<std::string>& order) {
    if (gender.empty()) { return false; }
    if (!toldGender.empty() || !nounEnds.empty() || std::ranges::contains(toldEnds, "gen", &End1::feat)) { return true; }  //told of in words
    int tells = 0, all = 0;
    std::vector<std::string> without, with;
    for (const std::string& f : order) { if (f != "gen" && f != "verb") { without.push_back(f); } }
    with = without;
    for (const char* f : {"gen", "onto", "unto"}) { with.push_back(f); }
    for (auto& [cls, fm] : forms) {
      Forms g;
      for (Forms::Seen s : fm.seen) {
        if (!(built && cls == "verb" && Choice::Of(s.at, "isa") == "isa")) { s.at["gen"] = GenderOf(s.at["ctrl"]); Object(s.at); }
        g.seen.push_back(s);
      }
      all += g.seen.size();
      //whom it's done to by class or not at all: that there's one known is no gender's
      for (Forms::Seen& s : g.seen) { for (const char* k : {"onto", "unto"}) { std::string v = Choice::Of(s.at, k); s.at["is" + std::string(k)] = v.empty() ? "" : v.ends_with("+") ? "+" : "1"; } }
      std::vector<std::string> a = without, b = with;
      for (const char* k : {"isonto", "isunto"}) { a.push_back(k); b.push_back(k); }
      tells += g.Mixed(a).first - g.Mixed(b).first;
    }
    return tells >= GENDERED && tells * GENDERED_OF >= all;
  }
  uint32_t ToldOf(const Form1& t) const {  //what a word told to have a form means: what both are known to, a verb before a tense's own word (va: going)
    auto w = words.find(Lower(t.word)), f = words.find(Lower(t.form));
    uint32_t m = 0;
    int best = -1;
    if (w == words.end()) { return 0; }
    for (auto& [x, n] : w->second) {
      const int s = n + (Tag(x).empty() ? 100000 : 0) + (f != words.end() && f->second.contains(x) ? 1000000 : 0);
      if (s > best) { best = s; m = x; }
    }
    return m;
  }
  //A verb with forms told of, one of them a tense's own word (va): its others in the present are that tense's words too (vais)
  void ToldHelps(Links& links) {
    std::map<uint32_t, std::set<std::string>> now;
    for (const Form1& t : toldForms) {
      auto k = t.at.find("tense");
      const uint32_t m = ToldOf(t);
      if (m && k != t.at.end() && k->second == "PRESENT" && ClassOf(m) == "verb") { now[m].insert(Lower(t.form)); }
    }
    for (auto& [m, fs] : now) {
      if (fs.size() < SHARED) { continue; }
      for (auto& [g, ws] : links) {
        if (Tag(g).empty() || Tag(g) == "PRESENT" || ws.contains(ONE) || std::ranges::none_of(fs, [&](const std::string& f) { return ws.contains(f); })) { continue; }
        for (const std::string& f : fs) { ws.insert(f); words[f].insert({g, 1}); }
        ws.insert(ONE);
      }
    }
  }
  /* A tense's own word that is a verb's too (va: going, and what's about to be; ont: having, and the past) has that verb's
     forms: one said, or told of, as the verb's (vas is the second person singular of aller) is the helper's there as well.
     It's the verb where they share SHARED forms or more (all, if fewer were heard) and never differ, by person and number */
  static constexpr size_t SHARED = 2;
  void Paradigms() {
    auto verbs = forms.find("verb");
    if (verbs == forms.end()) { return; }
    using Who = std::pair<std::string, std::string>;
    auto who = [](const Forms::Seen& s) { return Who{Choice::Of(s.at, "person"), Choice::Of(s.at, "num")}; };
    std::map<uint32_t, std::map<Who, std::set<std::string>>> of;  //in the present, of a verb alone
    for (const Forms::Seen& s : verbs->second.seen) { if (Choice::Of(s.at, "tense") == "PRESENT" && Choice::Of(s.at, "aux").empty()) { of[s.word][who(s)].insert(s.form); } }
    for (auto& [cls, fm] : forms) {
      if (cls[0] != '=' || cls == "=TENSE" || fm.seen.empty()) { continue; }
      std::map<uint32_t, std::map<Who, std::set<std::string>>> mine;
      std::map<uint32_t, Forms::Seen> like;
      for (const Forms::Seen& s : fm.seen) { mine[s.word][who(s)].insert(s.form); like.insert({s.word, s}); }
      for (auto& [w, cs] : mine) {
        for (auto& [v, vs] : of) {
          std::set<std::string> shared;
          bool differ = false;
          for (auto& [c, fs] : cs) {
            auto it = vs.find(c);
            if (it == vs.end()) { continue; }
            bool any = false;
            for (const std::string& f : fs) { if (it->second.contains(f)) { shared.insert(f); any = true; } }
            differ = differ || !any;
          }
          if (differ || shared.size() < std::min(SHARED, cs.size())) { continue; }
          for (auto& [c, fs] : vs) {
            if (cs.contains(c)) { continue; }
            Forms::Seen s = like.at(w);
            s.form = *fs.begin();
            s.at["person"] = c.first;
            s.at["num"] = c.second;
            for (const char* k : {"ctrl", "gen", "live"}) { s.at[k] = ""; }
            fm.seen.push_back(s);
          }
          break;
        }
      }
    }
  }
  //What's told of a kind of word (KINDS OF WORDS), for its forms to go by
  void KindTold(const std::string& cls, Forms& fm) {
    fm.ends.clear();
    fm.spells = spells;
    if (still.contains(cls)) { fm.must.clear(); return; }
    if (auto a = agree.find(cls); a != agree.end()) { fm.must.insert(a->second.begin(), a->second.end()); }
    for (const End1& e : toldEnds) {
      if (e.cls != cls) { continue; }
      std::string v = e.value;
      if (e.feat == "gen") {
        uint32_t n = NounOf(v), other = NounOf(v == "feminine" ? "masculine" : "feminine");
        v = n ? GenderOf(std::to_string(n)) : "";
        if (v.empty() || (other && GenderOf(std::to_string(other)) == v)) { continue; }
      }
      fm.ends.push_back({e.feat, v, e.end});
      fm.must.insert(e.feat);
    }
  }
  std::map<std::string, std::set<uint32_t>> sayable;  //a form, heard or worked out: the words it's of
  mutable std::map<std::string, bool> could;
  bool CouldBe(Forms& fm, uint32_t w, const std::string& form, const Feats& f) {  //l': any it's short for
    auto s = shorts.find(form);
    if (s == shorts.end() || s->second.size() < 2) { return fm.Could(w, s == shorts.end() || s->second.empty() ? form : s->second[0], f); }
    return std::ranges::any_of(s->second, [&](const std::string& y) { return fm.Could(w, y, f); });
  }
  //How many of t's words aren't in the form they'd have where they stand
  int Misformed(uint32_t t, const std::vector<std::string>& toks, const std::vector<int>& tokAt, bool open) {
    int n = 0;
    for (auto& [i, f] : Around(t, open)) {
      uint32_t w = (*places)[i];
      if (built && Choice::Of(f, "isa") == "?" && (ClassOf(w) == "kind" || ClassOf(w) == "quality")) { if (auto b = builts.find(Lower(toks[tokAt[i]])); b != builts.end() && b->second.contains(Bare(w))) { continue; } }  //not known yet whether it's said of someone, and it may be
      Settle(f, FormWord(w));
      Forms* fm = FormsOf(w, f);
      if (!fm) { continue; }
      f["next"] = Next(toks, tokAt[i]);
      f["after"] = After(toks, tokAt[i]);
      if (fixed.contains(Lower(toks[tokAt[i]]))) { continue; }
      std::string form = Lower(toks[tokAt[i]]), key = std::to_string(w) + " " + form;
      for (const std::string& v : fm->CellOf(f)) { key += "|" + v; }
      auto it = could.find(key);
      if (it == could.end()) { it = could.insert({key, CouldBe(*fm, w, form, f)}).first; }
      n += !it->second;
    }
    return n;
  }

  /******************** HELPERS ***********************/
  /* A language may have a word in every clause that says when, and who does what to whom, of whatever verb: Basque mutilak
     liburua irakurri du, etorri da, eman dizkidate. Its forms are many and nothing like each other, but in a clause there's
     one and never two, which few sets of words can say of themselves. So they're looked for first, by that alone: the
     commonest word not taught, then each that's in no clause with those already found, while nearly every clause has
     come to have one. Rare ones are told by the words they come after (irakurri, ez). They're all one word then, said
     of any tense (Links: HELPS), whose forms go by who, whom and to whom (Whom) */
  static constexpr float EVERY = 0.9f, PLACE = 0.5f, FORM = 0.7f;
  static constexpr size_t OFTEN = 5;  //heard so often, by itself in its clause
  static constexpr int IDLE_SHARE = 5;  //forms two tenses share, to share them all
  static constexpr int CLAUSES = 60;  //so many to tell by
  struct Left { std::map<std::string, int> w; Bag m; };  //of a lesson, not linked yet
  std::set<std::string> helpers;
  struct Help { std::set<std::string> who, whom, tow; bool any = false; };  //any: not one of them, or one seldom heard
  std::map<std::string, Help> helps;  //dizkit: he does, them, to me
  Help HelpIn(const std::vector<std::string>& ts, int i, int j) const {  //what the helpers of a stretch say of who and whom
    Help h;
    for (int k = i; k < j; k++) { if (auto it = helps.find(Lower(ts[k])); it != helps.end()) { h.who.insert(it->second.who.begin(), it->second.who.end()); h.whom.insert(it->second.whom.begin(), it->second.whom.end()); h.tow.insert(it->second.tow.begin(), it->second.tow.end()); } }
    h.any = h.who.empty();
    return h;
  }
  void Helpers(std::vector<Left>& left, Links& links) {
    helpers.clear();
    std::set<std::string> taught;
    std::vector<std::pair<std::string, uint32_t>> known;
    for (const Lesson& l : lessons) { if (l.toks.size() == 1) { taught.insert(Lower(l.toks[0])); if (Leaf(l.term) && !Pronoun(l.term) && !Tag(l.term).size()) { known.push_back({Lower(l.toks[0]), First(l.term)}); } } }
    std::vector<int> whens(lessons.size());
    std::map<uint32_t, int> tags;
    for (size_t i = 0; i < lessons.size(); i++) { for (auto& [m, n] : left[i].m) { if (When(Tag(m)) && lessons[i].toks.size() > 1) { whens[i] += n; tags[m] += n; } } }
    std::map<std::string, std::vector<int>> in;  //a word: the clauses it's in
    int all = 0;
    for (size_t i = 0; i < lessons.size(); i++) {
      if (whens[i] != 1) { continue; }
      all++;
      for (const std::string& t : lessons[i].toks) { if (std::string w = Lower(t); !taught.contains(w)) { in[w].push_back(i); } }
    }
    if (all < CLAUSES || tags.size() < 2) { return; }
    std::vector<std::string> by;
    for (auto& [w, is] : in) {  //emango, mostly where giving is: eman's own
      const bool form = std::ranges::any_of(known, [&](const auto& k) { return Forms::Alike(w, k.first) * (1 + (float)std::min(w.size(), k.first.size()) / std::max(w.size(), k.first.size())) / 2 >= FORM && std::ranges::count_if(is, [&](int i) { return left[i].m.contains(k.second); }) * 10 >= (long)is.size() * 9; });
      if (form) { taught.insert(w); } else { by.push_back(w); }
    }
    std::ranges::stable_sort(by, {}, [&](const std::string& w) { return -(int)in[w].size(); });
    std::set<std::string> best;
    std::vector<bool> has;
    int most = 0;
    for (size_t first = 0; first < by.size() && first < 4; first++) {
      std::set<std::string> is;
      std::vector<bool> on(lessons.size());
      int n = 0;
      for (size_t k = 0; k < by.size(); k++) {
        const std::string& w = by[k ? k <= first ? k - 1 : k : first];
        const std::vector<int>& at = in[w];
        if (at.size() < 2 || std::ranges::any_of(at, [&](int i) { return (bool)on[i]; }) || std::ranges::adjacent_find(at) != at.end()) { continue; }
        for (int i : at) { on[i] = true; }
        n += at.size();
        is.insert(w);
      }
      if (n > most) { most = n; best = is; has = on; }
    }
    if (most < all * EVERY || best.size() < MANY_ONE) { return; }
    std::erase_if(best, [&](const std::string& w) { return in[w].size() < OFTEN; });  //those surely so; the rest by their place
    int own1 = 0, sum = 0;  //katabat, alwalad: also one in a clause, but there with one thing (writing, a boy), and so its word; du goes with any
    for (const std::string& w : best) {
      std::map<uint32_t, int> with;
      for (int i : in[w]) { for (auto& [m, n] : left[i].m) { if (const std::string c = ClassOf(m); c == "verb" || c == "kind" || c == "quality") { with[m]++; } } }
      sum += in[w].size();
      if (std::ranges::any_of(with, [&](const auto& p) { return p.second * 10 >= (int)in[w].size() * 9; })) { own1 += in[w].size(); }
    }
    if (own1 * 3 > sum) { return; }
    for (size_t i = 0; i < lessons.size(); i++) { has[i] = whens[i] == 1 && std::ranges::any_of(lessons[i].toks, [&](const std::string& t) { return best.contains(Lower(t)); }); }
    std::set<std::string> no;  //in a clause with one of them: none itself
    for (bool any = true; any;) {  //each one found tells more of where they stand (eman zion, eman dizkit)
      any = false;
      std::map<std::string, std::pair<int, int>> before;  //a word: times one of them comes after it, times it's there
      std::pair<int, int> last;                           //times one ends its clause
      for (size_t i = 0; i < lessons.size(); i++) {
        const std::vector<std::string>& ts = lessons[i].toks;
        if (whens[i] != 1 || !has[i]) { continue; }
        for (size_t k = 0; k + 1 < ts.size(); k++) { auto& b = before[Lower(ts[k])]; b.second++; b.first += best.contains(Lower(ts[k + 1])); }
        last.second++;
        last.first += best.contains(Lower(ts.back()));
        for (const std::string& t : ts) { if (!best.contains(Lower(t))) { no.insert(Lower(t)); } }
      }
      std::map<std::string, float> more;
      for (size_t i = 0; i < lessons.size(); i++) {  //those seldom heard, and those of clauses within others (duen, dagoen)
        const std::vector<std::string>& ts = lessons[i].toks;
        if (!whens[i] || std::ranges::count_if(ts, [&](const std::string& t) { return best.contains(Lower(t)); }) >= whens[i]) { continue; }
        std::string is;
        float top = 0;
        for (size_t k = 1; k < ts.size(); k++) {
          const std::string w = Lower(ts[k]);
          auto b = before.find(Lower(ts[k - 1]));
          if (best.contains(w) || no.contains(w) || taught.contains(w)) { continue; }
          const float p = std::max(b == before.end() ? 0 : (float)b->second.first / b->second.second, whens[i] == 1 && k + 1 == ts.size() ? (float)last.first / last.second : 0);
          if (p > top) { top = p; is = w; }
        }
        if (top >= PLACE) { more[is] = std::max(more[is], top); }
      }
      for (auto& [w, p] : more) { any = best.insert(w).second || any; }
      for (size_t i = 0; i < lessons.size(); i++) { has[i] = whens[i] == 1 && std::ranges::any_of(lessons[i].toks, [&](const std::string& t) { return best.contains(Lower(t)); }); }
    }
    helpers = best;
    for (auto& [m, n] : tags) { links[m] = best; links[m].insert(ONE); links[m].insert(HELPS); }
    for (Left& x : left) {
      for (const std::string& w : best) {
        auto a = x.w.find(w);
        for (int n = a == x.w.end() ? 0 : a->second; n > 0; n--) {
          for (auto& [t, k] : tags) { if (auto b = x.m.find(t); b != x.m.end()) { if (!--b->second) { x.m.erase(b); } break; } }
        }
        if (a != x.w.end()) { x.w.erase(a); }
      }
    }
  }

  /******************** WORDS ***********************/
  /* Word w means m if m is there (nearly) whenever w is, and mostly w when m is: 2 x together / (times w + times m), by
     the share of w's times it's together, the best pair first, each taking its share of the lessons with it, so what's left is judged without them (a second word for the
     same thing, or a word with two meanings). A tie is tried each way; the best is the way with the least to learn */
  static constexpr float LINK_MIN = 0.5f, FORM_MIN = 0.7f, WRONG = 0.25f, SURE = 0.9f;  //WRONG: how much of what's heard of a word may be mistaken
  static constexpr int WAYS = 200, OFF = 3;  //ways tried at most, and how many of their choices aren't the likeliest
  static void Atoms(uint32_t t, Bag& out) {
    const Term& x = terms.Get(t);
    if (x.k == TK::Sym) { if (!IsGap(t)) { out[First(t)]++; } return; }
    for (uint32_t a : x.args) { Atoms(a, out); }
  }
  /* The that of a clause (the letter that he wrote) is no part of what's meant that a word says by itself: counted as the
     that of that letter, it would hide which word is that (iyon, 56 of 192). Only where there's such a word to find */
  static bool Pointed(uint32_t t, uint32_t m) {  //is m said of a thing in it: that letter
    const Term& x = terms.Get(t);
    if (x.k != TK::App) { return false; }
    return (x.args.size() == 2 && First(x.args[0]) == m) || std::ranges::any_of(x.args, [&](uint32_t a) { return Pointed(a, m); });
  }
  static void Clauses(uint32_t t, std::vector<uint32_t>& out) {  //the words for that, of the clauses in it
    const Term x = terms.Get(t);
    if (x.k != TK::App) { return; }
    if (x.args.size() == 3 && Leaf(x.args[0]) && KindOf(t) != "phrase" && !Clausal(x.args[1]) && Clausal(x.args[2]) && ClassOf(x.args[0]) != "conjunction" && ClassOf(x.args[0]) != "verb") { out.push_back(First(x.args[0])); }
    for (uint32_t a : x.args) { Clauses(a, out); }
  }
  struct Way { Links links; std::vector<Row> rows; float cost = 1e9; std::map<std::string, std::map<uint32_t, int>> words; };
  std::vector<Way> best;  //the ways that cost the least
  int tried = 0;

  /* Words that always carry a tense and not together (mei, did not), where another word says not alone (bu): neither's
     own word for it, but the tense's here, the not unsaid beside it (Rows: [thing] mei [verb] = past(not(...))) */
  std::map<std::string, uint32_t> fused;  //mei: PAST
  void Fused(const std::vector<Left>& left) {
    std::map<std::string, int> nw;
    std::map<std::pair<std::string, uint32_t>, int> both;
    std::set<uint32_t> ms;
    for (const Left& l : left) {
      for (auto& [w, a] : l.w) { nw[w]++; }
      for (auto& [m, b] : l.m) { ms.insert(m); for (auto& [w, a] : l.w) { both[{w, m}]++; } }
    }
    fused.clear();
    auto always = [&](const std::string& w, uint32_t m) { auto it = both.find({w, m}); return it != both.end() && it->second == nw[w] && nw[w] > 1; };
    for (uint32_t m : ms) {
      if (!Tag(m).empty() || !ClassOf(m).empty()) { continue; }
      std::set<std::string> one;             //say m
      std::map<std::string, uint32_t> two;  //and a tense
      for (auto& [w, n] : nw) {
        if (!always(w, m)) { continue; }
        uint32_t tense = 0;
        for (uint32_t t : ms) { if (!Tag(t).empty() && Tag(t) != "PRESENT" && Tag(t) != "PLURAL" && always(w, t)) { tense = t; } }
        if (tense) { two[w] = tense; } else { one.insert(w); }
      }
      if (!one.empty()) { fused.insert(two.begin(), two.end()); }
    }
  }
  /* A word left over that is mostly there with a pronoun left over (le lait est bon: not always), though not always the same one: it's all of
     them (le: him, it; lui: him, her), as few as account for it */
  static void Several(const std::vector<Left>& left, Links& links) {
    std::map<std::string, std::vector<const Left*>> in;
    for (const Left& l : left) { for (auto& [w, n] : l.w) { in[w].push_back(&l); } }
    for (auto& [w, ls] : in) {
      size_t all = ls.size();
      std::set<uint32_t> ms;
      while (true) {
        std::map<uint32_t, int> with;
        for (const Left* l : ls) { for (auto& [m, n] : l->m) { if (Pronoun(m)) { with[m]++; } } }
        auto most = std::ranges::max_element(with, {}, [](const auto& x) { return x.second; });
        if (most == with.end() || most->second < 2) { break; }
        uint32_t m = most->first;
        ms.insert(m);
        std::erase_if(ls, [&](const Left* l) { return l->m.contains(m); });
      }
      if (all > 2 && ls.size() * 2 <= all) { for (uint32_t m : ms) { links[m].insert(w); } }
    }
    std::map<uint32_t, int> nm;  //that and those are one word where many is said apart (iyon): there each time either's meant, and with nothing else
    for (const Left& l : left) { for (auto& [m, n] : l.m) { if (ClassOf(m) == "determiner") { nm[m]++; } } }
    std::map<std::string, std::vector<const Left*>> at;
    for (const Left& l : left) { for (auto& [w, n] : l.w) { at[w].push_back(&l); } }
    for (auto& [w, ls] : at) {
      std::map<uint32_t, int> with;
      for (const Left* l : ls) { for (auto& [m, n] : l->m) { if (nm.contains(m)) { with[m]++; } } }
      std::erase_if(with, [&](const auto& p) { return p.second < 2 || p.second * 10 < nm[p.first] * 9; });
      if (with.size() < 2) { continue; }
      size_t so = std::ranges::count_if(ls, [&](const Left* l) { return std::ranges::any_of(l->m, [&](const auto& p) { return with.contains(p.first); }); });
      if (so * 10 >= ls.size() * 9) { for (auto& [m, n] : with) { links[m].insert(w); } }
    }
  }
  /* A word left over, like those already known for a tense (avions, avaient: avons), is one of them if it's there with that
     tense time and again, though it's as often there without: it's a verb's of its own as well (nous avons un chien) */
  static constexpr float KIN = 0.3f;
  void Kin(const std::vector<Left>& left, Links& links) {
    std::map<std::string, int> nw;
    for (const Left& l : left) { for (auto& [w, n] : l.w) { nw[w]++; } }
    for (auto& [m, ws] : links) {
      if (Tag(m).empty() || !ws.contains(ONE)) { continue; }
      std::map<std::string, int> with;
      for (const Left& l : left) { if (l.m.contains(m)) { for (auto& [w, n] : l.w) { with[w]++; } } }
      const std::set<std::string> known = ws;
      for (auto& [w, n] : with) { if (n > 2 && n >= nw[w] * KIN && std::ranges::any_of(known, [&](const std::string& y) { return y != ONE && Alike(w, y); })) { ws.insert(w); } }
    }
  }
  static constexpr float TELLS = 2;
  std::map<uint32_t, int> had;  //a meaning: the lessons with it
  std::set<uint32_t> mute;  //meanings mostly left unsaid (Eliminate)
  static constexpr int MUTE_SEEN = 3;
  void Link(std::vector<Left> left, Links links, int off, bool loose = false) {  //loose: words not alike may be one's forms (what's left)
  //off: choices to make against the likeliest, exactly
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
    std::map<std::string, float> own1;  //a word always there with a relative clause, a question's who ...: how much oftener that is with it (not a not: laysa, is not, has being in it)
    if (!mute.empty()) {
      for (auto& [p, c] : both) {
        auto& [w, m] = p;
        const std::string cls = ClassOf(m);
        if (c < nw[w] || !Tag(m).empty() || cls == "kind" || cls == "verb" || cls == "quality" || cls == "modal" || Speaker::NodeOf(m) == CORE(not_)) { continue; }
        own1[w] = std::max(own1[w], (float)lessons.size() / std::max(1, had[m]));
      }
    }
    auto unsaid = [&](const std::string& w, uint32_t m, int c) {  //the, mostly unsaid (Eliminate): a word (zai) that's only there with it as often as any is not it
      if (!mute.contains(m)) { return false; }
      const float is = (float)c / nw[w] * lessons.size() / std::max(1, had[m]);
      auto o = own1.find(w);
      return is < TELLS * 2 || (o != own1.end() && o->second > is);  //kotoryy: that's its own, though being, unsaid, is always there too
    };
    auto good = [&](const std::string& w, uint32_t m, int c) { return unsaid(w, m, c) ? false : loose ? c > 1 && c >= nw[w] * (Tag(m).empty() ? 0.9f : 1 - WRONG) : c >= nw[w] * (1 - WRONG) || (c == nm[m] && c > 1); };  //the second: of the meanings w has, every time m is meant
    struct Pair { std::set<std::string> ws; uint32_t m = 0; float s = 0; };
    std::vector<Pair> pairs;
    /* FAMILY: forms of one word: alike, each there with m, and together they're there when it is more than one alone */
    std::map<std::string, std::vector<std::pair<int, int>>> in;  //a word: lessons, times
    for (size_t i = 0; i < left.size(); i++) { for (auto& [w, n] : left[i].w) { in[w].push_back({(int)i, n}); } }
    std::map<uint32_t, std::vector<std::string>> with;
    for (auto& [p, c] : both) { if (good(p.first, p.second, c)) { with[p.second].push_back(p.first); } }
    for (auto& [m, ws] : with) { std::erase_if(ws, [&](const std::string& w) { return fused.contains(w); }); }
    if (loose) {  //a tense's words mean nothing else that's left (étaient, were): those are their own
      std::set<std::string> more;
      for (auto& [m, ws] : with) { if (std::string c = Tag(m).empty() ? ClassOf(m) : ""; !c.empty() && c != "determiner") { more.insert(ws.begin(), ws.end()); } }  //a the may be unsaid: it's no rival
      for (auto& [m, ws] : with) { if (!Tag(m).empty()) { std::erase_if(ws, [&](const std::string& w) { return more.contains(w); }); } }
    }
    for (auto& [m, ws] : with) {
      std::string cls = ClassOf(m);
      bool open = cls == "kind" || cls == "verb" || cls == "quality" || cls == "determiner" || cls == "modal";
      std::vector<int> meant(left.size()), said(left.size());  //of a lesson: times m, times a word of the family
      for (size_t i = 0; i < left.size(); i++) { if (auto it = left[i].m.find(m); it != left[i].m.end()) { meant[i] = it->second; } }
      std::vector<const std::vector<std::pair<int, int>>*> at;
      for (const std::string& w : ws) { at.push_back(&in[w]); }
      std::vector<bool> placed(ws.size());
      for (size_t w = 0; w < ws.size(); w++) {
        if (placed[w]) { continue; }
        std::ranges::fill(said, 0);
        std::vector<size_t> f;
        int c = 0, n = 0;  //together, said
        auto more = [&](size_t v, int& c2, int& n2) {  //with v too
          c2 = c;
          n2 = n;
          for (auto [l, k] : *at[v]) { c2 += std::min(said[l] + k, meant[l]) - std::min(said[l], meant[l]); n2 += k; }
          if (loose && !Tag(m).empty() && Tag(m) != "PLURAL" && c2 > 4) { return (float)c2 / n2 * (0.55f + 0.2f * c2 / nm[m]); }  //a tense may be in the verb as well (courait): how surely they mean it
          return n2 ? 2.0f * c2 / (n2 + nm[m]) * c2 / n2 : 0;
        };
        auto take = [&](size_t v) { int c2, n2; float s = more(v, c2, n2); for (auto [l, k] : *at[v]) { said[l] += k; } c = c2; n = n2; f.push_back(v); placed[v] = true; return s; };
        float s = take(w);
        for (bool any = open || loose; any;) {
          any = false;
          size_t add = 0;
          float most = s + 1e-6;
          for (size_t v = 0; v < ws.size(); v++) {
            if (IsIn(v, f) || (!loose && std::ranges::none_of(f, [&](size_t x) { return Alike(ws[x], ws[v]); }))) { continue; }
            int c2, n2;
            if (float t = more(v, c2, n2); t > most) { most = t; add = v; any = true; }
          }
          if (any) { s = take(add); }
        }
        std::set<std::string> fam;
        for (size_t v : f) { fam.insert(ws[v]); }
        pairs.push_back({fam, m, s});
        top = std::max(top, s);
      }
    }
    /* Said only with this, a word means this, and not what most sentences have anyway (hal: a question, not the): how much
       oftener a meaning's there when the word is. For a word by itself; le, la, les are the's together */
    auto more = [&](const std::string& w, uint32_t m) { auto c = both.find({w, m}); return c == both.end() || !nw[w] ? 0 : (float)c->second / nw[w] * lessons.size() / std::max(1, had[m]); };
    for (Pair& p : pairs) {
      if (p.ws.size() != 1 || (ClassOf(p.m) != "determiner" && Tag(p.m).empty())) { continue; }
      const std::string& w = *p.ws.begin();
      const float own = more(w, p.m);
      for (const Pair& q : pairs) { if (q.m != p.m && q.ws.contains(w) && good(w, q.m, both[{w, q.m}]) && more(w, q.m) > own * TELLS) { p.s = 0; break; } }
    }
    top = 0;
    for (Pair& p : pairs) {  //les goes with many, and is a form of the: a word's form before a tag's own word
      if (!Tag(p.m).empty()) { for (const Pair& q : pairs) { if (q.ws.size() > 1 && q.s >= FORM_MIN && q.s < p.s && Tag(q.m).empty() && std::ranges::any_of(p.ws, [&](const std::string& w) { return q.ws.contains(w); })) { p.s = std::min(p.s, q.s - 0.01f); } } }
      if (!loose && !Tag(p.m).empty() && p.s < SURE) { p.s = 0; }  //one word of a tense, others still to come (a, then ont): looked at together, when words are left (loose)
      top = std::max(top, p.s);
    }
    if (top < LINK_MIN && !loose) { Link(left, links, off, true); return; }  //what's left: words not alike
    if (top < LINK_MIN) {  //nothing more to say
      if (off) { return; }  //tried with fewer
      tried++;
      Way way{links};
      Several(left, way.links);
      Kin(left, way.links);
      for (auto& [w, t] : fused) { way.links[t].insert(w); }
      for (auto& [m, ws] : way.links) { if (std::string g = Tag(m); !g.empty() && g != "PLURAL" && ws.size() >= MANY_ONE && std::ranges::none_of(ws, [&](const std::string& w) { return fused.contains(w); })) { ws.insert(ONE); } }  //wa, ya, cha, la: of, each found alone, is one word all the same
      std::set<std::string> fs = FormedOf(way.links);
      Forming here(fs);
      Rows(way);
      if (best.empty() || way.cost < best[0].cost - 1e-3) { best = {way}; }
      else if (way.cost < best[0].cost + 1e-3) { best.push_back(way); }
      return;
    }
    std::vector<Pair> ties;
    auto meet = [](const Pair& a, const Pair& b) { return a.m == b.m || std::ranges::any_of(a.ws, [&](const std::string& w) { return b.ws.contains(w); }); };
    for (const Pair& p : pairs) { if (p.s >= top - 1e-6 && (ties.empty() || meet(p, ties[0]))) { ties.push_back(p); } }  //rivals of the first; others wait their turn
    for (size_t i = 0; i < ties.size() && (!i || off); i++) {
      std::vector<Left> l = left;
      for (Left& x : l) {
        auto b = x.m.find(ties[i].m);
        for (const std::string& w : ties[i].ws) {
          auto a = x.w.find(w);
          if (a == x.w.end() || b == x.m.end()) { continue; }
          int c = std::min(a->second, b->second);
          if (!(a->second -= c)) { x.w.erase(a); }
          if (!(b->second -= c)) { x.m.erase(b); b = x.m.end(); }
        }
      }
      Links k = links;
      k[ties[i].m].insert(ties[i].ws.begin(), ties[i].ws.end());
      if (ties[i].ws.size() > 1 && !Tag(ties[i].m).empty() && Tag(ties[i].m) != "PLURAL") { k[ties[i].m].insert(ONE); }
      Link(l, k, off - (i > 0), loose);
    }
    if (off && top < SURE) {  //not each time one is, the other: or it means nothing by itself (zop's o, mostly there with the)
      for (Left& x : left) { for (const std::string& w : ties[0].ws) { x.w.erase(w); } }
      Link(left, links, off - 1);
    }
  }
  /* Words taught by themselves (chien = dog, le = him) are known: they're taken first, those with one meaning before those
     with several. Then, a sentence at a time, what's left when all else in it is known: one word, one thing nothing says,
     so it says that (je suis heureux: suis is being). Said so ELIM times, and mostly, it's known too, and may leave
     one over in others */
  static constexpr int ELIM = 2, OWN = 5;  //OWN: a word heard so often has a meaning of its own, if one goes with it much more
  static bool Content(uint32_t m) { std::string c = ClassOf(m); return (!c.empty() && c[0] != '=') || Tag(m) == "POSSESSIVE"; }
  void Eliminate(std::vector<Left>& left, Links& links) {
    std::map<std::string, std::set<uint32_t>> known;
    for (const Lesson& l : lessons) { if (l.toks.size() == 1 && Leaf(l.term) && !IsGap(l.term)) { known[Lower(l.toks[0])].insert(l.term); } }
    LinkKnown(known, left, links);
    std::set<std::string> taught;  //these mean something else only if it's clear
    for (auto& [w, ms] : known) { taught.insert(w); }
    for (const Form1& f : toldForms) {  //vas is the second person singular of aller: a word for going, as aller is
      if (auto k = known.find(Lower(f.word)); k != known.end()) { known[Lower(f.form)].insert(k->second.begin(), k->second.end()); }
    }
    mute.clear();
    LinkWhose(known, links);
    if (known.empty()) { return; }  //PROBLEM: shown no words alone, it's all by which are there together (Link)
    auto take = [&](Left& x, const std::string& w, uint32_t m) {
      auto a = x.w.find(w);
      auto b = x.m.find(m);
      if (a == x.w.end() || b == x.m.end()) { return false; }
      links[m].insert(w);
      if (!--a->second) { x.w.erase(a); }
      if (!--b->second) { x.m.erase(b); }
      return true;
    };
    auto all = [&]() {
      for (Left& x : left) {
        for (size_t most : {1, 99}) {
          for (auto& [w, n] : std::map<std::string, int>(x.w)) {
            auto k = known.find(w);
            if (k == known.end()) { continue; }
            for (int i = 0; i < n; i++) {
              std::vector<uint32_t> here;
              for (uint32_t m : k->second) { if (x.m.contains(m)) { here.push_back(m); } }
              if (here.empty() || here.size() > most) { break; }
              std::ranges::stable_sort(here, {}, [&](uint32_t m) { return -x.m[m]; });
              take(x, w, here[0]);
            }
          }
        }
      }
    };
    //A small word's meaning with its word known: left over it's unsaid (il me parle: to), nothing else's
    auto settled = [&](uint32_t m) { std::string c = ClassOf(m); return (c == "preposition" || c == "determiner" || c == "adverb" || c == "conjunction") && std::ranges::any_of(taught, [&](const std::string& w) { return known.at(w).contains(m); }); };
    //A word like a known one whose meaning is there unsaid is a form of it (donné: donner)
    auto alike = [&]() {
      std::map<uint32_t, std::set<std::string>> of;
      for (auto& [w, ms] : known) { for (uint32_t m : ms) { if (std::string c = ClassOf(m); c == "verb" || c == "kind" || c == "quality" || c == "modal" || (c == "determiner" && !helpers.empty() && w.size() > 2)) { of[m].insert(w); } } }
      bool any = false;
      std::map<std::string, int> times;
      std::map<std::string, std::map<uint32_t, int>> by;
      for (const Left& x : left) { for (auto& [w, n] : x.w) { times[w]++; if (!known.contains(w)) { for (auto& [m, k] : x.m) { by[w][m]++; } } } }
      auto own = [&](const std::string& w, uint32_t m) {  //alladhi, that: always with that, and a little like laysa, is not; it's no form of being
        if (times[w] < OWN) { return false; }
        const float is = (float)by[w][m] / std::max(1, had[m]);
        return std::ranges::any_of(by[w], [&](const auto& p) { return p.first != m && p.second * 10 >= times[w] * 9 && (float)p.second / std::max(1, had[p.first]) > is * TELLS; });
      };
      std::map<std::string, std::map<uint32_t, int>> fits;
      std::map<std::string, std::map<uint32_t, float>> like;  //the one it's most like, by how many sentences it would explain
      for (const Left& x : left) {
        for (auto& [w, n] : x.w) {
          if (known.contains(w)) { continue; }
          for (auto& [m, k] : x.m) {
            auto o = of.find(m);
            if (o == of.end()) { continue; }
            float top = 0;
            for (const std::string& y : o->second) { if (Alike(w, y)) { top = std::max(top, Forms::Alike(w, y)); } }
            if (top > 0) { like[w][m] += top; fits[w][m]++; }
          }
        }
      }
      for (auto& [w, ms] : like) { std::erase_if(ms, [&](const auto& p) { return fits[w][p.first] * 2 <= times[w] || (p.second < 0.9f * fits[w][p.first] && own(w, p.first)); }); }  //kitabi, my book: all of kitab is in it, whatever else goes with it  //laquelle, belle: only sometimes there with beautiful
      std::erase_if(like, [](const auto& p) { return p.second.empty(); });
      for (auto& [w, ms] : like) { known[w].insert(std::ranges::max_element(ms, {}, [](const auto& p) { return p.second; })->first); any = true; }
      if (any) { all(); }
      return any;
    };
    all();
    for (int i = 0; i < 4 && alike(); i++) {}
    for (int round = 0; round < 20; round++) {
      std::map<std::string, std::map<uint32_t, int>> votes, near;
      std::map<std::string, int> times;
      for (const Left& x : left) { for (auto& [w, n] : x.w) { times[w]++; for (auto& [m, k] : x.m) { near[w][m]++; } } }
      //Meanings often there in sentences whose words are all known, and none says it (you, in eat the apple; gou pao, the dog runs)
      std::map<uint32_t, std::pair<int, int>> bare;  //times unsaid, times there
      for (size_t i = 0; i < left.size(); i++) {
        if (!left[i].w.empty() || lessons[i].toks.size() < 2 || aside.contains(&lessons[i])) { continue; }
        Bag in;
        Atoms(lessons[i].term, in);
        for (auto& [m, n] : in) { if (Content(m)) { bare[m].second++; bare[m].first += left[i].m.contains(m); } }
      }
      for (auto& [m, b] : bare) { if (b.first >= MUTE_SEEN && b.first * 4 >= b.second) { mute.insert(m); } }
      auto oftener = [&](const std::string& w, uint32_t m) { return (float)near[w][m] / times[w] * lessons.size() / std::max(1, had[m]); };  //as Link's: how much oftener m is there with w
      auto other = [&](const std::string& w, uint32_t m, bool beside) {  //the, left over with la (not): that says not, the is unsaid; beside: other things are left over (hal, a question, not being)
        if (Pronoun(m) && near[w][m] * 2 < times[w]) {  //la tanam, do not sleep: you's unsaid, and la is mostly there without it, never without not
          if (std::ranges::any_of(near[w], [&](const auto& p) { return p.second * 10 >= times[w] * 9 && !Content(p.first) && oftener(w, p.first) > oftener(w, m); })) { return true; }
        }
        //bu, always there with not, and being only sometimes: it's not being (a tense, there in most, says nothing so: a, has)
        if ((near[w][m] * 10 < times[w] * 9 || (Pronoun(m) && mute.contains(m))) && std::ranges::any_of(near[w], [&](const auto& p) { return p.second * 10 >= times[w] * 9 && !Content(p.first) && (Tag(p.first).empty() || Tag(p.first) == "COMMAND" || Tag(p.first) == "QUESTION") && oftener(w, p.first) > oftener(w, m) * (Pronoun(m) ? 1 : TELLS); })) { return true; }  //bie, do not: you's unsaid with it too
        if (mute.contains(m) && (oftener(w, m) < TELLS * 2 || near[w][m] * 2 < times[w])) { return true; }  //the (gou pao): there with no word left to say it, so one left over needn't
        if (!beside && ClassOf(m) != "determiner") { return false; }
        return std::ranges::any_of(near[w], [&](const auto& p) { return p.first != m && p.second * 10 >= times[w] * 9 && (beside || !Content(p.first)) && oftener(w, p.first) > oftener(w, m) * TELLS; });
      };
      std::map<uint32_t, int> over;  //a determiner: sentences it's left over in
      for (const Left& x : left) { for (auto& [m, n] : x.m) { if (ClassOf(m) == "determiner") { over[m]++; } } }
      std::erase_if(over, [&](const auto& o) { return std::ranges::any_of(near, [&](const auto& p) { auto n = p.second.find(o.first); return times[p.first] >= ELIM && n != p.second.end() && n->second * 10 >= times[p.first] * 9 && oftener(p.first, o.first) > TELLS; }); });  //hatha, this: a word not known yet may well say it
      std::map<std::string, int> nothing;  //a word: sentences where all else is known and nothing's left for it to mean (na, in ang itim na aso)
      for (const Left& x : left) {
        std::vector<uint32_t> ms;
        if (x.w.size() == 1 && std::ranges::none_of(x.m, [&](const auto& p) { return Content(p.first); })) { nothing[x.w.begin()->first]++; }
        for (auto& [m, n] : x.m) { if (Content(m) && !settled(m)) { for (int i = 0; i < n; i++) { ms.push_back(m); } } }
        bool beside = false;
        if (ms.size() > 1) {  //kanat, was: the, never said here, isn't what it leaves over; being is
          std::vector<uint32_t> rest = ms;
          std::erase_if(rest, [&](uint32_t m) { return over.contains(m) && over[m] * 10 >= had[m] * 9; });
          if (rest.size() && rest.size() < ms.size()) { ms = rest; beside = true; }
        }
        if (ms.size() != 1) { continue; }
        std::vector<std::string> ws;  //not said by what's known, which may be there for something else (les)
        for (auto& [w, n] : x.w) { ws.push_back(w); }
        if (ws.size() > 1) { std::erase_if(ws, [&](const std::string& w) { return known.contains(w); }); }
        //txakur honekin, with this dog: this is taught (hau) and mostly said, so what's left may as well be a form of it as with
        if (ms.size() == 1 && ClassOf(ms[0]) == "preposition" && std::ranges::any_of(x.m, [&](const auto& p) { return p.first != ms[0] && ClassOf(p.first) == "determiner" && settled(p.first) && !mute.contains(p.first); })) { continue; }
        if (ws.size() == 1 && !other(ws[0], ms[0], beside)) { votes[ws[0]][ms[0]]++; }
      }
      bool more = false;
      for (auto& [w, ms] : votes) {
        int sum = 0;
        for (auto& [m, n] : ms) { sum += n; }
        for (auto& [m, n] : ms) {
          if (ClassOf(m) == "determiner" && nothing[w] > n) { continue; }  //the, unsaid now and then (sa hardin), beside a word that mostly says nothing: not its
          if (taught.contains(w) && std::ranges::none_of(known[w], [&](uint32_t k) { return ClassOf(k) == ClassOf(m); })) { continue; } if (n >= (taught.contains(w) ? 5 : ELIM) && (n * 2 > sum || (Pronoun(m) && n * 4 >= sum)) && known[w].insert(m).second) { more = true; }
        }
      }
      if (!more) { break; }
      all();
      alike();
    }
  }
  //Words taught alone, wherever their meaning is
  void LinkKnown(std::map<std::string, std::set<uint32_t>>& known, std::vector<Left>& left, Links& links) {
    for (size_t i = 0; i < lessons.size(); i++) {  //il y a: y is there, and nothing's there in there is a dog: SET PHRASES
      const Lesson& l = lessons[i];
      if (l.toks.size() < 2) { continue; }
      Bag in;
      Atoms(l.term, in);
      for (const std::string& w : l.toks) {
        auto k = known.find(Lower(w));
        if (k == known.end()) { continue; }
        for (auto& [m, n] : in) {  //white, said of a cat or of a man: English's two are one word here
          if (Leaf(m) && !k->second.contains(m) && std::ranges::any_of(k->second, [&](uint32_t o) { return terms.Get(o).s && Speaker::NodeOf(o) != Speaker::NodeOf(m) && syms.Name(terms.Get(o).v) == syms.Name(terms.Get(m).v); })) { k->second.insert(m); }
        }
        if (std::ranges::all_of(k->second, [&](uint32_t m) { std::string c = ClassOf(m); return !in.contains(m) && (c == "adverb" || c == "kind" || c == "quality" || c == "verb"); })) { aside.insert(&l); left[i] = {}; break; }
      }
    }
  }
  //ta, him, there whenever his is meant and he's not: it's his too (ta de gou)
  void LinkWhose(std::map<std::string, std::set<uint32_t>>& known, Links& links) {
    std::map<std::pair<std::string, uint32_t>, std::pair<int, int>> by;  //a word, whose: lessons with both; with the word, not him
    std::map<uint32_t, int> all;
    std::map<uint32_t, uint32_t> whose;  //him: his
    std::vector<Bag> in(lessons.size());
    for (size_t i = 0; i < lessons.size(); i++) { Atoms(lessons[i].term, in[i]); if (lessons[i].toks.size() < 2) { in[i].clear(); } for (auto& [m, n] : in[i]) { if (uint32_t o = OwnerOf(m)) { whose[o] = m; } } }
    for (size_t i = 0; i < lessons.size(); i++) {
      for (auto& [o, m] : whose) {
        if (in[i].empty() || in[i].contains(o)) { continue; }
        const bool is = in[i].contains(m);
        all[m] += is;
        std::set<std::string> had;
        for (const std::string& t : lessons[i].toks) { std::string w = Lower(t); auto k = known.find(w); if (k == known.end() || !k->second.contains(o) || !had.insert(w).second) { continue; } auto& b = by[{w, m}]; b.first += is; b.second++; }
      }
    }
    for (auto& [k, b] : by) { if (b.first >= ELIM && b.first * 10 >= all[k.second] * 9 && b.first * 2 > b.second) { known[k.first].insert(k.second); } }
  }
  static constexpr float ALIKE = 0.6f;  //of the shorter's letters shared
  std::map<std::pair<std::string, std::string>, bool> alikes;
  bool Alike(const std::string& a, const std::string& b) {
    auto it = alikes.find({a, b});
    return it != alikes.end() ? it->second : alikes[{a, b}] = Forms::Alike(a, b) >= ALIKE;
  }

  /******************** CONSTRUCTIONS ***********************/
  struct Node { uint32_t t = 0; std::vector<int> kids; int tok = -1; unsigned long long span = 0, lean = 0; };  //lean: words of no meaning that go with it (LEANING)
  struct Tree { std::vector<Node> n; std::vector<int> leaves; };
  static int Grow(uint32_t t, Tree& tr) {
    int me = tr.n.size();
    tr.n.push_back({t});
    const Term& x = terms.Get(t);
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
  /* DOUBTFUL: a word twice over (oğlan oğlanla koşar, the boy runs with the boy) may be said by either token, and which breaks
     up the fewest parts isn't surely right (the boy .. runs, with the boy between). Forms are learned from the other lessons first, then each such lesson is taken the way whose
     words are most as they'd be where they stand, and forms learned again from all */
  std::map<const Lesson*, std::vector<int>> chosen;  //each leaf's token; none: doubtful still
  static constexpr float BREAK = 0.2f;               //a part broken up, beside a form that's wrong there
  static constexpr size_t EACH_WAY = 24;                 //of one lesson, looked at
  bool Doubtful(const Links& links) {
    chosen.clear();
    for (const Lesson& l : lessons) {
      if (aside.contains(&l)) { continue; }
      Tree tr;
      Grow(l.term, tr);
      std::map<uint32_t, int> times;
      for (int i : tr.leaves) { times[tr.n[i].t]++; }
      if (std::ranges::none_of(times, [&](const auto& t) { return t.second > 1 && links.contains(t.first); })) { continue; }
      std::vector<std::vector<int>> ways;
      Align(l, links, tr, &ways);
      if (ways.size() > 1) { chosen[&l]; }
    }
    return !chosen.empty();
  }
  void Choose(const Links& links) {
    for (auto& [l, way] : chosen) {
      Tree tr;
      Grow(l->term, tr);
      std::vector<std::vector<int>> ways;
      Align(*l, links, tr, &ways);
      std::vector<uint32_t> at;
      uint32_t t = Placed(l->term, at);
      Placing p(at);
      const std::map<int, Feats> fs = Around(t, false);
      float least = 1e9f;
      std::vector<int> pick;
      for (const std::vector<int>& w : ways) {
        for (size_t k = 0; k < w.size(); k++) { tr.n[tr.leaves[k]].tok = w[k]; }
        Span(tr, 0);
        float off = BREAK * Broken(tr);
        for (auto& [i, f0] : fs) {
          if (i >= (int)w.size() || w[i] < 0 || Name(at[i])) { continue; }
          Feats f = f0;
          f.insert({"ctrl", ""});
          Settle(f, at[i]);
          uint32_t m = at[i];
          Forms* fm = FormsOf(m, f);
          if (!fm) { continue; }
          f["next"] = Next(l->heard, w[i]);
          f["after"] = After(l->heard, w[i]);
          const std::string form = Lower(l->toks[w[i]]);
          off += fm->Form(m, fm->CellOf(f)) == form ? 0 : CouldBe(*fm, m, form, f) ? 0.5f : 1;
        }
        if (off < least) { least = off; pick = w; }
      }
      way = pick;
    }
  }
  //Which token says which leaf: as many as can be, their parts broken up the least. ways: all that say as many and differ in words
  void Align(const Lesson& l, const Links& links, Tree& tr, std::vector<std::vector<int>>* ways = nullptr) const {
    std::vector<uint32_t> at;
    std::set<int> again;  //what's said once and meant twice (the flower that he saw _): only where it's said
    if (!Leaf(l.term)) {
      uint32_t t = PlacedAll(l.term, at);
      Placing here(at);
      std::vector<Piece2> ps;
      Pieces(t, {}, std::vector<int>(at.size(), -1), ps, 0);
      for (const Piece2& p : ps) { for (const Mem& m : p.g.ms) { if (m.type.ends_with("~") || m.type.ends_with("=")) { if (m.type[0] == 'P') { continue; } Again(m.t, again); } } }
    }
    if (auto c = chosen.find(&l); !ways && c != chosen.end() && c->second.size() == tr.leaves.size()) {
      for (size_t k = 0; k < tr.leaves.size(); k++) { tr.n[tr.leaves[k]].tok = c->second[k]; }
      Span(tr, 0);
      return;
    }
    std::vector<int> cur(tr.leaves.size(), -1), got;
    int bestn = -1, bestb = 0, steps = 0, most = -1;
    unsigned long long used = 0;
    std::function<void(size_t, int)> go = [&](size_t i, int n) {
      if (++steps > 20000 || n + (int)(tr.leaves.size() - i) < bestn) { return; }
      if (i == tr.leaves.size()) {
        for (size_t k = 0; k < cur.size(); k++) { tr.n[tr.leaves[k]].tok = cur[k]; }
        Span(tr, 0);
        int b = Broken(tr);
        if (n > bestn || (n == bestn && b < bestb)) { bestn = n; bestb = b; got = cur; }
        if (ways && n > most) { most = n; ways->clear(); }
        if (ways && n == most && ways->size() < EACH_WAY) {
          auto same = [&](const std::vector<int>& w) { for (size_t k = 0; k < w.size(); k++) { if ((w[k] < 0) != (cur[k] < 0) || (w[k] >= 0 && Lower(l.toks[w[k]]) != Lower(l.toks[cur[k]]))) { return false; } } return true; };
          if (std::ranges::none_of(*ways, same)) { ways->push_back(cur); }
        }
        return;
      }
      uint32_t t = tr.n[tr.leaves[i]].t;
      auto it = links.find(t);
      for (size_t k = 0; k < l.toks.size() && !again.contains(i); k++) {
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
  /* LEANING: a word that means nothing by itself, but is (nearly) always just before a thing, whatever the thing does in
     the sentence (les chiens aboient, j'aime les pommes; de l'eau), is part of saying the thing, not the sentence; one
     only there with things in one role (a mark of the object) is the sentence's */
  std::set<std::string> leaning;
  static bool Thing(const Tree& tr, int i) { std::string k = KindOf(tr.n[i].t); return k == "thing" || k == "kind"; }
  static void Things(const Tree& tr, int i, std::map<int, std::pair<int, std::string>>& at) {  //where each thing said begins: the widest there, its role
    const Node& n = tr.n[i];
    for (size_t k = 1; k < n.kids.size(); k++) {
      int c = n.kids[k];
      std::string h = Leaf(tr.n[n.kids[0]].t) ? ClassOf(tr.n[n.kids[0]].t) : "";
      if ((h == "verb" || h == "preposition") && tr.n[c].span && Thing(tr, c) && Together(tr, c)) { at.insert({Lo(tr.n[c].span), {c, h == "verb" ? std::to_string(k) : "at"}}); }
      Things(tr, c, at);
    }
  }
  void Leans(const Links& links) {
    leaning.clear();
    std::map<std::string, std::pair<int, std::map<std::string, int>>> by;  //word: times idle, roles of the thing after it
    for (const Lesson& l : lessons) {
      Tree tr;
      Grow(l.term, tr);
      Align(l, links, tr);
      std::map<int, std::pair<int, std::string>> at;
      Things(tr, 0, at);
      for (size_t k = 0; k < l.toks.size() && k < 63; k++) {
        if (tr.n[0].span >> k & 1) { continue; }
        auto& b = by[Lower(l.toks[k])];
        b.first++;
        size_t j = k + 1;
        while (j < l.toks.size() && j < 63 && !(tr.n[0].span >> j & 1)) { j++; }  //de l' eau: both lean
        if (auto it = at.find(j); it != at.end()) { b.second[it->second.second]++; }
      }
    }
    for (auto& [w, b] : by) {
      int n = 0, roles = 0;
      for (auto& [r, k] : b.second) { n += k; }
      for (auto& [r, k] : b.second) { roles += k > 1 && k * 10 >= n; }  //in a second role once: a lesson misread (fī albayt)
      bool art = std::ranges::any_of(links, [&](const auto& k) { return ClassOf(k.first) == "determiner" && k.second.contains(w); });  //les, an article elsewhere: here too, whatever else it is
      if (((b.first > 2 && n * 5 >= b.first * 4) || (art && n > 2)) && roles > 1) { leaning.insert(w); }
    }
  }
  void Lean(const Lesson& l, Tree& tr) const {
    if (leaning.empty()) { return; }
    std::map<int, std::pair<int, std::string>> at;
    Things(tr, 0, at);
    for (auto& [j, c] : at) {
      for (int k = j - 1; k >= 0 && !(tr.n[0].span >> k & 1) && leaning.contains(Lower(l.toks[k])); k--) { tr.n[c.first].lean |= 1ull << k; }
    }
  }
  struct Piece { Row row; std::map<std::string, uint32_t> fill; };  //fill: the word in each slot of a class
  //The smallest piece whose top is node i, and those under it
  static void Cut(const Lesson& l, const Tree& tr, int i, std::vector<Piece>& out) {
    const Node& n = tr.n[i];
    if (n.kids.empty()) { return; }
    Piece p;
    p.row.result = KindOf(n.t);
    p.row.asks = Asks(n.t);
    unsigned long long mine = i ? Range(n.span) | (p.row.result == "kind" ? 0 : n.lean) : (l.toks.size() >= 64 ? ~0ull : (1ull << l.toks.size()) - 1);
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
          for (size_t t = 0; t < l.toks.size(); t++) { if (c.lean >> t & 1) { b.row.parts.push_back({Lower(l.toks[t]), "", ""}); } }
          b.row.parts.push_back({"", "a", "kind"});
          b.row.meaning = Constructions::SlotSym("a");
          b.row.nums.insert(HeadNoun(c.t).num);
          out.push_back(b);
        }
        mine &= ~(Range(c.span) | c.lean);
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
    if (under.size() + p.fill.size() == 1 && n.kids.size() == 2) { p.row.nums.insert(HeadNoun(tr.n[n.kids[1]].t).num); }
    for (auto& [at, q] : parts) { if (!q.word.empty()) { mine &= ~(1ull << at); } }
    for (size_t k = 0; k < l.toks.size(); k++) { if (mine >> k & 1) { parts.push_back({(int)k, {Lower(l.toks[k]), "", ""}}); } }  //a word meaning nothing by itself: part of saying this
    std::ranges::stable_sort(parts, {}, [](const auto& x) { return x.first; });
    for (auto& [at, q] : parts) { p.row.parts.push_back(q); }
    out.push_back(p);
    for (int k : under) { Cut(l, tr, k, out); }
  }
  static std::string Shape(const Row& r) {  //its parts in order
    std::string s;
    for (const Part& p : r.parts) { s += Sep(s) + (p.slot.empty() ? p.word : "[" + p.slot + ": " + p.kind + "]"); }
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
  static std::multiset<std::string> Own(const Row& r) { std::multiset<std::string> out; for (const Part& p : r.parts) { if (p.slot.empty()) { out.insert(p.word); } } return out; }
  static bool Silent(const Row& r) { return r.parts.size() == 1 && !r.parts[0].slot.empty(); }
  //What a way of linking words makes of the lessons, and what it costs: parts to learn, words and meanings left over
  static constexpr int MOSTLY = 5;  //all but one in five
  void Rows(Way& way) {
    Leans(way.links);
    std::map<std::string, std::map<std::string, std::vector<Piece>>> by;  //meaning: order: pieces
    float cost = 0;
    std::set<std::string> idle;  //words meaning nothing by themselves: their rows cost, not their times
    for (const Lesson& l : lessons) {
      Tree tr;
      Grow(l.term, tr);
      Align(l, way.links, tr);
      Lean(l, tr);
      std::set<int> said;
      for (int k : tr.leaves) {
        const Node& n = tr.n[k];
        if (n.tok >= 0) { said.insert(n.tok); if (!Name(n.t) || Lower(l.toks[n.tok]) != Lower(Plain(n.t))) { way.words[Lower(l.toks[n.tok])][n.t]++; } }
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
        size_t ask = 0;  //a lesson misread now and then doesn't count
        for (const Piece& p : ps) { ask += p.row.asks; r.nums.insert(p.row.nums.begin(), p.row.nums.end()); }
        r.asks = ask * MOSTLY >= ps.size() * (MOSTLY - 1) && Silent(r);
        r.plain = std::ranges::none_of(ps, [](const Piece& p) { return p.row.asks; });
        made.push_back(r);
      }
      bool other = std::ranges::any_of(made, [](const Row& r) { return r.asks; });
      for (Row& r : made) { r.plain = r.plain && other; }
      size_t mi = std::distance(orders.begin(), orders.find(most)), i = 0;
      for (auto& [s, ps] : orders) {  //EXCEPTIONS: the words only ever in the rarer order
        size_t me = i++;
        if (me == mi || Own(made[me]) != Own(made[mi])) { continue; }  //other words in it: not the same said in another order
        std::set<std::string> slots;
        for (const Piece& p : ps) { for (auto& [slot, x] : p.fill) { slots.insert(slot); } }
        for (const std::string& slot : slots) {
          //std::set<uint32_t> here, there;
          std::map<uint32_t, int> here, there;  //times
          if (std::ranges::count_if(ps, [&](const Piece& p) { return !p.fill.contains(slot); }) * MOSTLY > (int)ps.size()) { continue; }  //a phrase there in some: not a word's own way
          for (const Piece& p : ps) { if (p.fill.contains(slot)) { here[p.fill.at(slot)]++; } }
          for (const Piece& p : orders[most]) { if (p.fill.contains(slot)) { there[p.fill.at(slot)]++; } }
          //if (there.empty() || std::ranges::any_of(here, [&](uint32_t h) { return there.contains(h); })) { continue; }
          std::set<uint32_t> ws;  //those of this order, but for a lesson misread now and then
          int own = 0;
          for (auto& [w, k] : here) { auto o = there.find(w); if (o == there.end() || o->second * 4 <= k) { ws.insert(w); own += k; } }
          bool pros = own > 2 && std::ranges::all_of(ws, [](uint32_t w) { return Pronoun(w); });  //only pronouns here, only phrases there (le chien le voit)
          if ((there.empty() && !pros) || ws.empty() || own * MOSTLY < (int)ps.size() * (MOSTLY - 1)) { continue; }
          made[me].only[slot] = ws;
          made[mi].never[slot].insert(ws.begin(), ws.end());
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
    two = toldTwo;
    int was = tries;
    tries = 0;
    Fit1();
    for (int i = 0; i < 3 && Twos(); i++) { Fit1(); }  //what's two words is seen once the others are known
    tries = was;
    if (tries) { Fit1(); }
    if (lessons.empty()) { return; }
    Keeping words_;
    Forming here(formedTags);
    Phrases();
    if (!literals.empty()) { Compose(said_); }  //what they say word by word shows how those words go: il y a, y before a
  }
  /* A form heard once or twice may be taken for the word beside it: niuvilaunngittangit, did not buy, for girl. But nearly
     all that's said of buying has niuvi in it, and of a girl niviaqsia: a form without the piece its word's others have,
     and with that of another word meant wherever it's heard, is that one's. Words with no such piece (go, went) are left */
  static constexpr float ROOTED = 0.75f;  //of the times a word is heard, with its piece
  static constexpr size_t PIECE = 3, ROOTS = 5;  //letters of a piece, at least; forms of a word, to have one
  static std::string RootOf(const std::map<std::string, int>& forms) {
    if (forms.size() < ROOTS) { return ""; }
    int all = 0;
    for (auto& [f, n] : forms) { all += n; }
    std::string best;
    std::set<std::string> had;
    int tried = 0;
    std::vector<std::pair<int, std::string>> most;
    for (auto& [f, n] : forms) { most.push_back({-n, f}); }
    std::ranges::sort(most);
    for (auto& [k, f] : most) {  //of one of the likeliest
      if (tried++ == 3) { break; }
      const Forms::Word x = Forms::Letters(f);
      for (size_t i = 0; i < x.size(); i++) {
        for (size_t j = i + PIECE; j <= x.size(); j++) {
          std::string s = Forms::Join({x.begin() + i, x.begin() + j});
          if (s.size() <= best.size() || !had.insert(s).second) { continue; }
          int with = 0;
          for (auto& [g, n] : forms) { with += g.contains(s) ? n : 0; }
          if (with >= all * ROOTED) { best = s; }
        }
      }
    }
    return best;
  }
  void Rooted(const std::vector<Left>& left, Links& links) {
    std::map<uint32_t, std::map<std::string, int>> of;
    for (auto& [w, ms] : words) { for (auto& [m, n] : ms) { if (const std::string c = ClassOf(m); c == "verb" || c == "kind" || c == "quality") { of[m][w] += n; } } }
    std::map<uint32_t, std::string> root;
    for (auto& [m, fs] : of) { if (std::string s = RootOf(fs); !s.empty()) { root[m] = s; } }
    if (root.size() < 2) { return; }
    std::map<std::string, std::map<uint32_t, int>> with;  //a word: what's meant where it's heard, how often
    std::map<std::string, int> times;
    for (const Left& x : left) { for (auto& [w, n] : x.w) { times[w]++; for (auto& [m, k] : x.m) { with[w][m]++; } } }
    for (auto& [w, ms] : words) {
      for (auto& [m, n] : std::map<uint32_t, int>(ms)) {
        auto r = root.find(m);
        if (r == root.end() ? !Tag(m).size() : w.contains(r->second)) { continue; }  //nor is a form of a woman (arnanga) the word for owning
        for (auto& [m2, s] : root) {
          if (m2 == m || !w.contains(s) || with[w][m2] < times[w]) { continue; }
          ms.erase(m);
          links[m].erase(w);
          ms[m2] += n;
          links[m2].insert(w);
          break;
        }
      }
    }
  }
  void Fit1() {
    Keeping words_;
    best.clear();
    tried = 0;
    words.clear();
    saidAs.clear();
    rows.clear();
    unsure.clear();
    goals.clear();
    chosen.clear();
    if (lessons.empty()) { return; }
    Sounds();
    std::vector<Left> left;
    std::map<uint32_t, bool> points;
    for (const Lesson& l : lessons) {
      std::vector<uint32_t> cs;
      Clauses(l.term, cs);
      for (uint32_t m : cs) { if (!points.contains(m)) { points[m] = std::ranges::any_of(lessons, [&](const Lesson& k) { return Pointed(k.term, m); }); } }
    }
    for (const Lesson& l : lessons) {
      Left x;
      Atoms(l.term, x.m);
      std::vector<uint32_t> cs;
      Clauses(l.term, cs);
      for (uint32_t m : cs) { if (points[m]) { if (auto it = x.m.find(m); it != x.m.end() && !--it->second) { x.m.erase(it); } } }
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
    had.clear();
    for (const Left& x : left) { for (auto& [m, n] : x.m) { had[m]++; } }
    Links base;
    aside.clear();
    Helpers(left, base);
    Eliminate(left, base);
    Fused(left);
    for (int off = 0; off <= tries; off++) { Link(left, base, off); }  //the likeliest first
    words = best[0].words;
    rows = best[0].rows;
    Links links = best[0].links;
    for (const Way& w : best) {
      for (auto& [k, m] : best[0].words) {
        auto it = w.words.find(k);
        if (it == w.words.end() || it->second != m) { unsure.insert(k); }
      }
      for (auto& [k, m] : w.words) { if (!words.contains(k)) { unsure.insert(k); } }
    }
    if (!helpers.empty()) {  //du is said of what is and of what will be (ikusiko du): so gaituzte is too, heard of only one
      std::map<std::pair<uint32_t, uint32_t>, int> share;
      for (const std::string& w : helpers) { if (auto it = words.find(w); it != words.end()) { for (auto& [a, n] : it->second) { for (auto& [b, k] : it->second) { if (a != b && When(Tag(a)) && When(Tag(b))) { share[{a, b}]++; } } } } }
      for (const std::string& w : helpers) { if (auto it = words.find(w); it != words.end()) { const std::map<uint32_t, int> had1 = it->second; for (auto& [p, n] : share) { if (n >= IDLE_SHARE && had1.contains(p.first)) { it->second.insert({p.second, 1}); } } } }
    }
    Rooted(left, links);
    ToldHelps(links);
    for (auto& [w, ms] : words) { for (auto& [m, n] : ms) { saidAs[m][w] += n; } }
    best.clear();
    formedTags = FormedOf(links);
    Forming here(formedTags);
    const bool doubt = Doubtful(links);
    Change(links, !doubt);
    if (doubt) { Choose(links); Change(links); }
    //Supply();
    literals.clear();
    Compose(links);
    said_ = links;
  }
  //A lesson; false if it's one already had
  bool Add(const std::string& form, const std::string& means, uint32_t term) {
    std::vector<std::string> ts = Tokens(form);
    if (ts.empty() || ts.size() > 60) { return false; }
    for (const Lesson& l : lessons) { if (l.term == term && Tokens(l.form) == ts) { return false; } }
    lessons.push_back({form, means, ts, term, false, ts});
    fitted = false;
    return true;
  }
  //Its rules, those most used first: orders of two parts, how a part is said, set phrases, genders, forms
  std::vector<std::string> Grammar() {
    Fit();
    Forming with(formedTags);
    std::vector<std::string> out;
    //How a part, a condition and what's said are written: @PAST is past, wme 43724 is the word itself
    static const std::map<std::string, std::string> names = {{"V", "verb"}, {"S", "subject"}, {"O", "object"}, {"O2", "second object"}, {"A", "quality"}, {"E", "inner clause"}, {"P", "phrase"}, {"adv", "adverb"}, {"N", "noun"}, {"det", "a / the"}, {"nodet", "no a / the"}, {"num", "number"}, {"adj", "adjective"}, {"of", "of"}, {"own", "owner"}, {"rel", "relative"}, {"prep", "preposition"}, {"T", "its thing"}, {"J", "joining word"}, {"L", "first"}, {"R", "second"}, {"S_", "no subject"}, {"O_", "no object"}};
    auto word = [&](const std::string& w) { if (w == COUNTER) { return std::string("its measure word"); } uint32_t m = Coded(w); return m ? Lower(TermStr(m)) : w.substr(0, w.find('\x07')); };
    auto part = [&](const std::string& y) {
      std::string b = y.substr(0, y.find(':')), w = y.contains(':') ? word(y.substr(y.find(':') + 1)) : "", about = b.ends_with("~") ? " (what it's about)" : b.ends_with("=") ? " (the same one)" : "";
      if (!about.empty()) { b.pop_back(); }
      auto it = names.find(b);
      return (w.empty() ? "" : "\"" + w + "\" of ") + (it != names.end() ? it->second : Lower(b[0] == '@' ? b.substr(1) : b)) + about;
    };
    auto when = [&](const std::string& f, const std::string& v) { return f[0] == 'w' && f != "wh" && !v.empty() && std::isdigit((unsigned char)v[0]) ? f.substr(1) + " " + Lower(TermStr(std::stoul(v))) : f + " " + v; };
    std::vector<std::pair<int, std::string>> rules;
    std::function<void(const Choice&, int, const std::string&, const std::function<std::string(const std::string&)>&)> walk = [&](const Choice& r, int i, const std::string& ifs, const auto& say) {
      const Choice::Node& n = r.nodes[i];
      if (n.yes >= 0) { walk(r, n.yes, ifs + (ifs.empty() ? "   if " : ", ") + when(n.f, n.v), say); walk(r, n.no, ifs, say); return; }
      auto m = std::ranges::max_element(n.n, {}, [](const auto& p) { return p.second; });
      if (m != n.n.end()) { rules.push_back({-(int)n.all, say(m->first) + ifs + "   (" + std::to_string((int)m->second) + " of " + std::to_string((int)n.all) + ")"}); }
    };
    for (auto& [k, r] : order) {
      if (r.nodes.empty()) { continue; }
      std::string a = part(k.substr(0, k.find('|'))), b = part(k.substr(k.find('|') + 1));
      walk(r, 0, "", [&](const std::string& way) { return "order: " + (way == "<" ? a + ", " + b : b + ", " + a); });
    }
    for (auto& [k, r] : said) {
      if (r.nodes.empty()) { continue; }
      walk(r, 0, "", [&](const std::string& how) {
        std::string s;
        for (const std::string& w : SplitTrim(how, ' ')) { s += Sep(s, " + ") + (w == "W" ? std::string("its word") : "\"" + word(w) + "\""); }
        return "said: " + part(k) + ": " + (s.empty() ? "unsaid" : s);
      });
    }
    std::ranges::stable_sort(rules, {}, [](const auto& p) { return p.first; });
    for (auto& [n, s] : rules) { out.push_back(s); }
    auto plain = [](uint32_t t) { return TermStr(Constructions::Map(t, [](uint32_t s) -> uint32_t { int i = SlotNo(s); return i < 0 ? 0 : MkTag("_" + std::to_string(i + 1)); })); };
    for (const Phrase& p : set) {
      std::vector<Mem> in;
      std::vector<uint32_t> as;
      uint32_t v = 0;
      for (const Mem& m : p.literal) { if (Wraps(m)) { in.push_back(m); } else if (m.type == "V") { v = m.t; } else { as.push_back(m.t); } }
      out.push_back("phrase: " + p.from + "   word by word " + plain(Wrap(in, MkApp(v, as))) + ", means " + plain(p.usual) + "   (" + std::to_string(p.n) + ")");
    }
    std::map<int, std::string> gs;
    for (auto& [n, g] : gender) { gs[g] += " " + Lower(TermStr(n)); }
    for (auto& [g, s] : gs) { out.push_back("gen " + std::to_string(g) + ":" + s); }
    for (const std::string& x : matching.Lines()) { out.push_back(x); }
    for (auto& [cls, fm] : forms) { for (const std::string& x : fm.Lines(cls)) { out.push_back(x); } }
    for (const std::string& x : told) { out.push_back("told: " + x); }
    return out;
  }

  /******************** TOLD ***********************/
  /* What's said of the language in words (TAI.h TAUGHT IN WORDS): which of two parts comes first, a word's form, a noun's
     gender, a word that marks something. What the lessons show outweighs it: it's for what they don't.
     And what neither says is worked out (Supply): the orders of parts heard in some constructions hold in those not heard
     (a verb with no object, a place with an object there), so each lesson says something of all; no word for the, or for
     now, and it's left unsaid */
  struct Mark { std::string word, what; int side = 0; };  //what: a tag, or not; side: -1 first, 1 last, 0 not told
  std::set<std::pair<std::string, std::string>> before;    //parts: verb subject object adjective noun article preposition place not
  std::vector<Form1> toldForms;
  std::map<std::string, std::string> toldGender;           //word: what its gender is called
  std::vector<Mark> marks;
  /* When a word is used, as told (USES): laquelle for feminine nouns, bel before a vowel sound, qui for people after a
     preposition, lesquels the plural of lequel (base: the word it's instead of) */
  struct Use {
    std::string word, base;
    Feats when;        //gen feminine, masculine; num one, many; is person, thing; next vowel, other
    std::string part;  //S, O, P (after a preposition), "" wherever it is
  };
  std::vector<Use> uses;
  std::set<std::string> fixed;                             //told not to change: qui
  /* KINDS OF WORDS told of (classes: kind a noun, quality an adjective, verb, determiner): what they agree in, that they
     don't change, what they end in where (the feminine of adjectives ends in e), what gender nouns ending so are, and how
     letters are written before others. For what lessons don't show */
  struct End1 { std::string cls, feat, value, end; };      //value: PLURAL, PAST, or what a gender is called
  std::map<std::string, std::set<std::string>> agree;      //quality: gen num
  std::set<std::string> still;
  std::vector<End1> toldEnds;
  std::map<std::string, std::string> nounEnds;             //a: feminine
  std::vector<Forms::Spell> spells;
  std::set<std::string> numbers;                           //one, many: those any lesson showed
  std::set<std::string> own;                               //words that are part of a construction: never a guessed thing
  std::vector<std::string> told;                           //the sentences, kept as the lessons are
  static constexpr float TOLD_W = 2, GUESSED_W = 3, UNSAID_W = 5;
  //What part of what's said each slot (and the word for not) of a construction is
  static void Parts(uint32_t m, std::map<std::string, std::string>& out, const std::string& as = "") {
    std::string s = Constructions::SlotOf(m);
    if (!s.empty()) { if (!as.empty()) { out[s] = as; } return; }
    const Term& x = terms.Get(m);
    if (x.k != TK::App) { return; }
    std::string h = Constructions::SlotOf(x.args[0]);
    size_t n = x.args.size();
    if (h.empty()) {
      if (Speaker::NodeOf(x.args[0]) == CORE(not_)) { out["not"] = "not"; }
      if (Speaker::NodeOf(x.args[0]) && Speaker::Branch(x.args[0]) == "action") { for (size_t i = 1; i < n; i++) { Parts(x.args[i], out, i == 1 ? "subject" : "object"); } return; }
      for (size_t i = 1; i < n; i++) { Parts(x.args[i], out, as.empty() ? "whole" : as); }
      return;
    }
    const std::string& k = kindOf->at(h);
    if (k == "verb") { out[h] = "verb"; for (size_t i = 1; i < n; i++) { Parts(x.args[i], out, i == 1 ? "subject" : "object"); } }
    else if (k == "preposition") { out[h] = "preposition"; if (n == 3) { Parts(x.args[1], out, "verb"); } Parts(x.args[n - 1], out, "place"); }
    else if (k == "quality" || k == "determiner") { out[h] = k == "quality" ? "adjective" : "article"; Parts(x.args[1], out, "noun"); }
  }
  inline static const std::map<std::string, std::string>* kindOf = nullptr;  //of the row Parts looks at: its slots' kinds
  static std::vector<std::string> PartsOf(const Row& r) {  //in the order said, "" what's none
    std::map<std::string, std::string> kinds, by;
    for (const Part& p : r.parts) { if (!p.slot.empty()) { kinds[p.slot] = p.kind; } }
    kindOf = &kinds;
    Parts(r.meaning, by);
    int own = std::ranges::count_if(r.parts, [](const Part& p) { return p.slot.empty(); });
    std::vector<std::string> out;
    for (const Part& p : r.parts) { std::string k = p.slot.empty() ? (own == 1 && by.contains("not") ? "not" : own == 1 ? "=" + p.word : "") : by.contains(p.slot) ? by[p.slot] : ""; out.push_back(k == "whole" ? (by.contains("not") ? "verb" : "") : k); }
    return out;
  }
#if 0  //told orders are COMPOSING's now: Heeded
  void Supply() {
    std::map<std::pair<std::string, std::string>, float> first;  //how often one part came before another
    std::string no;                                              //the word for not
    std::set<std::string> have;
    std::set<uint32_t> said;                                     //meanings with a row of any kind
    for (const Row& r : rows) {
      std::vector<std::string> ps = PartsOf(r);
      for (size_t i = 0; i < ps.size(); i++) {
        if (ps[i] == "not" && no.empty()) { no = r.parts[i].word; }
        for (size_t j = i + 1; j < ps.size(); j++) { if (!ps[i].empty() && !ps[j].empty() && ps[i] != ps[j]) { first[{ps[i], ps[j]}] += r.n; } }
      }
      have.insert(Means(r));
      said.insert(r.meaning);
    }
    for (const Mark& m : marks) { if (m.what == "not" && no.empty()) { no = m.word; } }
    std::map<std::string, std::string> when;  //a tense's own word
    for (const Row& r : rows) {
      int own = 0;
      std::string w;
      for (const Part& p : r.parts) { if (p.slot.empty()) { own++; w = p.word; } }
      const Term& x = terms.Get(r.meaning);
      if (own == 1 && x.k == TK::App && KindOf(r.meaning) == "statement") { when[Tag(x.args[0])] = w; }
    }
    for (const Mark& m : marks) { if ((m.what == "PAST" || m.what == "PRESENT" || m.what == "FUTURE") && !when.contains(m.what)) { when[m.what] = m.word; } }
    std::map<std::pair<std::string, std::string>, float> heard = first;
    for (auto [a, b] : before) {
      if (!no.empty()) { if (a == "=" + no) { a = "not"; } if (b == "=" + no) { b = "not"; } }  //ni comes before the verb
      if (!heard.contains({a, b}) && !heard.contains({b, a})) { first[{a, b}] += 1; }
    }
    for (const Mark& m : marks) { if (m.what == "not" && no == m.word) { if (m.side) { first[m.side < 0 ? std::make_pair("not", "verb") : std::make_pair("verb", "not")] += 1; } } }
    auto key = [](uint32_t node) { uint32_t s = tree.nodes[node].name; return MkWord(tree.senses[s].sym, s); };
    auto slot = [](const char* s) { return Constructions::SlotSym(s); };
    auto tag = [](const char* t) { return MkTag(t); };
    auto add = [&](const std::string& result, uint32_t meaning, std::vector<Part> ps, float cost) {
      Row r;
      r.result = result;
      r.parts = ps;
      r.meaning = meaning;
      r.cost = cost;
      r.guess = true;
      rows.push_back(r);
    };
    //A meaning no row has, in the order its parts take elsewhere; each order that does as well
    auto order = [&](const std::string& result, uint32_t meaning, std::vector<Part> ps) {
      Row r;
      r.result = result;
      r.meaning = meaning;
      r.parts = ps;
      if (have.contains(Means(r))) { return; }
      std::vector<int> ix(ps.size());
      for (size_t i = 0; i < ix.size(); i++) { ix[i] = i; }
      std::vector<std::string> parts = PartsOf(r);
      std::vector<std::vector<int>> best;
      float top = -1e9, sure = 0;
      do {
        float s = 0;
        bool all = true, apart = false;  //a preposition and its place stay together
        for (size_t i = 0; i < ix.size(); i++) {
          if (parts[ix[i]] == "preposition") { apart = !((i && parts[ix[i - 1]] == "place") || (i + 1 < ix.size() && parts[ix[i + 1]] == "place")); }
        }
        if (apart) { continue; }
        for (size_t i = 0; i < ix.size(); i++) {
          for (size_t j = i + 1; j < ix.size(); j++) {
            auto a = first.find({parts[ix[i]], parts[ix[j]]}), b = first.find({parts[ix[j]], parts[ix[i]]});
            float x = a == first.end() ? 0 : a->second, y = b == first.end() ? 0 : b->second;
            if (x + y > 0) { s += (x - y) / (x + y); } else { all = false; }
          }
        }
        for (size_t i = 0; i + 1 < ix.size(); i++) {  //not, or a tense's word, by its verb
          const std::string &x = parts[ix[i]], &y = parts[ix[i + 1]];
          auto mark = [](const std::string& p) { return p == "not" || p.starts_with("="); };
          if ((mark(x) && y == "verb") || (x == "verb" && mark(y))) { s += 0.1f; }
        }
        if (s > top + 1e-4) { top = s; best.clear(); sure = all; }
        if (s > top - 1e-4) { best.push_back(ix); }
      } while (std::ranges::next_permutation(ix).found);
      if (best.size() > 6) { best.resize(6); }
      for (auto& b : best) {
        std::vector<Part> o;
        for (int i : b) { o.push_back(ps[i]); }
        add(result, meaning, o, (sure ? TOLD_W : GUESSED_W) + (best.size() - 1) * 0.5f);
      }
    };
    uint32_t a = slot("a"), b = slot("b"), c = slot("c"), d = slot("d");
    Part V{"", "a", "verb"}, S{"", "b", "thing"}, O{"", "c", "thing"};
    order("event", MkApp(a, {b}), {S, V});
    order("event", MkApp(a, {b, c}), {S, V, O});
    order("kind", MkApp(a, {b}), {{"", "a", "quality"}, {"", "b", "kind"}});
    order("thing", MkApp(a, {b}), {{"", "a", "determiner"}, {"", "b", "kind"}});
    if (uint32_t be = key(CORE(being)); saidAs.contains(be)) { order("event", MkApp(a, {b, c}), {S, V, {"", "c", "quality"}}); }
    else { order("event", MkApp(be, {a, b}), {{"", "a", "thing"}, {"", "b", "quality"}}); }
    Part P{"", "a", "preposition"}, V2{"", "b", "verb"}, S2{"", "c", "thing"};
    order("event", MkApp(a, {MkApp(b, {c}), d}), {S2, V2, P, {"", "d", "thing"}});
    order("event", MkApp(a, {MkApp(b, {c, d}), slot("e")}), {S2, V2, {"", "d", "thing"}, P, {"", "e", "thing"}});
    if (!no.empty()) {
      uint32_t n = key(CORE(not_));
      Part N{no, "", ""};
      order("event", MkApp(n, {MkApp(a, {b})}), {S, N, V});
      order("event", MkApp(n, {MkApp(a, {b, c})}), {S, N, V, O});
    }
    for (auto& [tense, w] : when) {
      if (!first.contains({"=" + w, "verb"}) && !first.contains({"verb", "=" + w})) { continue; }  //said round the whole of it
      Part M{w, "", ""};
      order("statement", MkApp(tag(tense.c_str()), {MkApp(a, {b})}), {S, M, V});
      order("statement", MkApp(tag(tense.c_str()), {MkApp(a, {b, c})}), {S, M, V, O});
    }
    //Marks told of, then what no word says
    struct Way1 { const char* result; const char* what; const char* kind; };
    for (const Way1& w : {Way1{"statement", "PRESENT", "event"}, Way1{"statement", "PAST", "event"}, Way1{"statement", "FUTURE", "event"}, Way1{"kind", "PLURAL", "kind"}, Way1{"question", "QUESTION", "statement"}}) {
      uint32_t m = MkApp(tag(w.what), {a});
      if (said.contains(m)) { continue; }
      Part x{"", "a", w.kind};
      bool any = false;
      for (const Mark& k : marks) {
        if (k.what != w.what) { continue; }
        any = true;
        if (k.side <= 0) { add(w.result, m, {{k.word, "", ""}, x}, TOLD_W + (k.side ? 0 : 0.5f)); }
        if (k.side >= 0) { add(w.result, m, {x, {k.word, "", ""}}, TOLD_W); }
      }
      if (!any) { add(w.result, m, {x}, UNSAID_W - (std::string(w.what) == "PRESENT" ? 1 : 0)); }
    }
    for (const char* art : {"the", "a"}) {
      uint32_t w = key(Core::Find(tree, art, ""));
      if (!saidAs.contains(w) && !said.contains(MkApp(w, {a}))) { add("thing", MkApp(w, {a}), {{"", "a", "kind"}}, UNSAID_W - (std::string(art) == "the" ? 0.5f : 0)); }
    }
    for (const char* g : {"statement", "question"}) { goals.insert({g, 1}); }
    numbers.clear();
    for (const Row& r : rows) { numbers.insert(r.nums.begin(), r.nums.end()); }
    own.clear();
    for (const Row& r : rows) { for (const Part& p : r.parts) { if (p.slot.empty()) { own.insert(p.word); } } }
  }
#endif

  //The old way, by whole constructions (CONSTRUCTIONS): replaced by COMPOSING, whose small rules read and say more with less
#if 0
  /******************** READING ***********************/
  /* The least costly way constructions make one meaning of all the words (rarer ones cost more). A word not known is taken
     for any class at GUESS_W: zog*. A bare noun is a thing where one is wanted, dearly
     unless the lessons had one. What nothing marks (a language with no
     the, no plural) reads as what the lessons said most */
  static constexpr float GUESS_W = 6, BARE_W = 8, NAME_W = 2, ASK_W = 4, FORM_W = 8, NEW_W = 0.3f, ODD_W = 5;  //FORM_W: a word in a form it doesn't take there; NEW_W: a form worked out, not heard; ODD_W: a number never heard so (a girls)
  static constexpr int KEEP = 12;  //readings kept of a span
  struct Got { float cost = 1e9; uint32_t term = 0; float forms = 0; float All() const { return cost + forms; } };  //forms: what its words' forms cost, as far as is known yet
  using Gots = std::vector<Got>;
  struct Chart { std::vector<std::string> toks, heard; std::vector<uint32_t> at; std::vector<int> tokAt; std::map<std::tuple<std::string, int, int, bool>, Gots> had; bool guess = true; };  //guess: constructions no lesson showed too
  static void Keep(Gots& g, Got x) {
    for (Got& y : g) { if (y.term == x.term) { y.cost = std::min(y.cost, x.cost); return; } }
    g.push_back(x);
    std::ranges::stable_sort(g, {}, &Got::All);
    if (g.size() > KEEP) { g.pop_back(); }
  }
  static bool Allowed(const Row& r, const std::string& slot, uint32_t t) {
    t = Bare(t);
    //Two pronouns or more and nothing else: it's how pronouns go (je le vois), those not heard there too
    auto in = [&](const std::set<uint32_t>& ws) { return ws.contains(t) || (Pronoun(t) && ws.size() > 1 && std::ranges::all_of(ws, [](uint32_t w) { return Pronoun(w); })); };
    if (auto it = r.only.find(slot); it != r.only.end() && !in(it->second)) { return false; }
    if (auto it = r.never.find(slot); it != r.never.end() && in(it->second)) { return false; }
    return true;
  }
  static uint32_t Fill(uint32_t m, const std::map<std::string, uint32_t>& f) {
    return Constructions::Map(m, [&](uint32_t s) -> uint32_t { std::string n = Constructions::SlotOf(s); return n.empty() ? 0 : f.at(n); });
  }
  //Readings of words i..j as a kind; twice: this kind was just marked by nothing (a kind that's plural, unsaid: once)
  const Gots& Span(Chart& c, const std::string& kind, int i, int j, bool twice = false) {
    auto key = std::make_tuple(kind, i, j, twice);
    if (auto it = c.had.find(key); it != c.had.end()) { return it->second; }
    c.had[key] = {};  //in progress: nothing yet
    Gots out;
    if (j == i + 1) {
      std::string w = Lower(c.toks[i]);
      auto word = [&](float cost, uint32_t m) {  //the word at i, as a place of its own
        int k = 0;
        while (k < (int)c.at.size() && !(c.at[k] == m && c.tokAt[k] == i)) { k++; }
        if (k == (int)c.at.size()) { c.at.push_back(m); c.tokAt.push_back(i); }
        Keep(out, {cost, PlaceSym(k)});
      };
      if (auto s = shorts.find(Lower(c.heard[i])); s != shorts.end()) {  //l': what la means too
        for (size_t k = 1; k < s->second.size(); k++) { if (auto o = words.find(s->second[k]); o != words.end()) { for (auto& [m, n] : o->second) { if (ClassOf(m) == kind) { word(NEW_W, m); } } } }
      }
      auto it = words.find(w);
      auto fs = sayable.find(w);
      if (it != words.end() || fs != sayable.end()) {
        int all = 0;
        if (it != words.end()) {
          for (auto& [m, n] : it->second) { all += n; }
          for (auto& [m, n] : it->second) { if (ClassOf(m) == kind) { word(-std::log((float)n / all), m); } }
        }
        if (fs != sayable.end()) { for (uint32_t m : fs->second) { if (ClassOf(m) == kind && !(it != words.end() && it->second.contains(m))) { word(NEW_W, m); } } }
      } else if (kind == "thing" && std::isupper((unsigned char)c.toks[i][0])) { word(NAME_W, MkTag(c.toks[i] + "*")); }
      else if ((kind == "kind" || kind == "verb" || kind == "quality") && !own.contains(w)) { word(GUESS_W, MkTag(w + "*")); }
    }
    if (kind == "thing") { for (const Got& g : Gots(Span(c, "kind", i, j))) { Keep(out, {g.cost + BARE_W, g.term, g.forms}); } }
    for (const Row& r : rows) {
      if (r.result != kind || (int)r.parts.size() > j - i || (r.guess && !c.guess)) { continue; }
      bool loop = Silent(r) && r.parts[0].kind == kind;
      if (loop && twice) { continue; }
      std::map<std::string, uint32_t> f;
      std::function<void(size_t, int, float)> go = [&](size_t p, int at, float cost) {
        if (p == r.parts.size()) {
          if (at != j) { return; }
          uint32_t t = Fill(r.meaning, f);
          bool ask = (r.asks || r.plain) && Asks(t);
          if (!r.nums.empty()) { if (std::string k = HeadNoun(f.begin()->second).num; !r.nums.contains(k) && numbers.contains(k)) { cost += ODD_W; } }  //a girls; where no lesson has many, that says nothing
          if (!r.asks || ask) { Keep(out, {cost + (r.plain && ask ? ASK_W : 0), t, FORM_W * Misformed(t, c.heard, c.tokAt, true)}); }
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
  uint32_t Read(const std::string& text) {  //by what lessons showed, unless what's guessed fits much better (GUESS_OVER)
    float shown = 0, all = 0;
    uint32_t a = Read(text, false, shown), b = Read(text, true, all);
    return a && shown < all + GUESS_OVER ? a : b;
  }
  static constexpr float GUESS_OVER = 2;
  uint32_t Read(const std::string& text, bool guess, float& cost) {
    Fit();
    Forming with(formedTags);
    Chart c;
    c.heard = Apart(Glue(Pieced(text)));
    c.toks = Plainly(c.heard);
    for (size_t i = 0; i < c.heard.size(); i++) { if (c.heard[i].starts_with("-")) { c.heard[i] = c.toks[i]; } }
    c.guess = guess;
    if (c.toks.empty()) { return 0; }
    Placing here(c.at);
    Got top;
    int all = 0;
    for (auto& [k, n] : goals) { all += n; }
    for (auto& [k, n] : goals) {
      for (const Got& g : Span(c, k, 0, c.toks.size())) {
        float w = g.cost + FORM_W * Misformed(g.term, c.heard, c.tokAt, false) - std::log((float)n / all) + (k == "statement" && Asks(g.term) ? ASK_W : 0);
        if (w < top.cost) { top = {w, g.term}; }
      }
    }
    cost = top.cost;
    return top.term ? BareAll(top.term) : 0;
  }

  /******************** SAYING ***********************/
  /* The same constructions the other way: one whose meaning t is, its slots said the same way, the least costly. A concept
     it has no word for is left as its key, starred (house*), and noted in lacks */
  struct Out { float cost = 1e9; std::string s; int guess = 0; };  //guess: constructions in it no lesson showed
  std::set<uint32_t> lacks;
  static constexpr float SAID_W = 2;  //how much a verb's own way with a tense weighs beside which constructions are common
  static bool Match(uint32_t p, uint32_t t, std::map<std::string, uint32_t>& f) {
    if (std::string s = Constructions::SlotOf(p); !s.empty()) { return f.insert({s, t}).second; }
    if (p == t) { return true; }
    if (p == Bare(t)) { return ClassOf(t)[0] != '='; }  //a tense to be said by its word isn't left unsaid
    const Term& x = terms.Get(p), y = terms.Get(t);
    if (x.k != TK::App || y.k != TK::App || x.args.size() != y.args.size()) { return false; }
    for (size_t i = 0; i < x.args.size(); i++) { if (!Match(x.args[i], y.args[i], f)) { return false; } }
    return true;
  }
  Out Put(uint32_t t, const std::string& kind, std::map<std::pair<uint32_t, std::string>, Out>& had, std::map<int, Feats>& around) {
    auto key = std::make_pair(t, kind);
    if (auto it = had.find(key); it != had.end()) { return it->second; }
    had[key] = {};
    Out best;
    if (Leaf(t)) {
      if (!Fits(ClassOf(t), kind)) { return best; }
      if (Name(t)) { return had[key] = {0, Plain(t)}; }
      uint32_t w = Bare(t);
      auto it = saidAs.find(w);
      if (it == saidAs.end()) { return had[key] = {GUESS_W, TermStr(w) + "*"}; }
      Feats f = around[PlaceOf(t)];
      Settle(f, w);
      if (Forms* fm = FormsOf(w, f)) { return had[key] = {0, fm->Form(w, fm->CellOf(f))}; }  //its form here
      int all = 0, most = 0;
      for (auto& [w, n] : it->second) { all += n; if (n > most) { most = n; best.s = w; } }
      best.cost = -std::log((float)most / all);
      return had[key] = best;
    }
    for (const Row& r : rows) {
      if (!Fits(r.result, kind) || (r.asks && !Asks(t))) { continue; }
      std::map<std::string, uint32_t> f;
      if (!Match(r.meaning, t, f)) { continue; }
      Out o{r.cost + (r.plain && Asks(t) ? ASK_W : 0), "", r.guess};
      for (const Part& p : r.parts) {
        std::string w = p.word;
        if (!p.slot.empty()) {
          uint32_t x = f.at(p.slot);
          if (Leaf(x) && !Allowed(r, p.slot, x)) { o.cost = 1e9; break; }
          Out in = Put(x, p.kind, had, around);
          if (in.cost >= 1e8) { o.cost = 1e9; break; }
          o.cost += in.cost;
          o.guess += in.guess;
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
    Forming with(formedTags);
    std::vector<uint32_t> at;
    uint32_t p = Placed(t, at);
    Out o;
    for (bool own : {true, false}) {  //a tense by its word, and by the verb alone: as this verb goes
      Placing here(at);
      std::string g = TenseOf(p);
      if (!formedTags.contains(g) && !own) { break; }
      uint32_t q = own ? p : Constructions::Map(p, [&](uint32_t s) -> uint32_t { return PlaceOf(s) >= 0 && Tag(s) == g ? Bare(s) : 0; });
      std::map<std::pair<uint32_t, std::string>, Out> had;
      std::map<int, Feats> around = Around(q, false);
      Out x = Put(q, KindOf(q), had, around);
      if (formedTags.contains(g)) {
        float a = 0, b = 0;
        for (auto& [k, n] : saidBy) { if (k.first == g) { a += n.first; b += n.second; } }
        float all = a / (a + b);
        auto it = saidBy.find({g, VerbOf(t)});
        if (it != saidBy.end()) { a = it->second.first + all; b = it->second.second + 1 - all; }
        x.cost -= SAID_W * std::log(std::max(own ? a : b, 0.01f) / (a + b));
      }
      if (x.cost < o.cost) { o = x; }
    }
    lacks.clear();
    if (o.cost >= 1e8) { return ""; }
    Bag m;
    Atoms(t, m);
    for (auto& [a, n] : m) { if (!ClassOf(a).empty() && !Name(a) && !saidAs.contains(a) && o.s.find(TermStr(a) + "*") != std::string::npos) { lacks.insert(a); wanted.insert(a); } }
    return Joined(o.s);
  }
#endif

  /******************** COMPOSING ***********************/
  /* Words put together by small rules, as people do it: a phrase is as well understood as its parts are. What's said is
     a group (a clause, a thing, a phrase, a quality) of parts, some groups themselves:
       clause   S who does it, V, O, O2, A (big: the dog is big), E (a clause in it), not, modal, adv, P (to him), and
                its tags, each a part (@PAST, @QUESTION)
       thing    N, det, num, adj, own (whose), rel (that ran), P, @PLURAL; nodet: that nothing says which (dogs)
       phrase   prep, T;  quality  adv, A;  join  L, J, R (the dog and the cat)
     and a part taken from outside it is marked: S~ the one the clause is about (the dog that _ ran), S= the one the
     clause it's in is about (I want _ to see). Learned of them, each a Choice (Choice.h), over what's true of the parts:
       ORDER    of two parts, which comes first: O|V; and by what: O before V if O is a pronoun
       SAID     how a part is said: by its word (W), not at all, or with a word that goes with it and means nothing by
                itself (ne ... pas: not is ne W; est-ce que: @QUESTION)
     So he did not give me the book is five parts, each where its rules put it, never having been heard together. Saying
     takes the likeliest; reading finds the parts whose rules make what was heard likeliest: one grammar both ways */
  struct Mem { std::string type; uint32_t t = 0; bool arg = false; };  //t: its word or what's in it, 0 a part no word is of (nodet)
  struct Group { std::string kind; std::vector<Mem> ms; bool ok = true; };  //ms: what wraps the rest outermost first, then the core
  struct Outside { std::string role = "main"; uint32_t about = 0, who = 0; std::string neg = {}, beside = {}, by = {}; };  //beside, by: of who does it or what it's done to, which one the other is (Definite) and what verb it is; about: the thing a relative clause is of; who: the subject of the clause this one is in (both Bare)
  std::map<std::string, Choice> order, said;                     //O|V: < O first; not: "ne W"
  std::map<std::string, std::map<std::string, int>> goesWith;  //a word meaning nothing by itself: the parts it goes with
  std::map<std::string, std::map<std::string, int>> wraps;     //clause: tags outermost first (@QUESTION @PAST): times
  std::map<std::string, int> nests;                            //not>modal: not is outside it
  std::map<std::string, std::map<std::string, int>> shapes;    //a verb, or "": what it's said with (S O)
  inline static const uint32_t ABOUT = MkTag("\x06" "about"), WHO = MkTag("\x06" "who");  //while reading: S~ and S=, not known yet
  static Group Parted(uint32_t t, const Outside& o) {
    Group g;
    auto as = [&](const std::string& type, uint32_t x) {  //S, or S~, S=
      uint32_t b = BareAll(x);
      return Mem{type + (b == ABOUT || (o.about && b == o.about) ? "~" : type == "S" && (b == WHO || (o.who && b == o.who)) ? "=" : ""), x};
    };
    Term x = terms.Get(t);
    if (x.k == TK::App && Leaf(x.args[0]) && ClassOf(x.args[0]) == "conjunction" && x.args.size() == 3 && Clausal(x.args[1]) == Clausal(x.args[2])) {
      g.kind = "join";
      g.ms = {{"J", x.args[0]}, {"L", x.args[1]}, {"R", x.args[2]}};
      return g;
    }
    std::string k = KindOf(t);
    if (k == "phrase") {
      g.kind = "phrase";
      g.ms = {{"prep", x.args[0]}, as("T", x.args[1])};
      return g;
    }
    g.kind = Clausal(t) ? "clause" : k == "quality" ? "quality" : "thing";
    while (true) {
      x = terms.Get(t);
      if (x.k != TK::App) {
        g.ms.push_back({g.kind == "quality" ? "A" : g.kind == "clause" ? "V" : "N", t});
        break;
      }
      uint32_t h = x.args[0], a = x.args.size() > 1 ? x.args[1] : 0;
      std::string tag = Tag(h), c = Leaf(h) ? ClassOf(h) : KindOf(h);
      size_t n = x.args.size();
      if (g.kind == "clause") {
        if (Leaf(h) && c == "verb") {
          g.ms.push_back({"V", h});
          for (size_t i = 1; i < n; i++) {
            std::string kk = KindOf(x.args[i]);
            if (i > 1 && kk == "phrase" && terms.Get(x.args[i]).args.size() == 2) {  //gave it, to her: a phrase, whether the verb takes it or it's round the clause
              g.ms.push_back({as("P", terms.Get(x.args[i]).args[1]).type.starts_with("P~") ? "P~" : "P", x.args[i], true});
              continue;
            }
            std::string type = i == 1 ? "S" : Clausal(x.args[i]) ? "E" : kk == "quality" ? "A" : i == 2 ? "O" : "O2";
            if (IsGap(x.args[i])) { if (i == 1) { g.ms.push_back({"S_", x.args[i]}); } else { g.ms.push_back({"O_", x.args[i]}); } } else { g.ms.push_back(as(type, x.args[i])); }
          }
          break;
        }
        if (!Leaf(h)) { g.ok = false; break; }
        if (n == 2 && !tag.empty()) { g.ms.push_back({"@" + tag, h}); t = a; continue; }
        if (n == 2 && Speaker::NodeOf(Bare(h)) == CORE(not_)) { g.ms.push_back({"not", h}); t = a; continue; }
        if (n == 2) { g.ms.push_back({c == "modal" ? "modal" : "adv", h}); t = a; continue; }
        if (n == 3 && Clausal(a) && c == "preposition") { uint32_t p = MkApp(h, {x.args[2]}); g.ms.push_back({as("P", x.args[2]).type.starts_with("P~") ? "P~" : "P", p}); t = a; continue; }
        g.ok = false;
        break;
      }
      if (g.kind == "quality") { g.ms.push_back({"adv", h}); if (n != 2 || !Leaf(h)) { g.ok = false; break; } t = a; continue; }
      if (tag == "POSSESSIVE" && n == 3) { g.ms.push_back({"of", h}); g.ms.push_back(as("own", a)); t = x.args[2]; continue; }
      if (n == 2 && !tag.empty()) { g.ms.push_back({"@" + tag, h}); t = a; continue; }
      if (n == 3 && Clausal(x.args[2])) { g.ms.push_back({"rel", x.args[2]}); that = Bare(h); t = a; continue; }  //that(the dog, it ran)
      if (n == 3 && c == "preposition") { g.ms.push_back({"P", MkApp(h, {x.args[2]})}); t = a; continue; }
      if (n != 2) { g.ok = false; break; }
      g.ms.push_back({Leaf(h) && Name(h) ? "num" : c == "determiner" ? "det" : "adj", h});
      t = a;
    }
    if (g.kind == "thing" && (!Leaf(t) || ClassOf(t) == "kind") && std::ranges::none_of(g.ms, [](const Mem& m) { return m.type == "det" || m.type == "num"; })) { g.ms.push_back({"nodet", 0}); }
    return g;
  }
  static bool Is(const Group& g) { return std::ranges::any_of(g.ms, [](const Mem& m) { return m.type == "V" && Speaker::NodeOf(Bare(m.t)) == CORE(being); }); }
  //What the inside of part m knows of where it is
  /* What marks a thing may go by what's beside it in the clause: ang guro when a book is read, ng guro when the book is
     (binasa ng guro ang libro): which one the other is, or that there's none, and the verb */
  static void Beside(Outside& w, const Group& g, const Mem& m) {
    if (g.kind == "phrase" && m.type == "T") {  //kasama ng aso, but sa bahay: the preposition's own way
      for (const Mem& k : g.ms) { if (k.type == "prep") { w.by = std::to_string(Bare(k.t)); w.beside = "in"; } }
      return;
    }
    if (g.kind != "clause" || (m.type[0] != 'S' && m.type[0] != 'O')) { return; }
    w.beside = "no";
    for (const Mem& k : g.ms) {
      if (k.type == "V") { w.by = std::to_string(Bare(k.t)); }
      else if ((k.type[0] == 'S' || k.type[0] == 'O') && k.type[0] != m.type[0] && k.t) { w.beside = Leaf(k.t) && Asks(k.t) ? "wh" : Definite(k.t); }
    }
  }
  static Outside Within(uint32_t t, const Group& g, const Mem& m, const Outside& o) { Outside w = Within1(t, g, m, o); Beside(w, g, m); return w; }
  static Outside Within1(uint32_t t, const Group& g, const Mem& m, const Outside& o) {
    if (m.type == "N") { return {"N", o.about, 0}; }
    if (m.type == "rel") {
      uint32_t of = t;  //the thing without the clause
      for (Term x = terms.Get(t); x.k == TK::App; x = terms.Get(of)) { bool here = x.args.size() == 3 && x.args[2] == m.t; of = x.args.size() == 3 && Tag(x.args[0]) == "POSSESSIVE" ? x.args[2] : x.args[1]; if (here) { break; } }
      return {"rel", BareAll(of), 0};
    }
    if (m.type == "E") {
      uint32_t s = 0;
      for (const Mem& k : g.ms) { if (k.type[0] == 'S' && k.t) { s = BareAll(k.t); } }
      return {KindOf(m.t) == "question" ? "asked" : "inner", o.about, s};
    }
    if (m.type == "O" && Is(g)) { return {"pred", o.about, 0, std::ranges::contains(g.ms, "not", &Mem::type) ? "not" : "so"}; }  //wo bu shi nühai: what it's said to be, or not
    if (m.type == "O" && std::ranges::contains(g.ms, "not", &Mem::type)) { return {"O", o.about, 0, "not"}; }  //ez du libururik irakurri: what it's not done to may be said otherwise
    return {g.kind == "phrase" ? o.role : m.type, o.about, 0};
  }
  //What's true of a group, and of a part of it, for rules to go by
  static Feats Known(const Group& g, const Outside& o) {
    Feats f;
    f["in"] = o.role;
    if (!o.neg.empty()) { f["beneg"] = o.neg; }
    if (g.kind == "thing" && !o.beside.empty()) { f["beside"] = o.beside; f["wby"] = o.by; }
    for (const Mem& m : g.ms) {
      if (m.type == "@QUESTION") { f["ask"] = "yes"; }
      else if (m.type == "@COMMAND") { f["ask"] = "do"; }
      else if (m.type[0] == '@' && m.type != "@PLURAL") { f["tense"] = m.type.substr(1); }
      else if (m.type == "@PLURAL") { f["num"] = "many"; }
      else if (m.type == "not") { f["not"] = "not"; }
      else if (m.type == "modal") { f["modal"] = "modal"; f["wmodal"] = std::to_string(Bare(m.t)); }
      else if (m.type == "V") { f["wV"] = std::to_string(Bare(m.t)); if (Speaker::NodeOf(Bare(m.t)) == CORE(being)) { f["V"] = "be"; } else { f["Vsort"] = Sort(m.t); } }
      else if (m.type == "det") { f["wdet"] = std::to_string(Bare(m.t)); }
      else if (m.type == "nodet") { f["det"] = "none"; }
      else if (m.type == "num" && g.kind == "thing") { f["counted"] = "yes"; }  //tatlong lalaki: three man
      else if (g.kind == "clause" && m.type == "A" && Leaf(m.t)) { f["Asort"] = Sort(m.t); }
      else if (m.type.starts_with("own")) { f["own"] = m.type; }
      else if (m.type == "prep") { f["wprep"] = std::to_string(Bare(m.t)); }
      //else if (g.kind == "clause" && (m.type == "O" || m.type == "A" || m.type == "E")) { f["has"] = m.type; }
      if (g.kind == "clause" && (m.type == "O" || m.type == "A" || m.type == "E")) { f["has"] = m.type; }
      if (m.t && m.type != "E" && m.type != "rel" && AsksHere(m.t)) { f["wh"] = m.type; }
      if (m.type == "O" && m.t) { f["Odef"] = Definite(m.t); }  //ba men dakai le, the door; dakai le yi shan men, a door
      if (m.type == "S" && Pronoun(m.t)) { f["Spro"] = "pro"; }
      if (m.type == "S~" || m.type == "O~") { f["gap"] = m.type.substr(0, 1); }  //shuijiao le de lang, mai de pingguo: who does it, or what it's done to
      if (m.type == "S_") { f["Spro"] = "none"; }  //il faut: no one does it
      if (m.type == "T" && Pronoun(m.t)) { f["Tpro"] = Asks(m.t) ? "wh" : "pro"; }
    }
    if (g.kind == "thing" && !f.contains("num")) { f["num"] = "one"; }
    if (f.contains("not") && f.contains("modal")) {  //need not (not outside it) or must not
      f["nest"] = std::ranges::find(g.ms, "not", &Mem::type) < std::ranges::find(g.ms, "modal", &Mem::type) ? "not" : "modal";
    }
    return f;
  }
  /* What sort a determiner or a quality is, by the tree: whose it says (my, your), or the kind of quality (color, relative:
     big, old): words of a sort often go alike (wo de shu; shi hei de) */
  static std::string Sort(uint32_t t) {
    std::map<uint32_t, std::string>& known = sortOf;
    uint32_t w = Bare(t);
    if (auto it = known.find(w); it != known.end()) { return it->second; }
    uint32_t n = Leaf(w) ? Speaker::NodeOf(w) : 0;
    std::string s;
    if (n && ClassOf(w) == "determiner") { s = tree.PropOf(n, "owner") ? "whose" : ""; }
    else if (n && ClassOf(w) == "verb" && tree.Flag(n, "state")) { s = "state"; }
    else if (n && (ClassOf(w) == "quality" || ClassOf(w) == "verb")) {
      uint32_t top = tree.BranchNode(n);
      for (uint32_t k = n; k && k != top; k = tree.nodes[k].parent) { if (tree.nodes[k].parent == top && k != n) { s = tree.Name(k); } }
    }
    return known[w] = s;
  }
  static std::string Definite(uint32_t t) {  //which one a thing is, said or not: def (the, this, my), a, num (two dogs), none (bread)
    if (Leaf(t)) { return Pronoun(t) || Name(t) ? "def" : "none"; }
    const Term& x = terms.Get(t);
    if (Tag(x.args[0]) == "POSSESSIVE") { return "def"; }
    if (Leaf(x.args[0]) && ClassOf(x.args[0]) == "determiner") { return Speaker::NodeOf(Bare(x.args[0])) == CORE(a) ? "a" : "def"; }
    if (Leaf(x.args[0]) && Number_(x.args[0])) { return "num"; }
    return x.args.size() > 1 ? Definite(x.args[1]) : "none";
  }
  static void About(Feats& f, const Mem& m, const std::string& p) {
    if (!m.t) { return; }
    uint32_t x = m.t;
    if (m.type[0] == 'P' && IsApp(x)) { f["w" + p + "prep"] = std::to_string(Bare(Head(x))); x = terms.Get(x).args[1]; }
    if (Leaf(x)) {
      f["w" + p] = std::to_string(Bare(x));
      f[p + "sort"] = Sort(x);
      if (Pronoun(x)) { f[p + "pro"] = Asks(x) ? "wh" : "pro"; auto [who, num] = Person(x); f[p + "person"] = who.empty() ? "3" : who; }
      else if (Name(x)) { f[p + "pro"] = "name"; }
      if (Asks(x)) { f[p + "pro"] = "wh"; }
    } else { f[p + "pro"] = Asks(x) ? "wh" : "long"; if (m.type[0] == 'S' || m.type[0] == 'O') { f[p + "def"] = Definite(x); } }
  }
  //static Feats Alone(const Feats& of, const Mem& m) { Feats f = of; About(f, m, "me"); return f; }
  Feats Alone(const Feats& of, const Mem& m, const Group& g, const Outside& o) const { Feats f = of; About(f, m, "me"); Agreeing(f, m, g, o); return f; }
  /* What the words a part is said with may agree with: in a relative clause the noun it's about (dans lequel, dans
     laquelle: its gender, how many, a person or not: avec qui), and a tense's or modal's, who does it (nous avons à) */
  void Agreeing(Feats& f, const Mem& m, const Group& g, const Outside& o) const {
    auto of = [&](const std::string& p, uint32_t x) {
      if (x == ABOUT || x == WHO) { for (const char* k : {"gen", "num", "is", "live", "person"}) { f[p + k] = "?"; } return; }
      Noun n = HeadNoun(x);
      f[p + "gen"] = n.word && !Pronoun(n.word) ? GenderOf(std::to_string(n.word)) : "";
      f[p + "num"] = n.num.empty() ? "one" : "many";
      f[p + "is"] = n.word && Speaker::NodeOf(n.word) ? Pronoun(n.word) || tree.IsAnc(Speaker::NodeOf(n.word), CORE(person)) ? "person" : "thing" : "";
      f[p + "live"] = Live(n.word) ? "live" : "";
      f[p + "person"] = Leaf(x) && !Person(x).first.empty() ? Person(x).first : "3";
    };
    if (m.type.ends_with("~")) { if (o.about) { of("about", o.about); } }
    if (m.type == "rel") {  //the clause's own word (alladhi, allati) goes by the noun it's said of
      uint32_t n = 0;
      for (const Mem& x : g.ms) { if (x.type == "N") { n = x.t; } }
      if (n && std::ranges::contains(g.ms, "@PLURAL", &Mem::type)) { n = MkApp(MkTag("PLURAL"), {n}); }
      if (n) { of("about", n); }
      if (n) {  //kotoryy, kotorogo: who does it, or who it's done to
        const uint32_t head = HeadNoun(n).word, s = SubjectOf(m.t);
        f["gap"] = !s ? "" : s == ABOUT || (HeadNoun(s).word == head && !HasOther(s)) ? "S" : "O";
      }
    }
    //else if (m.type == "modal" || m.type[0] == '@' || m.type == "not") { for (const Mem& s : g.ms) { if (s.type[0] == 'S' && s.t && !IsGap(s.t)) { of("S", s.t); } } }  //its form agrees: AuxOf
  }
  static Feats Two(const Feats& of, const Mem& a, const Mem& b) { Feats f = of; About(f, a, "a"); About(f, b, "b"); return f; }
  //A piece said: part i of the group, its own words or (word) one that goes with it; at: where
  struct Bit { int i = 0; std::string word; float at = 0; std::string Type(const Group& g) const { return g.ms[i].type + (word.empty() ? "" : ":" + word); } };
  std::map<std::string, int> late;  //a piece: how many others it comes after, less those it comes before
  //No lesson has the two: a quality is nearer its noun than a or the is, as far as is known which side they're on
  float Unseen(const std::string& x, const std::string& y) const {
    auto side = [&](const std::string& p) { auto it = order.find("N|" + p); if (it == order.end() || it->second.seen.empty()) { return 0; } int n = 0; for (const auto& s : it->second.seen) { n += s.as == "<" ? 1 : -1; } return n < 0 ? -1 : 1; };
    const std::string bx = x.substr(0, x.find(':')), by = y.substr(0, y.find(':'));
    bool det = bx == "det" && by == "adj", adj = bx == "adj" && by == "det";
    if (!det && !adj) {  //ma, last with all it's been heard with, is likely last here
      auto a = late.find(x), b = late.find(y);
      int d = (a == late.end() ? 0 : a->second) - (b == late.end() ? 0 : b->second);
      return d < 0 ? 0.55f : d > 0 ? 0.45f : 0.5f;
    }
    int a = side("det"), b = side("adj");
    return a != b || !a ? 0.5f : det == (a < 0) ? 0.55f : 0.45f;
  }
  //The rule for pieces x, y (x before y in the alphabet); never seen together, that of the parts they go with (hen big: as big is)
  const Choice* RuleOf(const std::string& x, const std::string& y, bool& turned) const {
    turned = y < x;
    auto it = order.find(turned ? y + "|" + x : x + "|" + y);
    if (it != order.end()) { return &it->second; }
    std::string a = x.substr(0, x.find(':')), b = y.substr(0, y.find(':'));
    auto other = [&](const std::string& p, const std::string& k) { auto s = p == k ? stands.end() : stands.find(p.substr(k.size() + 1)); return s == stands.end() ? p : k + ":" + s->second; };
    if (std::string x1 = other(x, a), y1 = other(y, b); x1 != x || y1 != y) { return RuleOf(x1, y1, turned); }  //lesquelles: where lequel goes
    if (a == b || (a == x && b == y)) { return nullptr; }
    turned = b < a;
    it = order.find(turned ? b + "|" + a : a + "|" + b);
    return it == order.end() ? nullptr : &it->second;
  }
  //How likely pieces a, b are in that order
  float Before(const Group& g, const Feats& f, const Bit& a, const Bit& b) const {
    std::string x = a.Type(g), y = b.Type(g);
    if (x == y) { return 0.5f; }
    bool turn;
    const Choice* r = RuleOf(x, y, turn);
    if (!r) { return Unseen(x, y); }
    return r->P(turn ? Two(f, g.ms[b.i], g.ms[a.i]) : Two(f, g.ms[a.i], g.ms[b.i]), turn ? ">" : "<");
  }
  static void Auxed(Feats& f, const Group& g, const std::vector<Bit>& bs) {  //is when it is said by a word of its own?
    for (const Bit& b : bs) { const std::string& y = g.ms[b.i].type; if (b.word.empty() && (y == "modal" || (y[0] == '@' && y != "@QUESTION" && y != "@PLURAL"))) { f["aux"] = "aux"; } }
  }
  static std::string How(const std::vector<Bit>& bs, int i) {  //how part i is said: "ne W"; sorted, order is ORDER's
    std::vector<std::string> ws;
    for (const Bit& b : bs) { if (b.i == i) { ws.push_back(b.word.empty() ? "W" : b.word); } }
    std::ranges::sort(ws);
    std::string s;
    for (const std::string& w : ws) { s += Sep(s) + w; }
    return s;
  }
  float SaidSo(const Group& g, const Feats& f, int i, const std::string& how) const {
    auto it = said.find(g.ms[i].type);
    if (it == said.end()) { return how == "W" ? 0.5f : Choice::LEAST; }
    return SaidP(g.ms[i].type, it->second, Alone(f, g.ms[i], g, {}), how);
  }
  /* Said within a relative clause while it's not known what of (dans laquelle): what those words cost once it is. The
     noun's gender, how many and whether a person tell which noun it goes with (la fille du garçon avec laquelle) */
  struct OfIt { std::string type, how; Feats at; };
  struct Apart2 { Group g; Feats f; std::vector<Feats> me, as, bes; float rest = 0, forms = -1; bool bad = false; };  //a meaning taken apart, and what's known of each part; rest, forms: Compound's
  std::vector<OfIt> Leaning2(const Group& g, const Outside& o, const std::vector<Bit>& bs) const {
    std::vector<OfIt> out;
    for (size_t i = 0; i < g.ms.size(); i++) { if (g.ms[i].type.ends_with("~") && said.contains(g.ms[i].type)) { out.push_back({g.ms[i].type, How(bs, i), Alone(Known(g, o), g.ms[i], g, o)}); } }
    return out;
  }
  //The same of a thing in a clause, till what's beside it is known
  std::vector<OfIt> Leaning3(const Apart2& p, const std::vector<Bit>& bs) const {
    std::vector<OfIt> out;
    for (size_t i = 0; i < p.g.ms.size(); i++) {
      auto it = said.find(p.g.ms[i].type);
      if (it == said.end() || std::ranges::none_of(it->second.nodes, [](const Choice::Node& n) { return n.f == "beside" || n.f == "wby"; })) { continue; }
      Feats f = p.f;
      for (auto& [k, v] : p.me[i]) { f[k] = v; }
      out.push_back({it->first, How(bs, i), f});
    }
    return out;
  }
  float Known3(const std::vector<OfIt>& of, const Outside& o) const {
    float c = 0;
    for (const OfIt& x : of) {
      const Choice& r = said.at(x.type);
      Feats f = x.at;
      f["beside"] = o.beside;
      f["wby"] = o.by;
      c += std::log(SaidP(x.type, r, x.at, x.how)) - std::log(SaidP(x.type, r, f, x.how));
    }
    return std::max(c, 0.0f);
  }
  float Known2(const std::vector<OfIt>& of, uint32_t about) const {
    float c = 0;
    for (const OfIt& x : of) {
      const Choice& r = said.at(x.type);
      Feats f = x.at;
      Agreeing(f, {x.type, 0}, {}, {"rel", about, 0});
      c += std::log(SaidP(x.type, r, x.at, x.how)) - std::log(SaidP(x.type, r, f, x.how));
    }
    return std::max(c, 0.0f);
  }
  //What a group said in these pieces costs: how each part is said, and each two's order
  float Costs(const Group& g, const Outside& o, const std::vector<Bit>& bs, float most = 1e9) const {  //most: no more than this is of use
    return Costs(PartsOf2(g, o), bs, most);
  }
  Apart2 PartsOf2(const Group& g, const Outside& o) const {
    size_t n = g.ms.size();
    Apart2 p{g, Known(g, o), std::vector<Feats>(n), std::vector<Feats>(n), std::vector<Feats>(n)};
    for (size_t i = 0; i < n; i++) {
      About(p.me[i], g.ms[i], "me");
      Agreeing(p.me[i], g.ms[i], g, o);
      About(p.as[i], g.ms[i], "a");
      About(p.bes[i], g.ms[i], "b");
    }
    return p;
  }
  float Costs(const Apart2& p, const std::vector<Bit>& bs, float most = 1e9) const {
    const Group& g = p.g;
    const std::vector<Feats>&as = p.as, &bes = p.bes;
    float c = 0;
    for (size_t i = 0; i < g.ms.size(); i++) {
      auto it = said.find(g.ms[i].type);
      std::string how = How(bs, i);
      c -= std::log(it == said.end() ? how == "W" ? 0.5f : Choice::LEAST : SaidP(g.ms[i].type, it->second, Choice::View{&p.f, &p.me[i]}, how));
      if (c > most) { return 1e9; }
    }
    Feats f = p.f;
    Auxed(f, g, bs);
    std::vector<std::string> ys;
    for (const Bit& b : bs) { ys.push_back(b.Type(g)); }
    auto turn = [&](size_t i, size_t j) {  //as Before
      if (ys[i] == ys[j]) { return 0.5f; }
      bool t;
      const Choice* r = RuleOf(ys[i], ys[j], t);
      return !r ? Unseen(ys[i], ys[j]) : r->P(t ? Choice::View{&f, &as[bs[j].i], &bes[bs[i].i]} : Choice::View{&f, &as[bs[i].i], &bes[bs[j].i]}, t ? ">" : "<");
    };
    for (size_t i = 0; i < bs.size(); i++) { for (size_t j = i + 1; j < bs.size(); j++) { c -= std::log(bs[i].at < bs[j].at ? turn(i, j) : turn(j, i)); } if (c > most) { return 1e9; } }
    return c;
  }

  /******************** LEARNING TO COMPOSE ***********************/
  static bool Taken(const Mem& m) { return m.type != "P~" && (m.type.ends_with("~") || m.type.ends_with("=")); }  //from outside: nothing of its own is said of it
  static void Again(uint32_t t, std::set<int>& out) { const Term& x = terms.Get(t); if (x.k != TK::App) { out.insert(PlaceOf(t)); return; } for (uint32_t a : x.args) { Again(a, out); } }  //the places in t
  struct Piece2 { Group g; Outside o; std::vector<unsigned long long> on; int depth = 0; };  //of a lesson: on: which words each part is said by
  static void Pieces(uint32_t t, const Outside& o, const std::vector<int>& tok, std::vector<Piece2>& out, int depth) {
    if (Leaf(t) && ClassOf(t) != "kind") { return; }  //bread, alone, is a thing with no the or a
    Piece2 p{Parted(t, o), o, {}, depth};
    std::function<unsigned long long(uint32_t)> by = [&](uint32_t x) -> unsigned long long {
      const Term& y = terms.Get(x);
      if (y.k != TK::App) { int i = PlaceOf(x); return i >= 0 && tok[i] >= 0 && tok[i] < 63 ? 1ull << tok[i] : 0; }
      unsigned long long s = 0;
      for (uint32_t a : y.args) { s |= by(a); }
      return s;
    };
    for (const Mem& m : p.g.ms) { p.on.push_back(m.t ? by(m.t) : 0); }
    out.push_back(p);
    for (const Mem& m : p.g.ms) { if (m.t && (!Leaf(m.t) || (m.type != "N" && ClassOf(m.t) == "kind")) && !Taken(m)) { Pieces(m.t, Within(t, p.g, m, o), tok, out, depth + 1); } }
  }
  /* MEASURE WORDS (yi ben shu, san zhi gou): words with no meaning said with a number, a or this, which one going by the
     noun. They're one word to the rules (COUNTER), in a form each noun has, so what's heard of the common one is known of
     them all. Found by their nouns: each is most nouns' it's said with, which what goes with any noun (de) isn't */
  std::map<uint32_t, std::map<std::string, int>> counter;  //a noun: its measure words, times
  std::map<std::string, int> counters;                     //them all
  inline static const std::string COUNTER = "\x0f";
  std::string CounterOf(uint32_t noun) const {
    auto most = [](const auto& m) { return std::ranges::max_element(m, {}, [](const auto& p) { return p.second; })->first; };
    if (counters.empty()) { return ""; }
    auto it = counter.find(noun);
    return it == counter.end() ? most(counters) : most(it->second);
  }
  static constexpr size_t LONG = 4;  //letters a word has at least, for a likeness to tell
  bool Kindred(const std::string& a, const std::string& b) { return Letters(a).size() >= LONG && Letters(b).size() >= LONG && Alike(a, b); }
  static uint32_t NounIn(const Group& g) { for (const Mem& m : g.ms) { if (m.type == "N") { return Bare(m.t); } } return 0; }
  static constexpr size_t ALWAYS = 8;     //times a word's heard, to go with what's there each time
  static constexpr int COUNTERS = 3;      //so many at least, else it's one word that goes with nouns
  static constexpr float COUNTS = 0.8f;  //of a word's times, those with nouns it's the most said with

  std::vector<const Lesson*> phrases;  //lessons whose words don't mean, put together, what they say (SET PHRASES)
  static uint32_t PlacedAll(uint32_t t, std::vector<uint32_t>& at) {  //as Placed, tags and not too
    const Term& x = terms.Get(t);
    if (x.k != TK::App) { at.push_back(First(t)); return IsGap(t) ? t : AsMany(PlaceSym(at.size() - 1), t); }
    std::vector<uint32_t> a;
    for (uint32_t k : x.args) { a.push_back(PlacedAll(k, at)); }
    return MkApp(a[0], std::vector<uint32_t>(a.begin() + 1, a.end()));
  }
  static constexpr float UNSEEN_W = 4;  //a question's word in a kind of group it was never heard in
  static bool Asking(const Mem& m) { return m.t && m.type != "S" && m.type != "O" && !IsGap(m.t) && Leaf(m.t) && Asks(m.t); }  //where, when: a question's word that's no one in it
  static std::string Shape2(const Group& g) {
    std::string s;
    for (const Mem& m : g.ms) { std::string y = m.type.substr(0, m.type.find_first_of("~=")); if (y == "S" || y == "O" || y == "O2" || y == "A" || y == "E" || y == "S_" || y == "O_" || y == "P") { s += Sep(s) + (y == "S_" ? "S" : y == "P" && !m.arg ? "round" : y); } }
    return s;
  }
  static std::string Tensed(const Group& g) { for (const char* t : {"@PAST", "@PRESENT", "@FUTURE", "@COMMAND"}) { if (std::ranges::contains(g.ms, t, &Mem::type)) { return t; } } return ""; }
  static std::string Round(const Group& g) {  //what a thing has with it besides its words: a phrase, a clause, an owner
    std::set<std::string> ys;
    for (const Mem& m : g.ms) { if (m.type == "P" || m.type == "rel" || m.type.starts_with("own")) { ys.insert(m.type); } }
    std::string s;
    for (const std::string& y : ys) { s += Sep(s) + y; }
    return s;
  }
  bool BaredEver(uint32_t n) const {  //has a lesson had it so? One not heard of may be
    auto d = shapes.find("D" + std::to_string(Bare(n)));
    if (d == shapes.end()) { return true; }
    int all = 0;
    for (auto& [k, c] : d->second) { all += c; }
    return d->second.contains("none") || all < 5;
  }
  static std::string Bared(const Group& g) {  //has a thing a determiner?
    if (std::ranges::any_of(g.ms, [](const Mem& m) { return m.type.starts_with("own"); })) { return "some"; }  //the woman's cat: whose it is says which
    return std::ranges::contains(g.ms, "nodet", &Mem::type) ? std::ranges::contains(g.ms, "@PLURAL", &Mem::type) ? "none, many" : "none" : std::ranges::any_of(g.ms, [](const Mem& m) { return m.type == "det" && Speaker::NodeOf(Bare(m.t)) == CORE(a); }) && Massy(NounIn(g)) ? "a" : "some";  //a water: not as the water
  }
  static std::string Kindly(const Feats& f) { return " \x06" + Choice::Of(f, "gap") + " " + Choice::Of(f, "Vsort"); }
  std::set<std::pair<uint32_t, uint32_t>> quietAs;  //prepositions left unsaid: which, and the verb that takes it (give .. to), or 0 round the clause
  bool selfless = false;  //commands' subjects are never said: şu kapıyı aç is open that door, not that, open the door
  static constexpr int COMMANDS = 5;  //heard, to know
  float unsaidNot = 0;  //of all clauses, those denied by no word of its own (görmedi)
  static std::string Tags(const Group& g) {
    std::string s;
    for (const Mem& m : g.ms) { if (m.type[0] == '@' || m.type == "modal" || m.type == "num" || m.type.starts_with("own") || (m.type == "det" && g.kind == "thing")) { s += Sep(s) + m.type; if (m.type == "det") { s += std::to_string(Bare(m.t)); } } }  //many dogs, never a dogs
    return s;
  }
  static bool Core_(const std::string& y) { return y == "V" || y == "N" || y[0] == 'S' || y[0] == 'O' || y == "A" || y == "E" || y == "nodet" || y == "own" || y == "T" || y == "L" || y == "R"; }
  /* What was told of the language in words (TOLD), as if seen a few times, where no lesson shows it: orders of parts, the
     words that are marks (ma: a question) and where they stand, and the times and numbers only told of */
  static constexpr int AS_SEEN = 3;
  void Heeded() {
    static const std::map<std::string, std::string> parts = {{"verb", "V"}, {"subject", "S"}, {"object", "O"}, {"adjective", "adj"}, {"noun", "N"}, {"article", "det"}, {"preposition", "prep"}, {"place", "T"}, {"not", "not"}};
    std::map<std::string, std::string> means;  //a mark's word: the part it says
    for (const Mark& m : marks) { means[Lower(m.word)] = m.what == "not" ? "not" : "@" + m.what; }
    for (auto& [w, ms] : words) { for (auto& [m, n] : ms) { if (Speaker::NodeOf(m) == CORE(not_)) { means.insert({w, "not"}); } else if (std::string g = Tag(m); !g.empty() && g != "POSSESSIVE") { means.insert({w, "@" + g}); } } }
    auto type = [&](const std::string& p) -> std::string {
      if (p.starts_with("=")) { auto it = means.find(Lower(p.substr(1))); return it == means.end() ? "" : it->second; }
      auto it = parts.find(p);
      return it == parts.end() ? "" : it->second;
    };
    std::set<std::string> shown;
    for (auto& [k, r] : order) { if (!r.seen.empty()) { shown.insert(k); } }
    auto first = [&](std::string a, std::string b) {
      if (a.empty() || b.empty() || a == b) { return; }
      std::string k = a < b ? a + "|" + b : b + "|" + a;
      if (shown.contains(k)) { return; }
      for (int i = 0; i < AS_SEEN; i++) { order[k].seen.push_back({{}, a < b ? "<" : ">"}); }
    };
    for (auto& [a, b] : before) { first(type(a), type(b)); }
    std::set<std::string> tags;  //told of, and in no lesson
    for (const Mark& m : marks) {
      std::string y = means[Lower(m.word)];
      uint32_t t = m.what == "not" ? Parser::WordOfNode(CORE(not_)) : MkTag(m.what);
      if (!saidAs.contains(t)) { words[Lower(m.word)][t] += AS_SEEN; saidAs[t][Lower(m.word)] += AS_SEEN; }
      if (y[0] == '@') { tags.insert(y); }
      if (!said.contains(y)) { for (int i = 0; i < AS_SEEN; i++) { said[y].seen.push_back({{}, "W"}); } }
      if (m.side) { for (const char* o : {"S", "V", "O", "O2", "A", "P", "not", "adv", "@PAST", "@PRESENT", "@FUTURE"}) { if (y != "not" || std::string(o) == "V") { if (m.side < 0) { first(y, o); } else { first(o, y); } } } }
    }
    for (auto& [w, y] : means) {  //told only of where it is by the verb: it stays there
      if (y != "not" && y[0] != '@') { continue; }
      std::string k = "V|" + y;
      if (y[0] == '@') { k = y + "|V"; }
      if (shown.contains(k) || !order.contains(k)) { continue; }
      for (const char* o : {"S", "O", "O2", "A"}) {
        auto it = order.find(std::string(o) + "|V");
        if (it == order.end() || it->second.seen.empty()) { continue; }
        int n = 0;
        for (const auto& s : it->second.seen) { n += s.as == "<" ? 1 : -1; }
        if (!order.contains(y < o ? y + "|" + o : std::string(o) + "|" + y)) { if (n > 0) { first(o, y); } else { first(y, o); } }
      }
    }
    static const std::vector<std::string> outer = {"@QUESTION", "@PAST", "@PRESENT", "@FUTURE", "not", "modal", "@PROSPECTIVE", "@PERFECT", "@PROGRESSIVE"};  //what no lesson shows of which is round which
    for (size_t i = 0; i < outer.size(); i++) { for (size_t j = i + 1; j < outer.size(); j++) { if (!nests.contains(outer[i] + ">" + outer[j]) && !nests.contains(outer[j] + ">" + outer[i])) { nests[outer[i] + ">" + outer[j]] = 1; } } }
    for (auto& [k, n] : std::map<std::string, int>(nests)) {  //she's going to go to the garden: what a phrase is inside of for one tense's word it is for any not heard with one
      const size_t at = k.find('>');
      if (k[at + 1] != 'P' || (!k.starts_with("@PRESENT>") && !k.starts_with("@PAST>"))) { continue; }
      const std::string y = k.substr(at + 1);
      for (const std::string& o : outer) { if (o[0] == '@' && !nests.contains(o + ">" + y) && !nests.contains(y + ">" + o)) { nests[o + ">" + y] = 1; } }
    }
    for (const Form1& f : toldForms) {
      if (auto t = f.at.find("tense"); t != f.at.end()) { if (When(t->second)) { tags.insert("@" + t->second); } }
      else if (auto n = f.at.find("num"); n != f.at.end() && n->second == "PLURAL" && !f.at.contains("person")) { tags.insert("@PLURAL"); }
    }
    for (const End1& e : toldEnds) { if (e.feat == "tense" || (e.feat == "num" && e.cls == "kind")) { tags.insert("@" + e.value); } }
    for (const std::string& y : tags) {
      if (!said.contains(y)) { said[y].seen.push_back({{}, ""}); }  //by a form alone
      uint32_t t = MkTag(y.substr(1));
      if (std::ranges::any_of(said[y].seen, [](const auto& s) { return s.as.empty(); }) && !std::ranges::contains(silent[y], t)) { silent[y].push_back(t); }
      for (auto& [k, ws] : wraps) {
        bool thing = k.starts_with("thing");
        if (thing != (y == "@PLURAL") || (!thing && !k.starts_with("clause")) || std::ranges::any_of(ws, [&](const auto& p) { return p.first.contains(y); })) { continue; }
        for (auto& [s, n] : std::map<std::string, int>(ws)) {
          if (y == "@PLURAL") { ws[s + Sep(s) + y] += 1; }
          else if (y == "@QUESTION") { ws[y + Sep(s) + s] += 1; }
          else if (size_t at = s.find("@PRESENT"); at != std::string::npos) { ws[std::string(s).replace(at, 8, y)] += 1; }
        }
      }
    }
  }
  /******************** USES ***********************/
  /* What was told of when a word is used, brought to how parts are said (said). A word is
       ruled out  where it goes against all told of it (laquelle, a garden)
       preferred  where it fits (the more it's told by, the more), unless lessons say it another way in just such places
                  (à + a person: auquel, though qui is for people)
     The words told of are tried though no lesson said them so (more: lesquelles, told as lequel's feminine plural), going
     where the word they're instead of goes (stands). What's told of a word is left where lessons go against it: more than
     one in ten of the times it's said so (dont is de lequel, of a woman too)
     A gender's name is known by the nouns told to be of it, or those for people of one sex (GenderCalled) */
  std::map<std::string, std::set<std::string>> more;            //a part: ways to say it only told of
  std::map<std::string, std::string> stands;                    //lesquelles: lequel
  std::map<std::string, std::vector<const Use*>> usesOf;        //a part and word: what's told of it that lessons bear out
  uint32_t NounOf(const std::string& g) const {  //a noun of the gender called g
    for (auto& [w, g2] : toldGender) { if (auto it = words.find(w); g2 == g && it != words.end()) { for (auto& [m, n] : it->second) { if (ClassOf(m) == "kind") { return m; } } } }
    std::map<std::string, std::pair<int, uint32_t>> by;
    if (!nounEnds.empty()) { for (auto& [m, is] : ByEnd()) { if (is == g) { auto& b = by[GenderOf(std::to_string(m))]; b.first++; b.second = m; } } }
    for (auto& [m, ws] : saidAs) {
      uint32_t n = ClassOf(m) == "kind" ? Speaker::NodeOf(m) : 0;
      if (n && tree.Is(n, g == "feminine" ? CORE(female) : CORE(male))) { auto& b = by[GenderOf(std::to_string(m))]; b.first++; b.second = m; }
    }
    return by.empty() ? 0 : std::ranges::max_element(by, {}, [](const auto& p) { return p.second.first; })->second.second;
  }
  std::map<std::string, std::string> genderCalled;  //feminine: 2
  //Does use u hold there? 1 yes, -1 no, 0 not known
  template<class F> int Holds(const Use& u, const std::string& type, const F& f) const {
    if (!u.part.empty() && !type.starts_with(u.part)) { return -1; }
    bool unknown = false;
    for (auto& [k, v] : u.when) {
      const std::string& is = Choice::Of(f, "about" + k);
      std::string want = v;
      if (k == "gen") { auto g = genderCalled.find(v); want = g == genderCalled.end() ? "" : g->second; }
      if (is.empty() || is == "?" || want.empty()) { unknown = true; continue; }
      if (is != want) { return -1; }
    }
    return unknown ? 0 : 1;
  }
  //How part type said so (how) is by what's told: below 0 ruled out, else how much told of its words holds there
  template<class F> int ByUse(const std::string& type, const std::string& how, const F& f) const {
    if (usesOf.empty()) { return 0; }
    int fits = 0;
    for (const std::string& w : SplitTrim(how, ' ')) {
      auto it = usesOf.find(type + " " + w);
      if (it == usesOf.end()) { continue; }
      int best = -1;
      for (const Use* u : it->second) { int h = Holds(*u, type, f); best = std::max(best, h > 0 ? (int)u->when.size() + !u->part.empty() : h); }
      if (best < 0) { return -1; }
      fits += best;
    }
    return fits;
  }
  template<class F> float SaidP(const std::string& type, const Choice& r, const F& f, const std::string& how) const {
    float p = r.P(f, how);
    if (usesOf.empty()) { return p; }
    int u = ByUse(type, how, f);
    return u < 0 ? std::min(p, Choice::LEAST) : u > 0 ? std::max(p, 0.5f) : p;
  }
  std::string SaidMost(const std::string& type, const Choice& r, const Feats& f) const {
    std::string best = r.Most(f);
    if (usesOf.empty() || r.nodes.empty() || !type.ends_with("~")) { return best; }
    int u = ByUse(type, best, f);
    std::set<std::string> ways;
    for (auto& [h, n] : r.nodes[0].n) { ways.insert(h); }
    if (auto it = more.find(type); it != more.end()) { ways.insert(it->second.begin(), it->second.end()); }
    float top = u < 0 ? -1 : u + r.P(f, best);
    for (const std::string& h : ways) {
      int k = ByUse(type, h, f);
      if (k > 0) {
        int so = 0, not_ = 0;
        for (const auto& s : r.seen) { if (ByUse(type, h, s.at) >= k && Choice::Of(s.at, "wmeprep") == Choice::Of(f, "wmeprep")) { (s.as == h ? so : not_)++; } }
        if (not_ > 1 && not_ > so * 2) { k = 0; }
      }
      float s = k + r.P(f, h);
      if (k >= 0 && s > top + 1e-5f) { top = s; best = h; }
    }
    return best;
  }
  static std::string Instead(const std::string& how, const std::string& a, const std::string& b) {  //how with word b for a, "" if it has none
    std::vector<std::string> ws = SplitTrim(how, ' ');
    if (!std::ranges::contains(ws, a)) { return ""; }
    std::ranges::replace(ws, a, b);
    std::ranges::sort(ws);
    std::string s;
    for (const std::string& w : ws) { s += Sep(s) + w; }
    return s;
  }
  void Using() {  //once lessons are looked at, before rules are fitted to them
    more.clear();
    stands.clear();
    usesOf.clear();
    genderCalled.clear();
    if (uses.empty() && fixed.empty()) { return; }
    for (const char* g : {"feminine", "masculine"}) { if (uint32_t n = NounOf(g)) { genderCalled[g] = GenderOf(std::to_string(n)); } }
    if (genderCalled.size() == 2 && genderCalled["feminine"] == genderCalled["masculine"]) { genderCalled.clear(); }
    auto same = [&](const std::string& type, const std::string& w) { auto it = said.find(type); return it != said.end() && std::ranges::any_of(it->second.seen, [&](const auto& s) { return !Instead(s.as, w, w).empty(); }); };
    auto meant = [&](const std::string& w) { auto it = words.find(w); return it != words.end() && std::ranges::any_of(it->second, [](const auto& p) { return Content(p.first); }); };
    for (Use& u : uses) {  //laquelle, only told of: beside the word most like it (lequel)
      if (!u.base.empty() || !u.part.empty() || meant(u.word) || std::ranges::any_of(said, [&](const auto& p) { return p.first.ends_with("~") && same(p.first, u.word); })) { continue; }
      float top = 0.7f;
      for (auto& [type, r] : said) {
        if (!type.ends_with("~")) { continue; }
        for (const auto& s : r.seen) { for (const std::string& w : SplitTrim(s.as, ' ')) { if (w != "W" && !Coded(w) && Forms::Alike(w, u.word) > top) { top = Forms::Alike(w, u.word); u.base = w; } } }
      }
    }
    for (const Use& u : uses) {
      if (!u.base.empty()) {
        for (auto& [type, r] : said) {
          if (!type.ends_with("~")) { continue; }
          for (const auto& s : r.seen) { if (std::string h = Instead(s.as, u.base, u.word); !h.empty()) { more[type].insert(h); stands[u.word] = u.base; } }
        }
      } else if (!u.part.empty()) {  //que for the object: shown so nowhere yet
        std::string type = u.part + "~", how = u.part == "P" ? "W " + u.word : u.word;
        if (same(type, u.word) || meant(u.word)) { continue; }
        more[type].insert(how);
        Choice& r = said[type];
        if (r.seen.empty()) { for (int i = 0; i < AS_SEEN; i++) { r.seen.push_back({{}, how}); } }
        else { for (const auto& s : r.seen) { for (const std::string& w : SplitTrim(s.as, ' ')) { if (w != "W" && w != u.word && !Coded(w)) { stands.insert({u.word, w}); } } } }
      }
    }
    for (const std::string& w : fixed) {  //qui, seen of women, is for men as well
      std::set<std::string> gs;
      for (auto& [n, g] : gender) { gs.insert(std::to_string(g)); }
      for (auto& [type, r] : said) {
        if (!type.ends_with("~")) { continue; }
        std::set<std::string> had;
        for (const auto& s : std::vector<Choice::Seen>(r.seen)) {
          if (Instead(s.as, w, w).empty() || !had.insert(s.as + Choice::Of(s.at, "aboutis")).second) { continue; }
          for (const std::string& g : gs) { for (const char* n : {"one", "many"}) { Choice::Seen x = s; x.at["aboutgen"] = g; x.at["aboutnum"] = n; r.seen.push_back(x); } }
        }
      }
    }
    std::set<std::string> ws;
    for (const Use& u : uses) { ws.insert(u.word); }
    for (auto& [type, r] : said) {
      if (!type.ends_with("~")) { continue; }
      for (const std::string& w : ws) {
        std::vector<const Use*> of;
        for (const Use& u : uses) { if (u.word == w) { of.push_back(&u); } }
        int n = 0, broken = 0;
        for (const auto& s : r.seen) {
          if (Instead(s.as, w, w).empty()) { continue; }
          n++;
          broken += std::ranges::all_of(of, [&](const Use* u) { return Holds(*u, type, s.at) < 0; });
        }
        if (broken * 10 <= n) { usesOf[type + " " + w] = of; }
      }
    }
  }
  /* A word with a meaning told to have a form there (bel before a vowel sound, belle the feminine of beau): as if heard so,
     wherever the word it's instead of was */
  void FormsTold() {
    for (const Use& u : uses) {
      if (!u.when.contains("next") && (u.base.empty() || !u.when.contains("gen"))) { continue; }
      auto w = words.find(u.word);
      if (w == words.end() || w->second.empty()) { w = words.find(u.base); }
      if (w == words.end() || w->second.empty()) { continue; }
      uint32_t m = std::ranges::max_element(w->second, {}, [](const auto& p) { return p.second; })->first;
      if (ClassOf(m).empty() || ClassOf(m)[0] == '=') { continue; }
      Forms& fm = forms[FormsAs(m)];
      std::string like = u.base;
      auto heard = [&](const std::string& x) { return std::ranges::any_of(fm.seen, [&](const Forms::Seen& s) { return s.word == m && s.form == x; }); };
      if (heard(u.word) && u.when.contains("next")) { like = u.word; }
      if (like.empty()) {  //beside which other of its forms is it?
        float top = 0;
        for (const Forms::Seen& s : fm.seen) { if (s.word == m && Forms::Alike(s.form, u.word) > top) { top = Forms::Alike(s.form, u.word); like = s.form; } }
      }
      std::set<std::string> had;
      for (const Forms::Seen& s : std::vector<Forms::Seen>(fm.seen)) {
        if (s.word != m || s.form != like || !had.insert(s.at.at("ctrl")).second) { continue; }
        Forms::Seen x = s;
        x.form = u.word;
        if (auto k = u.when.find("next"); k != u.when.end()) { x.at["next"] = k->second == "vowel" ? "vowel" : ""; }
        if (auto k = u.when.find("num"); k != u.when.end()) { x.at["num"] = k->second == "many" ? "PLURAL" : ""; }
        if (auto k = u.when.find("gen"); k != u.when.end()) { if (uint32_t n = NounOf(k->second)) { x.at["ctrl"] = std::to_string(n); } }
        for (int i = 0; i < AS_SEEN; i++) { fm.seen.push_back(x); }
        if (u.when.contains("next")) { fm.must.insert("next"); }
      }
    }
  }

  //A lesson as told: its words, the parts of its meaning, and which word each part has
  struct Told2 { const Lesson* l; uint32_t t = 0; std::vector<uint32_t> at; std::vector<Piece2> ps; std::vector<bool> used; std::vector<std::map<std::string, std::pair<int, int>>> can; std::vector<int> tok = {}; };  //can: an idle word's parts it may go with: which piece, part
  struct Dets { int leaf = -1, noun = -1; unsigned long long on = 0; };  //of a thing: its determiner's leaf, its noun's word, all its words
  using Idle = std::map<std::string, std::vector<std::pair<int, int>>>;  //a word: where it is said, lesson and token
  void Compose(const Links& links) {
    order.clear();
    said.clear();
    goesWith.clear();
    wraps.clear();
    nests.clear();
    shapes.clear();
    std::vector<Told2> all;
    phrases.clear();
    std::map<std::string, int> parts;  //a part: times there
    Cover(links, all, parts);
    /* Which thing's the it is: a word for it is that of the nearest noun on the side it's mostly said on (binasa ng guro ang
       libro: the book's, though the teacher is the teacher too; ang bata ng babae: the child's, whose the isn't in the meaning) */
    NearestDets(all);
    //Words with no meaning of their own there: the parts each goes with, as few as account for it
    Idle idle = FindIdle(all);
    FindCounters(all, idle);
    const Idle families = KindredIdle(idle);
    PlaceIdle(all, families, parts);
    CountParts(all);
    FindUnsaid(all);
    Heeded();
    Using();
    Lateness();
  }
  //Each lesson with the word each part of its meaning has. Those whose words don't cover it are set phrases (SET PHRASES)
  void Cover(const Links& links, std::vector<Told2>& all, std::map<std::string, int>& parts) {
    std::set<uint32_t> worded;  //what some word means
    for (const Lesson& l : lessons) {
      if (Leaf(l.term) || l.toks.size() > 60 || (aside.contains(&l) && !literals.contains(&l))) { continue; }
      auto lit = literals.find(&l);
      const uint32_t term = lit == literals.end() ? l.term : lit->second;
      Tree tr;
      Grow(term, tr);
      Align(l, links, tr);
      all.push_back({&l, 0, {}, {}, std::vector<bool>(l.toks.size()), {}});
      Told2& x = all.back();
      std::vector<int> tok;
      for (int i : tr.leaves) { tok.push_back(tr.n[i].tok); if (tok.back() >= 0) { x.used[tok.back()] = true; } }
      uint32_t t = x.t = PlacedAll(term, x.at);
      Placing here(x.at);
      std::function<void(uint32_t)> joins = [&](uint32_t k) {  //that (the dog, it ran): no part of its own, its word goes with one (qui)
        const Term& y = terms.Get(k);
        if (y.k != TK::App) { return; }
        if (y.args.size() == 3 && Leaf(y.args[0]) && KindOf(k) != "phrase" && !Clausal(y.args[1]) && Clausal(y.args[2]) && ClassOf(y.args[0]) != "conjunction" && ClassOf(y.args[0]) != "verb") {
          if (int i = PlaceOf(y.args[0]); i >= 0 && tok[i] >= 0) { x.used[tok[i]] = false; tok[i] = -1; }
        }
        for (uint32_t a : y.args) { joins(a); }
      };
      joins(t);
      std::map<int, Feats> around;
      for (size_t i = 0; i < x.at.size(); i++) {  //nous n'avons pas à: the past's word with à, not a word for must
        uint32_t m = tok[i] >= 0 && ClassOf(x.at[i]) == "modal" ? AuxOf(Lower(l.toks[tok[i]])) : 0;
        if (!m) { continue; }
        if (around.empty()) { around = Around(t, false); }
        for (size_t v = 0; v < x.at.size(); v++) { if (ClassOf(x.at[v]) == "verb" && AuxForm(m, v, around) == Lower(l.toks[tok[i]])) { x.used[tok[i]] = false; tok[i] = -1; break; } }
      }
      Pieces(t, {}, tok, x.ps, 0);
      std::set<int> again;  //the flower that he saw (the flower): said once, and not in the clause
      for (const Piece2& p : x.ps) { for (const Mem& m : p.g.ms) { if (m.type.ends_with("~") || m.type.ends_with("=")) { Again(m.t, again); } } }
      bool moved = false;
      for (int i : again) {
        if (i < 0 || tok[i] < 0) { continue; }
        for (size_t j = 0; j < x.at.size(); j++) { if (x.at[j] == x.at[i] && tok[j] < 0 && !again.contains(j)) { std::swap(tok[i], tok[j]); moved = true; break; } }
      }
      if (moved) { x.ps.clear(); Pieces(t, {}, tok, x.ps, 0); }
      bool whole = true;  //what it's about has its words; else some of them say it another way (SET PHRASES)
      for (size_t i = 0; i < x.at.size(); i++) { std::string c = ClassOf(x.at[i]); if (tok[i] < 0 && !again.contains(i) && (c == "kind" || c == "quality")) { whole = false; } }
      for (const Piece2& p : x.ps) { whole = whole && p.g.ok; }
      bool verb = true;
      if (worded.empty()) { for (auto& [w, ms] : words) { for (auto& [m, n] : ms) { worded.insert(m); } } }
      for (size_t i = 0; i < x.at.size(); i++) { if (ClassOf(x.at[i]) == "verb" && tok[i] < 0 && !again.contains(i) && worded.contains(Bare(x.at[i]))) { verb = false; } }  //is, in a language with no word for it, is always so
      int other = 0;  //words there that have a meaning, and not here (il y a: he, there, has)
      for (size_t i = 0; i < x.used.size(); i++) {
        auto w = words.find(Lower(l.toks[i]));
        if (x.used[i] || w == words.end()) { continue; }
        for (auto& [m, n] : w->second) { std::string c = ClassOf(m); if (c == "adverb" || c == "kind" || c == "quality" || c == "verb") { whole = false; } other += Content(m) && c != "determiner" && !std::ranges::contains(x.at, Bare(m), [](uint32_t a) { return Bare(a); }); }  //that, in alladhi's clause, is meant
      }
      if (!verb && other) { whole = false; }
      if (!whole) { phrases.push_back(&l); all.pop_back(); continue; }
      x.tok = tok;
      for (const Piece2& p : x.ps) { for (const Mem& m : p.g.ms) { parts[m.type]++; if (m.t && Leaf(m.t)) { parts[m.type + " " + std::to_string(Bare(m.t))]++; if (std::string s = Sort(m.t); !s.empty()) { parts[m.type + " " + s]++; } } } }
    }
  }
  void NearestDets(std::vector<Told2>& all) {
    std::map<std::string, std::pair<int, int>> sides;  //a determiner: times before its noun, after
    auto dets = [&](const Told2& x, const std::string& type) {
      std::vector<Dets> out;
      for (const Piece2& p : x.ps) {
        if (p.g.kind != "thing") { continue; }
        Dets d;
        for (size_t m = 0; m < p.g.ms.size(); m++) {
          d.on |= p.on[m];
          if (p.g.ms[m].type == type) { d.leaf = PlaceOf(p.g.ms[m].t); }
          if (p.g.ms[m].type == "N" && p.on[m]) { d.noun = Lo(p.on[m]); }
        }
        if (d.noun >= 0) { out.push_back(d); }
      }
      return out;
    };
    for (const std::string type : {"det", "@PLURAL"}) {  //mga too: of the nearest
    sides.clear();
    for (Told2& x : all) { Placing here(x.at); const auto ds = dets(x, type); for (const Dets& d : ds) { if (ds.size() == 1 && d.leaf >= 0 && x.tok[d.leaf] >= 0) { auto& n = sides[Lower(x.l->toks[x.tok[d.leaf]])]; (x.tok[d.leaf] < d.noun ? n.first : n.second)++; } } }  //where there's one thing, and no doubt
    for (Told2& x : all) {
      Placing here(x.at);
      bool moved = false;
      const std::vector<Dets> ds = dets(x, type);
      for (size_t round = 0; round < ds.size(); round++) {
        bool any = false;
        for (const Dets& d : ds) {
          const int at = d.leaf < 0 ? -1 : x.tok[d.leaf];
          if (at < 0) { continue; }
          auto [pre, post] = sides[Lower(x.l->toks[at])];
          if (pre + post < 2 || std::max(pre, post) * 5 < (pre + post) * 4) { continue; }  //not known, or said on either side
          auto far = [&](int noun) { return std::abs(noun - at) + ((at < noun) == (pre > post) ? 0 : 100); };
          const Dets* best = &d;
          for (const Dets& k : ds) {
            if (d.on >> k.noun & 1 && k.noun != d.noun) { continue; }  //within it: na nanren mai de pingguo
            if (k.leaf >= 0 && &k != &d && x.tok[k.leaf] >= 0 && Bare(x.at[k.leaf]) == Bare(x.at[d.leaf])) { continue; }
            if (far(k.noun) < far(best->noun)) { best = &k; }
          }
          if (best == &d) { continue; }
          x.tok[d.leaf] = -1;
          if (best->leaf >= 0 && Bare(x.at[best->leaf]) == Bare(x.at[d.leaf])) { x.tok[best->leaf] = at; } else { x.used[at] = false; }  //another determiner's (ang puno nila: nila's the): it goes with that
          moved = any = true;
        }
        if (!any) { break; }
      }
      for (const Dets& d : ds) {  //of two words for it, the one beside its noun: binasa ng guro ang libro, both the
        if (d.leaf < 0) { continue; }
        for (int i = 0; i < (int)x.used.size(); i++) {
          auto w = words.find(Lower(x.l->toks[i]));
          if (x.used[i] || w == words.end() || !w->second.contains(Bare(x.at[d.leaf]))) { continue; }
          auto [pre, post] = sides[Lower(x.l->toks[i])];
          const int at = x.tok[d.leaf], away = std::abs(d.noun - i);
          if ((pre + post && (i < d.noun) != (pre > post)) || (at >= 0 && std::abs(d.noun - at) <= away)) { continue; }
          if (std::ranges::any_of(ds, [&](const Dets& k) { return k.noun != d.noun && k.noun > std::min(i, d.noun) && k.noun < std::max(i, d.noun); })) { continue; }
          if (at >= 0) { x.used[at] = false; }
          x.tok[d.leaf] = i;
          x.used[i] = true;
          moved = true;
        }
      }
      if (moved) { x.ps.clear(); Pieces(x.t, {}, x.tok, x.ps, 0); }
    }
    }
  }
  //Words with no meaning of their own there, and the parts each might go with
  Idle FindIdle(std::vector<Told2>& all) {
    std::map<std::string, std::vector<std::pair<int, int>>> idle;  //word: lesson, token
    for (size_t k = 0; k < all.size(); k++) {
      Told2& x = all[k];
      x.can.resize(x.used.size());
      for (int i = 0; i < (int)x.used.size(); i++) {
        if (x.used[i]) { continue; }
        idle[Lower(x.l->toks[i])].push_back({(int)k, i});
        int a = i, b = i;  //the nearest words that mean something
        while (a >= 0 && !x.used[a]) { a--; }
        while (b < (int)x.used.size() && !x.used[b]) { b++; }
        for (size_t j = 0; j < x.ps.size(); j++) {
          unsigned long long s = 0;
          for (unsigned long long o : x.ps[j].on) { s |= o; }
          if (!s || (Lo(s) > b && Lo(s) != 0) || Hi(s) - 1 < a) { continue; }
          if (Lo(s) > i && Lo(s) != b) { continue; }
          for (size_t m = 0; m < x.ps[j].g.ms.size(); m++) {  //the innermost there
            auto& c = x.can[i][x.ps[j].g.ms[m].type];
            c = {(int)j, (int)m};
          }
        }
        if (x.can[i].contains("P~")) { x.can[i].erase("prep"); }  //avec lesquels: what stands for the noun, not part of with
      }
    }
    return idle;
  }
  //Measure words: one of a set goes with each noun, beside its number (MEASURE WORDS)
  void FindCounters(std::vector<Told2>& all, Idle& idle) {
    counter.clear();
    counters.clear();
    {
      std::map<std::string, std::map<uint32_t, int>> by;  //a word: the nouns it's said with
      auto place = [&](int k, int i) -> std::pair<std::string, std::pair<int, int>> {  //the number or determiner it's with
        for (const char* y : {"num", "det"}) { if (auto c = all[k].can[i].find(y); c != all[k].can[i].end()) { return {y, c->second}; } }
        return {"", {-1, -1}};
      };
      for (auto& [w, at] : idle) {
        std::map<uint32_t, int> ns;
        int in = 0;
        for (auto [k, i] : at) { Placing here(all[k].at); auto p = place(k, i); if (p.second.first < 0) { continue; } if (uint32_t n = NounIn(all[k].ps[p.second.first].g)) { ns[n]++; in++; } }
        if (in * 10 >= (int)at.size() * 9 && in > 1) { by[w] = ns; }
      }
      std::set<std::string> forms1;  //kotoryy, kotoraya: one word, agreeing
      for (auto& [w, a] : by) { for (auto& [y, b] : by) { if (w < y && Kindred(w, y)) { forms1.insert({w, y}); } } }
      for (const std::string& w : forms1) { by.erase(w); }
      while (by.size() >= COUNTERS) {  //a thing has one of them: ba na shan men, ba there beside shan, isn't one
        std::map<std::pair<int, int>, std::set<std::string>> has;
        for (auto& [w, ns] : by) { for (auto [k, i] : idle[w]) { if (auto p = place(k, i); p.second.first >= 0) { has[{k, p.second.first}].insert(w); } } }
        std::string out;
        int most = 0;
        bool any = false;  //the one most often beside another goes, till that's rare
        for (auto& [w, ns] : by) { int with = 0, sum = 0; for (auto& [t, ws] : has) { if (ws.contains(w)) { sum++; with += ws.size() > 1; } } any = any || with * 5 > sum; if (with > most) { most = with; out = w; } }
        if (!any) { break; }
        by.erase(out);
      }
      while (by.size() >= COUNTERS) {
        std::map<uint32_t, std::pair<int, std::string>> top;
        for (auto& [w, ns] : by) { for (auto& [n, c] : ns) { top[n] = std::max(top[n], {c, w}); } }
        std::string worst;
        float least = 0;  //the most times it's with another's noun
        for (auto& [w, ns] : by) { float in = 0, sum = 0; for (auto& [n, c] : ns) { sum += c; in += top[n].second == w ? c : 0; } if (in < sum * COUNTS && sum - in > least) { least = sum - in; worst = w; } }
        if (worst.empty()) { break; }
        by.erase(worst);
      }
      if (by.size() >= COUNTERS) {
        for (auto& [w, ns] : by) {
          for (auto& [n, c] : ns) { counter[n][w] += c; counters[w] += c; }
          for (auto [k, i] : idle[w]) { auto p = place(k, i); if (p.second.first < 0) { all[k].can[i].clear(); continue; } goesWith[w][p.first]++; all[k].can[i] = {{"", p.second}}; }
        }
      }
    }
  }
  //Words alike are one word's forms: they go with the same part
  Idle KindredIdle(const Idle& idle) {
    std::map<std::string, std::vector<std::pair<int, int>>> families;  //words alike are one word's forms: they go with the same part
    {
      std::set<std::string> placed;
      for (auto& [w, a] : idle) {
        if (counters.contains(w) || !placed.insert(w).second) { continue; }
        auto& f = families[w];
        f = a;
        for (auto& [y, b] : idle) { if (!counters.contains(y) && !placed.contains(y) && Kindred(w, y)) { placed.insert(y); f.insert(f.end(), b.begin(), b.end()); } }
      }
    }
    return families;
  }
  //Each word with no meaning of its own goes with the part it is there with most
  void PlaceIdle(std::vector<Told2>& all, const Idle& families, std::map<std::string, int>& parts) {
    for (auto& [w0, at] : families) {
      std::vector<std::pair<int, int>> left = at;
      while (!left.empty()) {
        std::map<std::string, int> n;  //det, and "det a": of one word only (yi ge: a)
        auto meant = [&](int k, const std::string& y, std::pair<int, int> c) { uint32_t t = all[k].ps[c.first].g.ms[c.second].t; Placing here(all[k].at); return t && Leaf(t) ? y + " " + std::to_string(Bare(t)) : ""; };
        auto sort = [&](int k, const std::string& y, std::pair<int, int> c) { uint32_t t = all[k].ps[c.first].g.ms[c.second].t; Placing here(all[k].at); std::string s = t && Leaf(t) ? Sort(t) : ""; return s.empty() ? s : y + " " + s; };  //det whose: my, your
        for (auto [k, i] : left) { for (auto& [y, c] : all[k].can[i]) { n[y]++; if (std::string z = meant(k, y, c); !z.empty()) { n[z]++; } if (std::string z = sort(k, y, c); !z.empty()) { n[z]++; } } }
        std::string pick;
        float top = 0;
        for (auto& [y0, c] : n) {
          std::string y = y0.substr(0, y0.find(' '));
          float s = 2.0f * c / (left.size() + parts[y0]) * (Core_(y) && y != "nodet" && !y.contains('~') && !y.contains('=') ? 0.3f : 1);  //what's in every sentence says little
          if (s > top + 1e-5f) { top = s; pick = y0; }
        }
        /* A few of its times are one thing's (na, those), and something else is there every time (ba, the past): it's that's */
        if (!pick.empty() && left.size() == at.size() && at.size() >= ALWAYS && n[pick] * 2 < (int)at.size()) {
          float best = 0;
          for (auto& [y, c] : n) { float s = 2.0f * c / (left.size() + parts[y]); if (!Core_(y.substr(0, y.find(' '))) && c * 20 >= (int)at.size() * 19 && s > best) { best = s; pick = y; } }
        }
        if (pick.empty()) { break; }
        const std::string y = pick.substr(0, pick.find(' '));
        std::set<std::string> not1;  //of one part, those it's hardly ever with, though others have it every time: na goes with this, and not with the
        if (pick == y) {
          float most = 0;
          for (auto& [z, c] : n) { if (z.starts_with(y + " ") && parts[z] >= OWN) { most = std::max(most, (float)c / parts[z]); } }
          if (most >= SURE) { for (auto& [z, c] : n) { if (z.starts_with(y + " ") && parts[z] >= OWN && c * 2 < parts[z]) { not1.insert(z); } } }
        }
        auto barred = [&](int k, std::pair<int, int> c) { return !not1.empty() && not1.contains(meant(k, y, c)); };
        std::map<std::tuple<int, int, int>, int> near;  //ang malaking pinto na ito: one na is ito's, the nearest; the other something else's
        for (auto [k, i] : left) {
          auto c = all[k].can[i].find(y);
          if (c == all[k].can[i].end()) { continue; }
          if (barred(k, c->second)) { all[k].can[i].erase(c); continue; }
          const unsigned long long on = all[k].ps[c->second.first].on[c->second.second];
          auto far = [&](int t) { return !on ? 0 : t < Lo(on) ? Lo(on) - t : t >= Hi(on) ? t - Hi(on) + 1 : 0; };
          auto [at, fresh] = near.insert({{k, c->second.first, c->second.second}, i});
          if (!fresh && far(i) < far(at->second)) { at->second = i; }
        }
        for (auto [k, i] : left) { if (auto c = all[k].can[i].find(y); c != all[k].can[i].end() && near[{k, c->second.first, c->second.second}] == i && (pick == y || meant(k, y, c->second) == pick || sort(k, y, c->second) == pick)) { goesWith[Lower(all[k].l->toks[i])][y]++; auto keep = c->second; all[k].can[i] = {{"", keep}}; } }
        std::erase_if(left, [&](const auto& p) { return all[p.first].can[p.second].contains(""); });
      }
    }
  }
  //How each part is said, and in what order, as the lessons have it
  void CountParts(std::vector<Told2>& all) {
    for (Told2& x : all) {  //counted
      Placing here(x.at);
      std::vector<std::vector<Bit>> bits(x.ps.size());
      for (size_t j = 0; j < x.ps.size(); j++) { for (size_t m = 0; m < x.ps[j].on.size(); m++) { if (unsigned long long s = x.ps[j].on[m]) { bits[j].push_back({(int)m, Leaf(x.ps[j].g.ms[m].t) && ClassOf(x.ps[j].g.ms[m].t).empty() ? Lower(x.l->toks[Lo(s)]) : "", (float)Lo(s)}); } } }
      for (size_t i = 0; i < x.can.size(); i++) { if (auto c = x.can[i].find(""); c != x.can[i].end()) {
        std::string w = Lower(x.l->toks[i]);
        auto& bs = bits[c->second.first];
        if (counters.contains(w)) { w = COUNTER; }
        if (uint32_t m = x.ps[c->second.first].g.ms[c->second.second].type == "nodet" || x.ps[c->second.first].g.ms[c->second.second].type == "of" ? Article(w) : 0; m && AsThe(x.ps[c->second.first].g, x.t, m, w)) { w = "\x08" + std::to_string(m); }  //les chiens, le lait: one thing
        if (const Group& g = x.ps[c->second.first].g; g.ms[c->second.second].type == "modal") {  //n'avons pas à: the past's word, agreeing as it does
          auto v = std::ranges::find_if(g.ms, [](const Mem& y) { return y.type == "V"; });
          if (uint32_t m = AuxOf(w); m && v != g.ms.end()) { std::map<int, Feats> around = Around(x.t, false); if (AuxForm(m, PlaceOf(v->t), around) == w) { w = "\x08" + std::to_string(m); } }
        }
        while (std::ranges::any_of(bs, [&](const Bit& b) { return b.i == c->second.second && b.word == w; })) { w += "\x07"; }  //again (que ... que): a place of its own
        bs.push_back({c->second.second, w, (float)i});
      } }
      for (size_t j = 0; j < x.ps.size(); j++) {
        const Group& g = x.ps[j].g;
        Feats f = Known(g, x.ps[j].o);
        for (size_t m = 0; m < g.ms.size(); m++) { said[g.ms[m].type].seen.push_back({Alone(f, g.ms[m], g, x.ps[j].o), How(bits[j], m)}); }
        Auxed(f, g, bits[j]);
        for (const Bit& a : bits[j]) {
          for (const Bit& b : bits[j]) {
            std::string ya = a.Type(g), yb = b.Type(g);
            if (ya < yb) { order[ya + "|" + yb].seen.push_back({Two(f, g.ms[a.i], g.ms[b.i]), a.at < b.at ? "<" : ">"}); }
          }
        }
        wraps[g.kind + " " + x.ps[j].o.role][Tags(g)]++;
        if (f.contains("wh")) { wraps[g.kind + " " + x.ps[j].o.role + " wh"][Tags(g)]++; }  //what does it eat: a question
        wraps[g.kind][Tags(g)]++;
        if (g.kind == "clause" && x.ps[j].o.role != "main") { wraps[g.kind + " " + x.ps[j].o.role + Kindly(f)][Tags(g)]++; }
        for (size_t a = 0; a < g.ms.size(); a++) { for (size_t b = a + 1; b < g.ms.size(); b++) { nests[g.ms[a].type + ">" + g.ms[b].type]++; } }
        if (g.kind == "thing") { shapes["thing"][Round(g)]++; }
        for (const Mem& m : g.ms) { if (m.type == "N") { shapes["N" + std::to_string(Bare(m.t))][f.contains("num") && f.at("num") == "many" ? "many" : "one"]++; shapes["D" + std::to_string(Bare(m.t))][Bared(g)]++; } }
        if (g.kind == "clause") { for (const Mem& m : g.ms) { if ((m.type == "S" || m.type == "O") && Leaf(m.t) && Asks(m.t)) { shapes["?" + std::to_string(Bare(m.t))][m.type]++; } } }
        for (const Mem& m : g.ms) { if (Asking(m)) { shapes["?" + std::to_string(Bare(m.t))][g.kind == "clause" ? Shape2(g) : "in " + g.kind]++; } }  //where: with who's somewhere, and no more
        for (const Mem& m : g.ms) { if (m.type[0] == 'P' && m.t && !Leaf(m.t) && !m.arg) { shapes["round"][std::to_string(Bare(Head(m.t)))]++; } }
        if (g.kind == "clause") {
          for (const Mem& v : g.ms) {
            if (v.type != "V") { continue; }
            for (const Mem& m : g.ms) { if (m.type[0] == 'P' && m.t && !Leaf(m.t) && m.arg) { shapes["P" + std::to_string(Bare(v.t))][std::to_string(Bare(Head(m.t)))]++; } }
            shapes["T" + std::to_string(Bare(v.t))][Tensed(g)]++;
          }
        }
        for (const Mem& m : g.ms) { if (m.type == "V") { if (!x.ps[j].o.about && std::ranges::contains(g.ms, "@PRESENT", &Mem::type)) { shapes["G" + std::to_string(Bare(m.t))][std::ranges::contains(g.ms, "@PROGRESSIVE", &Mem::type) ? "on" : ""]++; } shapes[std::to_string(Bare(m.t))][Shape2(g)]++; shapes[""][Shape2(g)]++; } }
      }
    }
  }
  //What means something and often has no word: is, he, to
  void FindUnsaid(std::vector<Told2>& all) {
    silent.clear();
    unsaidIn.clear();
    unsaidNot = 0;
    int clauses = 0, nots = 0, orders = 0, whose = 0;  //whose: commands with who's told said
    verbless.clear();
    std::map<std::string, std::map<uint32_t, int>> un;
    quietAs.clear();
    for (Told2& x : all) {
      Placing here(x.at);
      std::set<uint32_t> bare;  //things whose preposition isn't said
      for (const Piece2& p : x.ps) { if (p.g.kind == "phrase") { for (size_t m = 0; m < p.g.ms.size(); m++) { if (p.g.ms[m].type == "prep" && !p.on[m]) { for (const Mem& k : p.g.ms) { if (k.type != "prep") { bare.insert(k.t); } } } } } }
      for (const Piece2& p : x.ps) { if (p.g.kind == "clause") { for (const Mem& k : p.g.ms) { if (k.type == "P" && terms.Get(k.t).args.size() == 2 && bare.contains(terms.Get(k.t).args[1])) { uint32_t v = 0; for (const Mem& y : p.g.ms) { if (y.type == "V") { v = Bare(y.t); } } quietAs.insert({Bare(Head(k.t)), k.arg ? v : 0}); } } } }
      for (const Piece2& p : x.ps) {
        for (size_t m = 0; m < p.g.ms.size(); m++) {
          const Mem& k = p.g.ms[m];
          clauses += k.type == "V";
          if (k.type == "S" && std::ranges::any_of(p.g.ms, [](const Mem& c) { return c.type == "@COMMAND"; })) { orders++; whose += p.on[m]; }
          nots += k.type == "not" && !p.on[m];
          if (k.type == "V" && !p.on[m]) { verbless.insert(p.o.role + " " + Shape2(p.g)); }
          if (k.t && Leaf(k.t) && !IsGap(k.t) && !p.on[m]) {
            un[k.type][Bare(k.t)]++;
            if (k.type == "S") { unsaidIn.insert({Bare(k.t), std::ranges::any_of(p.g.ms, [](const Mem& c) { return c.type == "@COMMAND"; })}); }
          }
        }
      }
    }
    for (auto& [y, ms] : un) { for (auto& [m, n] : ms) { if (n > 1 || y == "S") { silent[y].push_back(m); } } }
    selfless = orders >= COMMANDS && !whose;
    unsaidNot = clauses && nots > 1 ? (float)nots / clauses : 0;
  }
  //Which parts come late, how they are told apart, and what the least likely order costs
  void Lateness() {
    late.clear();
    for (auto& [k, r] : order) {
      int n = 0;
      for (const auto& s : r.seen) { n += s.as == "<" ? 1 : -1; }
      if (!n) { continue; }
      late[k.substr(0, k.find('|'))] += n > 0 ? -1 : 1;
      late[k.substr(k.find('|') + 1)] += n > 0 ? 1 : -1;
    }
    for (auto& [k, r] : order) { r.Fit(); }
    for (auto& [k, r] : said) { r.Fit(); }
    least.clear();
    for (auto& [k, r] : order) {
      for (const char* way : {"<", ">"}) {
        float p = Choice::LEAST;
        for (const Choice::Node& n : r.nodes) { if (n.yes < 0) { auto it = n.n.find(way); p = std::max(p, ((it == n.n.end() ? 0 : it->second) + Choice::EKE) / (n.all + Choice::EKE)); } }
        least[k + way] = -std::log(p);
      }
    }
  }

  /******************** COMPOSING WHAT'S SAID ***********************/
  //What a phrase t costs by how often its preposition is the one there (shapes, key): 0 where nothing's known
  float Usually(const std::string& key, uint32_t t) const {
    auto on = shapes.find(key);
    if (on == shapes.end()) { return 0; }
    const std::string is = std::to_string(Bare(Head(t)));
    float a = 0, b = 0;
    for (auto& [x, n] : on->second) { a += n; b += x == is ? n : 0; }
    return -std::log((b + 0.2f) / (a + 0.4f));
  }
  //Is w the form the determiner m would have there? ng tubig, water, isn't the water, ang tubig
  bool AsThe(const Group& g, uint32_t t, uint32_t m, const std::string& w) {
    auto fm = forms.find("determiner");
    auto n = std::ranges::find_if(g.ms, [](const Mem& x) { return x.type == "N"; });
    if (fm == forms.end() || fm->second.feats.empty() || !fm->second.had.contains(m) || n == g.ms.end() || PlaceOf(n->t) < 0) { return true; }
    std::map<int, Feats> around = Around(t, false);
    Feats at = around[PlaceOf(n->t)];
    at["det"] = TermStr(m);
    at["ctrl"] = std::to_string(Bare(n->t));
    Settle(at, m);
    const std::string s = fm->second.Form(m, fm->second.CellOf(at));
    return s.empty() || s == w;
  }
  uint32_t Article(const std::string& w) const {  //the determiner w is a form of, 0 if none
    auto it = words.find(w);
    if (it != words.end() && std::ranges::count_if(it->second, [](const auto& p) { return ClassOf(p.first) == "determiner"; }) > 1) { return 0; }  //ng, a and the: neither's own
    if (it != words.end()) { for (auto& [m, n] : it->second) { if (ClassOf(m) == "determiner") { return m; } } }
    return 0;
  }
  uint32_t AuxOf(const std::string& w) const {  //the tense w is a word of (avons: past), 0 if none
    auto it = words.find(w);
    if (it != words.end()) { for (auto& [m, n] : it->second) { if (ClassOf(m)[0] == '=') { return m; } } }
    return 0;
  }
  //Word m (a tense's) in the form it takes round verb place v: nous n'avons pas à
  std::string AuxForm(uint32_t m, int v, std::map<int, Feats>& around) {
    auto fm = forms.find(FormsAs(m));
    m = FormWord(m);
    if (fm == forms.end() || fm->second.feats.empty() || !fm->second.had.contains(m)) { return ""; }
    Feats at = around[v];
    at["mood"] = at["verb"] = "";
    Settle(at, m);
    return fm->second.Form(m, fm->second.CellOf(at));
  }
  static uint32_t Coded(const std::string& w) { return w.starts_with("\x08") ? std::stoul(w.substr(1)) : 0; }  //a word that goes with a part, as which word it is (\x08 the), whatever its form
  std::string WordHere(uint32_t t, std::map<int, Feats>& around) {
    uint32_t w = Bare(t);
    auto it = saidAs.find(w);
    if (it == saidAs.end()) { return Name(t) ? Plain(t) : TermStr(w) + "*"; }
    for (auto& [s, n] : it->second) { if (fixed.contains(s)) { return s; } }  //told not to change
    Feats f = around[PlaceOf(t)];
    Settle(f, w);
    if (Forms* fm = FormsOf(w, f)) {
      if (std::ranges::contains(fm->feats, "next") || std::ranges::contains(fm->feats, "after")) { return "\x0e" + std::to_string(PlaceOf(t)); }  //once the word after it is known (Sounded)
      if (std::string s = fm->Form(w, fm->CellOf(f)); !s.empty()) { return s; }
    }
    return std::ranges::max_element(it->second, {}, [](const auto& p) { return p.second; })->first;
  }
  std::vector<std::string> HowSaid(const Group& g, const Outside& o) const {  //of each part
    Feats f = Known(g, o);
    std::vector<std::string> out;
    for (const Mem& m : g.ms) { auto it = said.find(m.type); out.push_back(it == said.end() ? (m.t && !IsGap(m.t) ? "W" : "") : SaidMost(m.type, it->second, Alone(f, m, g, o))); }
    return out;
  }
  void Unsaid(uint32_t t, const Outside& o, std::set<uint32_t>& out) const {  //the tags in t no word of theirs says
    if (Leaf(t)) { return; }
    Group g = Parted(t, o);
    std::vector<std::string> how = HowSaid(g, o);
    for (size_t i = 0; i < g.ms.size(); i++) {
      if ((g.ms[i].type[0] == '@' || g.ms[i].type == "modal" || g.ms[i].type == "V") && !(" " + how[i] + " ").contains(" W ")) { out.insert(g.ms[i].t); }
      if (g.ms[i].t && !Leaf(g.ms[i].t) && !Taken(g.ms[i])) { Unsaid(g.ms[i].t, Within(t, g, g.ms[i], o), out); }
    }
  }
  std::string Tell2(uint32_t t, const Outside& o, std::map<int, Feats>& around) {
    if (Leaf(t) && (ClassOf(t) != "kind" || o.role == "N")) { return WordHere(t, around); }
    Group g = Parted(t, o);
    if (Leaf(t) && (!g.ok || !std::ranges::contains(g.ms, "N", &Mem::type))) { return WordHere(t, around); }  //tubig, water, may have a word of its own with it: ng tubig
    if (!g.ok) { return "?"; }
    std::vector<std::string> how = HowSaid(g, o);
    std::vector<Bit> bs;
    for (size_t i = 0; i < g.ms.size(); i++) { for (const std::string& w : SplitTrim(how[i], ' ')) { if (w == "W" && (!g.ms[i].t || IsGap(g.ms[i].t) || Taken(g.ms[i]))) { continue; } bs.push_back({(int)i, w == "W" ? "" : w}); } }
    if (bs.empty() || bs.size() > 14) { return ""; }
    //The order each two of them like best: over sets of those already said
    Feats f = Known(g, o);
    Auxed(f, g, bs);
    int n = bs.size();
    std::vector<std::vector<float>> c(n, std::vector<float>(n));
    for (int i = 0; i < n; i++) { for (int j = 0; j < n; j++) { if (i != j) { c[i][j] = -std::log(Before(g, f, bs[i], bs[j])); } } }
    std::vector<float> best(1 << n, 1e9);
    std::vector<int> last(1 << n, -1);
    best[0] = 0;
    for (int s = 0; s < 1 << n; s++) {
      for (int j = 0; j < n; j++) {
        if (s >> j & 1) { continue; }
        float x = best[s];
        for (int i = 0; i < n; i++) { if (s >> i & 1) { x += c[i][j]; } }
        if (x < best[s | 1 << j] - 1e-5f) { best[s | 1 << j] = x; last[s | 1 << j] = j; }
      }
    }
    std::vector<int> seq;
    for (int s = (1 << n) - 1; s; s &= ~(1 << last[s])) { seq.push_back(last[s]); }
    std::string out;
    for (size_t k = seq.size(); k-- > 0;) {
      const Bit& b = bs[seq[k]];
      std::string w = !b.word.empty() ? b.word.substr(0, b.word.find('\x07')) : Tell2(g.ms[b.i].t, Within(t, g, g.ms[b.i], o), around);
      if (w == COUNTER) { w = CounterOf(NounIn(g)); }
      if (uint32_t m = Coded(w); m && ClassOf(m)[0] == '=') {
        const Mem& v = *std::ranges::find_if(g.ms, [](const Mem& x) { return x.type == "V"; });
        w = AuxForm(m, PlaceOf(v.t), around);
      }
      else if (m) {  //in the form the noun has it take
        auto fm = forms.find("determiner");
        const Mem& noun = *std::ranges::find_if(g.ms, [](const Mem& x) { return x.type == "N"; });
        w = std::ranges::max_element(saidAs.at(m), {}, [](const auto& p) { return p.second; })->first;
        if (fm != forms.end() && !fm->second.feats.empty() && fm->second.had.contains(m)) {
          Feats at = around[PlaceOf(noun.t)];
          at["det"] = TermStr(m);
          at["ctrl"] = std::to_string(Bare(noun.t));
          Settle(at, m);
          if (std::string s = fm->second.Form(m, fm->second.CellOf(at)); !s.empty()) { w = s; }
        }
      }
      if (!w.empty()) { out += Sep(out) + w; }
    }
    return out;
  }
  //Words whose form goes by what's said next (bel arbre), from the last back
  std::string Sounded(const std::string& s, std::map<int, Feats>& around) {
    std::vector<std::string> ts = SplitTrim(s, ' ');
    for (size_t k = 2 * ts.size(); k-- > 0;) {
      const bool back = k >= ts.size();
      const size_t i = back ? k - ts.size() : ts.size() - 1 - k;  //then, from the first on, those that go by what's before (geldi mi)
      if (ts[i][0] != '\x0e') { continue; }
      if (back && std::ranges::contains(forms.at(FormsAs((*places)[std::stoi(ts[i].substr(1))])).feats, "after")) { continue; }
      int p = std::stoi(ts[i].substr(1));
      uint32_t w = (*places)[p];
      Feats f = around[p];
      Settle(f, w);
      Forms& fm = *FormsOf(w, f);
      f["next"] = Next(ts, i);
      f["after"] = After(ts, i);
      ts[i] = fm.Form(w, fm.CellOf(f));
      if (ts[i].empty()) { ts[i] = std::ranges::max_element(saidAs.at(Bare((*places)[p])), {}, [](const auto& p) { return p.second; })->first; }
    }
    std::string out;
    for (const std::string& w : ts) { out += Sep(out) + w; }
    return out;
  }
  std::string Composed(uint32_t t) {
    Fit();
    if (Leaf(t)) { for (const Lesson& l : lessons) { if (l.term == t && l.toks.size() == 1) { return l.toks[0]; } } }  //to go: aller, the word it was taught by
    Forming with(formedTags);
    t = InWords(t);
    Bag lacks;
    Atoms(t, lacks);
    for (auto& [a, n] : lacks) { if (std::string c = ClassOf(a); (c == "kind" || c == "verb" || c == "quality" || c == "adverb" || c == "preposition") && !Name(a) && !saidAs.contains(a)) { wanted.insert(a); } }
    std::vector<uint32_t> at;
    uint32_t p = PlacedAll(t, at);
    Placing here(at);
    std::set<uint32_t> un;
    Unsaid(p, {}, un);
    uint32_t q = Constructions::Map(p, [&](uint32_t s) -> uint32_t { return un.contains(s) ? Bare(s) : 0; });
    std::map<int, Feats> around = Around(q, false);
    return Joined(Sounded(Tell2(q, {}, around), around));
  }

  /******************** COMPOSING WHAT'S HEARD ***********************/
  /* The same rules the other way: what each stretch of words could be the parts of, put together into a meaning, and
     that meaning judged by what saying it so would cost (Costs): so nothing is understood by a rule it wouldn't be said
     by. A part left unsaid (the tense, the, who a command is to) is tried each way it may be */
  static constexpr float GUESS_W = 6, NAME_W = 2, FORM_W = 8, NEW_W = 0.3f;  //a word not known (zog*); one that's a name; a word in a form it doesn't take there; a form worked out, not heard
  static constexpr int KEEP = 12;  //readings kept of a stretch
  struct Got { float cost = 1e9; uint32_t term = 0; float forms = 0; float All() const { return cost + forms; } };  //forms: what its words' forms cost, as far as is known yet
  using Gots = std::vector<Got>;
  static void Keep(Gots& g, Got x) {
    for (Got& y : g) { if (y.term == x.term) { y.cost = std::min(y.cost, x.cost); return; } }
    g.push_back(x);
    std::ranges::stable_sort(g, {}, &Got::All);
    if (g.size() > KEEP) { g.pop_back(); }
  }
  struct Take { std::string type; uint32_t t = 0; std::string word; float cost = 0; int at = 0; float low = 0; int no = -1; int pred = 0; int to = 0; };  //a stretch as a part: t its meaning, or word: one that goes with a part of that type
  struct Heard2 { std::vector<std::string> toks, heard; std::vector<uint32_t> at; std::vector<int> tokAt; std::map<std::tuple<std::string, std::string, int, int>, Gots> had; std::vector<std::vector<Take>> one; int left = 0; std::map<uint32_t, std::vector<OfIt>> ofIt; std::map<std::tuple<uint32_t, int, int>, std::vector<OfIt>> besides; std::map<std::tuple<std::string, std::string, int, int>, std::map<uint32_t, std::vector<Take>>> how; std::set<uint32_t> quiet, spoken; };  //how: the parts a thing was put together from; quiet: phrases made with a preposition no word said, spoken: one a word did
  static constexpr size_t SAME = 4;  //ways to one place with the same parts that go on
  static constexpr float MARGIN = 8;  //a reading of a stretch this much worse than its best isn't tried
  static constexpr float TURN = 7;  //more unlikely an order than this isn't tried
  static constexpr size_t PARTS = 4;  //readings of a part tried in what it's part of
  std::map<std::string, float> least;  //O|V<: the least that order costs, wherever it's likeliest
  //Parts numbered, a type or a word that goes with one (det:le), and the least their order costs
  std::unordered_map<std::string, int> numbered;
  std::vector<std::string> marked;
  std::unordered_map<long long, float> turns;
  int Number(const std::string& y) { auto [it, fresh] = numbered.insert({y, (int)numbered.size()}); if (fresh) { marked.push_back(y); } return it->second; }
  float Turn(int a, int b) {  //a before b
    auto [it, fresh] = turns.insert({((long long)a << 32) | b, 0.0f});
    if (fresh) {
      const std::string &x = marked[a], &y = marked[b];
      auto l = least.find(x < y ? x + "|" + y + "<" : y + "|" + x + ">");
      if (l != least.end()) { it->second = l->second; }
    }
    return it->second;
  }
  static constexpr float JOIN = 1;  //two things joined, beside one
  static constexpr float ROUND = 4, GROW = 2;  //the first round's most, and how much more each next one's is
  static constexpr int STEPS = 1000000;  //pieces tried for a sentence
  uint32_t PlaceAt(Heard2& c, int tok, uint32_t m) const {
    for (size_t k = 0; k < c.at.size(); k++) { if (c.at[k] == m && c.tokAt[k] == tok) { return PlaceSym(k); } }
    c.at.push_back(m);
    c.tokAt.push_back(tok);
    return PlaceSym(c.at.size() - 1);
  }
  static std::string TypeOf(uint32_t m, bool inThing) {  //the part a word with meaning m is
    if (std::string g = Tag(m); !g.empty()) { return g == "POSSESSIVE" ? "of" : "@" + g; }
    if (Speaker::NodeOf(Bare(m)) == CORE(not_)) { return "not"; }
    std::string c = ClassOf(m);
    if (Name(m) && std::isdigit((unsigned char)Plain(m)[0])) { return "num"; }
    return c == "thing" || c == "kind" ? "N" : c == "determiner" ? "det" : c == "quality" ? "adj" : c == "verb" ? "V" : c == "modal" ? "modal" : c == "preposition" ? "prep" : c == "conjunction" ? "J" : "adv";
  }
  void Words2(Heard2& c) {  //what each word may be
    std::set<std::string> coded;  //types with an article that says nothing
    for (size_t i = 0; i < c.toks.size(); i++) {
      std::vector<Take>& out = c.one.emplace_back();
      std::string w = Lower(c.toks[i]);
      std::map<uint32_t, float> ms;
      auto add = [&](const std::string& y, float cost) {
        if (auto it = words.find(y); it != words.end()) { int all = 0; for (auto& [m, n] : it->second) { all += n; } for (auto& [m, n] : it->second) { ms.insert({m, cost - std::log((float)n / all) * 0.5f}); } }
        if (auto it = sayable.find(y); it != sayable.end()) { for (uint32_t m : it->second) { ms.insert({m, cost + NEW_W}); } }
      };
      add(w, 0);
      if (auto s = shorts.find(Lower(c.heard[i])); s != shorts.end()) { for (const std::string& y : s->second) { add(y, NEW_W); } }
      for (auto& [m, cost] : ms) { out.push_back({TypeOf(m, false), PlaceAt(c, i, m), "", cost, (int)i}); }
      std::set<std::string> as = {w};
      if (auto s = shorts.find(Lower(c.heard[i])); s != shorts.end()) { as.insert(s->second.begin(), s->second.end()); }
      std::set<std::pair<std::string, std::string>> had;
      for (const std::string& y : as) {
        std::string code = Article(y) ? "\x08" + std::to_string(Article(y)) : AuxOf(y) ? "\x08" + std::to_string(AuxOf(y)) : counters.contains(y) ? COUNTER : "";
        for (auto& [type, hs] : more) { for (const std::string& h : hs) { for (const std::string& x : SplitTrim(h, ' ')) { if (x == y && had.insert({type, x}).second) { out.push_back({type, 0, x, 0, (int)i, 0}); } } } }
        for (auto& [type, r] : said) {
          for (auto& [how, n] : r.nodes.empty() ? std::map<std::string, float>() : r.nodes[0].n) {
            if (n < 2 && r.nodes[0].all > 20) { continue; }  //once: some lesson misread
            for (const std::string& x : SplitTrim(how, ' ')) { if ((x == code && !code.empty()) || x.substr(0, x.find('\x07')) == y) { if (had.insert({type, x}).second) { out.push_back({type, 0, x, 0, (int)i, r.Least(x)}); } } }
          }
        }
      }
      if (out.empty() && !std::isupper((unsigned char)c.toks[i][0])) {  //not heard before: maybe a form of a word like it
        std::map<uint32_t, float> near;
        for (auto& [y, m2] : words) {
          if (y.size() < 3 || w.size() < 3 || y[0] != w[0] || !Alike(w, y)) { continue; }
          float a = Forms::Alike(w, y);
          for (auto& [m, n] : m2) { if (std::string cl = ClassOf(m); cl == "verb" || cl == "kind" || cl == "quality" || cl == "determiner") { near[m] = std::max(near[m], a); } }
        }
        for (auto& [m, a] : near) { out.push_back({TypeOf(m, false), PlaceAt(c, i, m), "", NEW_W + (1 - a) * GUESS_W, (int)i}); }
      }
      if (out.empty()) {
        if (std::isupper((unsigned char)c.toks[i][0])) { out.push_back({"N", MkTag(c.toks[i] + "*"), "", NAME_W, (int)i}); }
        else { uint32_t s = MkTag(w + "*"); out.push_back({"N", s, "", GUESS_W, (int)i}); }
      }
    }
  }
  static bool Fits2(const std::string& kind, const std::string& type) {
    static const std::set<std::string> thing = {"N", "det", "num", "adj", "of", "own", "own~", "rel", "P", "nodet", "@PLURAL"}, clause = {"V", "S", "O", "O2", "A", "E", "not", "modal", "adv", "P", "P~", "S~", "S=", "O~", "O2~", "S_", "O_"};
    if (kind == "thing") { return thing.contains(type); }
    if (kind == "phrase") { return type == "prep" || type == "T" || type == "T~"; }
    if (kind == "quality") { return type == "adv" || type == "A" || type == "adj"; }
    return clause.contains(type) || (type[0] == '@' && type != "@PLURAL");
  }
  //Parts put together: wrapped, outermost first as lessons have them
  uint32_t Built(const std::string& kind, std::vector<Mem> ws, uint32_t core, uint32_t of = 0, const std::string& outer = "") const {  //outer: which of not and a modal is outside the other  //of: the word owning is said by, if one is
    while (!ws.empty()) {  //the innermost first: the one the others are outside
      size_t in = 0;
      float best = -1e9;
      for (size_t i = 0; i < ws.size(); i++) {
        float s = 0;
        for (size_t j = 0; j < ws.size(); j++) {
          if (i == j) { continue; }
          auto a = nests.find(ws[j].type + ">" + ws[i].type), b = nests.find(ws[i].type + ">" + ws[j].type);
          float x = a == nests.end() ? 0 : a->second, y = b == nests.end() ? 0 : b->second;
          s += x + y ? (x - y) / (x + y) : 0;
          if (!outer.empty() && ws[i].type == outer && (ws[j].type == "not" || ws[j].type == "modal")) { s -= 100; }
        }
        if (ws[i].type == "@PLURAL") { s += 0.01f; }
        if (s > best) { best = s; in = i; }
      }
      Mem w = ws[in];
      ws.erase(ws.begin() + in);
      if (w.type[0] == 'P') { Term p = terms.Get(w.t); core = MkApp(p.args[0], {core, p.args[1]}); }
      else if (w.type == "rel") { core = MkApp(that, {core, Constructions::Map(Others(w.t, BareAll(core)), [&, c = BareAll(core)](uint32_t s) -> uint32_t { return s == ABOUT ? c : 0; })}); }
      else if (w.type.starts_with("own")) { core = MkApp(of ? of : MkTag("POSSESSIVE"), {w.t, core}); }
      else { core = MkApp(w.t, {core}); }
    }
    return core;
  }
  inline static uint32_t that = 0;  //what a relative clause is put on by: that(the dog, it ran)
  /* What a verb made of parts says by itself: takulauqtanga is he or she, it, before now, stated and not denied. Of the
     whos, whoms and whens left unsaid only those are put together that some place its form is of allows, as a helper's
     are (HelpIn); any: nothing known of it. v: the verb, or none of its own said (having, being, wanting), and then what's
     built on it says it: args, what comes after who */
  struct VerbSays {
    bool any = true, inner = false;
    const std::set<std::pair<std::string, std::string>>* with = nullptr;  //who and whom heard together, if they're one part
    std::vector<const Forms::Cell*> of;  //@S @O @I @T @N @R @M @V
    bool Fit(const std::string& s, const std::string& o, const std::string& t, const std::string& n, const std::string& r, const std::string& m) const {
      if (any || (with && !with->empty() && s != "?" && o != "?" && !with->contains({s, o}))) { return true; }  //he with me, never heard: how it's said isn't known, so it isn't told apart either
      auto as = [](const std::string& a, const std::string& b) { return a == "?" || a == b; };
      return std::ranges::any_of(of, [&](const Forms::Cell* c) { return as(s, (*c)[0]) && as(o, (*c)[1]) && as(t, (*c)[3]) && as(n, (*c)[4]) && as(r, (*c)[5]) && as(m, (*c)[6]); });
    }
  };
  static constexpr float OWN_WAY = 8;  //times a thing is heard, to have its own way with the and a
  VerbSays SaysOf(Heard2& c, uint32_t v, std::vector<uint32_t> args, bool inner = false) {
    VerbSays out;
    out.inner = inner;
    auto fm = forms.find("verb");
    if (fm == forms.end() || !fm->second.parts.on) { return out; }
    Feats f;
    uint32_t w = v;
    if (PlaceOf(v) < 0 && args.size() && KindOf(args[0]) == "event") {  //wanting, in what's wanted: by who does that
      const Term& x = terms.Get(args[0]);
      if (built && (!Leaf(x.args[0]) || ClassOf(x.args[0]) != "verb" || x.args.size() < 2 || x.args[1] != WHO)) { out.any = false; return out; }
      f["inside"] = TermStr(Bare(v));
      if (!Leaf(x.args[0]) || ClassOf(x.args[0]) != "verb") { return out; }
      w = v = x.args[0];
      if (built) { args.assign(x.args.begin() + 2, x.args.end()); } else if (PlaceOf(w) < 0) { return out; }
    }
    const bool being = Speaker::NodeOf(Bare(v)) == CORE(being);
    if (PlaceOf(v) < 0) {
      if (args.empty() || IsGap(args[0])) { out.any = !built || (being && !f.contains("inside")); return out; }  //built on nothing
      std::string k = KindOf(args[0]);
      if (k == "event") { out.any = !built; return out; }
      if (k != "quality" && k != "phrase") { k = "thing"; }
      {
        if (!built) { return out; }
        uint32_t x = args[0];
        f["role"] = k == "quality" ? "pred" : "obj";
        if (k == "phrase") { f["role"] = TermStr(Bare(Head(x))); x = terms.Get(x).args.back(); }
        while (IsApp(x)) { const Term& y = terms.Get(x); x = y.args.size() == 3 && Clausal(y.args[2]) ? y.args[1] : y.args.back(); }  //what's built on: the noun
        if (PlaceOf(x) < 0) { out.any = being || k != "thing"; return out; }
        f["num"] = k == "quality" ? "" : HeadNoun(args[0]).num;
        f["does"] = being ? "" : TermStr(Bare(v));
        f["isa"] = "isa";
        if (!Builds(First2(c, x), f)) { return out; }
        if (k != "quality" && !fm->second.had.contains(BuiltWord(First2(c, x), f))) { out.any = false; return out; }  //no verb is said by a thing's own word but those it's heard of
        w = x;
      }
    }
    const int p = PlaceOf(w);
    if (p < 0) { return out; }
    uint32_t m = Bare(c.at[p]);
    if (f.contains("isa")) { m = BuiltWord(m, f); }
    if (!fm->second.had.contains(m) || own_.contains(m)) { return out; }
    const auto& sp = fm->second.Spread(m);
    auto x = sp.find(fm->second.match.Deep(Lower(c.heard[c.tokAt[p]])));
    if (x == sp.end()) { out.any = !f.contains("isa"); return out; }  //not a form it's known to have: judged as any is
    out.any = false;
    out.with = &fm->second.met;
    for (uint32_t k : x->second) { const Forms::Cell& cell = fm->second.spread[k]; if (inner || cell[7] == Choice::Of(f, "inside")) { out.of.push_back(&cell); } }
    return out;
  }
  static uint32_t First2(const Heard2& c, uint32_t x) { return c.at[PlaceOf(x)]; }
  std::string WhoKey(uint32_t s) const {  //as Forms::Whole1 has it
    if (s == ABOUT || s == WHO || IsGap(s) || KindOf(s) == "clause" || Asks(s)) { return "?"; }
    const std::string p = Leaf(s) ? Person(s).first : "", n = HeadNoun(s).num;
    if (n == "?") { return n; }
    if (!p.empty()) { return p + Sep(n, "+"); }
    if (const Term& y = terms.Get(s); y.k == TK::App && Leaf(y.args[0]) && ClassOf(y.args[0]) == "conjunction") { return "pair"; }
    const uint32_t w = HeadNoun(s).word;
    if (!w) { return "?"; }
    const std::string g = GenderOf(std::to_string(w));
    return g.empty() && n.empty() ? "" : "~" + g + Sep(n, "+");
  }
  std::string WhomKey(uint32_t o) const {
    if (o == ABOUT || o == WHO || BareAll(o) == ABOUT || IsGap(o)) { return "?"; }
    if (Leaf(o) && Pronoun(o)) { return TermStr(Bare(o)); }
    const std::string k = KindOf(o);
    if (k == "quality" || k == "event" || k == "phrase" || Definite(o) != "def") { return ""; }
    Noun n = HeadNoun(o);
    return n.word ? "~" + GenderOf(std::to_string(n.word)) + (n.num == "PLURAL" ? "+" : "") : "?";
  }
  const Gots& Compound(Heard2& c, const std::string& kind, const std::string& role, int i, int j) {
    auto key = std::make_tuple(kind, role, i, j);
    if (auto it = c.had.find(key); it != c.had.end()) { return it->second; }
    c.had[key] = {};
    Gots out;
    if (kind == "clause" || kind == "thing" || kind == "phrase") {  //a clause without a verb, a thing without a noun: nothing to try
      bool verb = kind == "clause" && silent.contains("V"), noun = false, prep = role == "rel" || silent.contains("prep");
      for (int k = i; k < j; k++) { for (const Take& x : c.one[k]) { if (x.word.empty()) { verb = verb || x.type == "V"; noun = noun || x.type == "N"; } } }
      for (const Take& x : c.one[i]) { prep = prep || x.type == "prep"; }
      for (const Take& x : c.one[j - 1]) { prep = prep || x.type == "prep"; }
      if (kind == "clause" ? !verb : kind == "thing" ? !noun : !prep || (!noun && role != "rel")) { return c.had[key]; }
    }
    bool open = role != "main";
    bool inRel = role.ends_with("~");  //within a relative clause: what it's about may own something here (dont l'homme)
    std::string role0 = inRel ? role.substr(0, role.size() - 1) : role;
    const bool any = role0 == "any";  //a thing, wherever it may be: what's rare where one place is may be usual in another (kitabu, a book: read, but never reading)
    Outside o{any ? "S" : role0, role == "rel" || inRel ? ABOUT : 0, role == "inner" ? WHO : 0, role0 == "pred" || role0 == "O" ? "?" : ""};
    if (kind == "thing" && (any || role0 == "S" || role0 == "O" || role0 == "T")) { o.beside = o.by = "?"; }
    const bool owns = goesWith.end() != std::ranges::find_if(goesWith, [](const auto& p) { return p.second.contains("own~") || p.second.contains("of"); });
    const bool preds = wraps.contains("thing pred");  //O as what it's said to be: judge takes it only of being
    const bool relFirst = kind == "thing" && least.contains("N|rel>") && least.at("N|rel>") <= TURN;  //nanren mai de pingguo: the clause before what it's of
    std::vector<Take> ts;
    std::set<std::string> have;
    float bound = 0;  //at least what the parts being judged come to, before how they're wrapped
    auto most = [&]() { return std::min(out.size() >= KEEP ? out.back().All() : 1e9f, out.size() ? out[0].All() + MARGIN : 1e9f); };  //what costs more isn't kept, or not worth it
    /* What only the meaning tells, worked out once, however many ways the words come to it: its parts, how likely such
       a wrapping and such parts are together (rest), and its words' forms */
    std::unordered_map<uint32_t, Apart2> met;
    auto meet = [&](uint32_t t) -> Apart2& {
      auto [it, fresh] = met.try_emplace(t);
      Apart2& p = it->second;
      if (!fresh) { return p; }
      p.bad = true;
      Group g = Parted(t, o);
      const bool join = g.kind == "join" && (kind == "thing" || kind == "clause");
      if (!g.ok || (g.kind != kind && !join)) { return p; }
      p = PartsOf2(g, o);
      p.bad = true;
      if (join) { p.rest = JOIN; p.bad = false; return p; }
      const bool wh = p.f.contains("wh");
      if (kind == "clause" && (role == "rel" || role == "inner") && wh) { return p; }  //a question's word is of the question
      float cost = 0;
      std::string tags = Tags(g);
      auto w = wraps.find(kind + " " + role0 + (wh ? " wh" : ""));
      if (w == wraps.end()) { w = wraps.find(kind); }
      if (kind == "clause" && role0 != "main") {  //mai de shu, bought; ai de shu, loves: when, by what sort of verb it is and what's missing
        auto sort = wraps.find(kind + " " + role0 + Kindly(p.f));
        if (sort != wraps.end()) { int all = 0; for (auto& [k, m] : sort->second) { all += m; } if (all > 4) { w = sort; } }
      }
      int n = 0, all = 0;
      if (w != wraps.end()) { for (auto& [k, m] : w->second) { all += m; n += k == tags ? m : 0; } }
      cost -= std::log((n + 0.05f) / (all + 1.0f));
      if (kind == "thing") { ThingRarity(g, cost); }  //milk: never many
      for (const Mem& m : g.ms) { if (m.type[0] == 'P' && m.t && !Leaf(m.t) && !m.arg) { cost += Usually("round", m.t); } }  //and round a verb or a thing, not what it takes, in where to is never so
      if (kind != "clause") {
        for (const Mem& m : g.ms) {  //nor where the white is
          if (!Asking(m)) { continue; }
          auto it = shapes.find("?" + std::to_string(Bare(m.t)));
          if (it != shapes.end() && !it->second.contains("in " + kind)) { cost += UNSEEN_W; }
        }
      }
      if (kind == "clause") { ClauseRarity(g, cost); }
      p.rest = cost;
      p.bad = false;
      return p;
    };
    auto judge = [&](uint32_t t, float cost) {
      if (std::max(bound, cost) > most()) { return; }
      if (role == "rel" && kind == "clause" && !HasAbout(t)) { return; }  //a clause said of a thing has the thing in it
      Apart2& p = meet(t);
      if (p.bad || std::max(bound, cost) + p.rest > most()) { return; }
      const Group& g = p.g;
      cost += p.rest;
      std::vector<Bit> bs;
      std::vector<bool> used(g.ms.size());
      for (const Take& k : ts) {
        int at = -1;
        for (size_t m = 0; m < g.ms.size() && at < 0; m++) {
          std::string y = g.ms[m].type;
          if (k.word.empty() ? !used[m] && (g.ms[m].t == k.t || (y == k.type && (y == "E" || y == "rel"))) : y == k.type) { at = m; }
        }
        if (at < 0) { return; }
        bool own = Leaf(g.ms[at].t) && g.ms[at].t && ClassOf(g.ms[at].t).empty();
        if (k.pred && (k.pred == 1) != Is(g)) { return; }
        if (k.word.empty()) { used[at] = true; }
        else if (k.word == COUNTER) { if (auto n = counter.find(NounIn(g)); n != counter.end() && !n->second.contains(Lower(c.toks[k.at]))) { cost += FORM_W; } }  //yi ben gou
        bs.push_back({at, k.word.empty() ? own ? Lower(c.toks[k.at]) : "" : k.word, (float)k.at});
      }
      if (kind == "clause" && role0 == "main" && t != 0 && !p.f.contains("wh") && std::ranges::none_of(ts, [](const Take& k) { return k.type == "V" && k.word.empty(); }) && std::ranges::any_of(g.ms, [](const Mem& m) { return m.t && IsGap(m.t); })) { cost += VERB_W; }  //my children: that they are, and what, no word says
      if (kind == "clause" && std::ranges::none_of(ts, [](const Take& k) { return k.type == "V" && k.word.empty(); }) && !verbless.contains(role0 + " " + Shape2(g))) { cost += VERB_W; }  //nanren de gou: no dog that is a man
      cost += Costs(p, bs, most() - cost);
      if (cost >= 1e8) { return; }
      if (role == "rel" && kind == "clause") { c.ofIt[t] = Leaning2(g, o, bs); }
      if (kind == "thing" && !o.beside.empty()) { if (auto of = Leaning3(p, bs); of.size()) { auto& at = c.besides[{t, i, j}]; if (at.empty()) { at = of; } } }
      if (kind == "clause" || kind == "phrase") {
        for (const Take& k : ts) {
          if (!k.word.empty() || (k.type != "S" && k.type != "O" && k.type != "T")) { continue; }
          auto it = c.besides.find({k.t, k.at, k.to});
          if (it == c.besides.end()) { continue; }
          for (const Mem& m : g.ms) { if (m.type[0] == k.type[0] && m.t == k.t) { cost += Known3(it->second, Within(t, g, m, o)); break; } }
        }
        if (cost > most()) { return; }
      }
      if (kind == "thing") {
        for (const Take& k : ts) {
          if (k.type != "rel" || !k.word.empty()) { continue; }
          for (const Mem& m : g.ms) { if (m.type == "rel") { if (auto it = c.ofIt.find(k.t); it != c.ofIt.end()) { cost += Known2(it->second, Within(t, g, m, o).about); } } }
        }
      }
      if (p.forms < 0) { p.forms = FORM_W * Misformed(t, c.heard, c.tokAt, open || kind != "clause"); }
      Keep(out, {cost, t, p.forms});
      if (kind == "thing") { if (auto h = c.how[key].insert({t, ts}); !h.second && std::ranges::any_of(out, [&](const Got& g) { return g.term == t && g.cost == cost; })) { h.first->second = ts; } }
    };
    std::set<uint32_t> taken;  //phrases the verb takes
    std::function<void(float)> finish = [&](float cost) {
      if (kind == "clause" && taken.empty()) {
        uint32_t v = 0;
        std::vector<uint32_t> ps;
        for (const Take& k : ts) { if (k.word.empty()) { if (k.type == "V") { v = k.t; } if (k.type[0] == 'P') { ps.push_back(k.t); } } }
        //if (!v && ps.size() && silent.contains("V") && silent["V"].size()) { v = silent["V"][0]; }  //wo zai huayuan li: I (am) in the garden
        auto takes = [&](uint32_t v) { auto it = shapes.find(std::to_string(Bare(v))); return it != shapes.end() && std::ranges::any_of(it->second, [](const auto& p) { return p.first.contains('P'); }); };
        if (ps.size() && (v ? takes(v) : silent.contains("V") && std::ranges::any_of(silent["V"], takes))) {  //wo zai huayuan li: I (am) in the garden
          for (uint32_t p : ps) { taken = {p}; finish(cost); }
          taken.clear();
        }
      }
      if (kind == "clause") {  //to, unsaid for who's given something, isn't unsaid of what's bought
        uint32_t v = 0;
        for (const Take& k : ts) { if (k.word.empty() && k.type == "V") { v = Bare(k.t); } }
        //if (!v && silent["V"].size()) { v = Bare(silent["V"][0]); }
        auto quiet = [&](uint32_t p) {
          if (!taken.contains(p)) { return quietAs.contains({Bare(Head(p)), 0}); }
          return v ? quietAs.contains({Bare(Head(p)), v}) : std::ranges::any_of(silent["V"], [&](uint32_t x) { return quietAs.contains({Bare(Head(p)), Bare(x)}); });
        };
        for (const Take& k : ts) { if (k.word.empty() && k.type == "P" && c.quiet.contains(k.t) && !c.spoken.contains(k.t) && !quiet(k.t)) { return; } }
      }
      std::vector<Mem> ws;
      auto get = [&](const std::string& y) -> uint32_t { for (const Take& k : ts) { if (k.word.empty() && k.type == y) { return k.t; } } return 0; };
      for (const Take& k : ts) {
        if (!k.word.empty()) { continue; }
        if (kind == "thing" && k.type != "N") { if (k.type != "of") { ws.push_back({k.type, k.t}); } }
        if (kind == "clause" && k.type[0] == 'P' && taken.contains(k.t)) { continue; }
        if (kind == "clause" && (k.type == "not" || k.type == "modal" || k.type == "adv" || k.type[0] == 'P' || k.type[0] == '@')) { ws.push_back({k.type, k.t}); }
      }
      if (kind == "clause" && !have.contains("not")) {  //mei: did not, in a word
        if (std::ranges::any_of(ts, [](const Take& k) { return k.type == "not" && !k.word.empty(); })) { ws.push_back({"not", Parser::WordOfNode(CORE(not_))}); }  //la, laysat: words that go with a not, none of them its own
        else for (const Take& k : ts) { if (k.type[0] == '@' && (k.word.empty() || k.word == Lower(c.toks[k.at])) && fused.contains(Lower(c.toks[k.at]))) { ws.push_back({"not", Parser::WordOfNode(CORE(not_))}); break; } }
        if (!std::ranges::contains(ws, "not", &Mem::type)) { for (const Take& k : ts) { if (k.word.empty() && k.type == "V" && Denies(k.t, Lower(c.toks[k.at]))) { ws.push_back({"not", Parser::WordOfNode(CORE(not_))}); break; } } }
      }
      if (kind == "phrase") {
        uint32_t t = get("T"), p = get("prep");
        if (role == "rel" && !t) { t = ABOUT; }
        if (!t) { return; }
        if (p) { c.spoken.insert(MkApp(p, {t})); judge(MkApp(p, {t}), cost); return; }
        for (uint32_t q : silent["prep"]) { c.quiet.insert(MkApp(q, {t})); judge(MkApp(q, {t}), cost); }
        return;
      }
      if (kind == "quality") { uint32_t a = get("A"), v = get("adv"); if (a && v) { judge(MkApp(v, {a}), cost); } return; }
      if (kind == "thing") {
        uint32_t n = get("N");
        if (!n) { return; }
        if (inRel) {
          bool of = false;
          for (const std::string& y : have) { of = of || y.starts_with("own~") || y.starts_with("of"); }
          if (!of || have.contains("own")) { return; }
          ws.push_back({"own~", ABOUT});
        }
        const bool kindly = ClassOf(n) == "kind" || (Name(n) && !Whole(Bare(n)) && std::islower((unsigned char)Plain(n)[0]));  //a zog, whatever that is
        if (!kindly && ws.size()) { for (const Mem& w : ws) { if (w.type != "rel" && w.type != "P") { return; } } }
        for (const Mem& w : ws) { if (w.type == "own" && Leaf(w.t) && Pronoun(w.t) && std::ranges::any_of(saidAs, [&](const auto& p) { return OwnerOf(p.first) == Bare(w.t); })) { return; } }  //me's dog: my says so
        bool det = have.contains("det") || have.contains("num");
        std::vector<uint32_t> ds = {0};
        if (!det && kindly) { for (uint32_t d : silent["det"]) { ds.push_back(d); } }
        std::vector<std::pair<std::string, uint32_t>> also;  //the or a, or two, in the word itself
        for (uint32_t d : ds) { also.push_back({"det", d}); }
        if (!have.contains("num") && ClassOf(n) == "kind") { for (uint32_t d : silent["num"]) { also.push_back({"num", d}); } }
        const bool mass = Massy(n);
        for (auto& [y, d] : also) {
          if (d && mass && Speaker::NodeOf(Bare(d)) == CORE(a)) { continue; }  //milk, never a milk
          for (int many = 0; many < (ClassOf(n) == "kind" && !have.contains("@PLURAL") ? 2 : 1); many++) {
            std::vector<Mem> all = ws;
            if (!d && !many && !have.contains("@PLURAL") && !det && kindly && !mass && kind == "thing" && ClassOf(n) == "kind" && !BaredEver(n) && std::ranges::none_of(ws, [](const Mem& w) { return w.type.starts_with("own") || w.type == "of"; })) { continue; }  //a book, never book
            if (y == "num" && (mass || !(many || have.contains("@PLURAL")))) { continue; }
            if (d) { all.push_back({y, d}); }
            if (many) { all.push_back({"@PLURAL", MkTag("PLURAL")}); }
            judge(Built(kind, all, n, get("of")), cost);
          }
        }
        return;
      }
      std::vector<uint32_t> vs = {get("V")};
      if (!vs[0]) { vs = silent["V"]; }
      std::vector<uint32_t> ss = {get("S")};
      const Help help = HelpIn(c.toks, i, j);
      const uint32_t s0 = ss[0];
      if (s0 && !help.any && !Asks(s0) && KindOf(s0) != "clause") {  //mutilak ... duen: the boy, not the boys (mutilak too), who'd have duten
        const std::string p = Leaf(s0) ? Person(s0).first : "", n = HeadNoun(s0).num;
        if (n != "?" && std::ranges::none_of(help.who, [&](const std::string& w) { return w == p + Sep(n, "+") || w.contains('?'); })) { return; }
      }
      if (!ss[0]) {
        ss.clear();
        if (role == "inner") { ss.push_back(WHO); }
        if (role == "rel" && !have.contains("P~")) { ss.push_back(ABOUT); }
        if (role != "inner") {
          for (uint32_t s : silent["S"]) {
            if (!help.any && Leaf(s) && Pronoun(s) && !Asks(s)) { auto [p, n] = Person(s); if (!help.who.contains(p + Sep(n, "+"))) { continue; } }  //nuen: I, no one else
            ss.push_back(s);
          }
        }
        ss.push_back(Gap());
      }
      auto allOf = [](const auto& w) { int all = 0; for (auto& [k, m] : w->second) { all += m; } return all; };
      const auto vf = forms.find("verb");  //do its verbs' forms tell who it's done to?
      const bool objForms = vf != forms.end() && (std::ranges::contains(vf->second.feats, "obj") || std::ranges::contains(vf->second.feats, "@O") || !helps.empty()) && std::ranges::any_of(silent["O"], [](uint32_t x) { return Pronoun(x) && !Asks(x); });
      for (uint32_t v : vs) {
        for (uint32_t s : ss) {
          std::vector<std::vector<uint32_t>> rest = {{}};
          for (const char* y : {"O", "O2", "A", "E"}) { if (uint32_t x = get(y)) { rest[0].push_back(x); } }
          rest[0].insert(rest[0].end(), taken.begin(), taken.end());
          if (role == "rel" && s != ABOUT && !have.contains("P~") && !HasAbout(s) && rest[0].empty()) { rest = {{ABOUT}}; }
          else if (rest[0].empty()) {
            rest.push_back({Gap()});
            if (objForms && s != ABOUT) { for (uint32_t x : silent["O"]) { if (Pronoun(x) && !Asks(x) && (help.any ? helps.empty() : help.whom.contains(WhomOf(x)))) { rest.push_back({x}); } } }  //yarāhā, he sees her: said in the verb
            if (role == "asked") { for (uint32_t x : silent["O"]) { if (Asks(x)) { rest.push_back({x}); } } }  //what he wants, where no word says what
          }
          if (!help.any && get("O") && taken.empty() && !have.contains("P") && std::ranges::any_of(help.tow, [](const std::string& x) { return !x.empty(); })) {  //gutuna ematen dizut: to you, said in the helper
            const std::vector<uint32_t> r0 = rest[0];
            for (uint32_t q : silent["prep"]) {
              if (!quietAs.contains({Bare(q), Bare(v)})) { continue; }
              for (uint32_t x : silent["S"]) { if (Leaf(x) && Pronoun(x) && !Asks(x) && x != s && help.tow.contains(WhomOf(x))) { std::vector<uint32_t> r = r0; r.push_back(MkApp(q, {x})); rest.push_back(r); } }
            }
          }
          for (auto& r : rest) {
            std::vector<uint32_t> as = {s};
            as.insert(as.end(), r.begin(), r.end());
            for (size_t k = 1; k < as.size(); k++) { as[k] = Constructions::Map(as[k], [&](uint32_t x) -> uint32_t { return x == WHO && s != WHO ? BareAll(s) : 0; }); }  //I want _ to see: I see
            const VerbSays says = SaysOf(c, v, r, role0 == "inner" || role0 == "asked");  //within another's clause: who and when are the other's to say
            const bool ofThem = PlaceOf(v) >= 0;  //whom it says it's done to: only a verb said does
            const std::string who = says.inner ? "?" : WhoKey(s), whom = says.inner ? "?" : ofThem && r.size() ? WhomKey(r[0]) : "", inrel = role0 != "rel" ? "?" : s == ABOUT ? "S" : "O";
            if (!says.Fit(who, whom, "?", "?", inrel, "?")) { continue; }
            uint32_t core = MkApp(v, as);
            auto w = wraps.find(kind + " " + role0);
            if (w == wraps.end()) { continue; }
            auto wh = wraps.find(kind + " " + role0 + " wh");
            const bool asks = role == "main" && std::ranges::any_of(ts, [](const Take& k) { return k.word.empty() && Asks(k.t); });
            for (auto& [tags, n] : w->second) {  //tenses and moods it may be in, those said among them
              float odds = (n + 0.05f) / (allOf(w) + 1.0f);  //the likelier it may turn out, a question or not
              if (wh != wraps.end()) { auto q = wh->second.find(tags); odds = std::max(odds, ((q == wh->second.end() ? 0 : q->second) + 0.05f) / (allOf(wh) + 1.0f)); }
              if (bound - std::log(odds) > most()) { continue; }
              std::vector<Mem> all = ws;
              std::vector<std::string> want = SplitTrim(tags, ' ');
              if (s0 && selfless && std::ranges::contains(want, "@COMMAND")) { continue; }
              if (asks && !std::ranges::contains(want, "@QUESTION")) { continue; }  //where is it: asked, though no word but where says so
              bool ok = true;
              for (const Mem& m : ws) { if (m.type[0] == '@' || m.type == "modal") { auto it = std::ranges::find(want, m.type); if (it == want.end()) { ok = false; break; } want.erase(it); } }
              if (!ok) { continue; }
              if (!std::ranges::all_of(want, [&](const std::string& y) { return silent.contains(y); })) { continue; }
              if (!s0 && s != ABOUT && s != WHO && !IsGap(s) && !unsaidIn.contains({Bare(s), IsIn("@COMMAND", want)})) { continue; }  //who's unsaid in a command is no one elsewhere
              bool modal = false;
              for (const std::string& y : want) { if (y == "modal") { modal = true; } else { all.push_back({y, MkTag(y.substr(1))}); } }
              auto each = [&](const std::vector<Mem>& ms) {  //need not and must not: both ways, where both are heard
                if (!says.any && !says.inner) {
                  std::string t, asp, no, mood;
                  for (const Mem& m : ms) {
                    if (m.type == "not") { no = "not"; }
                    else if (m.type == "@QUESTION") { mood = "QUESTION"; }
                    else if (m.type == "@PROGRESSIVE") { asp = " PROGRESSIVE"; }
                    else if (m.type == "modal" || m.type == "@PERFECT" || (m.type[0] == '@' && !t.empty())) { t = "?"; }
                    else if (m.type[0] == '@') { t = m.type.substr(1); }
                  }
                  if (!says.Fit(who, whom, t == "?" ? t : t + asp, no, inrel, mood)) { return; }
                }
                bool n = std::ranges::contains(ms, "not", &Mem::type), md = std::ranges::contains(ms, "modal", &Mem::type);
                if (n && md && nests.contains("not>modal") && nests.contains("modal>not")) { for (const char* y : {"not", "modal"}) { judge(Built(kind, ms, core, 0, y), cost); } }
                else { judge(Built(kind, ms, core), cost); }
              };
              if (const auto no = silent.find("not"); no != silent.end() && no->second.size() && !have.contains("not") && unsaidNot > 0) {  //görmedi, did not see: in the verb itself
                std::vector<Mem> more = all;
                more.push_back({"not", no->second[0]});
                if (!modal) { const float had1 = cost; cost -= std::log(unsaidNot); each(more); cost = had1; }
              }
              if (!modal) { each(all); }
              else { for (uint32_t md : silent["modal"]) { std::vector<Mem> more = all; more.push_back({"modal", md}); each(more); } }
            }
          }
        }
      }
    };
    if (kind == "thing" && !any && role0 != "pred") {  //a thing's parts are the same wherever it is: only what that costs isn't
      auto first = std::make_tuple(kind, std::string(inRel ? "any~" : "any"), i, j);
      Gots gs = Compound(c, kind, std::get<1>(first), i, j);
      for (const Got& g : gs) {
        ts = c.how[first][g.term];
        float own = 0;
        for (const Take& k : ts) { own += k.cost; }
        if (ts.empty()) { Keep(out, g); } else { judge(g.term, own); }
      }
      if (j == i + 1) { for (const Take& k : c.one[i]) { if (k.word.empty() && k.type == "N" && (Pronoun(k.t) || Asks(k.t))) { Keep(out, {k.cost, k.t}); } } }  //one word: as below, whatever it is there (ce que le chien veut)
      return c.had[key] = out;
    }
    auto after = [&](int y) {  //the least a part's order with those before can cost; y: its Number
      float turn = 0;
      for (const Take& p : ts) { if (p.no != y) { turn += Turn(p.no, y); } }
      return turn;
    };
    auto over = [&](float cost) { return cost > (out.size() >= KEEP ? out.back().All() : 1e9) || (out.size() && cost > out[0].All() + MARGIN); };
    /* Ways that come to the same place with the same parts said go on alike: the few cheapest do */
    std::unordered_map<size_t, std::vector<float>> came;
    size_t with = 0;  //which parts are there
    const char* main = kind == "clause" ? "V" : kind == "thing" ? "N" : nullptr;
    auto alike = [&](int at, float cost) {
      std::vector<float>& v = came[with * 31 + at];
      if (v.size() >= SAME && cost >= v.back()) { return false; }
      v.insert(std::ranges::upper_bound(v, cost), cost);
      if (v.size() > SAME) { v.pop_back(); }
      return true;
    };
    /* The likeliest ways first, by rounds: those that come to no more than upto, then dearer ones, till they come to
       more than what's found is worth. What's found early rules out most of the rest without its being worked out */
    float done = -1e9, upto = 0;
    std::unordered_map<int, const Gots*> within;  //stretches as parts, by Try's no and where
    std::string names[16];
    std::function<void(int, float)> go = [&](int at, float cost) {  //cost: at least what it will come to
      if (cost > upto) { return; }
      if (c.left <= 0 || cost > (out.size() >= KEEP ? out.back().All() : 1e9) || (out.size() && cost > out[0].All() + MARGIN)) { return; }
      if (at == j && cost <= done) { return; }  //in a round before
      if (at == j) { float own = 0; for (const Take& k : ts) { own += k.cost; } bound = cost; finish(own); bound = 0; return; }
      if (!alike(at, cost)) { return; }
      if (main && !have.contains(main) && !(kind == "clause" && silent.contains("V"))) {  //none left to come
        bool any = false;
        for (int k = at; k < j && !any; k++) { for (const Take& x : c.one[k]) { any = any || (x.word.empty() && x.type == main); } }
        if (!any) { return; }
      }
      c.left--;
      auto put = [&](Take k, int end) {
        bool many = k.type == "adj" || k.type == "adv" || k.type == "P";
        std::string mark = k.word.empty() ? k.type : k.type + ":" + k.word;
        bool again = (k.type == "not" || k.type[0] == '@') && k.word.empty() && have.contains(mark);  //ne ... pas: one not in two words
        if (again) { k.word = Lower(c.toks[k.at]); mark = k.type + ":" + k.word; }
        if (have.contains(mark) && !many) { return; }
        if (again || k.no < 0) { k.no = Number(mark); }
        float turn = after(k.no);
        if (turn > TURN) { return; }
        bool fresh = have.insert(mark).second;
        size_t was = std::exchange(with, with + std::hash<std::string>()(mark));
        ts.push_back(k);
        go(end, cost + k.cost + k.low + turn);
        ts.pop_back();
        with = was;
        if (fresh) { have.erase(mark); }
      };
      for (const Take& k : c.one[at]) {
        std::string y = k.type;
        if (kind == "quality" && y == "adj") { y = "A"; }
        if (!Fits2(kind, y)) { continue; }
        Take x = k;
        if (y != k.type) { x.type = y; x.no = -1; }
        put(x, at + 1);
      }
      struct Try { const char* kind; std::string role; int no; float turn; bool whole = true; };  //a part of several words that may come next; whole: even if it's all there is
      std::vector<Try> tries;
      auto part = [&](const std::string& type, const char* k2, const std::string& r2, int no, bool whole = true) {
        if (have.contains(type) && type != "P") { return; }
        if (float turn = after(Number(type)); turn <= TURN && !over(cost + turn)) { tries.push_back({k2, r2, no, turn, whole}); names[no] = type; }
      };
      if (kind == "phrase" && role != "rel") { part("T", "thing", "T", 0); }
      if (kind == "clause") {
        int no = 1;
        for (const char* y : {"S", "O", "O2"}) {
          if (y[1] != '2' || have.contains("O")) { part(y, "thing", y, no); if (role == "rel" && owns) { part(y, "thing", std::string(y) + "~", no + 1); } }
          no += 2;
        }
        if (preds) { part("O", "thing", "pred", 14); }
        part("P", "phrase", "main", 7);
        if (role == "rel") { part("P~", "phrase", "rel", 8); }
        part("A", "quality", "main", 9);
        bool takes = false;  //does its verb take a clause (wanting to see)?
        for (const Take& k : ts) { if (k.type == "V" && k.word.empty()) { auto it = shapes.find(std::to_string(Bare(k.t))); takes = it == shapes.end() || std::ranges::any_of(it->second, [](const auto& p) { return p.first.contains('E'); }); } }
        if (!have.contains("V") && built && silent.contains("V")) { for (uint32_t v : silent["V"]) { if (auto it = shapes.find(std::to_string(Bare(v))); it != shapes.end()) { takes = takes || std::ranges::any_of(it->second, [](const auto& p) { return p.first.contains('E'); }); } } }  //nirijumavuq: wants to eat, the wanting in the eating
        if (takes) { part("E", "clause", "inner", 10); part("E", "clause", "asked", 11); }
      }
      if (kind == "thing") {
        part("own", "thing", "own", 12, at > i);
        part("P", "phrase", "main", 7, at > i);
        if (at > i || relFirst) { part("rel", "clause", "rel", 13, at > i); }
      }
      for (int e = at + 1; e <= j; e++) {
        if (at == i && e == j && kind == "thing") { continue; }
        for (const Try& y : tries) {
          if ((e == j && !y.whole) || over(cost + y.turn)) { continue; }
          const Gots*& gs = within[(y.no * 64 + at) * 64 + e];
          if (!gs) { gs = &Compound(c, y.kind, y.role, at, e); }
          //With what its words' forms cost (low), or the ways kept would be those with a word in a form it doesn't take (oğlanlar mektupları yazdı: the letters, not the letter)
          for (size_t q = 0; q < gs->size() && q < PARTS; q++) { put({names[y.no], (*gs)[q].term, "", (*gs)[q].cost, at, (*gs)[q].forms, -1, !preds || names[y.no] != "O" ? 0 : y.role == "pred" ? 1 : 2, e}, e); }
        }
      }
    };
    if (kind == "thing" || (kind == "clause" && role == "main")) {  //two, and a word that joins them
      for (int k = i + 1; k + 1 < j; k++) {
        for (const Take& y : c.one[k]) {
          if (y.type != "J" || !y.word.empty() || (kind == "clause" && j - i < 5)) { continue; }
          const Gots &ls = Compound(c, kind, role, i, k), &rs = Compound(c, kind, role, k + 1, j);
          for (size_t a = 0; a < ls.size() && a < PARTS; a++) {
            for (size_t b = 0; b < rs.size() && b < PARTS; b++) {
              ts = {{"L", ls[a].term, "", ls[a].cost, i}, y, {"R", rs[b].term, "", rs[b].cost, k + 1}};
              judge(MkApp(y.t, {ls[a].term, rs[b].term}), ls[a].cost + y.cost + rs[b].cost);
            }
          }
        }
      }
      ts.clear();
    }
    if (kind == "thing" || kind == "quality") {  //one word
      if (j == i + 1) { for (const Take& k : c.one[i]) { if (k.word.empty() && (kind == "thing" ? k.type == "N" && ClassOf(k.t) == "thing" : k.type == "adj")) { Keep(out, {k.cost, k.t}); } } }
    }
    for (float step = ROUND; done <= most() && done < 1e9f; step *= GROW) {
      upto = step > 60 ? 1e9f : step;
      came.clear();
      go(i, 0);
      done = upto;
    }
    return c.had[key] = out;
  }
  //...and a thing: how many, with the or a
  void ThingRarity(const Group& g, float& cost) {
    if (auto it = shapes.find("thing"); it != shapes.end()) {
      std::string s = Round(g);
      float a = 0, b = 0;
      for (auto& [x, m] : it->second) { a += m; b += x == s ? m : 0; }
      cost -= std::log((b + 0.05f) / (a + 1));
    }
    for (const Mem& m : g.ms) {
      if (m.type != "N") { continue; }
      auto it = shapes.find("N" + std::to_string(Bare(m.t)));
      if (it == shapes.end()) { continue; }
      float a = 0, b = 0;
      for (auto& [x, c2] : it->second) { a += c2; b += (x == "many") == std::ranges::any_of(g.ms, [](const Mem& k) { return k.type == "@PLURAL"; }) ? c2 : 0; }
      cost -= std::log((b + 0.5f) / (a + 1));
      if (auto d = shapes.find("D" + std::to_string(Bare(m.t))); d != shapes.end()) {  //milk, never with a the
        const std::string is = Bared(g);
        float all = 0, so = 0;
        for (auto& [x, c2] : d->second) { all += c2; so += x == is ? c2 : 0; }
        cost -= std::log((so + 0.5f) / (all + 1)) * (!so && all >= OWN_WAY && is != "none, many" ? 2 : 1);  //heard often and never so: its own way, whatever most things do (meat, never a meat). Of many it tells nothing: most are heard of one
      }
    }
  }
  //How seldom a clause is like this one in the lessons: its verb with such parts, going on or not, asked so
  void ClauseRarity(const Group& g, float& cost) {
    std::string v;
    for (const Mem& m : g.ms) { if (m.type == "V") { v = std::to_string(Bare(m.t)); } }
    if (auto on = shapes.find("G" + v); on != shapes.end() && std::ranges::contains(g.ms, "@PRESENT", &Mem::type)) {  //is eating, but loves: as that verb goes, where its form doesn't say
      const std::string is = std::ranges::contains(g.ms, "@PROGRESSIVE", &Mem::type) ? "on" : "";
      float a = 0, b = 0;
      for (auto& [x, m] : on->second) { a += m; b += x == is ? m : 0; }
      cost -= std::log((b + 0.2f) / (a + 0.4f));
    }
    for (const Mem& m : g.ms) { if (m.type[0] == 'P' && m.t && !Leaf(m.t) && m.arg) { cost += Usually("P" + v, m.t); } }  //sa, to or in: given to, as that verb goes
    if (auto on = shapes.find("T" + v); on != shapes.end() && on->second.size() == 1 && !on->second.contains(Tensed(g))) {  //gusto: wants, a verb only ever heard of the present
      float a = 0;
      for (auto& [x, n1] : on->second) { a += n1; }
      if (a >= OWN_WAY) { cost -= std::log(0.2f / (a + 0.4f)); }
    }
    std::string s = Shape2(g);
    auto share = [&](const std::string& k) { auto it = shapes.find(k); if (it == shapes.end()) { return 0.0f; } float a = 0, b = 0; for (auto& [x, m] : it->second) { a += m; b += x == s ? m : 0; } return b / (a + 1); };
    auto own = shapes.find(v);
    float n = 0;  //how much is known of this verb: the more, the less others say of it
    if (own != shapes.end()) { for (auto& [x, m] : own->second) { n += m; } }
    n /= n + 2;
    cost -= std::log(std::max(n * share(v) + (1 - n) * share(""), 0.001f));
    for (const Mem& m : g.ms) {  //where is the white book?: not whether it's white
      if (!Asking(m)) { continue; }
      const std::string k = "?" + std::to_string(Bare(m.t));
      auto it = shapes.find(k);
      if (it == shapes.end()) { continue; }
      float a = 0, b = 0;
      for (auto& [x, n1] : it->second) { a += n1; b += x == s ? n1 : 0; }
      cost -= std::log((b + 0.05f) / (a + 1));
    }
    for (const Mem& m : g.ms) {  //who does it, or is it done to? as that word mostly is
      if ((m.type != "S" && m.type != "O") || !Leaf(m.t) || !Asks(m.t)) { continue; }
      auto it = shapes.find("?" + std::to_string(Bare(m.t)));
      if (it == shapes.end()) { continue; }
      float a = 0, b = 0;
      for (auto& [x, k] : it->second) { a += k; b += x == m.type ? k : 0; }
      cost -= std::log((b + 0.2f) / (a + 0.4f));
    }
  }
  std::set<std::string> verbless;  //where a clause was heard with no word for its verb: main S A
  static constexpr float VERB_W = 6;  //one with none somewhere else
  static uint32_t Gap() { return MkSym(SYM_GAP); }
  std::set<std::pair<uint32_t, bool>> unsaidIn;  //who it's about, not said: in a command?
  std::map<std::string, std::vector<uint32_t>> silent;  //a part: the words it is when it isn't said
  //A clause about c, with others in it called the same: the girl that the girl loves (Parser.h Relate)
  static uint32_t Others(uint32_t t, uint32_t c) {
    std::function<bool(uint32_t)> in = [&](uint32_t k) { const Term& x = terms.Get(k); return x.k == TK::App && (BareAll(k) == c || std::ranges::any_of(x.args, in)); };
    const uint32_t noun = IsApp(c) ? Parser::NounOf(c) : 0;
    if (!noun || Pronoun(noun) || !in(t)) { return t; }
    return EachLeaf(t, [&](uint32_t s) { return Bare(s) == First(noun) ? Another(s) : s; });
  }
  static bool HasAbout(uint32_t t) { const Term& x = terms.Get(t); return t == ABOUT || std::ranges::any_of(x.args, HasAbout); }
  uint32_t Understand(const std::string& text, float* cost = nullptr) {
    Fit();
    Keeping words_;
    uint32_t t = Literal(text, cost);
    return t ? Usual(t) : 0;
  }
  uint32_t Literal(const std::string& text, float* cost = nullptr) {  //by its words
    Fit();
    Keeping words_;
    for (const Lesson& l : lessons) { if (Leaf(l.term) && Lower(l.form) == Lower(text)) { if (cost) { *cost = 0; } return BareAll(l.term); } }  //a word alone: as told
    Forming with(formedTags);
    //Heard2 c;
    //c.heard = Apart(Glue(Tokens(text)));
    Got best2;
    for (auto& [w, ws] : Cut(text, unspaced ? CUTS : 1)) {  //cut each way it may be, where nothing shows its words
      Got g = Literal(ws);
      if (g.term && g.cost + w < best2.cost) { best2 = {g.cost + w, g.term}; }
    }
    if (cost) { *cost = best2.cost; }
    return best2.term;
  }
  Got Literal(const std::vector<std::string>& ws) {
    Heard2 c;
    c.heard = Apart(Glue(ws));
    c.toks = Plainly(c.heard);
    for (size_t i = 0; i < c.heard.size(); i++) { if (c.heard[i].starts_with("-")) { c.heard[i] = c.toks[i]; } }
    c.left = STEPS;
    c.at.reserve(4096);
    Placing here(c.at);
    turns.clear();  //lessons may have been added
    Words2(c);
    for (auto& ks : c.one) { for (Take& k : ks) { k.no = Number(k.word.empty() ? k.type : k.type + ":" + k.word); } }
    Got top;
    int n = c.toks.size();
    for (const char* k : {"clause", "thing"}) {
      for (const Got& g : Gots(Compound(c, k, "main", 0, n))) {
        float w = g.cost + FORM_W * Misformed(g.term, c.heard, c.tokAt, false) + (k[0] == 't' ? 3 : 0);
        if (w < top.cost) { top = {w, g.term}; }
      }
    }
    //if (cost) { *cost = top.cost; }
    //return top.term ? BareAll(top.term) : 0;
    return {top.cost, top.term ? BareAll(top.term) : 0};
  }

  /******************** SET PHRASES ***********************/
  /* Some of what's said means more, or other, than its words put together: il y a un chien is, word by word, it has a
     dog there, and there is a dog is what's meant. It's still made of its words: such a lesson is read by the rules
     like any other, and what it comes to literally goes with what it usually means, what both have in common (a dog)
     free to be anything (_1). So a phrase is known as well as its parts are, takes its tense and its not from the
     same rules (il n'y a pas de chien, il y avait), and one whose words do mean what's said (how are you) needs
     nothing kept. A lesson is such a one if it has a word taught by itself whose meaning isn't in it (y: there) */
  struct Phrase { std::vector<Mem> literal; uint32_t usual = 0; int n = 1; std::string from; int with = -1; };  //literal: the parts of the clause that make it it; both with slots
  //with: the slot a phrase round it goes with, if it isn't the clause: there is (a wolf in the garden)
  std::vector<Phrase> set;
  std::map<const Lesson*, uint32_t> literals;  //what they say by their words
  std::set<const Lesson*> aside;  //lessons that are set phrases by a word taught
  static uint32_t SlotSym(int i) { return MkTag("\x05" + std::to_string(i)); }
  static int SlotNo(uint32_t t) { const Term& x = terms.Get(t); if (x.k != TK::Sym || x.s) { return -1; } const std::string& n = syms.Name(x.v); return n.starts_with("\x05") ? std::stoi(n.substr(1)) : -1; }
  static bool Fits(uint32_t p, uint32_t t, std::map<int, uint32_t>& got) {  //is t like p, its slots being got?
    if (int i = SlotNo(p); i >= 0) { auto [it, fresh] = got.insert({i, t}); return fresh || it->second == t; }
    if (p == t) { return true; }
    const Term &x = terms.Get(p), &y = terms.Get(t);
    if (x.k != TK::App || y.k != TK::App || x.args.size() != y.args.size()) { return false; }
    for (size_t i = 0; i < x.args.size(); i++) { if (!Fits(x.args[i], y.args[i], got)) { return false; } }
    return true;
  }
  static uint32_t Filled(uint32_t p, const std::map<int, uint32_t>& got) { return Constructions::Map(p, [&](uint32_t s) -> uint32_t { auto it = got.find(SlotNo(s)); return it == got.end() ? 0 : it->second; }); }
  static uint32_t Put2(uint32_t t, uint32_t from, uint32_t to) {  //t with to for each from
    if (t == from) { return to; }
    const Term& x = terms.Get(t);
    if (x.k != TK::App) { return t; }
    std::vector<uint32_t> a;
    for (uint32_t k : x.args) { a.push_back(Put2(k, from, to)); }
    return MkApp(a[0], std::vector<uint32_t>(a.begin() + 1, a.end()));
  }
  static bool Wraps(const Mem& m) { return m.type[0] == '@' || m.type == "not" || m.type == "adv" || m.type == "modal" || (m.type[0] == 'P' && !m.arg); }  //round the clause
  static uint32_t Wrap(const std::vector<Mem>& ws, uint32_t t) {  //outermost first
    for (size_t i = ws.size(); i-- > 0;) { if (ws[i].type[0] == 'P') { const Term& p = terms.Get(ws[i].t); t = MkApp(p.args[0], {t, p.args[1]}); } else { t = MkApp(ws[i].t, {t}); } }
    return t;
  }
  static size_t Size(uint32_t t) { size_t n = 1; for (uint32_t a : terms.Get(t).args) { n += Size(a); } return n; }
  Links said_;  //each meaning's words, as the lessons were last read
  static bool Whole(uint32_t t) { const Term& x = terms.Get(t); return x.k == TK::Sym ? x.s || !syms.Name(x.v).ends_with("*") : std::ranges::all_of(x.args, Whole); }  //no word in it not known
  //Does lit, what the words say, have something of its own (il y a: having) that t, what's meant, hasn't?
  static bool Says(uint32_t lit, uint32_t t) {
    if (!lit) { return false; }
    Bag a, b;
    Atoms(lit, a);
    Atoms(t, b);
    return std::ranges::any_of(a, [&](const auto& x) { std::string c = ClassOf(x.first); return (c == "verb" || c == "kind" || c == "quality" || c == "adverb") && !b.contains(x.first); });
  }
  //Is form w of verb v said only with a not (laysa: is not)?
  bool Denies(uint32_t v, const std::string& w) const {
    auto fm = forms.find(FormsAs(v));
    if (fm == forms.end()) { return false; }
    int n = 0;
    for (const Forms::Seen& s : fm->second.seen) {
      if (s.word != Bare(v) || s.form != w) { continue; }
      auto neg = s.at.find("neg");
      if (neg == s.at.end() || neg->second.empty()) { return false; }
      n++;
    }
    return n >= OWN;  //fewer may be chance: I do not open, and I open not heard yet
  }
  static bool Massy(uint32_t n) { const Term& x = terms.Get(Bare(n)); return x.s && tree.PropOf(tree.senses[x.s].node, "mass"); }
  //Is what it means only its own words put together another way (X saw Y: Y saw X)? A sentence misread, not a phrase
  static bool Shuffled(const auto& p) {
    Bag a, b;
    for (const Mem& m : p.literal) { if (m.t) { Atoms(m.t, a); } }
    Atoms(p.usual, b);
    return a == b;
  }
  void Phrases() {
    set.clear();
    std::vector<const Lesson*> ls(aside.begin(), aside.end());
    ls.insert(ls.end(), phrases.begin(), phrases.end());
    for (const Lesson* l : ls) {
      uint32_t lit = Literal(l->form), t = BareAll(l->term);
      if (!aside.contains(l) && !Says(lit, t)) { continue; }  //its words mean what's said: misread, or read by rules not learned yet, and no phrase
      if (!lit || lit == t || !Clausal(lit) || !Clausal(t) || !Whole(lit)) { continue; }  //PROBLEM: phrases that aren't clauses (tout à fait: all at made) aren't learned
      Group g = Parted(lit, {});
      if (!g.ok || g.kind != "clause") { continue; }
      Phrase p{{}, t, 1, l->form};
      for (const Mem& m : g.ms) {  //the time is as said, whichever it is
        if (m.type[0] != '@') { p.literal.push_back(m); continue; }
        std::vector<Mem> ws;
        uint32_t k = p.usual;
        bool same = false;
        while (!same) {
          Group u = Parted(k, {});
          if (u.ms.empty() || !Wraps(u.ms[0]) || u.ms[0].type[0] == 'P') { break; }
          k = terms.Get(k).args[1];
          if (u.ms[0].t == m.t) { same = true; } else { ws.push_back(u.ms[0]); }
        }
        if (same) { p.usual = Wrap(ws, k); } else { p.literal.push_back(m); }
      }
      std::vector<Mem*> by;
      uint32_t into = 0;
      for (Mem& m : p.literal) { if (!Wraps(m) && m.type != "V" && !IsGap(m.t)) { by.push_back(&m); } }
      int n = 0;
      for (size_t i = p.literal.size(); i-- > 0;) {  //in the garden, which its words put with having, is with the wolf in what's meant
        if (p.literal[i].type != "P" || p.literal[i].arg) { continue; }
        const Term& q = terms.Get(p.literal[i].t);
        Mem* m = nullptr;
        for (Mem* k : by) { if (Put2(p.usual, MkApp(q.args[0], {k->t, q.args[1]}), k->t) != p.usual) { m = k; } }
        if (!m) { continue; }
        p.usual = Put2(p.usual, MkApp(q.args[0], {m->t, q.args[1]}), m->t);
        into = m->t;
        p.literal[i].type = "";
      }
      std::ranges::stable_sort(by, {}, [](const Mem* m) { return -(int)Size(m->t); });
      for (Mem* m : by) { uint32_t u = Put2(p.usual, m->t, SlotSym(n)); if (u != p.usual) { if (m->t == into) { p.with = n; } p.usual = u; m->t = SlotSym(n++); } }
      std::erase_if(p.literal, [](const Mem& m) { return m.type.empty(); });
      if (Shuffled(p)) { continue; }
      if (!n) { continue; }  //nothing in common: PROBLEM: said whole, always the same (s'il vous plaît), it isn't learned
      auto same = [&](const Phrase& q) { return q.usual == p.usual && q.literal.size() == p.literal.size() && std::ranges::equal(q.literal, p.literal, [](const Mem& a, const Mem& b) { return a.type == b.type && a.t == b.t; }); };
      if (auto it = std::ranges::find_if(set, same); it != set.end()) { it->n++; it->with = std::max(it->with, p.with); } else { set.push_back(p); }
      literals[l] = t;
    }
    std::ranges::stable_sort(set, {}, [](const Phrase& p) { return -(int)p.literal.size(); });  //the most particular first
    for (auto& [l, t] : literals) { t = InWords(t); }
  }
  //What t, read by its words, is usually said for
  uint32_t Usual(uint32_t t) const {
    const Term& x = terms.Get(t);
    if (x.k != TK::App || set.empty()) { return t; }
    if (Clausal(t)) {
      Group g = Parted(t, {});
      for (const Phrase& p : set) {
        if (!g.ok) { break; }
        std::map<int, uint32_t> got;
        std::vector<Mem> rest = g.ms;
        bool ok = true;
        for (const Mem& m : p.literal) {
          auto it = std::ranges::find_if(rest, [&](const Mem& r) { std::map<int, uint32_t> b = got; if (r.type != m.type || !Fits(m.t, r.t, b)) { return false; } got = b; return true; });
          if (it == rest.end()) { ok = false; break; }
          rest.erase(it);
        }
        if (!ok || !std::ranges::all_of(rest, Wraps)) { continue; }
        for (auto& [i, v] : got) { v = Usual(v); }
        if (p.with >= 0) {
          for (size_t i = rest.size(); i-- > 0;) { if (rest[i].type == "P") { const Term& q = terms.Get(rest[i].t); got[p.with] = MkApp(q.args[0], {got[p.with], q.args[1]}); } }
          std::erase_if(rest, [](const Mem& m) { return m.type == "P"; });
        }
        return Wrap(rest, Filled(p.usual, got));
      }
    }
    std::vector<uint32_t> a;
    for (uint32_t k : x.args) { a.push_back(Usual(k)); }
    return MkApp(a[0], std::vector<uint32_t>(a.begin() + 1, a.end()));
  }
  //The words that usually mean t, taken literally: there is a dog: it has a dog there
  uint32_t InWords(uint32_t t) const {
    const Term& x = terms.Get(t);
    if (x.k != TK::App || set.empty()) { return t; }
    if (Clausal(t)) {
      for (const Phrase& p : set) {
        std::vector<Mem> ws;
        for (uint32_t k = t;;) {
          if (std::map<int, uint32_t> got; Fits(p.usual, k, got)) {
            for (auto& [i, v] : got) { v = InWords(v); }
            std::vector<Mem> in;
            std::vector<uint32_t> as;
            uint32_t v = 0;
            for (Mem m : p.literal) { m.t = Filled(m.t, got); if (Wraps(m)) { in.push_back(m); } else if (m.type == "V") { v = m.t; } else { as.push_back(m.t); } }
            in.insert(in.begin(), ws.begin(), ws.end());
            std::ranges::stable_sort(in, {}, [](const Mem& m) { return m.type == "adv" ? 0 : 1; });
            return Wrap(in, MkApp(v, as));
          }
          Group g = Parted(k, {});
          if (!g.ok || g.ms.empty() || !Wraps(g.ms[0])) { break; }
          ws.push_back(g.ms[0]);
          k = terms.Get(k).args[1];
        }
      }
    }
    std::vector<uint32_t> a;
    for (uint32_t k : x.args) { a.push_back(InWords(k)); }
    return MkApp(a[0], std::vector<uint32_t>(a.begin() + 1, a.end()));
  }

  /******************** ASKING ***********************/
  /* What it would learn most from being told (todo.txt stage 4): a sentence its guesses compete on. A few of it (HALVES)
     each learn from only part of the lessons; a sentence they'd say differently is one the lessons don't settle, and its
     answer tells the guesses apart. Sentences are made like the lessons (Like), so what's asked is what's often said, and
     things stand where their like have stood (dogs eat, books don't); a word it was asked to say and couldn't (wanted) is
     put in too. While it's open which word is which, a short sentence tells the most, and one a single word away from a
     lesson: the word that changed is it
     Asked by how sure each form's rule is instead, it asked for rare corners (I did not open), and learned less from its
     own questions than from any lessons at all */
  std::set<uint32_t> asked;   //meanings asked for already
  std::set<uint32_t> wanted;  //words it had none for when asked to say them
  static constexpr int HALVES = 5, LIKES = 120;
  static constexpr float KEPT = 0.7f, WANT_W = 1.5f;
  struct Seat { uint32_t verb; std::string role; auto operator<=>(const Seat&) const = default; };  //under this verb, in this role
  static void Seats(uint32_t t, std::map<int, Seat>& out, uint32_t verb = 0, const std::string& role = "") {
    if (int i = PlaceOf(t); i >= 0) { out[i] = {verb, role}; return; }
    const Term& y = terms.Get(t);
    if (y.k != TK::App) { return; }
    std::string c = Leaf(y.args[0]) ? ClassOf(y.args[0]) : "";
    Seats(y.args[0], out, 0, c == "verb" ? "verb" + std::to_string(y.args.size() - 1) : "");
    for (size_t k = 1; k < y.args.size(); k++) {
      if (c == "verb") { Seats(y.args[k], out, Bare(y.args[0]), std::to_string(k)); }
      else if (c == "preposition" && k == 2) { Seats(y.args[k], out, Bare(y.args[0]), "place"); }
      else { Seats(y.args[k], out, verb, role); }
    }
  }
  static uint32_t Shorter(uint32_t t) {  //t without what's said of its things (big), or where it was
    const Term& y = terms.Get(t);
    if (y.k != TK::App) { return t; }
    std::string c = Leaf(y.args[0]) ? ClassOf(y.args[0]) : "";
    if ((c == "quality" && y.args.size() == 2) || (c == "preposition" && y.args.size() == 3)) { return Shorter(y.args[1]); }
    std::vector<uint32_t> a;
    for (uint32_t k : y.args) { a.push_back(Shorter(k)); }
    return MkApp(a[0], std::vector<uint32_t>(a.begin() + 1, a.end()));
  }
  static bool Akin(uint32_t a, uint32_t b) { uint32_t x = Speaker::NodeOf(a), y = Speaker::NodeOf(b); return a == b || (x && y && tree.nodes[x].parent == tree.nodes[y].parent); }
  //Sentences like the lessons: one of them, some of its words others that stand so, perhaps many, past, denied or asked
  std::vector<uint32_t> Like(int n, uint32_t seed) {
    auto rnd = [&]() { seed = seed * 1664525u + 1013904223u; return (seed >> 8) / (float)(1 << 24); };
    std::map<Seat, std::set<uint32_t>> stood;
    std::map<std::string, std::set<uint32_t>> all;
    std::map<std::pair<std::string, Seat>, std::set<uint32_t>> alike;
    std::vector<uint32_t> from;
    std::set<uint32_t> had = asked;
    for (const Lesson& l : lessons) {
      had.insert(l.term);
      std::string k = KindOf(l.term);
      if (k != "statement" && k != "question") { continue; }
      from.push_back(l.term);
      std::vector<uint32_t> at;
      uint32_t p = Placed(l.term, at);
      Placing here(at);
      std::map<int, Seat> seats;
      Seats(p, seats);
      for (auto& [i, s] : seats) { stood[s].insert(at[i]); all[ClassOf(at[i])].insert(at[i]); alike[{ClassOf(at[i]), s}].insert(at[i]); }
    }
    std::vector<uint32_t> out;
    if (from.empty()) { return out; }
    std::vector<uint32_t> want;
    for (uint32_t w : wanted) { if (!saidAs.contains(w)) { want.push_back(w); } }
    uint32_t PLURAL = MkTag("PLURAL"), PAST = MkTag("PAST"), PRESENT = MkTag("PRESENT");
    auto pick = [&](const std::set<uint32_t>& s) { return *std::next(s.begin(), std::min<size_t>(rnd() * s.size(), s.size() - 1)); };
    for (int tries = 0; tries < n * 8 && (int)out.size() < n; tries++) {
      std::vector<uint32_t> at;
      bool one = rnd() < 0.4f;  //a single word changed
      int changed = 0;
      uint32_t src = from[std::min<size_t>(rnd() * from.size(), from.size() - 1)];
      if (!one && rnd() < 0.4f) { src = Shorter(src); }
      uint32_t p = Placed(src, at);
      Placing here(at);
      std::map<int, Seat> seats;
      Seats(p, seats);
      std::map<uint32_t, uint32_t> put;  //place: what's there now
      for (auto& [i, s] : seats) {
        std::string c = ClassOf(at[i]);
        if (Name(at[i]) || (c != "kind" && c != "quality" && c != "verb") || Speaker::NodeOf(at[i]) == CORE(being)) { continue; }
        uint32_t w = at[i];
        if (one ? !changed && rnd() < 0.4f : rnd() < 0.5f) { w = pick(c == "kind" ? all[c] : alike[{c, s}]); }
        if (!want.empty() && !(one && changed) && rnd() < 0.3f) { if (uint32_t x = want[std::min<size_t>(rnd() * want.size(), want.size() - 1)]; ClassOf(x) == c) { w = x; } }
        if (Speaker::NodeOf(w) == CORE(being)) { w = at[i]; }
        changed += w != at[i];
        put[PlaceSym(i)] = w;
      }
      bool ok = true;
      std::map<uint32_t, uint32_t> many;
      for (auto& [i, s] : seats) {  //does each thing stand where its like has?
        if (ClassOf(at[i]) != "kind") { continue; }
        uint32_t w = put.contains(PlaceSym(i)) ? put[PlaceSym(i)] : at[i], v = s.verb;
        for (auto& [j, z] : seats) { if (at[j] == s.verb && z.role.starts_with("verb") && put.contains(PlaceSym(j))) { v = put[PlaceSym(j)]; } }
        if (v) { auto it = stood.find({v, s.role}); ok &= it == stood.end() || std::ranges::any_of(it->second, [&](uint32_t o) { return Akin(o, w); }); }
        if (!one && rnd() < 0.25f) { many[PlaceSym(i)] = 1; }
      }
      if (!ok) { continue; }
      auto swap = [&](uint32_t t, auto&& self) -> uint32_t {
        const Term& y = terms.Get(t);
        if (y.k != TK::App) { return put.contains(t) ? put[t] : Bare(t); }
        if (y.args.size() == 2 && y.args[0] == PLURAL && many.contains(y.args[1])) { return self(y.args[1], self); }  //one of them
        if (y.args.size() == 2 && ClassOf(y.args[0]) == "determiner" && Speaker::NodeOf(y.args[0]) != Core::Find(tree, "a", "") && many.contains(y.args[1])) { return MkApp(Bare(y.args[0]), {MkApp(PLURAL, {self(y.args[1], self)})}); }
        std::vector<uint32_t> a;
        for (uint32_t k : y.args) { a.push_back(self(k, self)); }
        return MkApp(a[0], std::vector<uint32_t>(a.begin() + 1, a.end()));
      };
      uint32_t t = swap(p, swap);
      const Term& x = terms.Get(t);
      if ((x.args[0] == PAST || x.args[0] == PRESENT) && rnd() < (one ? changed ? 0 : 1 : 0.3f)) { t = MkApp(x.args[0] == PAST ? PRESENT : PAST, {x.args[1]}); }
      if (had.insert(t).second) { out.push_back(t); }
    }
    return out;
  }
  //The sentences worth asking for, the best first; none when its parts all agree
  std::vector<uint32_t> Wonder(int n = 1) {
    Fit();
    std::vector<uint32_t> cs = Like(LIKES, lessons.size() * 7919 + asked.size() + 1);
    std::map<uint32_t, std::set<std::string>> says;
    for (int h = 0; h < HALVES; h++) {
      Learned part;
      part.tries = 1;
      uint32_t seed = h * 104729u + lessons.size();
      for (const Lesson& l : lessons) { seed = seed * 1664525u + 1013904223u; if ((seed >> 8) % 1000 < KEPT * 1000) { part.lessons.push_back(l); } }
      part.before = before;
      part.toldForms = toldForms;
      part.toldGender = toldGender;
      part.uses = uses;
      part.fixed = fixed;
      part.agree = agree;
      part.still = still;
      part.toldEnds = toldEnds;
      part.nounEnds = nounEnds;
      part.spells = spells;
      part.marks = marks;
      for (uint32_t t : cs) { says[t].insert(part.Composed(t)); }
    }
    std::vector<std::pair<float, uint32_t>> by;
    for (uint32_t t : cs) {
      Bag m;
      Atoms(t, m);
      float d = says[t].size() - 1;
      for (auto& [a, k] : m) { if (wanted.contains(a) && !saidAs.contains(a)) { d += WANT_W; } }
      int n = 0, open = 0;
      for (auto& [a, k] : m) {
        auto it = saidAs.find(a);
        if (it == saidAs.end() || ClassOf(a).empty()) { continue; }
        n++;
        open += std::ranges::any_of(it->second, [&](const auto& w) { return unsure.contains(w.first); });
      }
      if (open) { d = (d + open) * 4 / (3 + n); }
      if (d > 0) { by.push_back({-d, t}); }
    }
    std::ranges::stable_sort(by, {}, [](const auto& p) { return p.first; });
    std::vector<uint32_t> out;
    for (auto& [d, t] : by) { if ((int)out.size() < n) { out.push_back(t); } }
    return out;
  }
};
