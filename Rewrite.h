#pragma once
#include <algorithm>
#include <fstream>
#include <functional>
#include <map>
#include <numeric>
#include <random>
#include <set>
#include <sstream>
#include <string>
#include <vector>
#include "Interrupt.h"
#include "Notation.h"

/******************** THE ENGINE ***********************/
/* One machinery for every algebra (the user's design, 2026-12-15): nothing about any particular algebra is built in.
     rules       equations, lhs = rhs, usable both ways: told, read from Data/algebra.txt (what numbers obey, in plain
                 writing), or found and proved (Explore). A definition (def) only unfolds, left to right
     rewriting   rewrite(e, at, rule, back): one step at a position (a path of part numbers), recorded (Step), so a
                 proof is a chain of equalities each with its rule
     reducing    ordered rewriting: a step is taken when it makes the expression smaller in a term order (LPO) whose
                 ranking of operations comes from the rules themselves (an operation that distributes over another
                 ranks above it; a defined one above what defines it), so x(y + z) multiplies out and nothing loops.
                 An operation the rules make commutative and associative is a bag of operands, sorted; a rule of
                 the shape a·x + b·x = (a + b)·x merges operands whose a, b are numerals (x + x = 2x, x·x = x²)
     proving     both sides reduced; if they differ, a bounded search that also takes steps uphill
     learning    Explore: terms built from a kind's defined operations are tried on random examples; terms that
                 always agree are conjectured equal, proved through a general structure (u = (u₁ … uₙ)), and the
                 proved ones become rules (an algebra learned, not told). Properties are named by templates in
                 Data/algebra.txt (commutative: x ∘ y = y ∘ x)
   The one built-in: numerals count (2 + 3 = 5, 2·3 = 6, 2⁻¹ = 1/2): Lit, EvalLit.
   //PROBLEM: Math.h's proofs about numbers (induction, parity, inequalities) still use Poly, a built-in normal form
   //  for one algebra; they should run on this engine once it's as strong (ring normal forms by search are slow)
   Math.h's proofs about numbers (induction, parity, inequalities) run on this engine too: Poly is only how they
   read its normal form (2026-12-15). Powers have one form by rules limited to numerals (where c is a numeral:
   2ⁿ⁺¹ = 2·2ⁿ; exponents merge only when neither is one: 2ⁿ2ᵐ = 2ⁿ⁺ᵐ, never undoing a split) and PrimePowers
   (4ⁿ = 2²ⁿ: counting); a pattern's operands match in any order where a letter is limited so
   PROBLEM: matching in any order (AC matching) only for rules with limited letters: for all rules it was 4x slower
     and changes which rules fire
   PROBLEM: kinds of results (a sum of vectors is a vector) still come from Notation.h ExKind, not from definitions
   PROBLEM: sums (Σ) and families are reduced part by part, but laws about sums (Σ (f + g) = Σ f + Σ g) need
     matching under a binder; matrix proofs fall back on Algebra.h's older Norm */

/******************** FRACTIONS ***********************/
/* An exact fraction n/d (d > 0, lowest terms): numerals' values.
   PROBLEM: overflow past long long isn't caught (fine for proofs' small numbers) */
struct Q {
  long long n = 0, d = 1;
  Q() = default;
  Q(long long v) : n(v) {}
  Q(long long a, long long b) : n(a), d(b) {
    if (d < 0) { n = -n; d = -d; }
    long long g = std::gcd(n < 0 ? -n : n, d);
    if (g > 1) { n /= g; d /= g; }
  }
  Q operator+(const Q& o) const { return {n * o.d + o.n * d, d * o.d}; }
  Q operator-(const Q& o) const { return {n * o.d - o.n * d, d * o.d}; }
  Q operator-() const { return {-n, d}; }
  Q operator*(const Q& o) const { return {n * o.n, d * o.d}; }
  Q operator/(const Q& o) const { return {n * o.d, d * o.n}; }
  Q& operator+=(const Q& o) { return *this = *this + o; }
  bool operator==(const Q&) const = default;
  auto operator<=>(const Q& o) const { return (__int128)n * o.d <=> (__int128)o.n * d; }
  bool Whole() const { return d == 1; }
  std::string Str() const { return d == 1 ? std::to_string(n) : std::to_string(n) + "/" + std::to_string(d); }
};

/******************** NUMERALS ***********************/
//Is e a numeral (3, 2.5, 1/2, −4)? Its value in q
inline bool Lit(const Ex& e, Q* q = nullptr) {
  if (e.IsNum()) {
    long long p = 1;
    if (!e.name.empty()) { for (int k = std::stoi(e.name); k > 0; k--) { p *= 10; } }
    if (q) { *q = Q(e.v, p); }
    return true;
  }
  Q a, b;
  if (e.op == "/" && e.a.size() == 2 && e.a[0].IsNum() && e.a[1].IsNum() && e.a[0].name.empty() && e.a[1].name.empty() && e.a[1].v > 0) {
    if (q) { *q = Q(e.a[0].v, e.a[1].v); }
    return Q(e.a[0].v, e.a[1].v) == Q(e.a[0].v, e.a[1].v) && std::gcd(e.a[0].v < 0 ? -e.a[0].v : e.a[0].v, e.a[1].v) == 1 && e.a[1].v != 1;
  }
  return false;
}
inline Ex LitEx(Q q) { return q.Whole() ? Ex::Num(q.n) : Ex::Op("/", {Ex::Num(q.n), Ex::Num(q.d)}); }
//Numerals counted: + · ^ (a whole power) − / neg of numerals; false if e isn't that
inline bool EvalLit(const Ex& e, Ex& out) {
  if (Lit(e)) { return false; }
  std::vector<Q> qs;
  for (const Ex& x : e.a) { Q q; if (!Lit(x, &q)) { return false; } qs.push_back(q); }
  Q r;
  if (e.op == "neg" && qs.size() == 1) { r = -qs[0]; }
  else if (qs.size() != 2) { return false; }
  else if (e.op == "+") { r = qs[0] + qs[1]; }
  else if (e.op == "−") { r = qs[0] - qs[1]; }
  else if (e.op == "·") { r = qs[0] * qs[1]; }
  else if (e.op == "/") { if (qs[1] == 0) { return false; } r = qs[0] / qs[1]; }
  else if (e.op == "^") {
    if (!qs[1].Whole() && qs[1].d <= 12 && qs[0] > 0) {  //4^(1/2) = 2: a root, when it's a numeral
      auto root = [&](long long v, long long k, long long& r) {
        for (r = 0; r <= v; r++) {
          long long p = 1;
          for (long long i = 0; i < k && p <= v; i++) { p *= r; }
          if (p == v) { return true; }
          if (p > v) { return false; }
        }
        return false;
      };
      long long rn, rd;
      if (!root(qs[0].n, qs[1].d, rn) || !root(qs[0].d, qs[1].d, rd)) { return false; }
      return EvalLit(Ex::Op("^", {LitEx(Q(rn, rd)), Ex::Num(qs[1].n)}), out);
    }
    if (!qs[1].Whole() || qs[1].n > 64 || qs[1].n < -64 || (qs[0] == 0 && qs[1].n < 0)) { return false; }
    Q b = qs[1].n < 0 ? Q(1) / qs[0] : qs[0];
    r = 1;
    for (long long k = 0; k < std::abs(qs[1].n); k++) { r = r * b; }
  }
  else { return false; }
  out = LitEx(r);
  return true;
}

/* A numeral to a power that isn't one, written by its primes: 6ⁿ = 2ⁿ·3ⁿ, 4ⁿ = 2^(2·n), (1/2)ⁿ = 2^((−1)·n),
   (−3)ⁿ = (−1)ⁿ·3ⁿ. Numerals' own facts (which numbers multiply to 6), so powers of one number are one form; false
   if e isn't that or is already a prime's power */
inline bool PrimePowers(const Ex& e, Ex& out) {
  Q c;
  if (e.op != "^" || e.a.size() != 2 || !Lit(e.a[0], &c) || Lit(e.a[1]) || c == 0) { return false; }
  auto primes = [](long long n, std::vector<std::pair<long long, int>>& out) {
    for (long long p = 2; p * p <= n; p++) {
      int k = 0;
      while (n % p == 0) { n /= p; k++; }
      if (k) { out.push_back({p, k}); }
    }
    if (n > 1) { out.push_back({n, 1}); }
  };
  std::vector<std::pair<long long, int>> ps;
  primes(c.n < 0 ? -c.n : c.n, ps);
  std::vector<std::pair<long long, int>> qs;
  primes(c.d, qs);
  for (auto& [p, k] : qs) { ps.push_back({p, -k}); }
  if (c.n > 0 && ps.size() == 1 && ps[0].second == 1) { return false; }  //2ⁿ
  if (c.n < 0 && ps.empty()) { return false; }  //(−1)ⁿ
  const Ex& x = e.a[1];
  std::vector<Ex> fs;
  if (c.n < 0) { fs.push_back(Ex::Op("^", {Ex::Num(-1), x})); }
  for (auto& [p, k] : ps) { fs.push_back(Ex::Op("^", {Ex::Num(p), k == 1 ? x : Ex::Op("·", {Ex::Num(k), x})})); }
  out = fs[0];
  for (size_t i = 1; i < fs.size(); i++) { out = Ex::Op("·", {out, fs[i]}); }
  return true;
}

/******************** RULES ***********************/
struct Rule {
  Ex lhs, rhs;
  std::set<std::string> metas;              //its letters
  std::map<std::string, std::string> kinds;  //a letter's kind (vector), else what Match's Fits says
  bool any = false;    //plain letters match anything (a law of a told operation); else numbers only
  bool def = false;    //unfolds left to right only
  std::string from;    //"background" (Data/algebra.txt), "told", "proved" (Explore), "derived"
  std::string name;    //how it's cited: the commutativity of + on vectors
  std::vector<std::string> proof;
  //its property (PropertyOf), worked out once
  mutable bool known = false;
  mutable std::string prop, propOp, propOver;
  mutable Ex propEl;
};
inline std::vector<Rule> background;  //Data/algebra.txt: what numbers obey
inline std::vector<Rule> told;        //told now (Math.h Forms)
inline std::vector<Rule> learned;     //found and proved (Explore)
inline std::vector<std::pair<std::string, Rule>> properties;  //names of shapes: commutative => x ∘ y = y ∘ x
inline std::vector<const Rule*> AllRules() {
  std::vector<const Rule*> out;
  for (auto* rs : {&told, &learned, &background}) { for (const Rule& r : *rs) { out.push_back(&r); } }
  return out;
}
inline std::string ExKey(const Ex& e) { return WriteEx(e, Style::Ascii); }
inline int Size(const Ex& e) { int n = 1; for (const Ex& x : e.a) { n += Size(x); } return n; }

//Does b fit the rule's letters' kinds?
inline bool KindsFit(const Rule& r, const Binding& b) {
  for (auto& [m, k] : r.kinds) {
    auto it = b.v.find(m);
    if (it == b.v.end()) { continue; }
    if (k == "numeral") { if (!Lit(it->second)) { return false; } continue; }  //where c is a numeral (Data/algebra.txt)
    if (k == "nonnumeral") { if (Lit(it->second)) { return false; } continue; }  //where a is not a numeral
    std::string xk = ExKind(it->second);
    if (!xk.empty() && xk != k) { return false; }
  }
  return true;
}
inline bool RuleMatch(const Rule& r, const Ex& pat, const Ex& t, Binding& b) {
  b = {};
  b.any = r.any || !r.kinds.empty();
  for (auto& [m, k] : r.kinds) { if (k == "numeral") { b.lits.insert(m); } if (k == "nonnumeral") { b.nonlits.insert(m); } }
  if (!Match(pat, t, r.metas, b)) { return false; }
  if (!r.kinds.empty()) {
    for (const std::string& m : r.metas) {  //letters with no kind given: numbers
      auto it = b.v.find(m);
      if (it != b.v.end() && !r.kinds.contains(m) && !r.any && ExKind(it->second) != "number") { return false; }
    }
  }
  if (r.from == "background" && !r.any) {  //the number algebra: its letters stand for numbers, not vectors or matrices
    for (auto& [m, v] : b.v) {
      std::string k = ExKind(v);
      if (!k.empty() && k != "number") { return false; }
    }
  }
  return KindsFit(r, b);
}

/******************** SHAPES ***********************/
/* Is a = b with letters renamed one to one (metas of each side), operations renamed too where ops maps them (a
   property's template ∘ => the rule's +)? */
inline bool Variant(const Ex& a, const Ex& b, const std::set<std::string>& am, const std::set<std::string>& bm,
                    std::map<std::string, std::string>& vs, std::map<std::string, std::string>& ops) {
  bool av = a.IsVar() && am.contains(a.name), bv = b.IsVar() && bm.contains(b.name);
  if (a.IsVar() && a.name == "e" && !am.contains("e")) {  //a template's element: any expression without letters
    std::set<std::string> in;
    LettersOf(b, in);
    for (const std::string& l : in) { if (bm.contains(l)) { return false; } }
    auto it = vs.find("e");
    if (it != vs.end()) { return it->second == ExKey(b); }
    vs["e"] = ExKey(b);
    return true;
  }
  if (av || bv) {
    if (!av || !bv) { return false; }
    auto it = vs.find(a.name);
    if (it != vs.end()) { return it->second == b.name; }
    for (auto& [x, y] : vs) { if (y == b.name) { return false; } }
    vs[a.name] = b.name;
    return true;
  }
  if (a.a.size() != b.a.size() || a.v != b.v || a.name != b.name) { return false; }
  if (a.op != b.op) {
    if (!ops.contains(a.op)) { return false; }
    if (ops.at(a.op).empty()) { ops[a.op] = b.op; }
    if (ops.at(a.op) != b.op) { return false; }
  } else if (ops.contains(a.op)) {  //the rule's operation is written as the template's (∘ told of itself)
    if (ops.at(a.op).empty()) { ops[a.op] = b.op; }
    if (ops.at(a.op) != b.op) { return false; }
  }
  for (size_t k = 0; k < a.a.size(); k++) { if (!Variant(a.a[k], b.a[k], am, bm, vs, ops)) { return false; } }
  return true;
}
//The property a rule is an instance of (commutative), with the operation it's of; "" if none
inline std::string FindProperty(const Rule& r, std::string* op, Ex* el, std::string* over);
inline std::string PropertyOf(const Rule& r, std::string* op = nullptr, Ex* el = nullptr, std::string* over = nullptr) {
  if (!r.known) { r.prop = FindProperty(r, &r.propOp, &r.propEl, &r.propOver); r.known = true; }
  if (op) { *op = r.propOp; }
  if (el) { *el = r.propEl; }
  if (over) { *over = r.propOver; }
  return r.prop;
}
inline std::string FindProperty(const Rule& r, std::string* op, Ex* el, std::string* over) {
  for (auto& [name, t] : properties) {
    for (int dir = 0; dir < 2; dir++) {
      std::map<std::string, std::string> vs, ops = {{"∘", ""}, {"⋆", ""}};
      const Ex& l = dir ? r.rhs : r.lhs;
      const Ex& rr = dir ? r.lhs : r.rhs;
      std::set<std::string> tm = t.metas;
      //a template's constant e (identity e: x ∘ e = x) matches the rule's constant: a letter that isn't a meta
      std::function<bool(const Ex&, const Ex&)> same = [&](const Ex& a, const Ex& b) {
        std::map<std::string, std::string> v2 = vs, o2 = ops;
        if (!Variant(a, b, tm, r.metas, v2, o2)) { return false; }
        vs = v2;
        ops = o2;
        return true;
      };
      if (!same(t.lhs, l) || !same(t.rhs, rr)) { continue; }
      if (op) { *op = ops["∘"]; }
      if (over) { *over = ops["⋆"]; }
      if (el) {
        std::function<void(const Ex&, const Ex&)> find = [&](const Ex& a, const Ex& b) {
          if (a.IsVar() && a.name == "e") { *el = b; }
          for (size_t k = 0; k < a.a.size() && k < b.a.size(); k++) { find(a.a[k], b.a[k]); }
        };
        find(t.lhs, l);
      }
      return name;
    }
  }
  return "";
}
//Rules of one property for op (at an expression of kinds that fit)
inline std::vector<const Rule*> WithProperty(const std::string& prop, const std::string& op) {
  std::vector<const Rule*> out;
  for (const Rule* r : AllRules()) { std::string o; if (PropertyOf(*r, &o) == prop && o == op) { out.push_back(r); } }
  return out;
}

/******************** ORDER ***********************/
/* Ranks of operations, from the rules: f distributes over g (x f (y g z) = (x f y) g (x f z)): f above g; a definition's
   operation above those it's defined by. A term order (LPO) on these: a step must go down it */
inline std::map<std::string, int> ranks;
inline int ruleGen = 0;  //counts changes to the rules (Rank): what was worked out under older rules is stale
inline std::string Head(const Ex& e) { return e.op == "of" || e.op == "sub" ? e.op + e.name : e.op; }
inline void Rank() {
  ruleGen++;
  ranks.clear();
  std::vector<std::pair<std::string, std::string>> above;
  for (const Rule* r : AllRules()) {
    std::string op;
    if (PropertyOf(*r, &op).starts_with("distributive")) {
      const Ex& l = Size(r->lhs) < Size(r->rhs) ? r->lhs : r->rhs;
      for (const Ex& x : l.a) { if (!x.a.empty() && x.op != l.op) { above.push_back({l.op, x.op}); } }
    }
    for (int dir = 0; dir < 2; dir++) {  //f(c, g(…, body)) = g(…, f(c, body)): f goes into g (c·Σ f(i) = Σ c·f(i)), so f ranks above g
      const Ex& a = dir ? r->rhs : r->lhs;
      const Ex& b = dir ? r->lhs : r->rhs;
      if (a.a.empty() || b.a.empty() || a.op == b.op || a.op == "v" || b.op == "v" || b.op == "of" || a.op == "of") { continue; }
      if (Size(a) != Size(b)) { continue; }  //moved in, not spread (x·(y + z) = x·y + x·z is distributivity's)
      bool child = false;
      for (const Ex& x : a.a) { child |= x.op == b.op; }
      if (child && b.a.back().op == a.op) { above.push_back({a.op, b.op}); }
    }
  }
  //a definition's head above what it's defined by, unless that would go round (Σ c = (b − a + 1)·c while c·Σ goes into Σ)
  auto reaches = [&](const std::string& from, const std::string& to) {
    std::set<std::string> seen{from};
    std::vector<std::string> todo{from};
    while (!todo.empty()) {
      std::string x = todo.back();
      todo.pop_back();
      if (x == to) { return true; }
      for (auto& [f, g] : above) { if (f == x && seen.insert(g).second) { todo.push_back(g); } }
    }
    return false;
  };
  for (const Rule* r : AllRules()) {
    if (!r->def) { continue; }
    std::function<void(const Ex&)> in = [&](const Ex& x) { if (!x.a.empty() && Head(x) != Head(r->lhs) && !reaches(Head(x), Head(r->lhs))) { above.push_back({Head(r->lhs), Head(x)}); } for (const Ex& y : x.a) { in(y); } };
    in(r->rhs);
  }
  for (int pass = 0; pass < 12; pass++) {
    bool more = false;
    for (auto& [f, g] : above) { if (ranks[f] <= ranks[g]) { ranks[f] = ranks[g] + 1; more = true; } }
    if (!more) { break; }
  }
}
inline int RankOf(const Ex& e) { auto it = ranks.find(Head(e)); return it == ranks.end() ? 0 : it->second; }
inline bool Atom(const Ex& e) { return e.a.empty() || Lit(e); }
//A total order on atoms: numerals, then letters
inline int AtomCmp(const Ex& a, const Ex& b) {
  bool la = Lit(a), lb = Lit(b);
  if (la != lb) { return la ? -1 : 1; }
  std::string x = ExKey(a), y = ExKey(b);
  return x < y ? -1 : x > y ? 1 : 0;
}
inline bool Occurs(const Ex& t, const Ex& s) { if (s == t) { return true; } for (const Ex& x : s.a) { if (Occurs(t, x)) { return true; } } return false; }
inline bool Greater(const Ex& s, const Ex& t);
inline bool GreaterEq(const Ex& s, const Ex& t) { return s == t || Greater(s, t); }
inline bool Greater(const Ex& s, const Ex& t) {
  if (s == t) { return false; }
  if (Atom(s)) { return Atom(t) && AtomCmp(s, t) > 0; }
  if (Atom(t) && !Lit(t) && !Occurs(t, s)) {  //a letter not in s: s is above it only by rank
    return true;
  }
  for (const Ex& x : s.a) { if (GreaterEq(x, t)) { return true; } }
  if (Atom(t)) { return true; }
  auto above = [&]() { for (const Ex& y : t.a) { if (!Greater(s, y)) { return false; } } return true; };
  int rs = RankOf(s), rt = RankOf(t);
  std::string hs = Head(s), ht = Head(t);
  if (rs != rt || hs != ht) {
    bool up = rs != rt ? rs > rt : hs > ht;
    return up && above();
  }
  if (s.name != t.name || s.v != t.v) { return (s.name + std::to_string(s.v)) > (t.name + std::to_string(t.v)) && above(); }
  for (size_t k = 0; k < s.a.size() && k < t.a.size(); k++) {
    if (s.a[k] == t.a[k]) { continue; }
    if (!Greater(s.a[k], t.a[k])) { return false; }
    for (size_t j = k + 1; j < t.a.size(); j++) { if (!Greater(s, t.a[j])) { return false; } }
    return true;
  }
  return s.a.size() > t.a.size();
}

/******************** STEPS ***********************/
struct Step {
  std::vector<int> at;  //where: part numbers from the top
  const Rule* rule = nullptr;
  bool back = false;    //rhs to lhs
  std::string why;      //the rule's citation, or what else happened (numerals, a definition)
  Ex after;             //the whole expression after it
};
//The letters free in e: not an index bound by a sum or family inside it
inline void FreeIn(const Ex& e, std::set<std::string>& out) {
  if (e.IsVar()) { out.insert(e.name); return; }
  if ((e.op == "Σ" || e.op == "fam") && e.a.size() == 3) {
    FreeIn(e.a[0], out);
    FreeIn(e.a[1], out);
    std::set<std::string> in;
    FreeIn(e.a[2], in);
    in.erase(e.name);
    out.insert(in.begin(), in.end());
    return;
  }
  if (e.op == "sub") { out.insert(e.name); }
  for (const Ex& x : e.a) { FreeIn(x, out); }
}
inline Ex& PartAt(Ex& e, const std::vector<int>& at) { Ex* x = &e; for (int k : at) { x = &x->a[k]; } return *x; }
inline std::string Cite(const Rule& r) {
  if (!r.name.empty()) { return r.name; }
  if (r.def) { return "the definition of " + Head(r.lhs); }
  return "the rule " + WriteEx(r.lhs, Style::Text) + " = " + WriteEx(r.rhs, Style::Text);
}
//rewrite(e, at, rule, back): the rule once at a position; false if it doesn't match there
inline bool Rewrite(const Ex& e, const std::vector<int>& at, const Rule& r, bool back, Ex& out) {
  Ex x = e;
  Ex& part = PartAt(x, at);
  Binding b;
  const Ex& from = back ? r.rhs : r.lhs;
  const Ex& to = back ? r.lhs : r.rhs;
  if (!RuleMatch(r, from, part, b)) { return false; }
  std::set<std::string> need;
  LettersOf(to, need);
  for (const std::string& m : need) { if (r.metas.contains(m) && !b.v.contains(m) && !b.seq.contains(m) && !b.seqFn.contains(m) && !b.fn.contains(m)) { return false; } }
  Ex was = part;
  part = Inst(to, r.metas, b);
  std::set<std::string> before, after;  //no letter set free that was bound (c·Σ_j f(j) = Σ_j c·f(j) only if c has no j)
  FreeIn(was, before);
  FreeIn(part, after);
  std::set<std::string> bound;  //indices bound in what was there
  std::function<void(const Ex&)> binders = [&](const Ex& x) { if ((x.op == "Σ" || x.op == "fam") && x.a.size() == 3) { bound.insert(x.name); } for (const Ex& y : x.a) { binders(y); } };
  binders(was);
  for (const std::string& l : after) { if (!before.contains(l) && bound.contains(l)) { return false; } }
  out = x;
  return true;
}

/******************** BAGS ***********************/
/* An operation the rules make commutative and associative (for these operands' kinds) is a bag: its operands
   flattened and sorted, its identity dropped, an absorbing element taking all, and merge rules combining operands */
//Is op associative at this expression (its operands' kinds)? Then its nesting doesn't matter: one, to the left
//Does r only regroup or reorder op's operands (u + (u + v) = u + u + v)? A bag does that itself
inline bool Rearranges(const Rule& r, const std::string& op) {
  if (r.lhs.op != op || r.rhs.op != op) { return false; }
  auto leaves = [&](const Ex& e) {
    std::vector<std::string> xs;
    std::function<void(const Ex&)> ops = [&](const Ex& x) { if (x.op == op && x.a.size() == 2) { ops(x.a[0]); ops(x.a[1]); } else { xs.push_back(ExKey(x)); } };
    ops(e);
    std::ranges::sort(xs);
    return xs;
  };
  return leaves(r.lhs) == leaves(r.rhs);
}
inline bool IsChain(const std::string& op, const Ex& at) {
  if (at.a.size() != 2) { return false; }
  std::vector<Ex> xs;
  std::function<void(const Ex&)> ops = [&](const Ex& x) { if (x.op == op && x.a.size() == 2) { ops(x.a[0]); ops(x.a[1]); } else { xs.push_back(x); } };
  ops(at);
  while (xs.size() < 3) { xs.push_back(xs.back()); }
  Ex t = Ex::Op(op, {Ex::Op(op, {xs[0], xs[1]}), xs[2]});
  for (const Rule* r : WithProperty("associative", op)) { Binding b; if (RuleMatch(*r, r->lhs, t, b) || RuleMatch(*r, r->rhs, t, b)) { return true; } }
  return false;
}
inline bool IsBag(const std::string& op, const Ex& at) {
  bool c = false, a = false;
  for (const Rule* r : WithProperty("commutative", op)) { Binding b; if (RuleMatch(*r, r->lhs, at, b) || RuleMatch(*r, r->rhs, at, b)) { c = true; break; } }
  if (!c) { return false; }
  std::vector<Ex> xs;
  std::function<void(const Ex&)> ops = [&](const Ex& x) { if (x.op == op && x.a.size() == 2) { ops(x.a[0]); ops(x.a[1]); } else { xs.push_back(x); } };
  ops(at);
  if (xs.size() < 3) { return true; }
  for (const Rule* r : WithProperty("associative", op)) {
    Ex t = Ex::Op(op, {Ex::Op(op, {xs[0], xs[1]}), xs[2]});
    Binding b;
    if (RuleMatch(*r, r->lhs, t, b) || RuleMatch(*r, r->rhs, t, b)) { a = true; break; }
  }
  return a;
}
inline const bool bagOpSet = (bagOp = [](const std::string& op, const Ex& at) {
  static bool in = false;  //IsBag matches properties' shapes itself: plainly
  if (in) { return false; }
  in = true;
  bool r = IsBag(op, at);
  in = false;
  return r;
}, true);
inline bool BagLess(const Ex& a, const Ex& b) { int c = AtomCmp(a, b); if (Atom(a) && Atom(b)) { return c < 0; } return ExKey(a) < ExKey(b); }
//An element named by a property for op that fits these operands (identity: 0 of +)
inline std::vector<Ex> Elements(const std::string& prop, const std::string& op, const Ex& at) {
  std::vector<Ex> out;
  for (const Rule* r : AllRules()) {
    std::string o;
    Ex el;
    if (PropertyOf(*r, &o, &el) != prop || o != op) { continue; }
    Binding b;
    Ex probe = at;
    bool fits = false;
    for (const Ex& x : {r->lhs, r->rhs}) { if (x.op == op && x.a.size() == 2) { for (int s = 0; s < 2 && !fits; s++) { Ex t = Ex::Op(op, {at.a[s], el}); fits = RuleMatch(*r, x, t, b) || RuleMatch(*r, x, Ex::Op(op, {el, at.a[s]}), b); } } }
    if (fits) { out.push_back(el); }
  }
  return out;
}
/* Merge rules: f(g(x, a), g(x, b)) = g(x, h(a, b)) (a·x + b·x = (a + b)·x; x^a·x^b = x^(a + b)). For two operands
   of the bag f with the same x and numeral a, b: one, g(x, a h b) counted. An operand not of the form g(x, a) is
   g(x, u) for g's identity u (x = 1·x, x = x¹) */
struct Merge { std::string f, g, h; int xside = 0; Ex unit; bool counts = false; std::string xkind, why; const Rule* rule = nullptr; };  //rule: the rule it comes from (a·x + b·x = (a + b)·x)  //why: how it's cited ("" for the number algebra's)  //xkind: what x must be (the number algebra's merges: numbers)
inline bool MergeFits(const Merge& m, const Ex& x) {
  if (m.xkind.empty()) { return true; }
  std::string k = ExKind(x);
  return m.xkind == "number" ? (k.empty() || k == "number") : k == m.xkind;
}  //counts: g(x, k) is k copies of x under f (h adds: 1 h 1 = 2)
/* Does f distribute over x's operation (· over +)? Then copies of x aren't counted ((n + 1)(n + 1) stays two, to be
   multiplied out), and a count of them is copies: (n + 1)² is (n + 1)(n + 1) */
inline bool SpreadsOver(const std::string& f, const Ex& x) {
  if (x.a.size() != 2) { return false; }
  for (const Rule* r : AllRules()) {
    std::string op;
    if (!PropertyOf(*r, &op).starts_with("distributive") || op != f) { continue; }
    const Ex& l = Size(r->lhs) < Size(r->rhs) ? r->lhs : r->rhs;
    for (const Ex& y : l.a) { if (y.op == x.op && y.a.size() == 2) { return true; } }
  }
  return false;
}
inline std::vector<Merge> Merges() {
  std::vector<Merge> out;
  for (const Rule* r : AllRules()) {
    for (int dir = 0; dir < 2; dir++) {
      if (dir && r->def) { continue; }  //a definition only unfolds: (xy)ⁿ = xⁿyⁿ doesn't merge 2ⁿ3ⁿ back into 6ⁿ
      const Ex& l = dir ? r->rhs : r->lhs;
      const Ex& rr = dir ? r->lhs : r->rhs;
      if (l.a.size() != 2 || l.a[0].op != l.a[1].op || l.a[0].a.size() != 2 || rr.op != l.a[0].op || rr.a.size() != 2) { continue; }
      for (int xs = 0; xs < 2; xs++) {
        const Ex &p = l.a[0], &q = l.a[1];
        if (!p.a[xs].IsVar() || !(p.a[xs] == q.a[xs]) || !(rr.a[xs] == p.a[xs])) { continue; }
        const Ex& hab = rr.a[1 - xs];
        if (hab.a.size() != 2 || !(hab.a[0] == p.a[1 - xs]) || !(hab.a[1] == q.a[1 - xs])) { continue; }
        Merge m{l.op, p.op, hab.op, xs, {}, false};
        m.rule = r;
        m.why = r->from == "background" ? "" : Cite(*r);
        if (auto it = r->kinds.find(p.a[xs].name); it != r->kinds.end()) { m.xkind = it->second; }
        else if (r->from == "background" && !r->any) { m.xkind = "number"; }
        for (const Rule* u : AllRules()) {  //g's identity on the a side: x·1 = x, x^1 = x (not 1^x)
          std::string o;
          Ex el;
          if (!PropertyOf(*u, &o, &el).starts_with("identity") || o != m.g || !Lit(el)) { continue; }
          bool side = false;
          for (const Ex& x : {u->lhs, u->rhs}) { if (x.op == m.g && x.a.size() == 2 && x.a[1 - xs] == el) { side = true; } }
          if (side) { m.unit = el; break; }
        }
        //if (m.unit.op.empty()) { continue; }
        Ex two;
        m.counts = EvalLit(Ex::Op(m.h, {m.unit, m.unit}), two) && two == Ex::Num(2);
        out.push_back(m);
      }
    }
  }
  return out;
}

/******************** REDUCING ***********************/
inline std::function<bool(const Ex&, Ex&, std::string&)> unfold;  //a told definition (Notation.h Expand), and how it's cited (Algebra.h sets it)
struct Reducer {
  std::vector<Step> steps;
  std::vector<Merge> merges = Merges();
  int budget = 4000;
  int depth = 0;  //reducers inside reducers (a merge's count worked out)
  void Note(const Ex& whole, const std::vector<int>& at, const Rule* r, bool back, const std::string& why) {
    steps.push_back({at, r, back, why, whole});
    if (r) { Use(r); }
  }
  /* Every rule used, cited or not (the number algebra's rules aren't cited in steps, a merge isn't a step's rule):
     in the order first used, for whoever says why (Math.h proofs: ByRules) */
  std::vector<const Rule*> used;
  void Use(const Rule* r) { if (r && std::ranges::find(used, r) == used.end()) { used.push_back(r); } }
  //A bag's operands put in order, counted and merged; true if it changed
  std::vector<std::string> cites;  //what a bag step used
  //A rule cited for what it did at: of at's kind (the commutativity of + on matrices isn't why numbers were swapped)
  static bool CitesFor(const Rule& r, const Ex& at) {
    if (r.kinds.empty()) { return true; }
    std::string k = ExKind(at);
    for (auto& [m, x] : r.kinds) { if (x == k) { return true; } }
    return false;
  }
  void CiteProp(const std::string& prop, const std::string& op, const Ex& at) {
    for (const Rule* r : WithProperty(prop, op)) {
      if (r->from == "background") { return; }
      if (!CitesFor(*r, at)) { continue; }
      std::string c = Cite(*r);
      if (std::ranges::find(cites, c) == cites.end()) { cites.push_back(c); }
      return;
    }
  }
  void CiteElement(const std::string& prop, const std::string& op, const Ex& el, const Ex& at) {
    for (const Rule* r : AllRules()) {
      std::string o;
      Ex x;
      if (!PropertyOf(*r, &o, &x).starts_with(prop) || o != op || !(x == el) || !CitesFor(*r, at)) { continue; }
      if (r->from == "background") { return; }
      std::string c = Cite(*r);
      if (std::ranges::find(cites, c) == cites.end()) { cites.push_back(c); }
      return;
    }
  }
  //An associative operation that isn't commutative: nested to the left, its identity dropped
  bool Chain(Ex& e) {
    if (e.a.size() != 2 || IsBag(e.op, e) || !IsChain(e.op, e)) { return false; }
    std::vector<Ex> xs;
    std::function<void(const Ex&)> ops = [&](const Ex& x) { if (x.op == e.op && x.a.size() == 2) { ops(x.a[0]); ops(x.a[1]); } else { xs.push_back(x); } };
    ops(e);
    std::vector<Ex> units = Elements("identity", e.op, e), zs;
    for (const Ex& x : xs) {
      bool unit = false;
      for (const Ex& u : units) { if (x == u && xs.size() > 1) { unit = true; CiteElement("identity", e.op, u, e); } }
      if (!unit) { zs.push_back(x); }
    }
    if (zs.empty()) { zs.push_back(xs[0]); }
    Ex out = zs[0];
    for (size_t k = 1; k < zs.size(); k++) { out = Ex::Op(e.op, {out, zs[k]}); }
    Ex nested = xs[0];
    for (size_t k = 1; k < xs.size(); k++) { nested = Ex::Op(e.op, {nested, xs[k]}); }
    if (!(nested == e)) { CiteProp("associative", e.op, e); }
    bool changed = !(out == e);
    e = out;
    return changed;
  }
  bool Bag(Ex& e) {
    if (e.a.size() != 2 || !IsBag(e.op, e)) { return false; }
    std::vector<Ex> xs;
    std::function<void(const Ex&)> ops = [&](const Ex& x) { if (x.op == e.op && x.a.size() == 2) { ops(x.a[0]); ops(x.a[1]); } else { xs.push_back(x); } };
    ops(e);
    std::vector<Ex> units = Elements("identity", e.op, e), zeros = Elements("absorbing", e.op, e);
    for (const Ex& x : xs) { for (const Ex& z : zeros) { if (x == z) { CiteElement("absorbing", e.op, z, e); e = z; return true; } } }
    //numerals together, counted
    std::vector<Ex> ys;
    Ex lit;
    bool has = false;
    for (const Ex& x : xs) {
      if (!Lit(x)) { ys.push_back(x); continue; }
      if (!has) { lit = x; has = true; continue; }
      Ex r;
      if (!EvalLit(Ex::Op(e.op, {lit, x}), r)) { ys.push_back(x); continue; }
      lit = r;
    }
    if (has) { ys.push_back(lit); }
    //merged: a·x + b·x
    for (const Merge& m : merges) {
      if (m.f != e.op) { continue; }
      for (size_t i = 0; i < ys.size(); i++) {
        for (size_t j = i + 1; j < ys.size(); j++) {
          Ex xi, ai, xj, aj;
          if (!Split(m, ys[i], xi, ai) || !Split(m, ys[j], xj, aj) || !(xi == xj) || SpreadsOver(m.f, xi) || !MergeFits(m, xi)) { continue; }
          Ex c;
          if (!EvalLit(Ex::Op(m.h, {ai, aj}), c)) {  //n + (−n): worked out, a numeral
            if (depth > 2) { continue; }
            Reducer sub;
            sub.depth = depth + 1;
            c = sub.Reduce(Ex::Op(m.h, {ai, aj}));
            if (!Lit(c)) { continue; }
          }
          //for (const Rule* r : AllRules()) { if (r->from != "background" && Merges().size() && PropertyOf(*r).empty() && r->lhs.op == m.f) { cites.push_back(Cite(*r)); break; } }
          if (!m.why.empty() && std::ranges::find(cites, m.why) == cites.end()) { cites.push_back(m.why); }
          Use(m.rule);
          ys[i] = Join(m, xi, c);
          ys.erase(ys.begin() + j);
          j--;
        }
      }
    }
    std::vector<Ex> zs;
    for (const Ex& y : ys) {
      bool unit = false;
      for (const Ex& u : units) { if (y == u && ys.size() > 1) { unit = true; CiteElement("identity", e.op, u, e); } }
      if (!unit) { zs.push_back(y); }
    }
    if (zs.empty()) { zs.push_back(units.empty() ? ys[0] : units[0]); }
    std::vector<Ex> before = zs;
    std::ranges::stable_sort(zs, BagLess);
    if (!(before == zs)) { CiteProp("commutative", e.op, e); }
    Ex out = zs[0];
    for (size_t k = 1; k < zs.size(); k++) { out = Ex::Op(e.op, {out, zs[k]}); }
    Ex nested = xs[0];
    for (size_t k = 1; k < xs.size(); k++) { nested = Ex::Op(e.op, {nested, xs[k]}); }
    if (xs.size() > 2 && !(nested == e)) { CiteProp("associative", e.op, e); }
    bool changed = !(out == e);
    e = out;
    return changed;
  }
  //y as g(x, a) with a a numeral (2x: x, 2; x: x, 1)
  bool Split(const Merge& m, const Ex& y, Ex& x, Ex& a) {
    if (y.op == m.g && y.a.size() == 2 && (Lit(y.a[1 - m.xside]) || !IsBag(m.g, y))) { x = y.a[m.xside]; a = y.a[1 - m.xside]; return true; }  //2x, 2ⁿ
    if (y.op == m.g && y.a.size() == 2 && Lit(y.a[m.xside]) && IsBag(m.g, y)) { x = y.a[1 - m.xside]; a = y.a[m.xside]; return true; }
    if (Lit(y)) { return false; }
    if (y.op == m.g && IsBag(m.g, y)) {  //2·x·y: the numeral and the rest
      std::vector<Ex> fs;
      std::function<void(const Ex&)> ops = [&](const Ex& z) { if (z.op == m.g && z.a.size() == 2) { ops(z.a[0]); ops(z.a[1]); } else { fs.push_back(z); } };
      ops(y);
      int at = -1;
      for (size_t k = 0; k < fs.size(); k++) { if (Lit(fs[k])) { at = k; } }
      if (at >= 0) {
        a = fs[at];
        fs.erase(fs.begin() + at);
        x = fs[0];
        for (size_t k = 1; k < fs.size(); k++) { x = Ex::Op(m.g, {x, fs[k]}); }
        return true;
      }
    }
    if (m.unit.op.empty()) { return false; }  //no identity on that side: only g(x, a) forms merge (2ⁿ·3ⁿ = 6ⁿ)
    x = y;
    a = m.unit;
    return true;
  }
  Ex Join(const Merge& m, const Ex& x, const Ex& a) {
    if (a == m.unit) { return x; }
    return m.xside == 0 ? Ex::Op(m.g, {x, a}) : Ex::Op(m.g, {a, x});
  }
  //One step down somewhere (innermost first); false if none
  bool StepDown(Ex& whole, Ex& e, std::vector<int>& at) {
    for (size_t k = 0; k < e.a.size(); k++) {
      at.push_back(k);
      if (StepDown(whole, e.a[k], at)) { return true; }
      at.pop_back();
    }
    if (e.IsVar() || e.IsNum()) { return false; }
    Ex x;
    if (EvalLit(e, x)) { e = x; Note(whole, at, nullptr, false, ""); return true; }  //counting: not cited
    if (PrimePowers(e, x)) { e = x; Note(whole, at, nullptr, false, ""); return true; }  //6ⁿ = 2ⁿ3ⁿ: counting too
    for (const Merge& m : merges) {  //(n + 1)²: (n + 1)(n + 1)
      Q k;
      if (!m.counts || e.op != m.g || e.a.size() != 2 || !Lit(e.a[1 - m.xside], &k) || !k.Whole() || k.n < 2 || k.n > 12 || !SpreadsOver(m.f, e.a[m.xside]) || !MergeFits(m, e.a[m.xside])) { continue; }
      Ex y = e.a[m.xside];
      Ex out = y;
      for (long long c = 1; c < k.n; c++) { out = Ex::Op(m.f, {out, y}); }
      e = out;
      Use(m.rule);
      Note(whole, at, nullptr, false, "");
      return true;
    }
    cites.clear();
    if (Chain(e)) { std::string w; for (const std::string& c : cites) { w += (w.empty() ? "" : "; ") + c; } Note(whole, at, nullptr, false, w); return true; }
    if (Bag(e)) { std::string w; for (const std::string& c : cites) { w += (w.empty() ? "" : "; ") + c; } Note(whole, at, nullptr, false, w); return true; }
    bool bag = e.a.size() == 2 && IsBag(e.op, e), chain = !bag && IsChain(e.op, e);
    for (const Rule* r : AllRules()) {
      std::string prop = PropertyOf(*r);
      if ((bag && (prop == "commutative" || prop == "associative" || Rearranges(*r, e.op))) || (chain && prop == "associative")) { continue; }
      for (int back = 0; back < 2; back++) {
        if (back && r->def) { continue; }
        const Ex& from = back ? r->rhs : r->lhs;
        if (from.op != e.op || from.IsVar()) { continue; }
        Ex y;
        //a definition always unfolds
        if (r->def && Lit(e)) { continue; }  //1/3 is a number, not 1·3⁻¹
        if (Rewrite(e, {}, *r, back, y) && ((r->def && !back) || Greater(e, y))) { e = y; Note(whole, at, r, back, r->from == "background" ? "" : Cite(*r)); return true; }
        if (bag && from.a.size() == 2) {  //a pair of a bag's operands
          std::vector<Ex> xs;
          std::function<void(const Ex&)> ops = [&](const Ex& z) { if (z.op == e.op && z.a.size() == 2) { ops(z.a[0]); ops(z.a[1]); } else { xs.push_back(z); } };
          ops(e);
          if (xs.size() < 3) { continue; }
          for (size_t i = 0; i < xs.size(); i++) {
            for (size_t j = 0; j < xs.size(); j++) {
              if (i == j) { continue; }
              Ex pair = Ex::Op(e.op, {xs[i], xs[j]}), z;
              if (!Rewrite(pair, {}, *r, back, z) || !((r->def && !back) || Greater(pair, z))) { continue; }
              std::vector<Ex> rest;
              for (size_t k = 0; k < xs.size(); k++) { if (k != i && k != j) { rest.push_back(xs[k]); } }
              rest.push_back(z);
              Ex out = rest[0];
              for (size_t k = 1; k < rest.size(); k++) { out = Ex::Op(e.op, {out, rest[k]}); }
              e = out;
              Note(whole, at, r, back, r->from == "background" ? "" : Cite(*r));
              return true;
            }
          }
        }
      }
    }
    std::string why;
    if (unfold && unfold(e, x, why) && !(x == e)) { e = x; Note(whole, at, nullptr, false, why); return true; }
    return false;
  }
  Ex Reduce(const Ex& e0) {
    Ex e = e0;
    for (int n = 0; n < budget; n++) {
      std::vector<int> at;
      Ex before = e;
      attention.Poll();
      if (!StepDown(e, e, at)) { return e; }
      steps.back().after = e;
    }
    return e;  //PROBLEM: out of budget (rules that grow without end) isn't reported
  }
};
inline Ex Reduce(const Ex& e, std::vector<Step>* steps = nullptr, std::vector<const Rule*>* used = nullptr) {
  Reducer r;
  Ex out = r.Reduce(e);
  if (steps) { *steps = r.steps; }
  if (used) { *used = r.used; }
  return out;
}

/******************** WRITING BACK ***********************/
/* A reduced expression written as people write it, top down: a definition folded back where it fits (x + (−1)·y =>
   x − y, x·y⁻¹ => x/y), a negative numeral taken apart to fit ((−3)·y as (−1)·(3·y)); a bag's operands put in
   writing order: biggest first, and a numeral last where the bag's identity is a numeral 0 (sums), first otherwise */
//Numerals inside e counted, nothing else (2^2 => 4)
inline Ex Counted(const Ex& e) {
  Ex r = e;
  for (Ex& x : r.a) { x = Counted(x); }
  Ex v;
  return EvalLit(r, v) ? v : r;
}
inline Ex Present(const Ex& e0) {
  Ex e = e0;
  for (const Rule* r : AllRules()) {  //a rule either way where it writes shorter: 2²ⁿ = (2²)ⁿ = 4ⁿ
    if (r->def || !PropertyOf(*r).empty()) { continue; }
    for (int back = 0; back < 2; back++) {
      Ex y;
      if (!Rewrite(e, {}, *r, back, y)) { continue; }
      y = Counted(y);
      if (ExKey(y).size() < ExKey(e).size()) { e = y; }
    }
  }
  if (e.op == "·" && e.a.size() == 2 && Lit(e.a[1]) && !Lit(e.a[0])) { std::swap(e.a[0], e.a[1]); }  //2²ⁿ·(4/3): the numeral first
  if (e.op == "·" && e.a.size() == 2 && Lit(e.a[0]) && !e.a[0].IsNum() && !Lit(e.a[1])) {  //(4/3)·4ⁿ => 4·4ⁿ/3
    Q q;
    Lit(e.a[0], &q);
    Ex top = q.n == 1 ? e.a[1] : Ex::Op("·", {Ex::Num(q.n), e.a[1]});
    return Ex::Op("/", {Present(top), Ex::Num(q.d)});
  }
  if (e.a.size() == 2 && IsBag(e.op, e)) {
    std::vector<Ex> xs;
    std::function<void(const Ex&)> ops = [&](const Ex& z) { if (z.op == e.op && z.a.size() == 2) { ops(z.a[0]); ops(z.a[1]); } else { xs.push_back(z); } };
    ops(e);
    bool sum = false;
    for (const Ex& u : Elements("identity", e.op, e)) { sum |= u == Ex::Num(0); }
    auto core = [](const Ex& x) { return x.op == "·" && x.a.size() == 2 && Lit(x.a[0]) ? x.a[1] : x; };
    auto neg = [](const Ex& x) { Q q; return (Lit(x, &q) && q < 0) || (x.op == "·" && x.a.size() == 2 && Lit(x.a[0], &q) && q < 0); };
    std::ranges::stable_sort(xs, [&](const Ex& a, const Ex& b) {
      bool la = Lit(a), lb = Lit(b);
      if (la != lb) { return sum ? lb : la; }
      if (sum && neg(a) != neg(b) && Size(core(a)) == Size(core(b))) { return !neg(a); }
      if (sum && Size(core(a)) != Size(core(b))) { return Size(core(a)) > Size(core(b)); }
      return false;
    });
    if (sum && xs.size() > 1 && neg(xs[0])) {  //−a + b: b − a
      for (size_t k = 1; k < xs.size(); k++) { if (!neg(xs[k])) { std::rotate(xs.begin(), xs.begin() + k, xs.begin() + k + 1); break; } }
    }
    Ex out = xs[0];
    for (size_t k = 1; k < xs.size(); k++) { out = Ex::Op(e.op, {out, xs[k]}); }
    e = out;
  }
  auto split = [](const Ex& x, Ex& out) {  //(−3)·y => (−1)·(3·y); −3 => (−1)·3
    Q c;
    if (x.op == "·" && x.a.size() == 2 && Lit(x.a[0], &c) && c < 0 && !(c == -1)) { out = Ex::Op("·", {Ex::Num(-1), Ex::Op("·", {LitEx(-c), x.a[1]})}); return true; }
    if (Lit(x, &c) && c < 0) { out = Ex::Op("·", {Ex::Num(-1), LitEx(-c)}); return true; }
    return false;
  };
  for (const Rule* r : AllRules()) {
    if (!r->def) { continue; }
    bool limited = false;  //a rule for numerals only is a normal form's choice (x²xᵏ), not a way of writing
    for (auto& [m, k] : r->kinds) { limited |= k == "numeral" || k == "nonnumeral"; }
    if (limited) { continue; }
    std::vector<Ex> tries = {e};
    Ex s;
    if (split(e, s)) { tries.push_back(s); }
    if (e.a.size() == 2 && split(e.a[1], s)) { Ex t = e; t.a[1] = s; tries.push_back(t); }
    for (const Ex& t : tries) {
      Binding b;
      if (!RuleMatch(*r, r->rhs, t, b)) { continue; }
      Ex f = Inst(r->lhs, r->metas, b);
      if (ExKey(f).size() > ExKey(e).size() + 2) { continue; }
      for (Ex& x : f.a) { x = Counted(Present(x)); }  //2²ⁿ: (2²)ⁿ, 4ⁿ; 2ⁿ5ⁿ: (2·5)ⁿ, 10ⁿ
      return f;
    }
  }
  for (Ex& x : e.a) { x = Present(x); }
  return e;
}

/******************** SIMPLEST ***********************/
/* The shortest equal form found (as written: Present): reduced, then a few steps of any rule either way (up too), each
   reduced again. Ordered rewriting alone can't go up and back down: 6ⁿ/3ⁿ = 3⁻ⁿ·6ⁿ = (1/3)ⁿ·6ⁿ = 2ⁿ */
inline Ex Simplest(const Ex& e0, int nodes = 120) {
  Ex start = Reduce(e0), best = start;
  size_t len = ExKey(Present(best)).size();
  std::set<std::string> seen = {ExKey(start)};
  std::vector<Ex> front = {start};
  int tried = 0;
  for (int round = 0; round < 3 && tried < nodes && !front.empty(); round++) {
    std::vector<Ex> next;
    for (const Ex& f : front) {
      std::function<void(const Ex&, std::vector<int>&)> walk = [&](const Ex& x, std::vector<int>& at) {
        for (const Rule* r : AllRules()) {
          for (int back = 0; back < 2 && tried < nodes; back++) {
            if (back && r->def) { continue; }
            Ex y;
            if (!Rewrite(f, at, *r, back, y)) { continue; }
            tried++;
            Ex z = Reduce(Counted(y));
            if (!seen.insert(ExKey(z)).second) { continue; }
            next.push_back(z);
            size_t l = ExKey(Present(z)).size();
            if (l < len) { len = l; best = z; }
          }
        }
        for (size_t k = 0; k < x.a.size(); k++) { at.push_back(k); walk(x.a[k], at); at.pop_back(); }
      };
      std::vector<int> at;
      walk(f, at);
    }
    front = next;
  }
  return best;
}

/******************** PROVING ***********************/
/* a = b? Both reduced; if they differ, a search from both: each step any rule either way (up too), then reduced, until
   the two sides meet (nodes: how many forms to try). steps: a's chain, then b's reversed */
inline bool ProveEq(const Ex& a, const Ex& b, std::vector<Step>& la, std::vector<Step>& lb, Ex& na, Ex& nb, int nodes = 300) {
  Reducer ra, rb;
  na = ra.Reduce(a);
  nb = rb.Reduce(b);
  la = ra.steps;
  lb = rb.steps;
  if (na == nb) { return true; }
  std::map<std::string, std::pair<Ex, int>> seen[2];  //key => form, side
  std::vector<Ex> front[2] = {{na}, {nb}};
  seen[0][ExKey(na)] = {na, 0};
  seen[1][ExKey(nb)] = {nb, 1};
  int tried = 0;
  for (int round = 0; round < 4 && tried < nodes; round++) {
    for (int s = 0; s < 2; s++) {
      std::vector<Ex> next;
      for (const Ex& f : front[s]) {
        std::function<void(const Ex&, std::vector<int>&)> walk = [&](const Ex& x, std::vector<int>& at) {
          for (const Rule* r : AllRules()) {
            for (int back = 0; back < 2 && tried < nodes; back++) {
              if (back && r->def) { continue; }
              Ex y;
              if (!Rewrite(f, at, *r, back, y)) { continue; }
              Ex z = Reduce(y);
              std::string k = ExKey(z);
              tried++;
              if (seen[s].contains(k)) { continue; }
              seen[s][k] = {z, s};
              if (seen[1 - s].contains(k)) { na = nb = z; return; }
              next.push_back(z);
            }
          }
          for (size_t k = 0; k < x.a.size(); k++) { at.push_back(k); walk(x.a[k], at); at.pop_back(); }
        };
        std::vector<int> at;
        walk(f, at);
        if (na == nb) { la.push_back({{}, nullptr, false, "search", na}); return true; }
      }
      front[s] = next;
    }
  }
  return false;
}

/******************** BACKGROUND ***********************/
/* Data/algebra.txt: lines of written math. "x + y = y + x" a rule about numbers; "define: x − y = x + (−1)·y" a
   definition; "name commutative: x ∘ y = y ∘ x" a property's name (∘, ⋆ stand for any operation, e for an element) */
inline bool RuleOf(const std::string& text, Rule& r) {
  Ex e;
  if (!ReadFormula(text, e) || e.op != "=" || e.a.size() != 2) { return false; }
  r.lhs = e.a[0];
  r.rhs = e.a[1];
  LettersOf(r.lhs, r.metas);
  LettersOf(r.rhs, r.metas);
  return true;
}
/* A rule's letters renamed apart (x => ⟨x⟩): what's told of letters in a story (let x be a vector) doesn't touch it.
   Public: the names back, for writing it */
//Every use of a letter renamed: as a letter, a function's name (f(i)), a sum's or family's index
inline Ex RenameAll(const Ex& e, const std::string& from, const std::string& to) {
  Ex r = e;
  if ((r.IsVar() || r.op == "of" || r.op == "Σ" || r.op == "fam" || r.op == "sub") && r.name == from) { r.name = to; }
  for (Ex& x : r.a) { x = RenameAll(x, from, to); }
  return r;
}
inline void Private(Rule& r) {
  std::set<std::string> ms;
  for (const std::string& m : r.metas) {
    std::string p = "⟨" + m + "⟩";
    r.lhs = RenameAll(r.lhs, m, p);
    r.rhs = RenameAll(r.rhs, m, p);
    if (r.kinds.contains(m)) { r.kinds[p] = r.kinds[m]; r.kinds.erase(m); }
    ms.insert(p);
  }
  r.metas = ms;
}
inline Rule Public(const Rule& r) {
  Rule o = r;
  std::set<std::string> ms;
  for (const std::string& m : r.metas) {
    if (!m.starts_with("⟨")) { ms.insert(m); continue; }
    std::string p = m.substr(3, m.size() - 6);
    o.lhs = RenameAll(o.lhs, m, p);
    o.rhs = RenameAll(o.rhs, m, p);
    if (o.kinds.contains(m)) { o.kinds[p] = o.kinds[m]; o.kinds.erase(m); }
    ms.insert(p);
  }
  o.metas = ms;
  return o;
}
inline bool LoadAlgebra(const std::string& path) {
  std::ifstream in(path);
  if (!in) { std::cerr << "can't open " << path << "\n"; return false; }
  background.clear();
  properties.clear();
  std::string line;
  while (std::getline(in, line)) {
    if (size_t c = line.find("//"); c != std::string::npos) { line = line.substr(0, c); }
    while (!line.empty() && std::isspace((unsigned char)line.back())) { line.pop_back(); }
    if (line.empty()) { continue; }
    Rule r;
    r.from = "background";
    if (line.starts_with("name ")) {
      size_t colon = line.find(':');
      if (colon == std::string::npos || !RuleOf(line.substr(colon + 1), r)) { std::cerr << "algebra.txt: can't read " << line << "\n"; continue; }
      r.metas.erase("e");
      properties.push_back({line.substr(5, colon - 5), r});
      continue;
    }
    if (line.starts_with("define:")) { r.def = true; line = line.substr(7); }
    if (line.starts_with("one way:")) { r.def = true; line = line.substr(8); }  //used left to right only, like a definition
    std::vector<std::string> lits;  //x^(a + c) = c... where x, c are numerals: those letters only take numerals
    if (size_t wh = line.find(" where "); wh != std::string::npos) {
      std::string cond = line.substr(wh + 7);
      line = line.substr(0, wh);
      bool non = cond.find(" not ") != std::string::npos;
      size_t are = cond.find(non ? " are not numerals" : " are numerals"), is = cond.find(non ? " is not a numeral" : " is a numeral");
      cond = cond.substr(0, std::min(are, is));
      if (non) { cond = "!" + cond; }
      for (char& ch : cond) { if (ch == ',') { ch = ' '; } }
      std::istringstream ws(cond);
      for (std::string l; ws >> l;) { if (l != "and") { lits.push_back(l); } }
    }
    if (!RuleOf(line, r)) { std::cerr << "algebra.txt: can't read " << line << "\n"; continue; }
    bool non = !lits.empty() && lits[0].starts_with("!");
    if (non) { lits[0] = lits[0].substr(1); }
    for (const std::string& l : lits) { r.kinds[l] = non ? "nonnumeral" : "numeral"; }
    Private(r);
    background.push_back(r);
  }
  Rank();
  return true;
}
//A rule's name from its property: the commutativity of + (on vectors)
inline std::string NameOf(const Rule& r, const std::string& on) {
  std::string op, over;
  Ex el;
  std::string p = PropertyOf(r, &op, &el, &over);
  if (p.empty()) { return ""; }
  const Form* f = notation.Head(op);
  std::string o = f ? f->text : op;
  static const std::map<std::string, std::string> nouns = {{"commutative", "commutativity"}, {"associative", "associativity"}, {"idempotent", "idempotence"}, {"distributive", "distributivity"}};
  std::string word = p;
  for (auto& [a, n] : nouns) { if (p.starts_with(a)) { word = n + p.substr(a.size()); } }
  if (p.starts_with("identity") || p.starts_with("absorbing")) { word = (p.starts_with("identity") ? "the identity " : "the absorbing ") + WriteEx(el, Style::Text); return word + " of " + o + (on.empty() ? "" : " on " + on); }
  if (!over.empty()) { const Form* g = notation.Head(over); o += " over " + (g ? g->text : over); }
  return "the " + word + " of " + o + (on.empty() ? "" : " on " + on);
}

/******************** LEARNING AN ALGEBRA ***********************/
/* Explore(kind, ops): terms over the kind's operations (letters u, v, w of the kind; k, j numbers; 0, 1), built up by
   size from one representative of each class; each is worked out on random examples (sample: a random value of a
   kind); terms that agree on every example are conjectured equal, smallest first; a conjecture the rules known
   already make equal is skipped; the others are proved through general structures (prove) and kept as rules.
   Out: the rules learned (proved) and what held on the examples but wasn't proved (guesses) */
inline std::string PluralOf(const std::string& k) { return k.ends_with("ix") || k.ends_with("ex") ? k.substr(0, k.size() - 2) + "ices" : k + "s"; }
struct Discovery { std::vector<Rule> laws, guesses; int terms = 0; std::map<std::string, std::string> constants; };
//A constant's name: its parts' numeral in bold if they're all one digit ((0 0 0): 𝟎), else c₁, c₂, ...
inline std::string ConstantName(const Ex& v, int n) {
  std::set<std::string> ps;
  std::function<void(const Ex&)> parts = [&](const Ex& x) { if (x.op == "vec" || x.op == "mat" || x.op == "row") { for (const Ex& y : x.a) { parts(y); } } else { ps.insert(ExKey(x)); } };
  parts(v);
  if (ps.size() == 1 && ps.begin()->size() == 1 && std::isdigit((unsigned char)(*ps.begin())[0])) { return Utf8(0x1D7CE + ((*ps.begin())[0] - '0')); }
  return "c" + Utf8(0x2080 + n);
}
inline Discovery Explore(const std::string& kind, const std::vector<std::string>& ops,
                         const std::function<bool(const std::string&, std::mt19937&, Ex&)>& sample,
                         const std::function<bool(const Ex&, const Ex&, std::vector<std::string>&)>& prove,
                         int most = 7) {
  Discovery out;
  std::map<std::string, std::string> keep = letterKinds;  //u, v, w are of the kind while exploring
  for (const std::string& v : {"u", "v", "w"}) { letterKinds[v] = kind; }
  for (const std::string& v : {"k", "j"}) { letterKinds.erase(v); }
  struct Restore { std::map<std::string, std::string>& lk, keep; ~Restore() { lk = keep; } } restore{letterKinds, keep};
  std::mt19937 rng(12345);
  const int N = 8;  //examples each term is valued on (5 let k²j = 2kj hold by chance)
  std::vector<std::string> kvars = {"u", "v", "w"}, nvars = {"k", "j"};
  std::vector<std::map<std::string, Ex>> envs(N);
  for (int s = 0; s < N; s++) {
    for (const std::string& v : kvars) { Ex x; if (!sample(kind, rng, x)) { return out; } envs[s][v] = x; }
    for (const std::string& v : nvars) { Ex x; sample("number", rng, x); envs[s][v] = x; }
  }
  std::vector<Ex> last(N);  //the values value() found, by sample
  auto value = [&](const Ex& t, int s, std::string& key) {
    Ex x = t;
    for (auto& [v, val] : envs[s]) { x = SubstVar(x, v, val); }
    Ex r = Reduce(x);
    last[s] = r;
    //a value: a numeral, or a structure of values ((4 4 −1) + 1 isn't: + has no meaning there)
    std::function<bool(const Ex&)> ground = [&](const Ex& y) {
      if (Lit(y)) { return true; }
      if (y.op != "vec" && y.op != "mat" && y.op != "row") { return false; }
      for (const Ex& z : y.a) { if (!ground(z)) { return false; } }
      return true;
    };
    if (!ground(r)) { return false; }
    key += ExKey(r) + "|";
    return true;
  };
  struct Class { Ex rep; std::string kind; };
  std::set<std::string> said;  //equations conjectured already
  std::map<std::string, Ex> meaning;  //a constant => what it was found as, with a letter of its own (𝟎 => 0z)
  auto Defined = [&](const Ex& t) {
    Ex x = t;
    for (auto& [c, m] : meaning) { x = SubstVar(x, c, m); }
    return x;
  };
  std::map<std::string, Class> classes;  //fingerprint => smallest term
  std::vector<std::vector<Ex>> bySize(most + 1);
  auto canonical = [&](const Ex& t) {  //letters first used in order: u before v, k before j
    std::vector<std::string> seenK, seenN;
    std::function<void(const Ex&)> walk = [&](const Ex& x) {
      if (x.IsVar()) {
        auto& s = std::ranges::find(kvars, x.name) != kvars.end() ? seenK : seenN;
        if (std::ranges::find(s, x.name) == s.end()) { s.push_back(x.name); }
      }
      for (const Ex& y : x.a) { walk(y); }
    };
    walk(t);
    for (size_t k = 0; k < seenK.size(); k++) { if (seenK[k] != kvars[k]) { return false; } }
    for (size_t k = 0; k < seenN.size(); k++) { if (seenN[k] != nvars[k]) { return false; } }
    return true;
  };
  auto consider = [&](const Ex& t, int size) {
    std::string key;
    for (int s = 0; s < N; s++) { if (!value(t, s, key)) { return; } }
    out.terms++;
    if (std::getenv("TAI_EXPLORE")) { std::cerr << "term " << ExKey(t) << " => " << key.substr(0, 60) << "\n"; }  //FOR TESTING
    auto it = classes.find(key);
    std::set<std::string> lets;
    LettersOf(t, lets);
    for (auto& [c, k] : out.constants) { lets.erase(c); }
    bool same = true;  //one value on every example: a constant, if t has letters (0u: the zero vector)
    for (int k = 1; k < N; k++) { same &= last[k] == last[0]; }
    if (it == classes.end() && same && !lets.empty() && !Lit(last[0])) {
      std::string c = ConstantName(last[0], out.constants.size() + 1);
      Ex t2 = t;  //the same with its letters others: u => w
      for (const std::string& l : lets) { t2 = SubstVar(t2, l, Ex::Var(std::ranges::find(kvars, l) != kvars.end() ? "w" : "j")); }
      std::vector<std::string> steps;
      if (!(t2 == t) && prove(t, t2, steps)) {
        out.constants[c] = kind;
        letterKinds[c] = kind;
        {
          Ex m = t;
          int z = 0;
          for (const std::string& l : lets) {
            bool k = std::ranges::find(kvars, l) != kvars.end();
            std::string fresh = (k ? "ζ" : "η") + Utf8(0x2080 + ++z);
            if (k) { letterKinds[fresh] = kind; }
            m = SubstVar(m, l, Ex::Var(fresh));
          }
          meaning[c] = m;
        }
        restore.keep[c] = kind;
        for (int k = 0; k < N; k++) { envs[k][c] = last[0]; }
        Rule r;
        r.lhs = t;
        r.rhs = Ex::Var(c);
        r.metas = lets;
        for (const std::string& m : lets) { r.kinds[m] = std::ranges::find(kvars, m) != kvars.end() ? kind : "number"; }
        r.from = "proved";
        //r.name = "the same for every " + std::string(std::ranges::find(kvars, *lets.begin()) != kvars.end() ? kind : "number") + ": call it " + c;
        r.name = "the " + kind + " " + c + " that " + WriteEx(t, Style::Text) + " is for every " + *lets.begin();
        r.proof = steps;
        out.laws.push_back(r);
        said.insert(ExKey(t) + "=" + c);
        Private(r);
        learned.push_back(r);
        Rank();
        classes[key] = {Ex::Var(c), ""};
        bySize[1].push_back(Ex::Var(c));
        return;
      }
    }
    if (it == classes.end()) { classes[key] = {t, ""}; bySize[size].push_back(t); return; }
    //if (!canonical(t)) { return; }
    (void)canonical;
    Ex rep = it->second.rep;
    Ex lhs = t;
    {  //the equation's letters renamed by first use (v + u = u + v => u + v = v + u)
      std::vector<std::string> seenK, seenN;
      std::function<void(const Ex&)> walk = [&](const Ex& x) {
        bool letter = std::ranges::find(kvars, x.name) != kvars.end() || std::ranges::find(nvars, x.name) != nvars.end();  //not a constant (𝟎)
        if (x.IsVar() && letter) {
          auto& s2 = std::ranges::find(kvars, x.name) != kvars.end() ? seenK : seenN;
          if (std::ranges::find(s2, x.name) == s2.end()) { s2.push_back(x.name); }
        }
        for (const Ex& y : x.a) { walk(y); }
      };
      walk(lhs);
      walk(rep);
      std::map<std::string, std::string> to;
      for (size_t k = 0; k < seenK.size(); k++) { to[seenK[k]] = kvars[k]; }
      for (size_t k = 0; k < seenN.size(); k++) { to[seenN[k]] = nvars[k]; }
      auto rename = [&](const Ex& x) { Ex y = x; for (auto& [a, b] : to) { y = SubstVar(y, a, Ex::Var("‹" + b + "›")); } for (auto& [a, b] : to) { y = SubstVar(y, "‹" + b + "›", Ex::Var(b)); } return y; };
      lhs = rename(lhs);
      rep = rename(rep);
    }
    const Ex& t2 = lhs;
    if (t2 == rep || !said.insert(ExKey(t2) + "=" + ExKey(rep)).second) { return; }
    //known already? the rules so far make them one
    Ex a = Reduce(t2), b = Reduce(rep);
    if (std::getenv("TAI_EXPLORE")) { std::cerr << "conjecture " << ExKey(t2) << " = " << ExKey(rep) << (a == b ? " known" : "") << "\n"; }  //FOR TESTING
    if (a == b) { return; }
    Rule r;
    r.lhs = t2;
    r.rhs = rep;
    LettersOf(t2, r.metas);
    LettersOf(rep, r.metas);
    for (auto& [c, k] : out.constants) { r.metas.erase(c); }
    for (const std::string& m : r.metas) { if (std::ranges::find(kvars, m) != kvars.end()) { r.kinds[m] = kind; } else { r.kinds[m] = "number"; } }
    r.from = "proved";
    std::vector<std::string> steps;
    bool proved = prove(Defined(t2), Defined(rep), steps);
    if (std::getenv("TAI_EXPLORE")) { std::cerr << "  proved " << proved << "\n"; }  //FOR TESTING
    if (proved) {
      r.proof = steps;
      r.name = NameOf(r, kind == "number" ? "" : PluralOf(kind));
      out.laws.push_back(r);
      Private(r);
      learned.push_back(r);
      Rank();
    } else {
      r.from = "guessed";
      out.guesses.push_back(r);
    }
  };
  size_t first = learned.size();  //this kind's laws start here
  for (const std::string& v : kvars) { consider(Ex::Var(v), 1); }
  for (const std::string& v : nvars) { consider(Ex::Var(v), 1); }
  consider(Ex::Num(0), 1);
  consider(Ex::Num(1), 1);
  for (int size = 3; size <= most; size += 2) {
    size_t nc = out.constants.size();  //a constant found at this size: the size again with it (u + 𝟎)
    //for (int ls = 1; ls < size - 1; ls += 2) {
    for (int ls = size - 2; ls >= 1; ls -= 2) {  //left-nested first: (u + v) + w is met before u + (v + w), so associativity is what's found
      int rs = size - 1 - ls;
      std::vector<Ex> L = bySize[ls], R = bySize[rs];  //copies: consider adds to bySize[size] only
      for (const std::string& op : ops) {
        for (const Ex& l : L) { for (const Ex& r : R) { consider(Ex::Op(op, {l, r}), size); } }
      }
    }
    if (out.constants.size() > nc) { size -= 2; }
  }
  //pruned: a law the others make true is dropped (u + (v + w) = v + (u + w), once + is commutative and associative); the last first, so the small ones stay and explain the big
  auto follows = [&](const Ex& a, const Ex& b) {
    std::vector<Step> la, lb;
    Ex na, nb;
    return ProveEq(a, b, la, lb, na, nb, 60);
  };
  for (int k = (int)out.laws.size() - 1; k >= 0; k--) {
    if (!out.laws[k].name.empty()) { continue; }  //named (an identity, associativity, a constant): the algebra's words, kept
    Rule held = learned[first + k];
    learned.erase(learned.begin() + first + k);
    Rank();
    if (std::getenv("TAI_EXPLORE")) { std::cerr << "prune " << ExKey(out.laws[k].lhs) << " => " << ExKey(Reduce(out.laws[k].lhs)) << " vs " << ExKey(Reduce(out.laws[k].rhs)) << "\n"; }  //FOR TESTING
    if (follows(out.laws[k].lhs, out.laws[k].rhs)) { out.laws.erase(out.laws.begin() + k); continue; }  //public letters: of the kind
    learned.insert(learned.begin() + first + k, held);
    Rank();
  }
  for (size_t k = 0; k < out.guesses.size();) {  //guesses the laws explain
    if (follows(out.guesses[k].lhs, out.guesses[k].rhs)) { out.guesses.erase(out.guesses.begin() + k); } else { k++; }
  }
  return out;
}
