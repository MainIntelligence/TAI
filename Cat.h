#pragma once
#include <cctype>
#include <map>
#include <string>
#include <tuple>
#include <vector>
#include "Sym.h"

/******************** CATEGORIES ***********************/
/* A category says how a word combines with its neighbours (categorial grammar):
     atoms   S (statement), Sq (question), NP (complete thing), N (bare noun), ADJ, PP, CONJ, INTJ,
             Sto / Sing / Sen (verb phrase after "to" / -ing form / participle)
     X/Y     takes a Y on its right and gives X      (love: (S\NP)/NP)
     X\Y     takes a Y on its left and gives X
   Categories are stored once, so two categories are equal exactly when their IDs are equal. */
struct Cat {
  uint32_t atom = 0;          //symbol ID when atomic
  uint32_t res = 0, arg = 0;  //category IDs when functional
  bool left = false;          //X\Y
  bool conj = false;          //X[conj]: "and X", waiting for the X on its left. res = X
  bool Atomic() const { return atom != 0; }
  bool IsFunc() const { return atom == 0 && !conj; }
  bool IsMod() const { return IsFunc() && res == arg; }  //X/X or X\X: modifiers keep the head of what they modify
};

struct CatMap {
  std::vector<Cat> cats{Cat{}};
  std::map<std::tuple<uint32_t, uint32_t, uint32_t, bool, bool>, uint32_t> ids;

  uint32_t Make(const Cat& c) {
    auto key = std::make_tuple(c.atom, c.res, c.arg, c.left, c.conj);
    auto it = ids.find(key);
    if (it != ids.end()) { return it->second; }
    cats.push_back(c);
    ids[key] = cats.size() - 1;
    return cats.size() - 1;
  }
  Cat Get(uint32_t id) const { return cats[id]; }
  uint32_t Atom(const std::string& s) { return Make({.atom = syms.Get(s)}); }
  uint32_t Func(uint32_t res, bool left, uint32_t arg) { return Make({.res = res, .arg = arg, .left = left}); }
  uint32_t Conj(uint32_t x) { return Make({.res = x, .conj = true}); }
};

inline CatMap cats;

inline std::string CatStr(uint32_t id) {
  Cat c = cats.Get(id);
  if (c.Atomic()) { return syms.Name(c.atom); }
  if (c.conj) { return CatStr(c.res) + "[conj]"; }
  auto wrap = [](uint32_t x) { return cats.Get(x).IsFunc() ? "(" + CatStr(x) + ")" : CatStr(x); };
  return wrap(c.res) + (c.left ? "\\" : "/") + wrap(c.arg);
}

//Parses "(S\NP)/NP". Slashes are left-associative. Returns 0 on error
struct CatParser {
  const std::string& s;
  size_t p = 0;

  void Skip() { while (p < s.size() && s[p] == ' ') { p++; } }
  uint32_t Prim() {
    Skip();
    if (p < s.size() && s[p] == '(') {
      p++;
      uint32_t c = Full();
      Skip();
      if (!c || p >= s.size() || s[p] != ')') { return 0; }
      p++;
      return c;
    }
    size_t st = p;
    while (p < s.size() && std::isalnum((unsigned char)s[p])) { p++; }
    if (st == p) { return 0; }
    return cats.Atom(s.substr(st, p - st));
  }
  uint32_t Full() {
    uint32_t c = Prim();
    while (c) {
      Skip();
      if (p >= s.size() || (s[p] != '/' && s[p] != '\\')) { return c; }
      bool left = s[p] == '\\';
      p++;
      uint32_t a = Prim();
      if (!a) { return 0; }
      c = cats.Func(c, left, a);
    }
    return 0;
  }
};

inline uint32_t ParseCat(const std::string& s) {
  CatParser cp{s};
  uint32_t c = cp.Full();
  cp.Skip();
  return cp.p == s.size() ? c : 0;
}

//Replaces the final result atom: SwapResult((S\NP)/NP, S, Sing) = (Sing\NP)/NP. Used for -ing and participle forms
inline uint32_t SwapResult(uint32_t c, uint32_t from, uint32_t to) {
  Cat x = cats.Get(c);
  if (x.Atomic()) { return c == from ? to : c; }
  if (!x.IsFunc()) { return c; }
  return cats.Func(SwapResult(x.res, from, to), x.left, x.arg);
}

inline uint32_t CAT_S = cats.Atom("S");
inline uint32_t CAT_SQ = cats.Atom("Sq");
inline uint32_t CAT_NP = cats.Atom("NP");
inline uint32_t CAT_N = cats.Atom("N");
inline uint32_t CAT_CONJ = cats.Atom("CONJ");
inline uint32_t CAT_OPEN = cats.Atom("OPEN");  //so, opening a sentence: So they went home (Parser::Close)
inline uint32_t CAT_SB = cats.Atom("Sb");
inline uint32_t CAT_STO = cats.Atom("Sto");
inline uint32_t CAT_SING = cats.Atom("Sing");
inline uint32_t CAT_SEN = cats.Atom("Sen");
inline uint32_t CAT_SPSS = cats.Atom("Spss");  //a passive participle phrase: baked _ by the sun (Parser.h: after a noun)
inline uint32_t CAT_VP = ParseCat("S\\NP");   //finite verb phrase
inline uint32_t CAT_ADJ = ParseCat("ADJ");  //predicate adjective
inline uint32_t CAT_SGAP = ParseCat("S/NP");  //a statement missing its object: you ate _
inline uint32_t CAT_NPMOD = ParseCat("NP\\NP");  //a noun phrase modifier: of the dog, that ran
inline uint32_t CAT_VPMOD = ParseCat("(S\\NP)\\(S\\NP)");  //a verb phrase modifier: to him, quickly
inline uint32_t CAT_FRONT = cats.Atom("Mf");  //the gap a fronted modifier fills (to whom did you talk): only fronted phrases take it
inline uint32_t CAT_BVP = ParseCat("Sb\\NP");  //bare verb phrase with no subject: a command
inline uint32_t CAT_TRANSPART = ParseCat("(Sen\\NP)/NP");  //a transitive participle: baked, used
inline uint32_t CAT_PASSVP = ParseCat("Spss\\NP");  //its passive: what was baked (the NP) by whoever
inline uint32_t CAT_SINGVP = ParseCat("Sing\\NP");  //an -ing verb phrase (was Parser.h's)
//These are English's directions; types.txt category lines name them in the grammar's (Types.h DIRECTIONS)

/* The slashes the parser's own rules ask (Parser.h CombineItems): true when the argument comes first (\). English's
   are the defaults; types.txt's slash lines set them by grammar.txt's orders (Types.h DIRECTIONS, TypeTable::Load) */
struct SlashDirs {
  bool subj = true;    //a verb's subject: I ran
  bool obj = false;    //its objects, and the side gaps are left on: ate _
  bool post = true;    //modifiers after the verb phrase: ran to him (and the gap a fronted one fills)
  bool pre = false;    //fronted, before the clause it takes: to him I talked, that book I read
  bool pobj = false;   //a preposition's object: to him
  bool rhead = true;   //a relative or noun modifier's head: the apple (that) you ate
  bool avp = false;    //an asked auxiliary's verb phrase: did you + talk
  bool wh = false;     //a question word's clause: whom + did you talk to
  bool conjl = true;   //coordination: X + and X
  bool conjr = false;  //and + X
  bool rise = true;    //a rise (a written ?) after its sentence: is it red? (grammar.txt order asked)
};
inline SlashDirs dirs;

//Verb forms other than finite S: bare, to-infinitive, -ing, participle
inline bool IsVerbForm(uint32_t c) { return c == CAT_SB || c == CAT_STO || c == CAT_SING || c == CAT_SEN || c == CAT_SPSS; }

//Matches a modifier's argument p against category a. A plain S in p also matches one other verb form,
//so one adverb entry modifies "runs", "run", "to run" and "running". form = the verb form S stood for
inline bool MatchCat(uint32_t p, uint32_t a, uint32_t& form) {
  if (p == a) { return true; }
  Cat pc = cats.Get(p), ac = cats.Get(a);
  if (pc.Atomic()) {
    if (p != CAT_S || !IsVerbForm(a) || (form && form != a)) { return false; }
    form = a;
    return true;
  }
  return pc.IsFunc() && ac.IsFunc() && pc.left == ac.left && MatchCat(pc.res, ac.res, form) && MatchCat(pc.arg, ac.arg, form);
}
