#pragma once
#include <functional>
#include <map>
#include <set>
#include <string>
#include <vector>
#include "Program.h"
#include "World.h"

/******************** LESSON PROGRAMS ***********************/
/* What one mind teaches another, as a program (Data/code/lesson language.txt; TAI.h LESSON PROGRAMS). Minds number and place
   their concepts each their own way, so a program names each one it uses first: its key, and the one it's under:
       concept "animal" under "living thing", "thing".
       concept "wolf" under "animal", "thing".            (from the root down)
   and from then on the program's names mean what they were found or made to be here (at), never whatever this mind would
   take the word for. bat@tool is a name of the program's only: the key is what's before the @
     FOUND    one of that key under that parent, or placed less finely here (wolf under animal, for one under canine).
              Two that fit: it could be either, and that's said, not guessed
     MADE     none: a concept here from now on, with its types, words and what the program says of it (expectations, topics,
              properties, slots, links), as sure as the sender is trusted. A concept that was here already keeps what this
              mind says of it: of that only what's told (tell) can change anything
   PROBLEM: one this mind calls by another key (hound for dog) is made anew */
struct Lesson {
  static constexpr int DEEP = 200;       //a meaning's parts within parts, at most
  static constexpr size_t LONG = 4000;   //bytes of one text
  static constexpr int BROAD = 3;        //concepts this near the root are too broad to be what another's placed under less finely

  /******************** NAMES ***********************/
  std::map<std::string, uint32_t> at;    //a program's name: the concept here
  std::map<uint32_t, std::string> called;  //writing: the program's name for one of ours
  std::vector<uint32_t> named;             //...in the order it tells of them
  static std::string Key(const std::string& name) { return name.substr(0, name.find('@')); }
  //One line of ordinary text: nothing in it can end a line of what's kept (files a line each)
  static bool Line(const std::string& s) { return s.size() <= LONG && std::ranges::none_of(s, [](unsigned char c) { return c < 32 || c == 127; }); }
  //A new concept's or word's spelling: none of the marks the dictionary's text form is read by
  static bool Spelling(const std::string& s) { return !s.empty() && s.size() <= 80 && Line(s) && s.find_first_of(":;<>[]{}()|,=#@\"`~%+*$_/\\") == std::string::npos && s.front() != ' ' && s.back() != ' '; }
  //A language's name, which names a file too
  static bool Language(const std::string& s) { return !s.empty() && s.size() <= 40 && std::ranges::all_of(s, [](unsigned char c) { return std::isalnum(c) || c == '-' || c == '_'; }); }

  //The program's name for n, told of from the root down
  const std::string& Name(uint32_t n) {
    if (const auto it = called.find(n); it != called.end()) { return it->second; }
    if (tree.IsOne(n)) { return NameOne(n); }
    if (tree.nodes[n].parent) { Name(tree.nodes[n].parent); }
    std::string s = tree.Name(n);
    for (int k = 0; at.contains(s); k++) { s = tree.Name(n) + "@" + (k ? std::to_string(k) : tree.Name(tree.nodes[n].parent)); }
    at[s] = n;
    named.push_back(n);
    return called[n] = s;
  }

  /* One in particular (World.h Entity; its node ONES + its id), told of after what it's a kind of and whose it is. Which ones may go is the
     sender's to say (TAI.h WHAT'S SENT); here each is only written */
  const std::string& NameOne(uint32_t n) {
    const Entity& e = world.ents[n - ONES];
    if (unnamed.contains(n)) { return NameUnnamed(n); }
    if (e.Kind()) { Name(e.Kind()); }
    if (e.Owner()) { Name(ONES + e.Owner()); }
    const std::string as = e.name ? Called(e.name) : e.Kind() ? "the " + tree.Name(e.Kind()) : "one";
    std::string s = as;
    for (int k = 2; at.contains(s); k++) { s = as + "@" + std::to_string(k); }
    at[s] = n;
    named.push_back(n);
    return called[n] = s;
  }
  //One said of more than once, who isn't to be told of: someone, one dog. Which one isn't said, only that it's the same one each time
  std::set<uint32_t> unnamed;
  static uint32_t KindUnnamed(uint32_t n) { const uint32_t k = world.ents[n - ONES].Kind(); return k && !tree.Is(k, CORE(person)) ? k : CORE(person); }
  const std::string& NameUnnamed(uint32_t n) {
    const uint32_t k = KindUnnamed(n);
    Name(k);
    const std::string as = k == CORE(person) ? "someone" : "one " + tree.Name(k);
    std::string s = as;
    for (int i = 1; i == 1 || at.contains(s); i++) { s = as + "@" + std::to_string(i); }
    at[s] = n;
    named.push_back(n);
    return called[n] = s;
  }
  static std::string Called(uint32_t name) { std::string s(World::Name(name)); if (IsMention(s)) { return MentionedIn(s); } Unstar(s); return s; }

  /******************** MEANINGS ***********************/
  /* World::Enc's form by the program's names: `lying down`, $PAST for what's no concept, and boy#2 for a second boy
     (Term.h SECOND REFERENTS). name: how a concept is written */
  static std::string Write(uint32_t t, const std::function<std::string(uint32_t)>& name) {
    const Term x = terms.Get(t);
    auto tok = [](const std::string& w) { return w.empty() || w.find_first_of(" (),`#\t\n") != std::string::npos ? "`" + w + "`" : w; };
    if (x.k == TK::Sym) {
      if (const uint32_t id = World::RefId(t)) { return tok(name(ONES + id)); }  //one in particular
      int nth = 1;
      for (uint32_t k = First(t); k != t; k = nextOf[k]) { nth++; }
      if (x.s && x.s < tree.senses.size() && tree.senses[x.s].live) { return tok(name(tree.senses[x.s].node)) + (nth > 1 ? "#" + std::to_string(nth) : ""); }
      return "$" + tok(syms.Name(x.v));
    }
    if (x.k != TK::App) { return "$_"; }
    std::string out = Write(x.args[0], name) + "(";
    for (int i = 1; i < x.args.size(); i++) { out += (i > 1 ? ", " : "") + Write(x.args[i], name); }
    return out + ")";
  }
  //Back: 0 if it's no meaning, why in bad. node: the concept a name is, 0 if none
  static uint32_t Read(const std::string& s, const std::function<uint32_t(const std::string&)>& node, std::string& bad) {
    size_t p = 0;
    const uint32_t t = Read(s, p, 0, node, bad);
    while (p < s.size() && s[p] == ' ') { p++; }
    if (t && p < s.size()) { bad = "there's more after it"; return 0; }
    if (!t && bad.empty()) { bad = "it isn't whole"; }
    return t;
  }
  static uint32_t Read(const std::string& s, size_t& p, int deep, const std::function<uint32_t(const std::string&)>& node, std::string& bad) {
    if (deep > DEEP) { bad = "it goes too deep"; return 0; }
    while (p < s.size() && s[p] == ' ') { p++; }
    const bool raw = p < s.size() && s[p] == '$';
    p += raw;
    std::string w;
    if (p < s.size() && s[p] == '`') {
      const size_t e = s.find('`', p + 1);
      if (e == std::string::npos) { return 0; }
      w = s.substr(p + 1, e - p - 1);
      p = e + 1;
    } else {
      const size_t a = p;
      while (p < s.size() && !std::strchr("(), #", s[p])) { p++; }
      w = s.substr(a, p - a);
    }
    if (w.empty()) { return 0; }
    uint32_t head = 0;
    if (raw) {
      if (w[0] == '@') { bad = w + " is one of this mind's own: nothing from outside can mean it"; return 0; }
      head = MkTag(w);
    } else {
      const uint32_t n = node(w);
      if (!n) { bad = "it doesn't say what " + w + " is"; return 0; }
      head = World::W(n);  //a concept's word, or one in particular
      if (p < s.size() && s[p] == '#') {  //a second one called the same
        const int nth = p + 1 < s.size() ? s[p + 1] - '0' : 0;
        if (nth < 2 || nth > 9) { return 0; }
        for (int k = 1; k < nth; k++) { head = Another(head); }
        p += 2;
      }
    }
    if (p >= s.size() || s[p] != '(') { return head; }
    p++;
    for (std::vector<uint32_t> as;;) {
      const uint32_t a = Read(s, p, deep + 1, node, bad);
      if (!a) { return 0; }
      as.push_back(a);
      while (p < s.size() && s[p] == ' ') { p++; }
      if (p >= s.size() || (s[p] != ',' && s[p] != ')')) { return 0; }
      if (s[p++] == ')') { return MkApp(head, as); }
    }
  }
  std::string Said(uint32_t t) { return Write(t, [&](uint32_t n) { return Name(n); }); }
  uint32_t Means(const std::string& s) { return Read(s, [&](const std::string& w) { const auto it = at.find(w); return it == at.end() ? 0u : it->second; }, err); }

  /******************** WRITING ***********************/
  std::vector<uint32_t> steps;  //what's taught, as the program's doings
  static uint32_t Do(const char* key, const std::vector<std::string>& with) {
    std::vector<uint32_t> a;
    for (const std::string& s : with) { std::string q = "\""; for (char c : s) { if (c == '"' || c == '\\') { q += '\\'; } q += c; } a.push_back(MkTag(q + "\"")); }
    return MkApp(CodeLang::Concept(key), a);
  }
  void Step(const char* key, const std::vector<std::string>& with) { steps.push_back(Do(key, with)); }
  static std::string Marks(uint32_t s) {  //a word's types, register and grammatical feature: thing (casual)
    const Sense& x = tree.senses[s];
    std::string m = x.reg ? tree.Name(x.reg) : "";
    if (x.gram) { m += Sep(m) + tree.Name(x.gram); }
    return wtypes.Str(x.types) + (m.empty() ? "" : " (" + m + ")");
  }
  //What's taught, and before it the concepts it's in, each with what's said of it for a mind that has to make it
  uint32_t Whole() {
    std::vector<uint32_t> all;
    std::map<uint32_t, std::string> own = called;
    for (uint32_t n : std::vector<uint32_t>(named)) {
      if (tree.IsOne(n)) {
        const Entity& e = world.ents[n - ONES];
        if (unnamed.contains(n)) { all.push_back(Do("know-one", {own[n], own[KindUnnamed(n)], "", ""})); continue; }
        all.push_back(Do("know-one", {own[n], e.Kind() ? own[e.Kind()] : "", e.name ? Called(e.name) : "", e.Owner() ? own[ONES + e.Owner()] : ""}));
        continue;
      }
      const Node& x = tree.nodes[n];
      all.push_back(Do("know-concept", {own[n], x.parent ? own[x.parent] : "", Marks(x.name)}));
      for (uint32_t s : x.syns) { all.push_back(Do("give-word", {own[n], tree.langs[tree.senses[s].lang], tree.Spell(s), Marks(s)})); }
    }
    auto known = [&](uint32_t m) { return own.contains(m); };
    for (uint32_t n : std::vector<uint32_t>(named)) {  //once all are named: what's said of them by those the program tells of anyway
      if (tree.IsOne(n)) { continue; }  //what's told of it is said
      const Node& x = tree.nodes[n];
      auto say = [&](const std::string& s) { all.push_back(Do("say-of-concept", {own[n], s})); };
      if (!x.expect.empty() && std::ranges::all_of(x.expect, [&](const auto& v) { return std::ranges::all_of(v, known); })) {
        std::string s;
        for (const auto& v : x.expect) { s += s.empty() ? "" : ", "; std::string o; for (uint32_t m : v) { o += Sep(o, "|") + own[m]; } s += o.empty() ? "_" : o; }
        say("expects " + s);
      }
      for (uint32_t m : x.rel) { if (known(m)) { say("topic " + own[m]); } }
      for (const auto& [k, p] : x.props) { if (k != "told") { say("property " + PropStr(k, p)); } }  //told: this mind's own talk, word for word (TAI.h WHAT IT WAS TOLD A WORD IS), never sent
      for (const Link& l : x.also) { if (known(l.parent) && l.sure.Believed()) { say("link " + own[l.parent] + " %" + l.share.Str()); } }
      for (const Slot& sl : x.slots) {
        std::vector<uint32_t> ns = {sl.key};
        Concepts(sl.val, ns);
        if (Particular(sl.val)) { continue; }  //dogs fear Mary: told, where she may be told of
        if (std::ranges::all_of(ns, known) && (!sl.val || sl.sure.Believed())) { say(sl.val ? "slot " + own[sl.key] + " %" + sl.share.Str() + ": " + Write(sl.val, [&](uint32_t m) { return own[m]; }) : std::string(sl.need ? "needs " : "has ") + own[sl.key]); }
      }
    }
    all.insert(all.end(), steps.begin(), steps.end());
    return MkApp(CodeLang::Concept("whole-program"), all);
  }
  //Is anyone or anything in particular in t, met or only named?
  static bool Particular(uint32_t t) {
    const Term x = terms.Get(t);
    return x.k == TK::App ? std::ranges::any_of(x.args, Particular) : t && (World::RefId(t) || World::IsName(t));
  }
  static void Concepts(uint32_t t, std::vector<uint32_t>& out) {
    if (!t) { return; }
    const Term x = terms.Get(t);
    if (x.k == TK::App) { for (uint32_t a : x.args) { Concepts(a, out); } }
    else if (x.k == TK::Sym && x.s && x.s < tree.senses.size() && tree.senses[x.s].live) { out.push_back(tree.senses[x.s].node); }
  }

  /******************** TAKING ***********************/
  Sure trust = TRUST_PERSON;       //in who sent it
  std::string err;                 //why the last wasn't done
  std::set<uint32_t> made;         //concepts there weren't
  std::vector<uint32_t> making;    //...in order
  std::vector<std::string> notes;  //what's worth saying of how it went
  bool looking = false;            //only find: nothing's made (TakeBack)
  bool No(const std::string& s) { err = s; return false; }

  bool Concept(const std::string& name, const std::string& under, const std::string& types) {
    if (at.contains(name)) { return No(name + " is told of twice"); }
    const std::string key = Key(name);
    uint32_t up = 0;
    if (!under.empty()) {
      const auto it = at.find(under);
      if (it == at.end()) { return No("it doesn't say what " + under + " is, before saying " + name + " is one"); }
      up = it->second;
      if (tree.IsOne(up)) { return No(under + " is one in particular: nothing is under it"); }
    }
    std::vector<uint32_t> fit;
    for (uint32_t s : tree.SensesOf(key)) {
      const uint32_t n = tree.senses[s].node, p = tree.nodes[n].parent;
      if (tree.nodes[n].name != s || tree.Spell(s) != key || n == up || std::ranges::any_of(at, [&](const auto& x) { return x.second == n; })) { continue; }  //one it means by another name isn't this too
      if (up ? p == up : !p) { fit = {n}; break; }  //just where it's said to be
      if (up && !made.contains(up) && tree.IsAnc(n, up)) { fit.push_back(n); }
      else if (up && p && tree.Depth(p) >= BROAD && tree.IsAnc(up, p) && !tree.IsAnc(up, n)) { fit.push_back(n); }
    }
    if (fit.size() > 1) { return No(key + " could be two concepts here: " + tree.Ref(fit[0]) + " or " + tree.Ref(fit[1])); }
    if (!fit.empty()) { at[name] = fit[0]; return true; }
    if (looking) { return No("there's no " + name + " here"); }
    if (!up) { return No("there's no " + key + " at the root here"); }
    if (!Spelling(key)) { return No("\"" + key + "\" can't be a concept's key"); }
    TypeList tl;
    std::string marks;
    if (!Types(types, tl, marks)) { return false; }
    const uint32_t n = tree.AddNode(key, up, tl, "", err);
    if (!n) { return false; }
    if (!tree.CheckNode(n, err)) { return false; }  //all of it is undone, this too
    tree.nodes[n].sure = {trust.lo, 1};
    if (!Marked(tree.nodes[n].name, marks)) { return false; }
    at[name] = n;
    made.insert(n);
    making.push_back(n);
    return true;
  }
  /* One in particular: found here by what it's called, when it's of a kind that can be (and someone of the talk isn't it, nor anyone's own),
     else met now, known only by what the program says */
  std::vector<uint32_t> met;  //those there weren't
  uint32_t who = 0;           //looking: who sent it
  bool One(const std::string& name, const std::string& under, const std::string& as, const std::string& whose) {
    if (at.contains(name)) { return No(name + " is told of twice"); }
    uint32_t kind = 0, own = 0, word = 0;
    if (!under.empty()) { kind = Told(under); if (!kind) { return false; } if (tree.IsOne(kind) || !IsNoun(kind)) { return No(under + " isn't what one can be a kind of"); } }
    if (!whose.empty()) { own = Told(whose); if (!own) { return false; } if (!tree.IsOne(own)) { return No(whose + " isn't someone"); } own -= ONES; }
    if (!as.empty()) {
      if (!Spelling(as)) { return No("\"" + as + "\" can't be a name"); }
      word = kind && tree.Is(kind, CORE(word)) ? MkTag(MentionOf(as)) : MkTag(as + "*");
      if (!World::IsOneWord(word) && !World::IsName(word)) { return No("\"" + as + "\" can't be a name"); }
    } else if (!own && !kind) { return No("nothing says which " + name + " is"); }
    const bool some = !word && !own;  //someone, the sender not saying who: no one known here
    if (some && looking) {  //who that was: met through the sender alone
      for (uint32_t id = FIRST_THING; id < world.ents.size(); id++) {
        const Entity& e = world.ents[id];
        if (e.hidden || e.name || e.Owner() || e.Kind() != kind || std::ranges::any_of(at, [&](const auto& x) { return x.second == ONES + id; })) { continue; }
        bool any = false, else_ = false;
        for (const Fact& f : world.facts) { if (World::Mentions(f.term, id)) { any = true; else_ |= std::ranges::any_of(f.just, [&](const Just& j) { return j.source != who; }); } }
        if (any && !else_) { at[name] = ONES + id; return true; }
      }
    }
    for (uint32_t id = FIRST_THING; !some && id < world.ents.size(); id++) {
      const Entity& e = world.ents[id];
      if (e.hidden || e.reference || e.as || e.line || e.name != word || e.Owner() != own || id == world.speaker || id == world.listener) { continue; }
      if (kind && e.Kind() && !tree.Is(e.Kind(), kind) && !tree.IsAnc(e.Kind(), kind)) { continue; }
      at[name] = ONES + id;
      return true;
    }
    if (looking) { return No("there's no " + name + " here"); }
    Entity& e = world.New();
    e.name = word;
    e.SetKind(kind);
    if (kind) { e.head = e.noun = NodeWord(kind); }
    if (own) { e.SetOwner(own); }
    at[name] = ONES + e.id;
    met.push_back(e.id);
    return true;
  }
  bool Types(const std::string& s, TypeList& tl, std::string& marks) {
    const size_t p = s.find('(');
    if (p != std::string::npos) { marks = s.substr(p + 1, s.find(')', p) - p - 1); }
    return wtypes.Parse(s.substr(0, p), tl, err);
  }
  bool Marked(uint32_t s, const std::string& marks) {  //casual, feminine: as in the dictionary's text form
    std::stringstream ws(marks);
    for (std::string r; ws >> r;) {
      std::string bad;
      const uint32_t n = tree.Find(r, bad);
      if (!n) { return No("no register or grammatical feature " + r); }
      bool gram = false;
      for (uint32_t a = tree.nodes[n].parent; a && !gram; a = tree.nodes[a].parent) { gram = tree.Name(a) == "grammatical"; }
      (gram ? tree.senses[s].gram : tree.senses[s].reg) = n;
    }
    return true;
  }
  uint32_t Told(const std::string& name) { const auto it = at.find(name); if (it == at.end()) { No("it doesn't say what " + name + " is"); return 0; } return it->second; }

  bool Word(const std::string& name, const std::string& lang, const std::string& word, const std::string& types) {
    const uint32_t n = Told(name);
    if (!n) { return false; }
    if (tree.IsOne(n)) { return No(name + " is one in particular, not a concept"); }
    if (!made.contains(n)) { return true; }  //this mind has its own words for it
    if (!Spelling(word)) { return No("\"" + word + "\" can't be a word"); }
    if (lang.size() < 2 || lang.size() > 3 || !std::ranges::all_of(lang, [](char c) { return c >= 'a' && c <= 'z'; })) { return No("\"" + lang + "\" isn't a language's code"); }
    const int lg = tree.LangId(lang);
    TypeList tl;
    std::string marks;
    if (lg < 0 || !Types(types, tl, marks)) { return false; }
    const uint32_t s = tree.AddSyn(word, n, tl, err, 0, lg);
    return s && tree.CheckSense(s, err) && Marked(s, marks);
  }

  //expects animal|machine, food; topic baseball; property lasts 1h..2h; link tool %1..1; has / needs purpose; slot purpose %1..1: ...
  bool Say(const std::string& name, const std::string& what) {
    const uint32_t n = Told(name);
    if (!n) { return false; }
    if (tree.IsOne(n)) { return No(name + " is one in particular, not a concept"); }
    if (!made.contains(n)) { return true; }  //...and knows what it's like
    const size_t sp = what.find(' ');
    if (sp == std::string::npos) { return No("nothing said of " + name); }
    const std::string kind = what.substr(0, sp), rest = what.substr(sp + 1);
    if (kind == "property") {
      std::string k;
      Prop p;
      return ParseProp(rest, k, p, err) && tree.SetProp(n, k, p, err);
    }
    if (kind == "expects") {
      std::vector<std::vector<uint32_t>> ex;
      std::stringstream ss(rest);
      for (std::string sl; std::getline(ss, sl, ',');) {
        ex.emplace_back();
        std::stringstream os(sl.substr(std::min(sl.size(), sl.find_first_not_of(' '))));
        for (std::string o; std::getline(os, o, '|');) { if (o != "_") { const uint32_t m = Told(o); if (!m || tree.IsOne(m)) { return No("nothing expects " + o); } ex.back().push_back(m); } }
      }
      tree.nodes[n].expect = ex;
      return true;
    }
    const size_t c = rest.find(": "), pc = rest.substr(0, c).find(" %");
    Share share = ALL;
    if (pc != std::string::npos && !Share::Parse(rest.substr(pc + 2, c == std::string::npos ? c : c - pc - 2), share)) { return No("a bad share: " + rest); }
    const uint32_t m = Told(rest.substr(0, std::min(pc, c)));
    if (!m) { return false; }
    if (tree.IsOne(m)) { return No("a concept can't rest on one in particular"); }
    if (m == n) { return No(name + " can't be told of by itself"); }
    const Sure sure{trust.lo, 1};
    if (kind == "topic") { tree.nodes[n].rel.push_back(m); return true; }
    if (kind == "link") { if (tree.IsAnc(m, n)) { return No(name + " can't be a kind of one of its own kinds"); } tree.SetLink(n, m, share, sure); return true; }
    if (kind == "has" || kind == "needs") { tree.DeclareSlot(n, m, kind == "needs"); return true; }
    if (kind == "slot" && c != std::string::npos) {
      const uint32_t v = Means(rest.substr(c + 2));
      if (v && TermStr(v).contains('@')) { return No("a concept can't rest on one in particular"); }
      if (v) { tree.FillSlot(n, m, v, sure, share); }
      return v != 0;
    }
    return No("\"" + kind + "\" isn't something said of a concept");
  }

  /******************** WHAT'S TOLD ***********************/
  static uint32_t Plain(uint32_t t) {  //without its probably
    const Term x = terms.Get(t);
    if (x.k != TK::App) { return t; }
    if (x.args.size() == 2 && World::NodeOf(x.args[0]) == CORE(probably)) { return Plain(x.args[1]); }
    if (x.args.size() == 2 && World::IsTagSym(x.args[0])) { return MkApp(x.args[0], {Plain(x.args[1])}); }
    return t;
  }
  //Is it a statement of kinds: something one mind can tell another, meaning the same to both? "" or why not
  static std::string Tellable(uint32_t t) {
    const std::string h = IsApp(t) ? World::Name(World::Head(t)) : "";
    if (h == "QUESTION" || h == "COMMAND" || h == "VOCATIVE" || h.empty()) { return "only what's so can be told, not asked or ordered"; }
    std::vector<uint32_t> ns;
    Concepts(t, ns);
    for (uint32_t n : ns) { if (n == CORE(me) || n == CORE(you)) { return "who I and you are isn't the same to both"; } }
    return "";
  }
  //How sure the mind already is that t isn't so, by what it was told of just that and what the dictionary says; clash: only
  //by what else the kind is (a dog is a tool: a doubt, to ask about)
  static float Against(uint32_t t, bool& clash, bool byref = false) {
    bool neg = false;
    const uint32_t pos = World::Positive(CanonTerm(Plain(t)), neg);
    for (const Fact& f : world.facts) { if (f.term == pos) { return neg ? f.sure.lo : 1 - f.sure.hi; } }
    const World::Prior p = World::Known(pos, byref);
    clash = p.clash && !neg;
    return clash ? 0 : neg ? p.sup : p.opp;
  }
};
