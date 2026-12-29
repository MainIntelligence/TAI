#pragma once
#include <functional>
#include <map>
#include <set>
#include <string>
#include <vector>
#include "Tree.h"

/******************** CONSTRUCTIONS ***********************/
/* A form paired with a meaning (todo.txt GRAMMAR LEARNING DESIGN): what a language says as one piece, its meaning not
   made of its words'. One a line (Data/lang/<language>/constructions.txt; Tai::Construct adds one):
       RESULT: PARTS = MEANING (FLAGS)
       statement: il *falloir [v: action] = must(v(_))
     RESULT   what the whole is: statement, question, thing, kind (a noun with no article), quality
     PARTS    words by their base form (est-ce_que: one of several words), * on the one that inflects or that the rest
              hangs on, and slots [name: what fills it]: thing, kind, quality, statement, clause (said with that),
              action (a verb and what follows, no subject)
     MEANING  a term over the slots, concepts by key. An action is given its subject, v(s) or v(_): no one's. # is where
              tense goes when it isn't around the whole
     FLAGS    whole    a not on it denies all of it (he does not have to eat), not what's inside
              read     understood, never said (Speak has its own way)
              a number how likely, as a word type's weight
              as FORM  its * word in this form only (as ING: he is going to eat, but not he goes to eat), or any of several
     An action or clause in a meaning loses its present tense under a modal (must(eat(you)): Parser.h OBLIGATION).
   Read one of two ways:
     a word's sense   the * word takes the other parts on their sides (its category), its template the meaning. A fixed
                      word that's a noun phrase of the language (il) is a thing like any other, to modals and not, that
                      must be that word (ONLY: Parser::Guarded); any other is a category only that word fills (W:to)
     idiom RESULT:    made of words the grammar reads anyway: read so first, and its literal meaning taken for this one
                      (Parser.h IDIOMS), under any tense, not or adverb: il y avait un chien, it was not necessary to eat
   Said by Speak.h Constructed, its * word in the clause's tense, the rest as it stands */
struct Construction {
  struct Part { std::string word, slot, kind; bool head = false; };  //a fixed word, or a slot and its kind
  std::string line, result;
  std::vector<Part> parts;
  uint32_t meaning = 0;  //slots as SlotSym, concepts as @key
  bool idiom = false, whole = false, read = false;
  std::set<std::string> forms;  //its * word's, any if none (as ING)
  float w = 1;
  WordType type;         //what its * word gets, when it isn't an idiom
  const Part& Head() const { for (const Part& p : parts) { if (p.head) { return p; } } return parts[0]; }
};

struct Constructions {
  std::vector<Construction> all;
  std::map<std::string, std::vector<int>> heads;  //* word => those it reads as a sense
  std::set<std::string> fixed;                    //words that fill a category of their own
  bool guarded = false;                           //some fixed word is a noun phrase (ONLY)
  int gen = 0;                                    //changes with every change: what's worked out from them is redone

  /******************** SYMBOLS ***********************/
  static std::string SlotTok(const std::string& name, const std::string& kind) { return "\x01" + name + ":" + kind; }  //a token standing for a slot
  static std::string HeadTok(const std::string& lemma) { return "\x02" + lemma; }  //...for a verb in the present
  static uint32_t SlotSym(const std::string& name) { return MkTag("\x01" + name); }
  static std::string SlotOf(uint32_t t) {  //the slot t stands for, "" if none
    Term x = terms.Get(t);
    if (x.k != TK::Sym || x.s) { return ""; }
    std::string n = syms.Name(x.v);
    return n.starts_with("\x01") ? n.substr(1) : "";
  }
  static uint32_t ConceptOf(uint32_t t) {  //the node @key names, 0 if t isn't one
    Term x = terms.Get(t);
    if (x.k != TK::Sym || x.s) { return 0; }
    std::string n = syms.Name(x.v);
    return n.starts_with("@") ? Core::Find(tree, n.substr(1), "") : 0;
  }
  static uint32_t Map(uint32_t t, const std::function<uint32_t(uint32_t)>& f) {  //t with each symbol f names another for put in
    Term x = terms.Get(t);
    if (x.k == TK::Sym) { uint32_t r = f(t); return r ? r : t; }
    if (x.k == TK::Lam) { return MkLam(x.v, Map(x.args[0], f)); }
    if (x.k != TK::App) { return t; }
    std::vector<uint32_t> a;
    for (int i = 1; i < x.args.size(); i++) { a.push_back(Map(x.args[i], f)); }
    return MkApp(Map(x.args[0], f), a);
  }
  //Its concepts as words of the language read (their keys where it has none)
  static uint32_t Words(uint32_t t) {
    return Map(t, [](uint32_t s) -> uint32_t {
      uint32_t n = ConceptOf(s), w = n ? tree.WordFor(n, language) : 0;
      if (n && !w) { w = tree.nodes[n].name; }
      return w ? SenseWord(w) : 0;
    });
  }

  /******************** READING ONE ***********************/
  static uint32_t CatOf(const std::string& kind) {
    static const std::map<std::string, const char*> atoms = {{"statement", "S"}, {"question", "Sq"}, {"clause", "Sc"}, {"thing", "NP"}, {"kind", "N"}, {"quality", "ADJ"}};
    if (kind == "action") { return CAT_BVP; }
    auto it = atoms.find(kind);
    return it == atoms.end() ? 0 : cats.Atom(it->second);
  }
  static uint32_t WordCat(const std::string& w) { return cats.Atom("W:" + w); }
  static bool IsWordCat(uint32_t c) { return !cats.Get(c).IsFunc() && CatStr(c).starts_with("W:"); }  //filled by that word alone, never left out
  static bool Noun(const std::string& w) {  //is w a noun phrase of the language by itself (il, it)?
    for (uint32_t s : tree.WordSenses(w, language)) { for (auto [ti, x] : tree.senses[s].types) { if (wtypes.types[ti].cls == "pronoun") { return true; } } }
    return false;
  }
  static bool Fail(std::string& err, const std::string& e) { err = e; return false; }
  bool Parse(const std::string& full, Construction& c, std::string& err) const {
    std::string s = full;
    c.line = full;
    if (s.starts_with("idiom ")) { c.idiom = true; s = s.substr(6); }
    size_t col = s.find(':'), eq = s.rfind(" = ");
    if (col == std::string::npos || eq == std::string::npos || eq < col) { return Fail(err, "needs RESULT: PARTS = MEANING"); }
    c.result = SplitTrim(s.substr(0, col), ' ').empty() ? "" : SplitTrim(s.substr(0, col), ' ')[0];
    if (!CatOf(c.result)) { return Fail(err, "no result " + c.result); }
    std::string ps = s.substr(col + 1, eq - col - 1), m = s.substr(eq + 3);
    std::set<std::string> slots;
    for (size_t i = 0; i < ps.size();) {
      if (ps[i] == ' ') { i++; continue; }
      Construction::Part p;
      if (ps[i] == '[') {
        size_t e = ps.find(']', i), k = ps.find(':', i);
        if (e == std::string::npos || k == std::string::npos || k > e) { return Fail(err, "a slot is [name: kind]"); }
        std::vector<std::string> n = SplitTrim(ps.substr(i + 1, k - i - 1), ' '), kd = SplitTrim(ps.substr(k + 1, e - k - 1), ' ');
        if (n.size() != 1 || kd.size() != 1 || !CatOf(kd[0])) { return Fail(err, "can't read slot " + ps.substr(i, e - i + 1)); }
        p.slot = n[0];
        p.kind = kd[0];
        if (!slots.insert(p.slot).second) { return Fail(err, "two slots " + p.slot); }
        i = e + 1;
      } else {
        size_t e = std::min(ps.find(' ', i), ps.size());
        p.word = ps.substr(i, e - i);
        if (p.word.starts_with("*")) { p.head = true; p.word = p.word.substr(1); }
        std::ranges::replace(p.word, '_', ' ');
        i = e;
      }
      c.parts.push_back(p);
    }
    if (std::ranges::count_if(c.parts, [](const Construction::Part& p) { return p.head && !p.word.empty(); }) != 1) { return Fail(err, "needs one * word"); }
    while (!m.empty() && m.back() == ' ') { m.pop_back(); }
    if (size_t f = m.rfind(" ("); f != std::string::npos && m.ends_with(")")) {  //(whole, 0.5)
      for (const std::string& x : SplitTrim(m.substr(f + 2, m.size() - f - 3), ',')) {
        if (x == "whole") { c.whole = true; }
        else if (x == "read") { c.read = true; }
        else if (x.starts_with("as ")) { for (const std::string& f : SplitTrim(x.substr(3), ' ')) { c.forms.insert(f); } }
        else if (float w = std::atof(x.c_str()); w > 0) { c.w = w; }
        else { return Fail(err, "no flag " + x); }
      }
      m = m.substr(0, f);
    }
    uint32_t t = ParseTemplate(m);
    if (!t) { return Fail(err, "can't read meaning " + m); }
    bool ok = true;
    c.meaning = Map(t, [&](uint32_t x) -> uint32_t {
      uint32_t v = terms.Get(x).v;
      std::string n = syms.Name(v);
      if (v == HASH || n == "_" || std::ranges::all_of(n, [](unsigned char h) { return std::isupper(h); })) { return 0; }
      if (slots.contains(n)) { return SlotSym(n); }
      if (!Core::Find(tree, n, "")) { ok = Fail(err, "no concept " + n); }
      return MkTag("@" + n);
    });
    return ok;
  }
  //What the * word is as a sense: the other parts on their sides, nearest first, and the meaning over them
  void Compile(Construction& c) {
    int at = 0;
    while (!c.parts[at].head) { at++; }
    std::map<int, uint32_t> var;
    uint32_t cat = CatOf(c.result), body = c.meaning;
    std::string ms = c.result == "quality" ? "adjective" : c.result == "thing" || c.result == "kind" ? "determiner" : c.result == "question" ? "question" : "aux";
    auto call = [&](const char* tag, uint32_t x) { return MkApp(MkTag(tag), {x}); };
    if (c.whole) { body = call("WHOLE", body); }
    if (!HasHash(body)) { body = MkApp(MkSym(HASH), {body}); }
    std::map<std::string, uint32_t> slot;
    for (int i = 0; i < c.parts.size(); i++) { if (i != at) { var[i] = FreshVar(); if (!c.parts[i].slot.empty()) { slot[c.parts[i].slot] = var[i]; } } }
    body = Map(body, [&](uint32_t s) -> uint32_t { std::string n = SlotOf(s); return n.empty() ? 0 : MkVar(slot[n]); });
    auto take = [&](int i, bool left) {
      const Construction::Part& p = c.parts[i];
      uint32_t ac = p.word.empty() ? CatOf(p.kind) : 0;
      if (!ac && left && c.result == "statement" && Noun(p.word)) {
        ac = CAT_NP;
        guarded = true;
        body = MkApp(MkTag("ONLY"), {MkVar(var[i]), MkTag("=" + p.word), body});
      }
      if (!ac) { ac = WordCat(p.word); fixed.insert(p.word); }
      cat = cats.Func(cat, left, ac);
    };
    for (int i = 0; i < at; i++) { take(i, true); }
    for (int i = (int)c.parts.size() - 1; i > at; i--) { take(i, false); }
    for (int i = 0; i < at; i++) { body = MkLam(var[i], body); }
    for (int i = (int)c.parts.size() - 1; i > at; i--) { body = MkLam(var[i], body); }
    c.type = {ms + ".construction", ms, "", {{cat, body, c.w}}};
  }

  /******************** THE LANGUAGE'S ***********************/
  void Clear() { all.clear(); heads.clear(); fixed.clear(); guarded = false; gen++; }
  bool Add(const std::string& line, std::string& err, bool mirrored = false) {
    Construction c;
    if (!Parse(line, c, err)) { return false; }
    if (c.idiom) {  //read word by word: its words must be ones the language reads
      for (const Construction::Part& p : c.parts) { if (!p.word.empty() && tree.WordSenses(p.word, language).empty()) { return Fail(err, "no word " + p.word + " to read an idiom by"); } }
    }
    if (mirrored) { std::ranges::reverse(c.parts); }
    if (!c.idiom) { Compile(c); heads[c.Head().word].push_back(all.size()); }
    all.push_back(c);
    gen++;
    return true;
  }
  //Those of a file (none is fine: a language needn't have any)
  bool Load(const std::string& path, bool mirrored = false) {
    Clear();
    if (!std::ifstream(path)) { return true; }
    return ForLines(path, [&](const std::string& line, int) {
      std::string err;
      if (Add(line, err, mirrored)) { return true; }
      std::cerr << "constructions: " << err << "\n";
      return false;
    });
  }
  //Has lemma a construction hanging on it whose forms are of a class need fits?
  template <typename F>
  bool Heads(const std::string& lemma, F fits) const {
    auto it = heads.find(lemma);
    return it != heads.end() && std::ranges::any_of(it->second, [&](int i) { return fits(all[i].type.cls); });
  }
};
