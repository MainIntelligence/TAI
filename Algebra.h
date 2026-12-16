#pragma once
#include <algorithm>
#include <functional>
#include <map>
#include <set>
#include <string>
#include <vector>
#include "Notation.h"
#include "Rewrite.h"

/******************** ALGEBRA ***********************/
/* Algebras taught, not built in (the user's choice, 2026-12-15): what an operation does on a structure, and which
   laws it obeys, are told as equations, and those decide how expressions are rewritten.
     definitions   (a₁ … aₙ) + (b₁ … bₙ) = (a₁ + b₁ … aₙ + bₙ)      a structure's operation by its parts, any size
                   k(a₁ … aₙ) = (ka₁ … kaₙ)                          (Notation.h FAMILIES, Match: a's parts bound)
                   (a₁ … aₙ)·(b₁ … bₙ) = a₁b₁ + … + aₙbₙ             the answer needn't be a structure
                   [a_{ij}]·[b_{jk}] = [Σ_j a_{ij}b_{jk}]            by general entries (sizes from the match)
                   \avg{a₁, …, aₙ} = (a₁ + … + aₙ)/n                 a command taking any number of expressions
     laws          x ⊕ y = y ⊕ x                commutative: operands put in one order
                   (x ⊕ y) ⊕ z = x ⊕ (y ⊕ z)    associative: nesting dropped
                   x ⊕ e = x                    e an identity: dropped
                   x ⊕ x = x                    idempotent: repeats dropped
                   x ⊗ z = z                    z absorbs: the whole is z
                   x ⊗ (y ⊕ z) = x⊗y ⊕ x⊗z      ⊗ distributes over ⊕: multiplied out
                   anything else                a rule, used from its bigger side to its smaller
   A law's letters may be told a kind (let u and v be vectors: u + v = v + u holds of vectors), else it's of
   anything. A definition's plain letters stand for numbers (k above), its indexed ones for parts (aᵢ).
   //Normal form (Norm): parts first; numbers by Poly (Math.h numberForm: fractions, letters, function values; what
   //it can't take apart is one atom); then a definition (rewritten and normalized again); then the operation's laws.
   Normal form (Norm): the engine's (Rewrite.h): told definitions unfolded, then every rule by ordered rewriting;
   numbers by Data/algebra.txt's rules like everything else.
   Letters of a kind with a shape (u: a vector) are a general one of it in proofs (Generic: u = (u₁ … uₙ)), so a
   law about all vectors is proved by their parts (u + v = v + u since uᵢ + vᵢ = vᵢ + uᵢ).
   //PROBLEM: a sum's terms don't move across sums (Σ_k (Σ_j a_{ij}b_{jk}) c_{kl} vs Σ_j a_{ij} Σ_k b_{jk}c_{kl}), so
   //  matrix products don't associate yet; same-ranged sums are merged (Σ f + Σ g = Σ (f + g))
   Canon puts expressions equal but for bound names in one form: indices renamed by position, nested finite sums
   with independent ranges put in one order (so (AB)C = A(BC) is proved by swapping two sums)
   PROBLEM: sums whose ranges depend on each other (Σ_{i≤n} Σ_{j≤i}) aren't reordered (that's a change of range)
   PROBLEM: equal-size laws (x ⊕ y = y ⊕ x is one; a rule like (x ⊕ y) ⊗ z = (x ⊗ z) ⊕ (y ⊗ z) another) have
     no direction to rewrite in, unless they're one of the properties above */
struct Law {
  enum Kind { COMM, ASSOC, UNIT, IDEM, ZERO, DIST, RULE } k = RULE;
  std::string op, over;  //the operation; DIST: what it distributes over
  Ex lhs, rhs, el;       //RULE: lhs => rhs; UNIT, ZERO: the element; DIST, ASSOC: lhs => rhs too
  std::set<std::string> metas;
  bool left = true;      //UNIT: e ⊕ x (left) or x ⊕ e; DIST: x ⊗ (y ⊕ z) (left) or (y ⊕ z) ⊗ x
  std::string Name() const {
    static const char* n[] = {"commutative", "associative", "an identity", "idempotent", "absorbing", "distributive", "a rule"};
    return n[k];
  }
};
inline std::vector<Law> laws;
//inline std::function<bool(const Ex&, Ex&)> numberForm;  //a number's normal form, written (Math.h: Eval, FromPoly) (retired with NormOld)
inline std::vector<std::string> normWhy;               //what Norm used, for a proof's reasons

inline int ExSize(const Ex& e) { int n = 1; for (const Ex& x : e.a) { n += ExSize(x); } return n; }
inline bool HasMeta(const Ex& e, const std::set<std::string>& metas) {
  if ((e.IsVar() || e.op == "of") && metas.contains(e.name)) { return true; }
  for (const Ex& x : e.a) { if (HasMeta(x, metas)) { return true; } }
  return false;
}
inline bool IsStructure(const Ex& e) {  //made of parts, or a letter of a kind (not a number)
  if (e.op == "vec" || e.op == "mat" || e.op == "row" || e.op == "fam") { return true; }
  if (e.IsVar() && !KindLetter(e.name).empty()) { return true; }
  for (const Ex& x : e.a) { if (IsStructure(x)) { return true; } }
  return false;
}

/******************** LAWS ***********************/
/* Which property an equation told is (x ⊕ y = y ⊕ x: commutative); false if it isn't a law about an operation (its
   letters bare on both sides, the same operation on both). RULE: oriented big to small */
inline bool Classify(const Ex& l0, const Ex& r0, const std::set<std::string>& metas, Law& law) {
  auto meta = [&](const Ex& x) { return x.IsVar() && metas.contains(x.name); };
  auto bin = [](const Ex& x) { return x.a.size() == 2 && !x.IsNum() && !x.IsVar() && x.op != "of" && x.op != "sub" && x.op != "vec" && x.op != "mat" && x.op != "row"; };
  for (int pass = 0; pass < 2; pass++) {
    const Ex& l = pass ? r0 : l0;
    const Ex& r = pass ? l0 : r0;
    law.metas = metas;
    if (!bin(l)) { continue; }
    const Ex &x = l.a[0], &y = l.a[1];
    law.op = l.op;
    if (meta(x) && meta(y) && !(x == y) && r.op == l.op && bin(r) && r.a[0] == y && r.a[1] == x) { law.k = Law::COMM; return true; }
    if (bin(x) && x.op == l.op && meta(x.a[0]) && meta(x.a[1]) && meta(y) && r.op == l.op && bin(r) && r.a[0] == x.a[0] && bin(r.a[1]) && r.a[1].op == l.op && r.a[1].a[0] == x.a[1] && r.a[1].a[1] == y) {
      law.k = Law::ASSOC;
      law.lhs = r;  //x ⊕ (y ⊕ z) => (x ⊕ y) ⊕ z: nested to the left
      law.rhs = l;
      return true;
    }
    if (meta(x) && meta(y) && x == y && r == x) { law.k = Law::IDEM; return true; }
    if (meta(x) && meta(y) && !(x == y) && (r == x || r == y)) {  //x ∘ e = x: the letter that goes is an identity, not a variable
      const Ex& e = r == x ? y : x;
      law.k = Law::UNIT;
      law.el = e;
      law.left = r == y;
      law.metas.erase(e.name);
      return true;
    }
    if (meta(x) && !HasMeta(y, metas) && r == x) { law.k = Law::UNIT; law.el = y; law.left = false; return true; }
    if (meta(y) && !HasMeta(x, metas) && r == y) { law.k = Law::UNIT; law.el = x; law.left = true; return true; }
    if (meta(x) && !HasMeta(y, metas) && r == y) { law.k = Law::ZERO; law.el = y; return true; }
    if (meta(y) && !HasMeta(x, metas) && r == x) { law.k = Law::ZERO; law.el = x; return true; }
    if (meta(x) && bin(y) && meta(y.a[0]) && meta(y.a[1]) && bin(r) && r.op == y.op && r.a[0] == Ex::Op(l.op, {x, y.a[0]}) && r.a[1] == Ex::Op(l.op, {x, y.a[1]})) {
      law.k = Law::DIST; law.over = y.op; law.left = true; law.lhs = l; law.rhs = r;
      return true;
    }
    if (meta(y) && bin(x) && meta(x.a[0]) && meta(x.a[1]) && bin(r) && r.op == x.op && r.a[0] == Ex::Op(l.op, {x.a[0], y}) && r.a[1] == Ex::Op(l.op, {x.a[1], y})) {
      law.k = Law::DIST; law.over = x.op; law.left = false; law.lhs = l; law.rhs = r;
      return true;
    }
  }
  return false;
}
//A rule from an equation that isn't a property: from its bigger side to its smaller; false if they're the same size
inline bool Orient(const Ex& l, const Ex& r, const std::set<std::string>& metas, Law& law) {
  int a = ExSize(l), b = ExSize(r);
  if (a == b) { return false; }
  law.k = Law::RULE;
  law.lhs = a > b ? l : r;
  law.rhs = a > b ? r : l;
  law.op = law.lhs.op;
  law.metas = metas;
  std::set<std::string> in;  //the smaller side's letters must all be the bigger's (x ⊕ 0 = x, not 0 = x ⊕ ...)
  LettersOf(law.rhs, in);
  for (const std::string& m : in) { if (metas.contains(m)) { std::set<std::string> big; LettersOf(law.lhs, big); if (!big.contains(m)) { return false; } } }
  return true;
}

/******************** NORMAL FORM ***********************/
inline std::string Key(const Ex& e) { return WriteEx(e, Style::Ascii); }
//Do x's operands fit the law's letters' kinds (a law told of vectors, for vectors)?
inline bool LawFits(const Law& law, const std::vector<Ex>& xs) {
  for (const std::string& m : law.metas) {
    std::string k = KindLetter(m);
    if (k.empty()) { continue; }
    for (const Ex& x : xs) { std::string xk = ExKind(x); if (!xk.empty() && xk != k) { return false; } }
  }
  return true;
}
inline void Operands(const Ex& e, const std::string& op, std::vector<Ex>& out) {
  if (e.op == op && e.a.size() == 2) { Operands(e.a[0], op, out); Operands(e.a[1], op, out); } else { out.push_back(e); }
}
inline Ex Nest(const std::string& op, const std::vector<Ex>& xs) {
  Ex e = xs[0];
  for (size_t k = 1; k < xs.size(); k++) { e = Ex::Op(op, {e, xs[k]}); }
  return e;
}
inline void Why(const std::string& w) { if (std::ranges::find(normWhy, w) == normWhy.end()) { normWhy.push_back(w); } }
inline std::string OpName(const std::string& op) { const Form* f = notation.Head(op); return f ? f->text : op; }  //+, ⊕
inline bool IsArith(const std::string& op) {
  return op == "+" || op == "−" || op == "·" || op == "/" || op == "^" || op == "neg" || op == "#" || op == "v" || op == "sub" || op == "of" || op == "Σ";
}

inline Ex Norm(const Ex& e, int depth = 0);
//inline Ex NormOld(const Ex& e, int depth = 0);
/*(retired 2026-12-15: the older normal form, by Poly and laws by kind; the engine (Rewrite.h) does all of it now)
//The operation's laws on e (its parts already normal): multiplied out, rules, then its operands' order and repeats
inline bool ByLaws(const Ex& e, Ex& out, int depth) {
  if (e.a.size() != 2) { return false; }
  for (const Law& law : laws) {  //distributive, rules: rewrite and normalize again
    if (law.op != e.op || (law.k != Law::DIST && law.k != Law::RULE)) { continue; }
    Binding b;
    b.any = true;
    if (!Match(law.lhs, e, law.metas, b) || !LawFits(law, e.a)) { continue; }
    Why(law.k == Law::DIST ? "the distributivity of " + OpName(law.op) + " over " + OpName(law.over) : "the rule " + WriteEx(law.lhs, Style::Text) + " = " + WriteEx(law.rhs, Style::Text));
    out = NormOld(Inst(law.rhs, law.metas, b), depth + 1);
    return true;
  }
  bool comm = false, assoc = false, idem = false;
  std::vector<Ex> units, zeros;
  for (const Law& law : laws) {
    if (law.op != e.op || !LawFits(law, e.a)) { continue; }
    if (law.k == Law::COMM) { comm = true; }
    if (law.k == Law::ASSOC) { assoc = true; }
    if (law.k == Law::IDEM) { idem = true; }
    if (law.k == Law::UNIT) { units.push_back(NormOld(law.el, depth + 1)); }
    if (law.k == Law::ZERO) { zeros.push_back(NormOld(law.el, depth + 1)); }
  }
  if (!comm && !assoc && !idem && units.empty() && zeros.empty()) { return false; }
  std::vector<Ex> xs;
  if (assoc) { Operands(e, e.op, xs); } else { xs = e.a; }
  std::vector<Ex> ys;
  for (const Ex& x : xs) {
    if (std::ranges::find(zeros, x) != zeros.end()) { Why("the absorbing " + WriteEx(x, Style::Text) + " of " + OpName(e.op)); out = x; return true; }
    if (std::ranges::find(units, x) != units.end() && xs.size() > 1) { Why("the identity " + WriteEx(x, Style::Text) + " of " + OpName(e.op)); continue; }
    ys.push_back(x);
  }
  if (ys.empty()) { ys.push_back(units[0]); }
  if (comm) {
    std::vector<Ex> before = ys;
    std::ranges::stable_sort(ys, [](const Ex& a, const Ex& b) { return Key(a) < Key(b); });
    if (!(before == ys)) { Why("the commutativity of " + OpName(e.op)); }
  }
  if (idem) {
    std::vector<Ex> zs;
    for (const Ex& y : ys) { if (zs.empty() || !(zs.back() == y)) { zs.push_back(y); } }
    if (zs.size() != ys.size()) { Why("the idempotence of " + OpName(e.op)); }
    ys = zs;
  }
  if (!assoc && ys.size() == 2) { out = Ex::Op(e.op, ys); return !(out == e); }
  if (assoc && xs.size() > 2 && !(Nest(e.op, xs) == e)) { Why("the associativity of " + OpName(e.op)); }
  out = ys.size() == 1 ? ys[0] : Nest(e.op, ys);
  return !(out == e);
}
(* The older normal form (before Rewrite.h): parts first, a family with whole-number ends as its parts; a number by
   Poly; a structure by its definition; then the laws by kind. Kept for sums over indices (matrix products), which the
   engine can't rewrite under their binders yet *)
inline Ex NormOld(const Ex& e, int depth) {
  if (depth > 60) { return e; }  //PROBLEM: rules that loop (x = x ⊕ 0 told both ways) stop here, not found
  Ex r = e;
  for (Ex& x : r.a) { x = NormOld(x, depth + 1); }
  if (r.op == "vec" || r.op == "row" || r.op == "mat" || r.op[0] == '\\' || r.op == "of") { r.a = Unfamily(r.a); }
  if (IsArith(r.op) && !r.IsNum() && !r.IsVar() && ExKind(r) == "number" && numberForm) {
    Ex x;
    if (numberForm(r, x)) { return x; }
  }
  Ex x;
  if (Expand(r, x) && !(x == r)) {
    std::string k;  //the kind it's on: k(a₁ … aₙ) is on vectors
    for (const Ex& y : r.a) { if (k.empty() && IsStructure(y)) { k = ExKind(y); } }
    if (k.ends_with("ix") || k.ends_with("ex")) { k = k.substr(0, k.size() - 2) + "ice"; }  //matrices
    Why("the definition of " + (r.op[0] == '\\' || r.op == "of" ? (r.op == "of" ? r.name : r.op) : OpName(r.op)) + (k.empty() ? "" : " on " + k + "s"));
    return NormOld(x, depth + 1);
  }
  if (ByLaws(r, x, depth)) { return x; }
  return r;
}
*/
/* What a defined operation gives: the kind of the right side of the definition whose left side's parts are of the
   kinds of e's parts ((a₁ … aₙ)·(b₁ … bₙ) = a₁b₁ + … + aₙbₙ: two vectors give a number). "" if none says */
inline std::string DefinedKind(const Ex& e) {
  if (e.a.empty() || e.IsVar() || e.IsNum() || e.op == "vec" || e.op == "mat" || e.op == "row" || e.op == "fam") { return ""; }
  static int depth = 0;
  if (depth > 4) { return ""; }
  depth++;
  std::string out;
  for (const UserForm& u : userForms) {
    if (u.lhs.op != e.op || u.lhs.a.size() != e.a.size() || !IsStructure(u.lhs)) { continue; }
    bool fits = true;
    for (size_t k = 0; k < e.a.size() && fits; k++) {
      std::string pk = ExKind(u.lhs.a[k]), ek = ExKind(e.a[k]);
      fits = !ek.empty() && pk == ek;
    }
    if (fits) { out = ExKind(u.rhs); break; }
  }
  depth--;
  return out;
}
inline const bool resultKindSet = (resultKind = DefinedKind, true);
//How a definition used on r is cited: the definition of + on vectors
inline std::string DefWhy(const Ex& r) {
  std::string k;  //the kind it's on: k(a₁ … aₙ) is on vectors
  for (const Ex& y : r.a) { if (k.empty() && IsStructure(y)) { k = ExKind(y); } }
  return "the definition of " + (r.op[0] == '\\' || r.op == "of" ? (r.op == "of" ? r.name : r.op) : OpName(r.op)) + (k.empty() ? "" : " on " + PluralOf(k));
}
/* What the engine (Rewrite.h) unfolds: a family with whole-number ends is its parts, a sum with numeral ends its
   terms (Σ_{j=1}^{2} f = f(1) + f(2)), a told definition its right side (Notation.h Expand) */
inline bool Unfold(const Ex& e, Ex& out, std::string& why) {
  why.clear();
  if (e.op == "vec" || e.op == "row" || e.op == "mat" || (!e.op.empty() && e.op[0] == '\\') || e.op == "of") {
    std::vector<Ex> ps = Unfamily(e.a);
    if (!(ps == e.a)) { out = e; out.a = ps; return true; }
  }
  if (e.op == "Σ" && e.a.size() == 3 && e.a[0].IsNum() && e.a[1].IsNum() && e.a[0].name.empty() && e.a[1].name.empty() && e.a[1].v - e.a[0].v < 64) {
    if (e.a[1].v < e.a[0].v) { out = Ex::Num(0); return true; }
    out = SubstVar(e.a[2], e.name, Ex::Num(e.a[0].v));
    for (long long k = e.a[0].v + 1; k <= e.a[1].v; k++) { out = Ex::Op("+", {out, SubstVar(e.a[2], e.name, Ex::Num(k))}); }
    return true;
  }
  if (Expand(e, out) && !(out == e)) { why = DefWhy(e); return true; }
  return false;
}
/* e's normal form by the engine: told definitions unfolded, then the rules (told, learned, Data/algebra.txt) by
   ordered rewriting; what it used goes to normWhy */
inline Ex Norm(const Ex& e, int depth) {
  (void)depth;
  unfold = Unfold;
  std::vector<Step> st;
  Ex r = Reduce(e, &st);
  for (const Step& s : st) {
    std::string w = s.why;
    for (size_t at = 0; !w.empty();) {
      size_t c = w.find("; ", at);
      Why(w.substr(0, c));
      if (c == std::string::npos) { break; }
      w = w.substr(c + 2);
    }
  }
  return r;
}
/* Bound indices named by where they are (the first family's i, the next j, ...), and sums nested directly in one
   another put in one order (by their ranges: finite sums whose ranges don't depend on each other swap), so
   expressions equal but for their indices' names are one form */
inline Ex Canon(const Ex& e) {
  std::function<Ex(const Ex&)> chains = [&](const Ex& x) -> Ex {
    Ex r = x;
    for (Ex& y : r.a) { y = chains(y); }
    if (r.op != "Σ" || r.a[2].op != "Σ") { return r; }
    std::vector<Ex> chain;  //Σ_a Σ_b ... body: the binders, outermost first
    Ex body = r;
    while (body.op == "Σ") { chain.push_back(body); body = body.a[2]; }
    std::set<std::string> vars;
    for (const Ex& c : chain) { vars.insert(c.name); }
    for (const Ex& c : chain) {
      std::set<std::string> in;
      LettersIn(c.a[0], in);
      LettersIn(c.a[1], in);
      for (const std::string& v : vars) { if (in.contains(v)) { return r; } }  //a range on another's index: not swapped
    }
    std::ranges::stable_sort(chain, [](const Ex& a, const Ex& b) { return Key(a.a[1]) + "|" + Key(a.a[0]) < Key(b.a[1]) + "|" + Key(b.a[0]); });
    for (int k = chain.size() - 1; k >= 0; k--) { chain[k].a[2] = body; body = chain[k]; }
    return body;
  };
  int n = 0;
  std::function<Ex(const Ex&)> mark = [&](const Ex& x) -> Ex {
    Ex r = x;
    if (r.op == "fam" || r.op == "Σ") {
      std::string to = "⟨" + std::to_string(n++) + "⟩";
      r.a[0] = mark(r.a[0]);
      r.a[1] = mark(r.a[1]);
      r.a[2] = mark(SubstVar(r.a[2], r.name, Ex::Var(to)));
      r.name = to;
      return r;
    }
    for (Ex& y : r.a) { y = mark(y); }
    return r;
  };
  Ex m = mark(chains(e));
  std::set<std::string> used;
  LettersIn(m, used);
  std::map<std::string, std::string> names;
  const char* pool[] = {"i", "j", "k", "l", "p", "q", "r", "s", "t", "u", "v", "w"};
  int at = 0;
  for (int k = 0; k < n; k++) {
    while (at < 12 && used.contains(pool[at])) { at++; }
    names["⟨" + std::to_string(k) + "⟩"] = at < 12 ? pool[at++] : "⟨" + std::to_string(k) + "⟩";
  }
  std::function<Ex(const Ex&)> name = [&](const Ex& x) -> Ex {
    Ex r = x;
    if (r.IsVar() && names.contains(r.name)) { return Ex::Var(names.at(r.name)); }
    if ((r.op == "fam" || r.op == "Σ") && names.contains(r.name)) { r.name = names.at(r.name); }
    for (Ex& y : r.a) { y = name(y); }
    if (r.op == "sub") { return SubEx(r.name, r.a); }
    return r;
  };
  return name(m);
}
//Normal and canonical: equal expressions are equal Ex
inline Ex Normal(const Ex& e) { return Canon(Norm(Canon(Norm(e)))); }
//inline Ex NormalOld(const Ex& e) { return Canon(NormOld(Canon(NormOld(e)))); }
inline bool HasSum(const Ex& e) { if (e.op == "Σ") { return true; } for (const Ex& x : e.a) { if (HasSum(x)) { return true; } } return false; }

//Generic sizes renamed for reading: #u => n, #v => m (one letter each, not used in e)
inline Ex Sized(const Ex& e) {
  std::set<std::string> used, sizes;
  LettersIn(e, used);
  std::function<void(const Ex&)> look = [&](const Ex& x) { if (x.IsVar() && x.name.starts_with("#")) { sizes.insert(SizeRep(x.name)); } for (const Ex& y : x.a) { look(y); } };
  look(e);
  std::map<std::string, std::string> to;
  const char* names[] = {"n", "m", "p", "q", "r", "s"};
  int k = 0;
  for (const std::string& s : sizes) {
    while (k < 6 && used.contains(names[k])) { k++; }
    to[s] = k < 6 ? names[k++] : s;
  }
  std::function<Ex(const Ex&)> go = [&](const Ex& x) {
    if (x.IsVar() && x.name.starts_with("#")) { return Ex::Var(to.contains(SizeRep(x.name)) ? to.at(SizeRep(x.name)) : x.name); }
    Ex y = x;
    for (Ex& z : y.a) { z = go(z); }
    return y;
  };
  return go(e);
}
/* Letters of a kind with a shape as a general one of it (u => (u₁ … u_{#u}), A => [A_{ij}]), for proofs about all of
   them; said: what each stands for */
inline Ex Generic(const Ex& e, std::vector<std::pair<std::string, Ex>>* said = nullptr) {
  if (e.IsVar()) {
    std::string shape = ShapeOf(KindLetter(e.name));
    if (shape.empty()) { return e; }
    Ex g;
    if (shape == "vec") { g = Ex::Op("vec", {Fam("i", Ex::Num(1), Ex::Var("#" + e.name), SubEx(e.name, {Ex::Var("i")}))}); }
    else if (shape == "mat") {
      g = Ex::Op("mat", {Fam("i", Ex::Num(1), Ex::Var("#" + e.name + "r"), Ex::Op("row", {Fam("j", Ex::Num(1), Ex::Var("#" + e.name + "c"), SubEx(e.name, {Ex::Var("i"), Ex::Var("j")}))}))});
    }
    else { return e; }
    if (said && std::ranges::find_if(*said, [&](auto& p) { return p.first == e.name; }) == said->end()) { said->push_back({e.name, g}); }
    return g;
  }
  Ex r = e;
  for (Ex& x : r.a) { x = Generic(x, said); }
  return r;
}
