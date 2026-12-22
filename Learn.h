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
     FORMS         a word's forms are one word to all this (sleeps, slept: found as one by their likeness, Family); which
                   form it takes is learned apart (Forms.h), by where it stands (FEATURES), and checked when reading: a
                   past no word marks is read where the verb has its past form
   GIVEN, not learned: meanings, and the wide kinds things are of (KindOf)
   PROBLEM: a form is a whole word: an ending or a change inside it is another word (stage 2) (done: Forms.h)
   PROBLEM: what a tense or not breaks apart (the dog did not eat) is learned per number of things said of the verb */
struct Learned {
  struct Lesson { std::string form, means; std::vector<std::string> toks; uint32_t term = 0; bool told = false; std::vector<std::string> heard; };  //told: in words (TOLD), kept as the sentence that said it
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
  static std::vector<std::string> Tokens(const std::string& text) {
    std::vector<std::string> out;
    for (std::string w : SplitTrim(text, ' ')) {
      while (!w.empty() && std::string(".?!,").contains(w.back())) { w.pop_back(); }  //PROBLEM: marks that are part of its writing (¿) stay on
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
    for (const std::string& w : ts) { if (!out.empty() && glued.contains({Lower(out.back()), Lower(w)})) { out.back() += w; } else { out.push_back(w); } }
    return out;
  }
  std::set<std::pair<std::string, std::string>> dashed;       //est, elle: joined by a hyphen
  std::set<std::string> whole;                                //words that stand by themselves
  static std::string Initial(const std::string& w) { size_t n = 1; while (n < w.size() && ((unsigned char)w[n] & 0xC0) == 0x80) { n++; } return w.substr(0, n); }
  void Sounds() {
    shorts.clear();
    cutBefore.clear();
    dashed.clear();
    whole.clear();
    std::map<std::string, int> times;
    std::map<std::string, std::map<std::string, int>> next;
    //A hyphened word only ever after one word and before one (est-ce que): no word of its own there, the two are one
    std::map<std::string, std::pair<std::map<std::string, int>, std::map<std::string, int>>> round;
    for (Lesson& l : lessons) {
      std::vector<std::string> ts = Tokens(l.form);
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
      l.heard = Apart(Glue(Tokens(l.form)));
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
        if (all && there * 10 <= all) { by.push_back({-times[y], y}); }
      }
      //Seen before one letter only (ma sœur), it says nothing of the others: not where another is known better (me)
      if (std::ranges::any_of(by, [&](const auto& b) { return next[b.second].size() > 1; })) { std::erase_if(by, [&](const auto& b) { return next[b.second].size() < 2; }); }
      std::ranges::sort(by);
      for (auto& [k, y] : by) { shorts[w].push_back(y); }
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
      if (ls.size() < 3 || two.contains(w)) { continue; }
      float top = 0;
      std::pair<std::string, std::string> pick;
      for (auto& [p, pm] : ps) {
        for (auto& [d, dm] : ds) {
          if (p == w || d == w || beside.contains({p, d})) { continue; }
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
            n += a > 0 && b > 0;
          }
          float s = (float)n / ls.size() + 1e-4f * in[d].size() / lessons.size();
          if (s > top) { top = s; pick = {p, d}; }
        }
      }
      if (top >= 0.75f) { two[w] = pick; }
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
      if (std::ranges::any_of(shorts, [&](const auto& x) { return std::ranges::find(x.second, ts[i + 1]) != x.second.end() && i + 2 < ts.size() && cutBefore.at(x.first).contains(Initial(Lower(ts[i + 2]))); })) { continue; }  //de l'homme
      for (auto& [w, p] : two) { if (p.first == ts[i] && p.second == ts[i + 1]) { ts[i] = w; ts.erase(ts.begin() + i + 1); break; } }
    }
    for (size_t i = 0; i < ts.size(); i++) {
      std::string w = ts[i];
      if (i + 1 < ts.size()) {
        for (auto& [x, ys] : shorts) { if (std::ranges::find(ys, Lower(w)) != ys.end() && cutBefore.at(x).contains(Initial(Lower(ts[i + 1])))) { w = x; break; } }
      }
      bool on = out.empty() || out.back() == '\'' || w[0] == '-';
      if (i && !on && dashed.contains({Lower(ts[i - 1]), Lower(ts[i])})) { out += "-"; on = true; }
      out += (on ? "" : " ") + w;
    }
    return out;
  }
  /* A word's place in a meaning, not just the word: while reading and saying, leaf i stands as \x04i, a symbol of its own,
     so two dogs are told apart (which token, which form); Bare is the word itself */
  inline static const std::vector<uint32_t>* places = nullptr;
  struct Placing { const std::vector<uint32_t>* was = places; Placing(const std::vector<uint32_t>& p) { places = &p; } ~Placing() { places = was; } };
  static uint32_t PlaceSym(int i) { return MkSym(syms.Get("\x04" + std::to_string(i))); }
  static int PlaceOf(uint32_t t) {
    Term x = terms.Get(t);
    if (!places || x.k != TK::Sym || x.s) { return -1; }
    const std::string& n = syms.Name(x.v);
    return n.starts_with("\x04") ? std::stoi(n.substr(1)) : -1;
  }
  static uint32_t Bare(uint32_t t) { int i = PlaceOf(t); return i < 0 ? t : (*places)[i]; }
  static uint32_t BareAll(uint32_t t) { return Constructions::Map(t, [](uint32_t s) { return Bare(s); }); }
  static uint32_t Placed(uint32_t t, std::vector<uint32_t>& at) {  //t with its words as places; at: which word each is (every leaf counts one)
    Term x = terms.Get(t);
    if (x.k != TK::App) { at.push_back(t); return ClassOf(t).empty() ? t : PlaceSym(at.size() - 1); }
    std::vector<uint32_t> a;
    for (uint32_t k : x.args) { a.push_back(Placed(k, at)); }
    return MkApp(a[0], std::vector<uint32_t>(a.begin() + 1, a.end()));
  }
  static bool Leaf(uint32_t t) { return terms.Get(t).k == TK::Sym; }
  static bool IsGap(uint32_t t) { t = Bare(t); Term x = terms.Get(t); return x.k == TK::Sym && x.v == SYM_GAP; }
  static std::string Tag(uint32_t t) {  //PAST, QUESTION ..., "" if t isn't one
    t = Bare(t);
    Term x = terms.Get(t);
    std::string n = x.k == TK::Sym && !x.s ? syms.Name(x.v) : "";
    return !n.empty() && std::ranges::all_of(n, [](unsigned char c) { return std::isupper(c); }) ? n : "";
  }
  static bool Name(uint32_t t) { t = Bare(t); Term x = terms.Get(t); return x.k == TK::Sym && !x.s && x.v != SYM_GAP && Tag(t).empty(); }  //John*, 3
  static std::string Plain(uint32_t t) { t = Bare(t); std::string n = syms.Name(terms.Get(t).v); while (n.ends_with("*")) { n.pop_back(); } return n; }
  static bool Asks(uint32_t t) {  //is there a question word in t?
    t = Bare(t);
    Term x = terms.Get(t);
    if (x.k == TK::Sym) { return x.s && Speaker::IsClass(t, "wh"); }
    return std::ranges::any_of(x.args, [](uint32_t a) { return Asks(a); });
  }
  /* Tags said by several words are words that change too (a, ont, ai: past; est, sont: with going): their class is their
     own, =PAST. Which are, is each language's (Formed) */
  inline static const std::set<std::string>* formed = nullptr;
  struct Forming { const std::set<std::string>* was = formed; Forming(const std::set<std::string>& f) { formed = &f; } ~Forming() { formed = was; } };
  std::set<std::string> formedTags;
  inline static const std::string ONE = "\x05";  //among a tag's words in Links: they're one that changes (found as a family), not each its own (le, mei: past, not past)
  static std::set<std::string> FormedOf(const Links& links) {
    std::set<std::string> out;
    for (auto& [m, ws] : links) { if (ws.contains(ONE) && !Tag(m).empty()) { out.insert(Tag(m)); } }
    return out;
  }
  //The class of words t is one of, as a slot's kind; "" for what's always its own word (a tense, not)
  static std::string ClassOf(uint32_t t) {
    t = Bare(t);
    if (formed) { if (std::string g = Tag(t); !g.empty() && formed->contains(g)) { return "=" + g; } }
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
    Term x = terms.Get(t);
    if (x.k != TK::App) { return {Bare(t), ClassOf(t) == "thing" ? Person(t).second : ""}; }
    uint32_t h = x.args[0];
    std::string g = Tag(h), c = Leaf(h) ? ClassOf(h) : KindOf(h);
    if (g == "PLURAL") { return {HeadNoun(x.args[1]).word, "PLURAL"}; }
    if (g == "POSSESSIVE" && x.args.size() == 3) { return HeadNoun(x.args[2]); }
    if (c == "conjunction") { return {0, "PLURAL"}; }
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
  static bool Pronoun(uint32_t t) { return Leaf(t) && Speaker::NodeOf(Bare(t)) && tree.BranchNode(Speaker::NodeOf(Bare(t))) == CORE(pronoun); }
  static uint32_t SubjectOf(uint32_t t) {  //who does what t says is done
    Term x = terms.Get(t);
    if (x.k != TK::App || x.args.size() < 2) { return 0; }
    return Leaf(x.args[0]) && ClassOf(x.args[0]) == "verb" ? x.args[1] : SubjectOf(x.args[1]);
  }
  static uint32_t VerbOf(uint32_t t) {  //what t says is done
    Term x = terms.Get(t);
    if (x.k != TK::App || x.args.size() < 2) { return 0; }
    return Leaf(x.args[0]) && ClassOf(x.args[0]) == "verb" ? Bare(x.args[0]) : VerbOf(x.args[1]);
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
  void Settle(Feats& f, uint32_t w) {  //the noun it goes with as its gender, its verb as whether it's one apart
    if (auto c = f.find("ctrl"); c != f.end()) { f["gen"] = GenderOf(c->second); }
    if (std::string& v = f["verb"]; v.starts_with("v")) { auto a = apart.find(ClassOf(w)); v = a != apart.end() && a->second.contains(std::stoul(v.substr(1))) ? "1" : ""; }
  }
  static void Walk(uint32_t t, Feats f, std::map<int, Feats>& out) {
    Term x = terms.Get(t);
    auto noun = [](Feats& f, uint32_t of) {  //an adjective or determiner goes with a noun
      Noun n = HeadNoun(of);
      f["who"] = n.word && Speaker::NodeOf(n.word) && (Pronoun(n.word) || tree.IsAnc(Speaker::NodeOf(n.word), CORE(person))) ? "person" : "";
      f["ctrl"] = n.word && (!Pronoun(n.word) || Person(n.word).first.empty()) ? std::to_string(n.word) : "";
      return n;
    };
    auto agree = [&](Feats& f, uint32_t s) {  //a verb with its subject
      if (!s) { return; }
      f["num"] = noun(f, s).num;
      f["person"] = Leaf(s) ? Person(s).first : "";
    };
    if (x.k != TK::App) {
      if (int i = PlaceOf(t); i >= 0) { out[i] = f; }
      return;
    }
    uint32_t h = x.args[0], a = x.args.size() > 1 ? x.args[1] : 0;
    std::string g = Tag(h), c = Leaf(h) ? ClassOf(h) : KindOf(h);
    auto thing = [&](uint32_t s, const std::string& role) { Feats n = f; n["role"] = role; n["num"] = n["det"] = ""; Walk(s, n, out); };
    if (!g.empty() && Leaf(h) && !ClassOf(h).empty()) {  //=PAST: ont, by its subject; est, by its verb
      Feats m = f;
      uint32_t s = SubjectOf(a);
      agree(m, s);
      if (uint32_t v = VerbOf(a)) { m["verb"] = "v" + std::to_string(v); }
      Walk(h, m, out);
    }
    if (g == "QUESTION") { f["mood"] = g; }
    else if (g == "COMMAND" || g == "PRESENT" || g == "PAST" || g == "FUTURE") { f["tense"] = g; f["aux"] = PlaceOf(h) >= 0 ? "aux" : ""; }  //a couru, courait: is a word of its own saying the past?
    else if (g == "PLURAL") { f["num"] = g; }
    else if (g == "POSSESSIVE" && x.args.size() == 3) {
      thing(a, "owner");
      f["det"] = "of";
      Walk(x.args[2], f, out);
      return;
    }
    else if (Leaf(h) && Speaker::NodeOf(Bare(h)) == CORE(not_)) { f["neg"] = "not"; }
    else if (c == "modal") {
      Feats m = f;
      agree(m, SubjectOf(a));
      Walk(h, m, out);
      f["tense"] = "modal";
    } else if (c == "verb") {
      Feats v = f;
      agree(v, a);
      v["obj"] = x.args.size() > 2 && Pronoun(x.args[2]) ? TermStr(Bare(x.args[2])) : "";
      Walk(h, v, out);
      for (size_t i = 1; i < x.args.size(); i++) {
        if (i == 2 && KindOf(x.args[i]) == "quality") {  //the dog is big: big goes with the dog
          Feats q = f;
          q["num"] = noun(q, a).num;
          q["role"] = "pred";
          q["det"] = "";
          Walk(x.args[i], q, out);
        } else { thing(x.args[i], i == 1 ? "subj" : Speaker::NodeOf(Bare(h)) == CORE(being) ? "pred" : i == 2 ? "obj" : "obj2"); }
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
      if (c == "determiner") { f["num"] = ""; }  //PLURAL in it says so again
      Walk(a, f, out);
      return;
    }
    bool own = !g.empty() && Leaf(h) && !ClassOf(h).empty();  //walked above, with its subject
    for (size_t i = own; i < x.args.size(); i++) { Walk(x.args[i], f, out); }
  }
  static std::map<int, Feats> Around(uint32_t t, bool open) {
    std::map<int, Feats> out;
    Feats f;
    for (const char* k : {"num", "det", "role", "tense", "neg", "mood", "person", "obj"}) { f[k] = open ? "?" : ""; }
    f["verb"] = f["aux"] = "";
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
  void Genders() {
    std::map<std::pair<uint32_t, uint32_t>, std::pair<int, int>> tell;  //two nouns: times the same, times not
    for (auto& [cls, fm] : forms) {
      std::map<std::pair<uint32_t, Forms::Cell>, std::map<std::string, std::set<uint32_t>>> g;
      for (const Forms::Seen& s : fm.seen) {
        const std::string& c = s.at.at("ctrl");
        if (c.empty()) { continue; }
        Feats at = s.at;
        bool one = at["num"].empty();
        if (one) { at["who"] = ""; }  //one noun shows its gender plainest: many may all go alike, or as people or things
        Forms::Cell cell = fm.CellOf(at);
        cell.push_back(at["num"]);
        g[{s.word, cell}][s.form].insert(std::stoul(c));
      }
      std::set<uint32_t> tells;  //words that change so
      for (auto& [k, fs] : g) { if (fs.size() > 1) { tells.insert(k.first); } }
      for (auto& [k, fs] : g) {
        if (!tells.contains(k.first)) { continue; }
        for (auto& [f1, n1] : fs) { for (auto& [f2, n2] : fs) { for (uint32_t a : n1) { for (uint32_t b : n2) { if (a != b) { (f1 == f2 ? tell[{a, b}].first : tell[{a, b}].second) += k.second.back().empty() ? 3 : 1; } } } } }
      }
    }
    for (auto& [w1, g1] : toldGender) {  //gata is feminine
      for (auto& [w2, g2] : toldGender) {
        auto a = words.find(w1), b = words.find(w2);
        if (w1 == w2 || a == words.end() || b == words.end() || a->second.empty() || b->second.empty()) { continue; }
        auto& t = tell[{a->second.begin()->first, b->second.begin()->first}];
        (g1 == g2 ? t.first : t.second) += 5;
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
    if (classes < 2) { gender.clear(); }
    for (auto& [n, g] : gender) { if (auto it = saidAs.find(n); it != saidAs.end() && !Pronoun(n)) { endings[Forms::Last(it->second.begin()->first, 1)][g]++; } }
  }
  //How words change, from the lessons as the way chosen reads them
  std::map<std::pair<std::string, uint32_t>, std::pair<int, int>> saidBy;  //a tense, a verb: times a word said it, times the verb alone (il a mangé, il voulait)
  static std::string TenseOf(uint32_t t) {  //the first tag of a statement said in or by itself: PAST
    Term x = terms.Get(t);
    if (x.k != TK::App) { return ""; }
    std::string g = Leaf(x.args[0]) ? Tag(x.args[0]) : "";
    return g.empty() || g == "QUESTION" ? (x.args.size() > 1 ? TenseOf(x.args[1]) : "") : g;
  }
  static bool HasPlace(uint32_t t, const std::string& g) {  //is tag g in t a place (a word)?
    Term x = terms.Get(t);
    if (x.k != TK::App) { return PlaceOf(t) >= 0 && Tag(t) == g; }
    return std::ranges::any_of(x.args, [&](uint32_t a) { return HasPlace(a, g); });
  }
  void Change(const Links& links) {
    static const std::vector<std::string> order = {"num", "tense", "aux", "verb", "person", "gen", "who", "det", "role", "neg", "obj", "mood"};
    forms.clear();
    gender.clear();
    saidBy.clear();
    for (const Lesson& l : lessons) {
      Tree tr;
      Grow(l.term, tr);
      Align(l, links, tr);
      std::vector<uint32_t> at;
      uint32_t t = Placed(l.term, at);
      Placing p(at);
      t = Constructions::Map(t, [&](uint32_t s) -> uint32_t { int i = PlaceOf(s); return i >= 0 && ClassOf(at[i])[0] == '=' && tr.n[tr.leaves[i]].tok < 0 ? at[i] : 0; });  //a tense no word says
      if (std::string g = TenseOf(t); formedTags.contains(g)) { if (uint32_t v = VerbOf(t)) { auto& n = saidBy[{g, v}]; (HasPlace(t, g) ? n.first : n.second)++; } }
      for (auto& [i, f] : Around(t, false)) {
        int tok = tr.n[tr.leaves[i]].tok;
        if (tok < 0 || Name(at[i])) { continue; }
        if (auto s = shorts.find(Lower(l.heard[tok])); s != shorts.end() && s->second.size() > 1) { continue; }  //l': le or la, not known which
        f.insert({"ctrl", ""});
        forms[ClassOf(at[i])].seen.push_back({at[i], Lower(l.toks[tok]), f});
      }
    }
    for (const Form1& t : toldForms) {  //the plural of omo is omini
      auto w = words.find(Lower(t.word));
      if (w == words.end() || w->second.empty()) { continue; }
      uint32_t m = std::ranges::max_element(w->second, {}, [](const auto& p) { return p.second; })->first;
      Feats f;
      for (const char* k : {"num", "det", "role", "tense", "neg", "mood", "person", "obj", "who", "ctrl", "verb", "aux"}) { f[k] = ""; }
      if (ClassOf(m) == "verb") { f["tense"] = "PRESENT"; }
      forms[ClassOf(m)].seen.push_back({m, Lower(t.word), f});
      f[t.feat] = t.value;
      forms[ClassOf(m)].seen.push_back({m, Lower(t.form), f});
    }
    for (auto& [cls, fm] : forms) {
      if (!cls.starts_with("=")) { continue; }
      VerbsApart(cls, fm);
      for (Forms::Seen& s : fm.seen) { std::string& v = s.at["verb"]; v = v.size() > 1 && apart[cls].contains(std::stoul(v.substr(1))) ? "1" : ""; }
    }
    for (int pass = 0; pass < 3; pass++) {  //what's left untold by the rest tells the genders, which then tell what the rest seemed to
      for (auto& [cls, fm] : forms) {
        for (Forms::Seen& s : fm.seen) { s.at["gen"] = GenderOf(s.at["ctrl"]); }
        fm.Fit(order);
        if (auto g = std::ranges::find(fm.feats, "gen"); g != fm.feats.end() && pass < 2) { fm.feats.erase(g); }
      }
      if (pass < 2) { Genders(); }
    }
    sayable.clear();
    could.clear();
    for (auto& [cls, fm] : forms) { for (auto& [f, ws] : fm.All()) { for (uint32_t w : ws) { sayable[f].insert(w); } } }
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
      auto fm = forms.find(ClassOf(w));
      if (fm == forms.end() || fm->second.feats.empty() || !fm->second.had.contains(w)) { continue; }
      Settle(f, w);
      std::string form = Lower(toks[tokAt[i]]), key = std::to_string(w) + " " + form;
      for (const std::string& v : fm->second.CellOf(f)) { key += "|" + v; }
      auto it = could.find(key);
      if (it == could.end()) { it = could.insert({key, CouldBe(fm->second, w, form, f)}).first; }
      n += !it->second;
    }
    return n;
  }

  /******************** WORDS ***********************/
  /* Word w means m if m is there (nearly) whenever w is, and mostly w when m is: 2 x together / (times w + times m), by
     the share of w's times it's together, the best pair first, each taking its share of the lessons with it, so what's left is judged without them (a second word for the
     same thing, or a word with two meanings). A tie is tried each way; the best is the way with the least to learn */
  static constexpr float LINK_MIN = 0.5f, FORM_MIN = 0.7f, WRONG = 0.25f, SURE = 0.9f;  //WRONG: how much of what's heard of a word may be mistaken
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
  }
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
    auto good = [&](const std::string& w, uint32_t m, int c) { return loose ? c > 1 && c >= nw[w] * (Tag(m).empty() ? 0.9f : 1 - WRONG) : c >= nw[w] * (1 - WRONG) || (c == nm[m] && c > 1); };  //the second: of the meanings w has, every time m is meant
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
            if (std::ranges::find(f, v) != f.end() || (!loose && std::ranges::none_of(f, [&](size_t x) { return Alike(ws[x], ws[v]); }))) { continue; }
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
      for (auto& [w, t] : fused) { way.links[t].insert(w); }
      std::set<std::string> fs = FormedOf(links);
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
    two.clear();
    int was = tries;
    tries = 0;
    Fit1();
    for (int i = 0; i < 3 && Twos(); i++) { Fit1(); }  //what's two words is seen once the others are known
    tries = was;
    if (tries) { Fit1(); }
  }
  void Fit1() {
    best.clear();
    tried = 0;
    words.clear();
    saidAs.clear();
    rows.clear();
    unsure.clear();
    goals.clear();
    if (lessons.empty()) { return; }
    Sounds();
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
    Fused(left);
    for (int off = 0; off <= tries; off++) { Link(left, {}, off); }  //the likeliest first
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
    for (auto& [w, ms] : words) { for (auto& [m, n] : ms) { saidAs[m][w] += n; } }
    best.clear();
    formedTags = FormedOf(links);
    Forming here(formedTags);
    Change(links);
    Supply();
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
  //Its constructions as rows, the most used first
  std::vector<std::string> Grammar() {
    Fit();
    Forming with(formedTags);
    std::vector<Row> rs = rows;
    std::ranges::stable_sort(rs, [](const Row& a, const Row& b) { return a.n > b.n; });
    std::vector<std::string> out;
    for (const Row& r : rs) {
      std::string m = TermStr(Constructions::Map(r.meaning, [](uint32_t s) -> uint32_t { std::string n = Constructions::SlotOf(s); return n.empty() ? 0 : MkSym(syms.Get(n)); }));
      std::string s = r.result + ": " + Shape(r) + " = " + m + (r.asks ? "   (with a question word)" : "") + (r.guess ? "   (guessed)" : "");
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
    std::map<int, std::string> gs;
    for (auto& [n, g] : gender) { gs[g] += " " + Lower(TermStr(n)); }
    for (auto& [g, s] : gs) { out.push_back("gen " + std::to_string(g) + ":" + s); }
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
  struct Form1 { std::string word, feat, value, form; };
  struct Mark { std::string word, what; int side = 0; };  //what: a tag, or not; side: -1 first, 1 last, 0 not told
  std::set<std::pair<std::string, std::string>> before;    //parts: verb subject object adjective noun article preposition place not
  std::vector<Form1> toldForms;
  std::map<std::string, std::string> toldGender;           //word: what its gender is called
  std::vector<Mark> marks;
  std::set<std::string> numbers;                           //one, many: those any lesson showed
  std::set<std::string> own;                               //words that are part of a construction: never a guessed thing
  std::vector<std::string> told;                           //the sentences, kept as the lessons are
  static constexpr float TOLD_W = 2, GUESSED_W = 3, UNSAID_W = 5;
  //What part of what's said each slot (and the word for not) of a construction is
  static void Parts(uint32_t m, std::map<std::string, std::string>& out, const std::string& as = "") {
    std::string s = Constructions::SlotOf(m);
    if (!s.empty()) { if (!as.empty()) { out[s] = as; } return; }
    Term x = terms.Get(m);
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
      Term x = terms.Get(r.meaning);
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
    auto tag = [](const char* t) { return MkSym(syms.Get(t)); };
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
      } else if (kind == "thing" && std::isupper((unsigned char)c.toks[i][0])) { word(NAME_W, MkSym(syms.Get(c.toks[i] + "*"))); }
      else if ((kind == "kind" || kind == "verb" || kind == "quality") && !own.contains(w)) { word(GUESS_W, MkSym(syms.Get(w + "*"))); }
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
    c.heard = Apart(Glue(Tokens(text)));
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
    Term x = terms.Get(p), y = terms.Get(t);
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
      if (auto fm = forms.find(ClassOf(w)); fm != forms.end() && !fm->second.feats.empty() && fm->second.had.contains(w)) {  //its form here
        Feats f = around[PlaceOf(t)];
        Settle(f, w);
        return had[key] = {0, fm->second.Form(w, fm->second.CellOf(f))};
      }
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
    Term y = terms.Get(t);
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
    Term y = terms.Get(t);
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
    uint32_t PLURAL = MkSym(syms.Get("PLURAL")), PAST = MkSym(syms.Get("PAST")), PRESENT = MkSym(syms.Get("PRESENT"));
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
        Term y = terms.Get(t);
        if (y.k != TK::App) { return put.contains(t) ? put[t] : Bare(t); }
        if (y.args.size() == 2 && y.args[0] == PLURAL && many.contains(y.args[1])) { return self(y.args[1], self); }  //one of them
        if (y.args.size() == 2 && ClassOf(y.args[0]) == "determiner" && Speaker::NodeOf(y.args[0]) != Core::Find(tree, "a", "") && many.contains(y.args[1])) { return MkApp(Bare(y.args[0]), {MkApp(PLURAL, {self(y.args[1], self)})}); }
        std::vector<uint32_t> a;
        for (uint32_t k : y.args) { a.push_back(self(k, self)); }
        return MkApp(a[0], std::vector<uint32_t>(a.begin() + 1, a.end()));
      };
      uint32_t t = swap(p, swap);
      Term x = terms.Get(t);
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
      part.marks = marks;
      for (uint32_t t : cs) { says[t].insert(part.Say(t)); }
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
