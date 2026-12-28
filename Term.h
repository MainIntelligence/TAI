#pragma once
#include <iterator>
#include <unordered_map>
#include <algorithm>
#include <deque>
#include <functional>
#include <iostream>
#include <unordered_set>
#include <cctype>
#include <map>
#include <string>
#include <tuple>
#include <vector>
#include "Sym.h"

/******************** TERMS ***********************/
/* Functional forms are terms, built from symbol IDs:
     Sym  a word or tag              love, PAST   (words also carry their sense ID: which "bat" it is)
     App  function applied to args   love(I, my(girlfriend)), very(big)(dog)
     Var  a variable                 _3
     Lam  \v.body, a function still waiting for an argument (only appears mid-parse)
   Every term is stored once (hash-consed), so equal meanings share one ID. ID 0 = none */
enum struct TK : uint8_t { Sym, Var, Lam, App };

#ifdef TERM_CHECKED
constexpr bool TERM_CHECK = true;
#else
constexpr bool TERM_CHECK = false;
#endif
struct Term {
  TK k = TK::Sym;
  uint32_t v = 0;              //Sym: symbol ID, Var/Lam: variable number
  uint32_t s = 0;              //Sym of a known word: its sense ID in the type tree (0 = tag or unknown word)
  std::vector<uint32_t> args;  //Lam: {body}, App: {function, arg1, arg2, ...}
};

struct TermMap {
  std::deque<Term> terms = std::deque<Term>(1);  //a deque: what Get gives stays where it is while more are made
  //std::map<std::tuple<TK, uint32_t, uint32_t, std::vector<uint32_t>>, uint32_t> ids;
  struct Same {  //the terms are their own keys: found by what's in them
    using is_transparent = void;
    const std::deque<Term>* of;
    static size_t Of(TK k, uint32_t v, uint32_t s, const std::vector<uint32_t>& args) {
      size_t h = ((size_t)k * 31 + v) * 0x9E3779B97F4A7C15ull + s;
      for (uint32_t a : args) { h = (h ^ (h >> 29) ^ a) * 0xBF58476D1CE4E5B9ull; }
      return h ^ (h >> 32);
    }
    size_t operator()(uint32_t i) const { const Term& t = (*of)[i]; return Of(t.k, t.v, t.s, t.args); }
    size_t operator()(const Term& t) const { return Of(t.k, t.v, t.s, t.args); }
    static bool Eq(const Term& a, const Term& b) { return a.k == b.k && a.v == b.v && a.s == b.s && a.args == b.args; }
    bool operator()(uint32_t a, uint32_t b) const { return a == b; }
    bool operator()(const Term& a, uint32_t b) const { return Eq(a, (*of)[b]); }
    bool operator()(uint32_t a, const Term& b) const { return Eq((*of)[a], b); }
  };
  std::unordered_set<uint32_t, Same, Same> ids{1024, Same{&terms}, Same{&terms}};
  TermMap() {}
  TermMap(const TermMap&) = delete;  //ids look into terms
  uint32_t nextvar = 1;

  uint32_t Make(TK k, uint32_t v, std::vector<uint32_t> args, uint32_t s = 0) {
    Term x{k, v, s, std::move(args)};
    auto it = ids.find(x);
    if (it != ids.end()) { return *it; }
    terms.push_back(std::move(x));
    ids.insert(terms.size() - 1);
    return terms.size() - 1;
  }
  //const Term& Get(uint32_t id) const { return terms[id]; }  //stays good: terms are never moved
  const Term& Get(uint32_t id) const {  //stays good until what it's from is let go (Scratch)
    if constexpr (TERM_CHECK) { if (id >= terms.size() || dead.contains(id)) { std::cerr << "term " << id << " was let go, and is used\n"; std::abort(); } }
    return terms[id];
  }

  /******************** LETTING TERMS GO ***********************/
  /* Reading tries far more than it keeps: a window of 36 words makes 150,000 terms, its answer is a few dozen. Kept, they were
     nearly all the memory a mind took. So what's tried is scratch: terms made since a mark (at) are let go once the answer is
     known (Scratch), all but what the answer (kept) and what remembers terms by itself (holders) still say. Those move down
     to fill the gap, in the order they were made: a term's parts are always older than it, so one pass does it.
     A holder calls what it's given on each term it remembers and puts back what that returns: once to say it's wanted, once
     to learn where it went.
     What's only worked out by term (Norm) forgets what it knew of them (forgets).
     TERM_CHECK (make a copy with -DTERM_CHECKED): nothing moves; what would have gone is marked, and using it aborts */
  using Visit = std::function<uint32_t(uint32_t)>;
  std::vector<std::function<void(const Visit&)>> holders;
  std::vector<std::function<void(uint32_t)>> forgets;  //what's worked out by term, for speed: forgets all of terms at and after (their ids are used again)
  std::unordered_set<uint32_t> dead;  //TERM_CHECK
  void LetGo(uint32_t at, const std::vector<std::vector<uint32_t>*>& kept = {}) {
    const uint32_t n = terms.size();
    if (at >= n) { return; }
    for (const auto& f : forgets) { f(at); }
    std::vector<uint32_t> to(n - at, 0);  //where each goes, 0 nowhere
    const auto all = [&](const Visit& f) {
      for (std::vector<uint32_t>* v : kept) { for (uint32_t& t : *v) { t = f(t); } }
      for (const auto& h : holders) { h(f); }
    };
    all([&](uint32_t t) { if (t >= at) { to[t - at] = 1; } return t; });
    for (uint32_t i = n; i-- > at;) { if (to[i - at]) { for (uint32_t a : terms[i].args) { if (a >= at) { to[a - at] = 1; } } } }
    if constexpr (TERM_CHECK) {
      for (uint32_t i = at; i < n; i++) { if (!to[i - at] && dead.insert(i).second) { ids.erase(i); } }
      return;
    }
    for (uint32_t i = at; i < n; i++) { ids.erase(i); }  //by what it says: before anything moves
    uint32_t next = at;
    for (uint32_t i = at; i < n; i++) {
      if (!to[i - at]) { continue; }
      Term x = std::move(terms[i]);
      for (uint32_t& a : x.args) { if (a >= at) { a = to[a - at]; } }
      terms[next] = std::move(x);
      to[i - at] = next++;
    }
    while (terms.size() > next) { terms.pop_back(); }
    for (uint32_t i = at; i < next; i++) { ids.insert(i); }
    all([&](uint32_t t) { return t < at ? t : to[t - at]; });
  }
};

inline TermMap terms;
/* What's made while it lives is let go when it ends (or is left: Interrupt.h), all but what Keep names. Only round what
   gives back terms by Keep alone: nothing else made inside may be remembered outside, but by a holder */
struct Scratch {
  uint32_t at = terms.terms.size();
  std::vector<std::vector<uint32_t>*> kept;
  Scratch() = default;
  Scratch(const Scratch&) = delete;
  void Keep(std::vector<uint32_t>& v) { kept.push_back(&v); }
  void End() { if (at != UINT32_MAX) { terms.LetGo(at, kept); } at = UINT32_MAX; }
  ~Scratch() { End(); }
};
//A map from terms kept for speed (forgets): its value a term too (both)
template <class M> void ForgetFrom(M& m, uint32_t at, bool both = false) { std::erase_if(m, [&](const auto& kv) { if constexpr (std::is_same_v<typename M::mapped_type, uint32_t>) { if (both && kv.second >= at) { return true; } } return kv.first >= at; }); }
//A map from terms, as a holder: its keys and (both) its values
template <class M> void HoldKeys(M& m, const TermMap::Visit& f, bool both) {
  M to;
  for (const auto& [k, v] : m) { const uint32_t a = f(k); to[a] = both ? (typename M::mapped_type)f((uint32_t)v) : v; }
  m = std::move(to);
}
inline std::string stressMark;  //written stress around a word (grammar.txt stress: *dog*), set when the grammar loads: Token.h, Flavor.h SpokenWords
inline uint32_t DOLLAR = syms.Get("$");  //template placeholder for the word itself
inline uint32_t HASH = syms.Get("#");    //template placeholder for where inflection tags go

inline uint32_t MkSym(uint32_t s) { return terms.Make(TK::Sym, s, {}); }
inline uint32_t MkTag(const std::string& name) { return MkSym(syms.Get(name)); }  //PAST, QUESTION
inline bool IsApp(uint32_t t) { return terms.Get(t).k == TK::App; }  //f(x)
inline bool IsApp(uint32_t t, int n) { const Term& x = terms.Get(t); return x.k == TK::App && (int)x.args.size() == n + 1; }  //...of so many
inline uint32_t MkWord(uint32_t s, uint32_t sense) { return terms.Make(TK::Sym, s, {}, sense); }
inline uint32_t MkVar(uint32_t v) { return terms.Make(TK::Var, v, {}); }
inline uint32_t MkLam(uint32_t v, uint32_t body) { return terms.Make(TK::Lam, v, {body}); }
inline uint32_t MkApp(uint32_t f, std::vector<uint32_t> a) { a.insert(a.begin(), f); return terms.Make(TK::App, 0, std::move(a)); }
inline uint32_t FreshVar() { return terms.nextvar++; }

/******************** SECOND REFERENTS ***********************/
/* The girl that the girl loves: two girls, and the clause has to say which one is whose. The one the clause is about keeps
   the word as it is; any other called the same is girl₂ (then girl₃): another term with the same sense, so what goes by
   concepts sees a girl, and what compares terms sees someone else. Made where a relative clause is put on its noun
   (relate, Parser.h), only when both are called the same */
inline std::unordered_map<uint32_t, uint32_t> firstOf;  //girl₂: girl, girl₃: girl
inline std::unordered_map<uint32_t, uint32_t> nextOf;   //girl: girl₂, girl₂: girl₃
inline const bool HOLD_SECONDS = (terms.holders.push_back([](const TermMap::Visit& f) { HoldKeys(firstOf, f, true); HoldKeys(nextOf, f, true); }), true);  //LETTING TERMS GO
inline uint32_t First(uint32_t leaf) { if (firstOf.empty()) { return leaf; } auto it = firstOf.find(leaf); return it == firstOf.end() ? leaf : it->second; }
inline uint32_t Another(uint32_t leaf) {
  if (auto it = nextOf.find(leaf); it != nextOf.end()) { return it->second; }
  static const char* const NTH[] = {"₂", "₃", "₄", "₅", "₆", "₇", "₈", "₉"};
  const uint32_t first = First(leaf), v = terms.Get(first).v, s = terms.Get(first).s;
  size_t n = 0;
  for (uint32_t k = first; k != leaf; k = nextOf[k]) { n++; }
  if (n >= std::size(NTH)) { return leaf; }
  const uint32_t t = MkWord(syms.Get(syms.Name(v) + NTH[n]), s);
  firstOf[t] = first;
  return nextOf[leaf] = t;
}
inline uint32_t AsMany(uint32_t leaf, uint32_t like) { std::vector<uint32_t> k; for (uint32_t f = First(like); f != like; f = nextOf[f]) { leaf = Another(leaf); } return leaf; }  //leaf, as far on as like is
inline bool HasOther(uint32_t t) {
  if (firstOf.empty()) { return false; }
  const Term& x = terms.Get(t);
  if (x.k == TK::Sym) { return firstOf.contains(t); }
  return std::ranges::any_of(x.args, HasOther);
}
template<class F> uint32_t EachLeaf(uint32_t t, const F& f) {
  const Term& x = terms.Get(t);
  if (x.k == TK::Sym) { return f(t); }
  if (x.k == TK::Var) { return t; }
  if (x.k == TK::Lam) { return MkLam(x.v, EachLeaf(x.args[0], f)); }
  std::vector<uint32_t> a;
  for (uint32_t k : x.args) { a.push_back(EachLeaf(k, f)); }
  return MkApp(a[0], std::vector<uint32_t>(a.begin() + 1, a.end()));
}
inline uint32_t Firsts(uint32_t t) { return HasOther(t) ? EachLeaf(t, First) : t; }  //who's who no longer told: once each is a referent
inline uint32_t (*relate)(uint32_t lam, uint32_t arg) = nullptr;  //a relative and its clause, about to be put on arg

/******************** REDUCTION ***********************/
inline bool FreeIn(uint32_t v, uint32_t t) {
  Term x = terms.Get(t);
  if (x.k == TK::Var) { return x.v == v; }
  if (x.k == TK::Lam) { return x.v != v && FreeIn(v, x.args[0]); }
  for (uint32_t a : x.args) { if (FreeIn(v, a)) { return true; } }
  return false;
}

//t[v := r]. No capture check needed: every argument passed in the parser is a closed term,
//and every lexical template is instantiated with fresh variables
inline uint32_t Subst(uint32_t t, uint32_t v, uint32_t r) {
  Term x = terms.Get(t);
  switch (x.k) {
    case TK::Sym: return t;
    case TK::Var: return x.v == v ? r : t;
    case TK::Lam: return x.v == v ? t : MkLam(x.v, Subst(x.args[0], v, r));
    case TK::App: {
      std::vector<uint32_t> a;
      for (int i = 1; i < x.args.size(); i++) { a.push_back(Subst(x.args[i], v, r)); }
      return MkApp(Subst(x.args[0], v, r), a);
    }
  }
  return t;
}

//Normal form: beta-reduce (\v.b)(a) => b[v:=a], and eta-reduce \v.f(v) => f so "\n.big(n)" prints as "big"
/* Terms are made once and never change (TermMap: the same term is the same id), so a term's normal form is too:
   kept by id (normOf, 0 not yet), the parser asks for the same ones over and over */
inline std::vector<uint32_t> normOf;
inline std::vector<uint32_t> normLater;  //those whose normal form was made after them: forgotten with it (LETTING TERMS GO)
inline const bool FORGET_NORM = (terms.forgets.push_back([](uint32_t at) {
  if (normOf.size() > at) { normOf.resize(at); }
  std::erase_if(normLater, [&](uint32_t t) { if (t < at && normOf[t] >= at) { normOf[t] = 0; } return t >= at || !normOf[t]; });
}), true);
inline uint32_t NormOnce(uint32_t t);
inline uint32_t Norm(uint32_t t) {
  if (t < normOf.size() && normOf[t]) { return normOf[t]; }
  uint32_t r = NormOnce(t);
  if (t >= normOf.size()) { normOf.resize(t + t / 2 + 1024, 0); }
  normOf[t] = r;
  if (r > t) { normLater.push_back(t); }
  return r;
}
inline uint32_t NormOnce(uint32_t t) {
  Term x = terms.Get(t);
  if (x.k == TK::Lam) {
    uint32_t b = Norm(x.args[0]);
    Term bt = terms.Get(b);
    if (bt.k == TK::App && bt.args.size() == 2 && bt.args[1] == MkVar(x.v) && !FreeIn(x.v, bt.args[0])) { return bt.args[0]; }
    return MkLam(x.v, b);
  }
  if (x.k != TK::App) { return t; }
  uint32_t f = Norm(x.args[0]);
  std::vector<uint32_t> rest;
  for (int i = 1; i < x.args.size(); i++) { rest.push_back(Norm(x.args[i])); }
  int used = 0;
  while (used < rest.size() && terms.Get(f).k == TK::Lam) {
    Term ft = terms.Get(f);
    f = Norm(Subst(relate ? relate(f, rest[used]) : ft.args[0], ft.v, rest[used]));
    used++;
  }
  if (used > 0 && used == rest.size()) { return f; }
  rest.erase(rest.begin(), rest.begin() + used);
  return MkApp(f, rest);  //zero-arg calls like wow() stay calls
}

//holes: print missing arguments as "_" and hide the lambdas (say(_, hello) instead of \_1.say(_1, hello))
inline std::string TermStr(uint32_t t, bool holes = false) {
  Term x = terms.Get(t);
  switch (x.k) {
    case TK::Sym: return syms.Name(x.v);
    case TK::Var: return holes ? "_" : "_" + std::to_string(x.v);
    case TK::Lam: return (holes ? "" : "\\_" + std::to_string(x.v) + ".") + TermStr(x.args[0], holes);
    case TK::App: {
      std::string s = TermStr(x.args[0], holes) + "(";
      for (int i = 1; i < x.args.size(); i++) { s += (i > 1 ? ", " : "") + TermStr(x.args[i], holes); }
      return s + ")";
    }
  }
  return "";
}

/******************** TEMPLATES ***********************/
/* Templates give a word type's meaning, e.g. transitive actions: \o.\s.$(s, o)
     $       the word itself (its lemma)
     \x.     a variable waiting for an argument (in the order the category takes them)
     #(...)  where inflection tags go. Without #, tags wrap the body under the lambdas
   Any other name is a symbol (QUESTION, PROGRESSIVE, you). */
struct TParser {
  const std::string& s;
  size_t p = 0;
  bool bad = false;
  std::vector<std::pair<std::string, uint32_t>> scope;
  uint32_t nvar = 0;

  void Skip() { while (p < s.size() && std::isspace((unsigned char)s[p])) { p++; } }
  bool Eat(char c) { Skip(); if (p < s.size() && s[p] == c) { p++; return true; } return false; }
  std::string Ident() {
    Skip();
    size_t st = p;
    while (p < s.size() && (std::isalnum((unsigned char)s[p]) || s[p] == '_' || s[p] == '~' || s[p] == '\'')) { p++; }
    return s.substr(st, p - st);
  }
  uint32_t Expr() {
    if (Eat('\\')) {
      std::string n = Ident();
      if (n.empty() || !Eat('.')) { bad = true; return 0; }
      uint32_t v = ++nvar;
      scope.push_back({n, v});
      uint32_t b = Expr();
      scope.pop_back();
      return b ? MkLam(v, b) : 0;
    }
    uint32_t a = Atom();
    while (a && Eat('(')) {
      std::vector<uint32_t> args;
      if (!Eat(')')) {
        do {
          uint32_t x = Expr();
          if (!x) { return 0; }
          args.push_back(x);
        } while (Eat(','));
        if (!Eat(')')) { bad = true; return 0; }
      }
      a = MkApp(a, args);
    }
    return a;
  }
  uint32_t Atom() {
    if (Eat('(')) {
      uint32_t x = Expr();
      if (!Eat(')')) { bad = true; return 0; }
      return x;
    }
    if (Eat('$')) { return MkSym(DOLLAR); }
    if (Eat('#')) { return MkSym(HASH); }
    std::string n = Ident();
    if (n.empty()) { bad = true; return 0; }
    for (int i = (int)scope.size() - 1; i >= 0; i--) {
      if (scope[i].first == n) { return MkVar(scope[i].second); }
    }
    return MkSym(syms.Get(n));
  }
};

inline uint32_t ParseTemplate(const std::string& s) {
  TParser tp{s};
  uint32_t t = tp.Expr();
  tp.Skip();
  return (tp.bad || tp.p != s.size()) ? 0 : t;
}

inline bool HasHash(uint32_t t) {
  Term x = terms.Get(t);
  if (x.k == TK::Sym) { return x.v == HASH; }
  for (uint32_t a : x.args) { if (HasHash(a)) { return true; } }
  return false;
}

//Tags apply innermost first: {PRESENT} around x => PRESENT(x)
inline uint32_t Wrap(uint32_t x, const std::vector<uint32_t>& tags) {
  for (uint32_t tg : tags) { x = MkApp(MkSym(tg), {x}); }
  return x;
}

inline uint32_t WrapBody(uint32_t t, const std::vector<uint32_t>& tags) {
  Term x = terms.Get(t);
  if (x.k == TK::Lam) { return MkLam(x.v, WrapBody(x.args[0], tags)); }
  return Wrap(t, tags);
}

inline uint32_t Inst(uint32_t t, std::map<uint32_t, uint32_t>& ren, uint32_t word, uint32_t sense, const std::vector<uint32_t>& tags) {
  Term x = terms.Get(t);
  switch (x.k) {
    case TK::Sym: return x.v == DOLLAR ? MkWord(word, sense) : t;
    case TK::Var: return MkVar(ren[x.v]);
    case TK::Lam: {
      uint32_t nv = FreshVar();
      ren[x.v] = nv;
      return MkLam(nv, Inst(x.args[0], ren, word, sense, tags));
    }
    case TK::App: {
      Term f = terms.Get(x.args[0]);
      if (f.k == TK::Sym && f.v == HASH && x.args.size() == 2) { return Wrap(Inst(x.args[1], ren, word, sense, tags), tags); }
      std::vector<uint32_t> a;
      for (int i = 1; i < x.args.size(); i++) { a.push_back(Inst(x.args[i], ren, word, sense, tags)); }
      return MkApp(Inst(x.args[0], ren, word, sense, tags), a);
    }
  }
  return t;
}

//Builds a word's meaning from its type's template, with fresh variables and its inflection tags.
//sense: which meaning of the word (type tree sense ID), 0 for unknown words
inline uint32_t Instantiate(uint32_t tmpl, uint32_t word, uint32_t sense, const std::vector<uint32_t>& tags) {
  std::map<uint32_t, uint32_t> ren;
  uint32_t t = Inst(tmpl, ren, word, sense, tags);
  if (!HasHash(tmpl) && !tags.empty()) { t = WrapBody(t, tags); }
  return Norm(t);
}
