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
    std::set<std::string> nums;  //one kind made something of: the numbers it was seen with (a with one, never with many)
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

  /******************** MEANINGS ***********************/
  static std::vector<std::string> Tokens(const std::string& text) {
    std::vector<std::string> out;
    for (std::string w : SplitTrim(text, ' ')) {
      while (!w.empty() && std::string(".?!,").contains(w.back())) { w.pop_back(); }  //PROBLEM: marks that are part of its writing (¿) stay on
      if (!w.empty()) { out.push_back(w); }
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
  //The class of words t is one of, as a slot's kind; "" for what's always its own word (a tense, not)
  static std::string ClassOf(uint32_t t) {
    t = Bare(t);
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
    if (g == "QUESTION") { f["mood"] = g; }
    else if (g == "COMMAND" || g == "PRESENT" || g == "PAST" || g == "FUTURE") { f["tense"] = g; }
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
    for (uint32_t k : x.args) { Walk(k, f, out); }
  }
  static std::map<int, Feats> Around(uint32_t t, bool open) {
    std::map<int, Feats> out;
    Feats f;
    for (const char* k : {"num", "det", "role", "tense", "neg", "mood", "person", "obj"}) { f[k] = open ? "?" : ""; }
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
  void Change(const Links& links) {
    static const std::vector<std::string> order = {"num", "tense", "person", "gen", "who", "det", "role", "neg", "obj", "mood"};
    forms.clear();
    gender.clear();
    for (const Lesson& l : lessons) {
      Tree tr;
      Grow(l.term, tr);
      Align(l, links, tr);
      std::vector<uint32_t> at;
      uint32_t t = Placed(l.term, at);
      Placing p(at);
      for (auto& [i, f] : Around(t, false)) {
        int tok = tr.n[tr.leaves[i]].tok;
        if (tok < 0 || Name(at[i])) { continue; }
        f.insert({"ctrl", ""});
        forms[ClassOf(at[i])].seen.push_back({at[i], Lower(l.toks[tok]), f});
      }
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
  //How many of t's words aren't in the form they'd have where they stand
  int Misformed(uint32_t t, const std::vector<std::string>& toks, const std::vector<int>& tokAt, bool open) {
    int n = 0;
    for (auto& [i, f] : Around(t, open)) {
      uint32_t w = (*places)[i];
      auto fm = forms.find(ClassOf(w));
      if (fm == forms.end() || fm->second.feats.empty() || !fm->second.had.contains(w)) { continue; }
      if (auto c = f.find("ctrl"); c != f.end()) { f["gen"] = GenderOf(c->second); }
      std::string form = Lower(toks[tokAt[i]]), key = std::to_string(w) + " " + form;
      for (const std::string& v : fm->second.CellOf(f)) { key += "|" + v; }
      auto it = could.find(key);
      if (it == could.end()) { it = could.insert({key, fm->second.Could(w, form, f)}).first; }
      n += !it->second;
    }
    return n;
  }

  /******************** WORDS ***********************/
  /* Word w means m if m is there (nearly) whenever w is, and mostly w when m is: 2 x together / (times w + times m), by
     the share of w's times it's together, the best pair first, each taking its share of the lessons with it, so what's left is judged without them (a second word for the
     same thing, or a word with two meanings). A tie is tried each way; the best is the way with the least to learn */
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
    auto good = [&](const std::string& w, uint32_t m, int c) { return c >= nw[w] * (1 - WRONG) || (c == nm[m] && c > 1); };  //the second: of the meanings w has, every time m is meant
    struct Pair { std::set<std::string> ws; uint32_t m = 0; float s = 0; };
    std::vector<Pair> pairs;
    /* FAMILY: forms of one word: alike, each there with m, and together they're there when it is more than one alone */
    std::map<std::string, std::vector<std::pair<int, int>>> in;  //a word: lessons, times
    for (size_t i = 0; i < left.size(); i++) { for (auto& [w, n] : left[i].w) { in[w].push_back({(int)i, n}); } }
    std::map<uint32_t, std::vector<std::string>> with;
    for (auto& [p, c] : both) { if (good(p.first, p.second, c)) { with[p.second].push_back(p.first); } }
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
          return n2 ? 2.0f * c2 / (n2 + nm[m]) * c2 / n2 : 0;
        };
        auto take = [&](size_t v) { int c2, n2; float s = more(v, c2, n2); for (auto [l, k] : *at[v]) { said[l] += k; } c = c2; n = n2; f.push_back(v); placed[v] = true; return s; };
        float s = take(w);
        for (bool any = open; any;) {
          any = false;
          size_t add = 0;
          float most = s + 1e-6;
          for (size_t v = 0; v < ws.size(); v++) {
            if (std::ranges::find(f, v) != f.end() || std::ranges::none_of(f, [&](size_t x) { return Alike(ws[x], ws[v]); })) { continue; }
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
    if (top < LINK_MIN) {  //nothing more to say
      if (off) { return; }  //tried with fewer
      tried++;
      Way way{links};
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
      Link(l, k, off - (i > 0));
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
          b.row.nums.insert(HeadNoun(c.t).num);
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
        for (const Piece& p : ps) { r.asks = r.asks && p.row.asks; r.nums.insert(p.row.nums.begin(), p.row.nums.end()); }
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
          if (std::ranges::any_of(ps, [&](const Piece& p) { return !p.fill.contains(slot); })) { continue; }  //a phrase there in some: not a word's own way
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
    Change(links);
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
    std::map<int, std::string> gs;
    for (auto& [n, g] : gender) { gs[g] += " " + Lower(TermStr(n)); }
    for (auto& [g, s] : gs) { out.push_back("gen " + std::to_string(g) + ":" + s); }
    for (auto& [cls, fm] : forms) { for (const std::string& x : fm.Lines(cls)) { out.push_back(x); } }
    return out;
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
  struct Chart { std::vector<std::string> toks; std::vector<uint32_t> at; std::vector<int> tokAt; std::map<std::tuple<std::string, int, int, bool>, Gots> had; };
  static void Keep(Gots& g, Got x) {
    for (Got& y : g) { if (y.term == x.term) { y.cost = std::min(y.cost, x.cost); return; } }
    g.push_back(x);
    std::ranges::stable_sort(g, {}, &Got::All);
    if (g.size() > KEEP) { g.pop_back(); }
  }
  static bool Allowed(const Row& r, const std::string& slot, uint32_t t) {
    t = Bare(t);
    if (auto it = r.only.find(slot); it != r.only.end() && !it->second.contains(t)) { return false; }
    if (auto it = r.never.find(slot); it != r.never.end() && it->second.contains(t)) { return false; }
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
      else if (kind == "kind" || kind == "verb" || kind == "quality") { word(GUESS_W, MkSym(syms.Get(w + "*"))); }
    }
    if (kind == "thing") { for (const Got& g : Gots(Span(c, "kind", i, j))) { Keep(out, {g.cost + BARE_W, g.term, g.forms}); } }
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
          if (!r.nums.empty() && !r.nums.contains(HeadNoun(f.begin()->second).num)) { cost += ODD_W; }
          if (!r.asks || ask) { Keep(out, {cost + (r.plain && ask ? ASK_W : 0), t, FORM_W * Misformed(t, c.toks, c.tokAt, true)}); }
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
    Placing here(c.at);
    Got top;
    int all = 0;
    for (auto& [k, n] : goals) { all += n; }
    for (auto& [k, n] : goals) {
      for (const Got& g : Span(c, k, 0, c.toks.size())) {
        float cost = g.cost + FORM_W * Misformed(g.term, c.toks, c.tokAt, false) - std::log((float)n / all) + (k == "statement" && Asks(g.term) ? ASK_W : 0);
        if (cost < top.cost) { top = {cost, g.term}; }
      }
    }
    return top.term ? BareAll(top.term) : 0;
  }

  /******************** SAYING ***********************/
  /* The same constructions the other way: one whose meaning t is, its slots said the same way, the least costly. A concept
     it has no word for is left as its key, starred (house*), and noted in lacks */
  struct Out { float cost = 1e9; std::string s; };
  std::set<uint32_t> lacks;
  static bool Match(uint32_t p, uint32_t t, std::map<std::string, uint32_t>& f) {
    if (std::string s = Constructions::SlotOf(p); !s.empty()) { return f.insert({s, t}).second; }
    if (p == t || p == Bare(t)) { return true; }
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
        if (auto c = f.find("ctrl"); c != f.end()) { f["gen"] = GenderOf(c->second); }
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
      Out o{r.cost + (r.plain && Asks(t) ? ASK_W : 0), ""};
      for (const Part& p : r.parts) {
        std::string w = p.word;
        if (!p.slot.empty()) {
          uint32_t x = f.at(p.slot);
          if (Leaf(x) && !Allowed(r, p.slot, x)) { o.cost = 1e9; break; }
          Out in = Put(x, p.kind, had, around);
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
    std::vector<uint32_t> at;
    uint32_t p = Placed(t, at);
    Out o;
    {
      Placing here(at);
      std::map<int, Feats> around = Around(p, false);
      o = Put(p, KindOf(p), had, around);
    }
    lacks.clear();
    if (o.cost >= 1e8) { return ""; }
    Bag m;
    Atoms(t, m);
    for (auto& [a, n] : m) { if (!ClassOf(a).empty() && !Name(a) && !saidAs.contains(a) && o.s.find(TermStr(a) + "*") != std::string::npos) { lacks.insert(a); } }
    return o.s;
  }
};
