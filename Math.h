#pragma once
#include <functional>
#include <numeric>
#include <map>
#include <set>
#include <string>
#include <vector>
#include "Notation.h"
#include "Algebra.h"
#include "World.h"

/******************** MATH ***********************/
/* Mathematics in the mind's own meanings (the user's choice, 2026-12-14): expressions are terms like any other, and
   proofs are steps it can say.
     x plus y, two times k, x minus one   plus(x, y), times(2, k), minus(x, 1): operators (types.txt operator)
     the sum of x and y                   of(the(sum), and(x, y)): as plus (product: times, difference: minus)
     two times some number plus one       said flat, times binds first: plus(times(2, #), 1); # the number some
                                          number stands for (a witness)
     a letter (x, k)                      any number
   //Normal form (Poly): a sum of whole-number multiples of products of letters (2k + 2m), so equal expressions are
   //the same form, and each rewrite is a step: x plus y is two times k plus two times m, that is two times the sum of
   //k and m.
   Normal form: the engine's (Rewrite.h, by Data/algebra.txt's number rules: 2026-12-15), an Ex the proof methods
   read directly (NUMBERS IN NORMAL FORM): a sum of numeral multiples of products of factors (2k + 2m), so equal
   expressions are the same Ex, and each rewrite is a step: x plus y is two times k plus two times m, that is two
   times the sum of k and m. Function values (f(n + 1)) and sums (Σ, index #i) are Ex nodes, opaque to the engine
   Definitions are told, as rules with a witness (x is even if and only if x is two times some number): unfolded,
   a fact gives a new number (x is even: x is two times some number k); folded, an expression of that shape is one
   (two times the sum of k and m is even, the sum of k and m being a number: sums and products of numbers are).
   Proof methods (todo.txt LOGIC):
     direct          suppose the premises, unfold them, put the expression in normal form, fold it into the goal
     contradiction   the goal's opposite: what the expression is (odd) can't also be the goal (even): two times a
                     number would be one, and one isn't two times any whole number. Definitions sharing a multiplier
                     with different remainders exclude each other (division leaves one remainder)
     cases           a number with nothing said of it: each remainder the definitions cover (every number is even
                     or odd: two leaves zero or one), proved one by one
     construction, counter-example   among small numbers (World.h PROOF METHODS)
     induction       along the order told functions work down in (RECURSION, INDUCTION): starts, stride, letter
     equations, comparisons   x plus y is y plus x; n times n is greater than two times n if n is at least three
   //PROBLEM: no induction yet (a step from n to n plus one needs statements about n, e.g. sums up to n)
   PROBLEM: sums up to n (the sum of the numbers from one to n) aren't read: tell them as a function (s of n plus
   one is s of n plus n plus one)
   //PROBLEM: no powers, division or inequalities; witnesses are whole numbers only
   //PROBLEM: powers only to a number (n², not 2ⁿ); division only where it's exact; witnesses are whole numbers only
   Multipliers are fractions (Q: 1/2 + 1/3 = 5/6, n/2 + n/2 = n, 2.5); division by a number is a fraction
   //PROBLEM: powers only to a number (n², 2^(-1), not 2ⁿ: exponents aren't Polys), so positional numerals (bᴺ) and
   //  geometric sums (repeating decimals: Σ 9/10ᵏ = 1 − 1/10ⁿ) can't be stated; no limits; witnesses are whole numbers
   Letter exponents (Poly POWERS): 2ⁿ⁺¹ = 2·2ⁿ, 4ⁿ = 2²ⁿ, 6ⁿ/3ⁿ = 2ⁿ; geometric sums prove by induction
   (9/10 + … + 9/10ⁿ = 1 − 1/10ⁿ); a power of a number at least one is at least one (2ⁿ ≥ n + 1 by induction on n)
   PROBLEM: no limits (0.999… = 1), no "for every N there is" (positional numerals: every number below bᴺ has N
     digits), witnesses are whole numbers; spoken powers (two to the n) aren't read
   PROBLEM: a proof isn't kept as a belief with its steps as reasons yet (why? after a proof)
   Written math (Notation.h): a formula is one token, read into Ex, its term built from Ex (+(n*, 1), Σ(i*, 1, n*,
   i*)); spoken terms are read into Ex flat (Flatten), so both reach Poly the same way (Eval). Proofs are said in a
   style (sayStyle): Words (Speak.h), or Text, TeX, Ascii through the notation's writer; Auto: as it was asked (a
   formula in it: Text). Sums (Σ_{i=1}^{n} body, or 1 + 3 + … + (2n + 1)) are function values defined by their
   own recursion (SUMS), so induction works on them like on told functions */
/******************** FRACTIONS ***********************/
//struct Q moved to Rewrite.h (numerals' values, for the engine too)
/*(******************** FRACTIONS ***********************)
(* An exact fraction n/d (d > 0, lowest terms): Poly's multipliers, so 1/2 + 1/2 = 1 and n/2 + n/2 = n.
   PROBLEM: overflow past long long isn't caught (fine for proofs' small numbers) *)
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

*/
/*(retired 2026-12-15: Poly, the proofs' view of a normal form; they read the engine's Ex now: Math NUMBERS IN NORMAL FORM)
using Mono = std::vector<std::string>;  //letters multiplied, sorted: {k, m} is k times m; {} a number alone; @f(...) a function's value
inline std::map<std::string, std::pair<std::string, std::map<Mono, Q>>> polyApps;  //a function value's name => its function and argument (Poly::App)
struct Poly {
  //std::map<Mono, long long> c;  //monomial => its whole-number multiplier (none 0)
  std::map<Mono, Q> c;  //monomial => its multiplier, a fraction (none 0)

  static Poly Num(Q v) { Poly p; if (v != 0) { p.c[{}] = v; } return p; }
  static Poly Letter(const std::string& l) { Poly p; p.c[{l}] = 1; return p; }
  (* THE ENGINE'S NORMAL FORM. A Poly is no algebra of its own (2026-12-15): it's how the proofs read a number's
     normal form, a sum of numeral multiples of products of factors (letters, function values, powers). Every sum,
     product, power and substitution is worked out by the engine (Rewrite.h Reduce, by Data/algebra.txt's number
     rules) and read back (Read); a function value is one opaque factor (its name), so the engine only sees
     numbers' arithmetic. Worked-out forms are remembered until the rules change (ruleGen) *)
  static Ex ToEx(const Poly& p) { return ToExBy(p, [](const std::string&) { return Ex(); }); }
  //Written as the engine reads it; by: what a factor stands for instead (an empty Ex: itself)
  static Ex ToExBy(const Poly& p, const std::function<Ex(const std::string&)>& by) {
    Ex out;
    bool any = false;
    for (auto& [m, v] : p.c) {
      Ex t;
      bool has = false;
      if (v != 1 || m.empty()) { t = LitEx(v); has = true; }
      for (const std::string& x : m) {
        Ex f = by(x);
        if (f.op.empty() && !f.IsNum() && !f.IsVar()) { f = IsPow(x) ? Ex::Op("^", {ToExBy(Base(x), by), ToExBy(Exp(x), by)}) : Ex::Var(x); }
        t = has ? Ex::Op("·", {t, f}) : f;
        has = true;
      }
      out = any ? Ex::Op("+", {out, t}) : t;
      any = true;
    }
    return any ? out : Ex::Num(0);
  }
  //A normal form read: false if it isn't a sum of numeral multiples of products (1/(n + 1))
  static bool Read(const Ex& e, Poly& p) {
    Q q;
    if (Lit(e, &q)) { p = Num(q); return true; }
    if (e.IsVar()) { p = Letter(e.name); return true; }
    Poly a, b;
    if (e.op == "+" && e.a.size() == 2) {
      if (!Read(e.a[0], a) || !Read(e.a[1], b)) { return false; }
      p = a;
      for (auto& [m, v] : b.c) { if ((p.c[m] += v) == 0) { p.c.erase(m); } }
      return true;
    }
    if (e.op == "·" && e.a.size() == 2) {
      if (!Read(e.a[0], a) || !Read(e.a[1], b)) { return false; }
      p = {};
      for (auto& [ma, x] : a.c) {  //factors side by side (the engine has multiplied out already)
        for (auto& [mb, y] : b.c) {
          Mono m = ma;
          m.insert(m.end(), mb.begin(), mb.end());
          std::ranges::sort(m);
          if ((p.c[m] += x * y) == 0) { p.c.erase(m); }
        }
      }
      return true;
    }
    if (e.op == "^" && e.a.size() == 2) {
      if (!Read(e.a[0], a) || !Read(e.a[1], b)) { return false; }
      bool whole = b.Const() && b.Coef().Whole() && !b.c.empty();
      if (whole && b.Value() > 0 && b.Value() <= 64 && a.c.size() == 1 && a.c.begin()->second == 1) {  //x²: x twice
        Mono m;
        for (long long k = 0; k < b.Value(); k++) { m.insert(m.end(), a.c.begin()->first.begin(), a.c.begin()->first.end()); }
        std::ranges::sort(m);
        p = {};
        p.c[m] = 1;
        return true;
      }
      if (whole && b.Value() < 0 && a.c.size() != 1) { return false; }  //1/(n + 1): no normal form
      p = RawPow(a, b);
      return true;
    }
    return false;
  }
  static inline std::unordered_map<std::string, Poly> worked;
  static inline int workedGen = -1;
  //e worked out by the engine and read; false if it has no normal form
  static bool Work(const Ex& e, Poly& p) {
    if (workedGen != ruleGen) { worked.clear(); workedGen = ruleGen; }
    std::string key = ExKey(e);
    if (auto it = worked.find(key); it != worked.end()) { p = it->second; return !(p.c.size() == 1 && p.c.contains({"⊥"})); }
    if (std::getenv("TAI_WORK")) { std::cerr << "worked " << key << "\n"; }  //FOR TESTING
    auto keep = unfold;
    unfold = nullptr;  //nothing here to unfold: function values are opaque
    bool ok = Read(Reduce(e), p);
    unfold = keep;
    if (!ok) { p = Letter("⊥"); }
    worked[key] = p;
    return ok;
  }
  static Poly Worked(const Ex& e) { Poly p; if (!Work(e, p)) { std::cerr << "Poly: no normal form for " << ExKey(e) << "\n"; return {}; } return p; }
  Poly operator+(const Poly& o) const {
    if (c.empty()) { return o; }
    if (o.c.empty()) { return *this; }
    return Worked(Ex::Op("+", {ToEx(*this), ToEx(o)}));
  }
  Poly operator*(Q k) const {
    if (k == 0 || c.empty()) { return {}; }
    if (k == 1) { return *this; }
    return Worked(Ex::Op("·", {LitEx(k), ToEx(*this)}));
  }
  Poly operator-(const Poly& o) const { return *this + o * -1; }
  Poly operator*(const Poly& o) const {
    if (c.empty() || o.c.empty()) { return {}; }
    return Worked(Ex::Op("·", {ToEx(*this), ToEx(o)}));
  }
  (*(old: Poly's own arithmetic, before the engine did it)
  Poly operator+(const Poly& o) const {
    Poly r = *this;
    for (auto& [m, v] : o.c) { if ((r.c[m] += v) == 0) { r.c.erase(m); } }
    return r;
  }
  Poly operator*(Q k) const {
    Poly r;
    if (k != 0) { for (auto& [m, v] : c) { r.c[m] = v * k; } }
    return r;
  }
  Poly operator*(const Poly& o) const {
    Poly r;
    for (auto& [a, x] : c) {
      for (auto& [b, y] : o.c) {
        Mono m = a;
        m.insert(m.end(), b.begin(), b.end());
        std::ranges::sort(m);
        r = r + MergePowers(m, x * y);
      }
    }
    return r;
  }
  *)
  bool operator==(const Poly&) const = default;
  bool Const() const { return c.empty() || (c.size() == 1 && c.begin()->first.empty()); }
  //long long Value() const { auto it = c.find({}); return it == c.end() ? 0 : it->second; }
  long long Value() const { Q q = Coef(); return q.n / q.d; }  //the number alone, whole part (Coef: exactly)
  Q Coef() const { auto it = c.find({}); return it == c.end() ? Q(0) : it->second; }
  bool Whole() const { for (auto& [m, v] : c) { if (!v.Whole()) { return false; } } return true; }
  //Is every multiplier a whole multiple of k? q: this over k
  bool Divides(long long k, Poly& q) const {
    if (!k) { return false; }
    q = {};
    for (auto& [m, v] : c) {
      Q x = v / Q(k);
      if (!v.Whole() || !x.Whole()) { return false; }
      q.c[m] = x;
    }
    return true;
  }
  (* A function's value (f of n plus one) is one factor, named by the function and its argument's normal form, so
     equal arguments are the same value: @f(1;1.n;) *)
  static bool IsApp(const std::string& x) { return x.starts_with("@"); }
  std::string Key() const {
    std::string s;
    for (auto& [m, v] : c) { s += v.Str(); for (const std::string& x : m) { s += "." + x; } s += ";"; }
    return s;
  }
  static Poly App(const std::string& fn, const Poly& arg) {
    if (fn.starts_with("_") && arg.Const() && arg.Coef().Whole() && arg.Value() >= 0) {  //a_{i}, i = 3: the letter a₃ (Notation.h SubEx)
      return Letter(SubEx(fn.substr(1), {Ex::Num(arg.Value())}).name);
    }
    std::string n = "@" + fn + "(" + arg.Key() + ")";
    polyApps[n] = {fn, arg.c};
    return Letter(n);
  }
  static std::string Fn(const std::string& a) { return polyApps.at(a).first; }
  static Poly Arg(const std::string& a) { Poly p; p.c = polyApps.at(a).second; return p; }
  //An argument's parts by place (‹1›, ‹2›, ...): g(x, y), a_{ij}, a power's base and exponent
  static std::vector<Poly> Places(const Poly& arg) {
    std::vector<Poly> out;
    for (int k = 1;; k++) {
      std::string mark = "‹" + std::to_string(k) + "›";
      Poly at;
      for (auto& [m, v] : arg.c) {
        auto it = std::ranges::find(m, mark);
        if (it == m.end()) { continue; }
        Mono rest = m;
        rest.erase(rest.begin() + (it - m.begin()));
        at.c[rest] = v;
      }
      if (at.c.empty()) { break; }
      out.push_back(at);
    }
    return out;
  }

  (* POWERS. bᴱ with E not a whole number is one factor, @^ with base and exponent by place, in a normal form:
       a whole constant in E is multiplied out             2ⁿ⁺¹ = 2·2ⁿ, x^(k+2) = x²xᵏ
       a number base is its primes, a product its factors 4ⁿ = 2²ⁿ, 6ⁿ = 2ⁿ3ⁿ, (1/2)ⁿ = 2⁻ⁿ, (xy)ⁿ = xⁿyⁿ
       a power's power multiplies exponents                (2ⁿ)ᵐ = 2ⁿᵐ
       powers of one base in a product add exponents       2ⁿ·2ᵐ = 2ⁿ⁺ᵐ, 2ⁿ·2⁻ⁿ = 1
     so equal powers are one factor. Substituting a number for the exponent's letter works it out (2ⁿ, n = 3: 8).
     PROBLEM: a letter times its power isn't merged (x·xⁿ stays, x^(n+1) is written x·xⁿ: the same form, but
       x⁻¹·xⁿ and x^(n−1) differ); (−1)ⁿ doesn't know (−1)²ⁿ = 1; 0ⁿ stays a power; a sum's power stays one factor *)
  static bool IsPow(const std::string& x) { return x.starts_with("@^"); }
  static Poly Base(const std::string& x) { return Places(Arg(x))[0]; }
  static Poly Exp(const std::string& x) { auto ps = Places(Arg(x)); return ps.size() > 1 ? ps[1] : Poly{}; }
  static Poly RawPow(const Poly& b, const Poly& e) {  //bᴱ as one factor, as given
    if (e.c.empty()) { return Num(1); }
    //Poly arg = b * Letter("‹1›") + e * Letter("‹2›");
    Poly arg;  //base and exponent marked by place: tags, not arithmetic
    for (auto& [m, v] : b.c) { Mono x = m; x.push_back("‹1›"); std::ranges::sort(x); arg.c[x] = v; }
    for (auto& [m, v] : e.c) { Mono x = m; x.push_back("‹2›"); std::ranges::sort(x); arg.c[x] = v; }
    std::string n = "@^(" + b.Key() + ")(" + e.Key() + ")";
    polyApps[n] = {"^", arg.c};
    return Letter(n);
  }
  (*(old: powers worked out by Poly itself; now Data/algebra.txt's power rules and Rewrite.h PrimePowers)
  static std::vector<std::pair<long long, int>> Primes(long long n) {
    std::vector<std::pair<long long, int>> out;
    for (long long p = 2; p * p <= n; p++) {
      int k = 0;
      while (n % p == 0) { n /= p; k++; }
      if (k) { out.push_back({p, k}); }
    }
    if (n > 1) { out.push_back({n, 1}); }
    return out;
  }
  //b to a whole number k (negative only for a number base); false if it can't be
  static bool WholePow(const Poly& b, long long k, Poly& p) {
    if (k > 64 || k < -64) { return false; }
    Poly x = b;
    if (k < 0) {
      if (!b.Const() || b.Coef() == 0) { return false; }
      x = Num(Q(1) / b.Coef());
    }
    p = Num(1);
    for (long long i = 0; i < std::abs(k); i++) { p = p * x; }
    return true;
  }
  static bool Pow(const Poly& b, const Poly& e, Poly& p) {
    Q c = e.Coef();
    long long whole = c.Whole() ? c.n : 0;
    Poly rest = e - Num(whole);
    if (rest.c.empty()) {
      if (WholePow(b, whole, p)) { return true; }
      if (b.c.size() != 1) { return false; }
      rest = e;  //x⁻¹: kept as a power
      whole = 0;
    }
    Poly head;
    if (!WholePow(b, whole, head)) { return false; }
    p = head * PowOf(b, rest);
    return true;
  }
  static Poly PowOf(const Poly& b, const Poly& e) {  //bᴱ, E with no whole constant: factor by factor
    if (b.c.size() != 1) { return RawPow(b, e); }  //(n + 1)ᵏ: one factor
    auto& [m, q] = *b.c.begin();
    Poly r = Num(1);
    if (q != 1) {
      if (q < 0) { r = r * RawPow(Num(-1), e); }
      long long n = q.n < 0 ? -q.n : q.n;
      for (auto& [pr, k] : Primes(n)) { r = r * RawPow(Num(pr), e * Q(k)); }
      for (auto& [pr, k] : Primes(q.d)) { r = r * RawPow(Num(pr), e * Q(-k)); }
    }
    for (const std::string& x : m) {
      if (IsPow(x)) { Poly t; if (Pow(Base(x), Exp(x) * e, t)) { r = r * t; } else { r = r * RawPow(Base(x), Exp(x) * e); } }
      else { r = r * RawPow(Letter(x), e); }
    }
    return r;
  }
  //1/b for b a number times powers (3·2ⁿ: 2⁻ⁿ/3); false for anything else (a letter, a sum)
  static bool Inverse(const Poly& b, Poly& inv) {
    if (b.c.size() != 1 || b.c.begin()->second == 0) { return false; }
    auto& [m, q] = *b.c.begin();
    inv = Num(Q(1) / q);
    for (const std::string& x : m) {
      if (!IsPow(x)) { return false; }
      Poly t;
      if (!Pow(Base(x), Exp(x) * Q(-1), t)) { return false; }
      inv = inv * t;
    }
    return true;
  }
  //A product's powers of one base made one: 2ⁿ·2ᵐ = 2ⁿ⁺ᵐ
  static Poly MergePowers(const Mono& m, Q k) {
    int n = 0;
    for (const std::string& x : m) { n += IsPow(x); }
    if (n < 2) { return Poly{{{m, k}}}; }
    Mono rest;
    std::map<std::string, std::pair<Poly, Poly>> by;  //base key => base, summed exponent
    for (const std::string& x : m) {
      if (!IsPow(x)) { rest.push_back(x); continue; }
      Poly b = Base(x);
      auto& [bb, ee] = by[b.Key()];
      bb = b;
      ee = ee + Exp(x);
    }
    bool merged = by.size() < (size_t)n;
    if (!merged) { return Poly{{{m, k}}}; }
    Poly r = Poly{{{rest, k}}};
    for (auto& [key, be] : by) {
      Poly t;
      if (!Pow(be.first, be.second, t)) { t = RawPow(be.first, be.second); }
      Poly s;  //multiplied in without merging again (one factor per base now)
      for (auto& [rm, rv] : r.c) {
        for (auto& [tm, tv] : t.c) {
          Mono u = rm;
          u.insert(u.end(), tm.begin(), tm.end());
          std::ranges::sort(u);
          if ((s.c[u] += rv * tv) == 0) { s.c.erase(u); }
        }
      }
      r = s;
    }
    return r;
  }
  //Letter l put as by: x => 2k + 1 (in function values too: f of x => f of 2k + 1)
  Poly Subst(const std::string& l, const Poly& by) const {
    Poly r;
    for (auto& [m, v] : c) {
      Poly t = Num(v);
      //for (const std::string& x : m) { t = t * (x == l ? by : Letter(x)); }
      for (const std::string& x : m) {
        if (IsPow(x)) {  //2ⁿ, n = 3: 8
          Poly b = Base(x).Subst(l, by), e = Exp(x).Subst(l, by), v;
          t = t * (Pow(b, e, v) ? v : RawPow(b, e));
          continue;
        }
        t = t * (x == l ? by : IsApp(x) ? App(Fn(x), Arg(x).Subst(l, by)) : Letter(x));
      }
      r = r + t;
    }
    return r;
  }
  *)
  //bᴱ worked out (2ⁿ⁺¹ = 2·2ⁿ, 4ⁿ = 2²ⁿ); false if it has no normal form
  static bool Pow(const Poly& b, const Poly& e, Poly& p) { return Work(Ex::Op("^", {ToEx(b), ToEx(e)}), p); }
  //1/b for b a number times powers (3·2ⁿ: 2⁻ⁿ/3); false for anything else (a letter, a sum)
  static bool Inverse(const Poly& b, Poly& inv) {
    if (b.c.size() != 1 || b.c.begin()->second == 0) { return false; }
    for (const std::string& x : b.c.begin()->first) { if (!IsPow(x)) { return false; } }
    return Work(Ex::Op("^", {ToEx(b), Ex::Num(-1)}), inv);
  }
  //Letter l put as by: x => 2k + 1 (in function values and powers too: f of x => f of 2k + 1; 2ⁿ, n = 3: 8)
  Poly Subst(const std::string& l, const Poly& by) const {
    Ex b = ToEx(by);
    std::function<Ex(const std::string&)> put = [&](const std::string& x) -> Ex {
      if (x == l) { return b; }
      if (IsApp(x) && !IsPow(x)) {
        Poly v = App(Fn(x), Arg(x).Subst(l, by));
        return ToEx(v);
      }
      return Ex();
    };
    return Worked(ToExBy(*this, put));
  }
  //A function value a put as by: f of m => m times m
  Poly SubstApp(const std::string& a, const Poly& by) const {
    Ex b = ToEx(by);
    return Worked(ToExBy(*this, [&](const std::string& x) { return x == a ? b : Ex(); }));
  }
  (*(old: before the engine)
  //A function value a put as by: f of m => m times m
  Poly SubstApp(const std::string& a, const Poly& by) const {
    Poly r;
    for (auto& [m, v] : c) {
      Poly t = Num(v);
      for (const std::string& x : m) { t = t * (x == a ? by : Letter(x)); }
      r = r + t;
    }
    return r;
  }
  *)
  //The letters, in function values' arguments too (f of n: n)
  std::set<std::string> Letters() const {
    std::set<std::string> out;
    //for (auto& [m, v] : c) { for (const std::string& x : m) { out.insert(x); } }
    for (auto& [m, v] : c) {
      for (const std::string& x : m) {
        if (!IsApp(x)) { out.insert(x); continue; }
        if (IsPow(x)) { for (const Poly& part : Places(Arg(x))) { for (const std::string& y : part.Letters()) { out.insert(y); } } continue; }
        for (const std::string& y : Arg(x).Letters()) { out.insert(y); }
      }
    }
    return out;
  }
  std::set<std::string> Apps() const {
    std::set<std::string> out;
    for (auto& [m, v] : c) { for (const std::string& x : m) { if (IsApp(x)) { out.insert(x); } } }
    return out;
  }
  //a's multiplier if a is only ever alone (3 f of m, not f of m times m); false if not
  bool Linear(const std::string& a, Q& k) const {
    k = 0;
    for (auto& [m, v] : c) {
      if (std::ranges::find(m, a) == m.end()) { continue; }
      if (m.size() != 1) { return false; }
      k = v;
    }
    return true;
  }
  bool IsAtom(std::string& a) const {  //exactly one function value, alone: f of m
    if (c.size() != 1 || c.begin()->second != 1 || c.begin()->first.size() != 1 || !IsApp(c.begin()->first[0])) { return false; }
    a = c.begin()->first[0];
    return true;
  }
};

*/
/******************** SUMS ***********************/
/* A sum is a function of its end (Σ_{i=a}^{n} body: S(n)), defined by its own recursion: S(a) = body(a), S(n + 1) =
   S(n) + body(n + 1) (S(a − 1) = 0: none added): Math::Unfold. In normal form its index is #i, so equal sums are
   one value; written with the letter it was read with, and as a series (1 + 3 + … + (2n + 1)) if it was read so */
//struct SumDef { std::string var; Poly body; long long from = 0; bool series = false; };
//inline std::map<std::string, SumDef> sumDefs;
struct SumLook { std::string var; bool series = false; };
inline std::map<std::string, SumLook> sumLook;  //a sum (Math::SumKey: start and body, index #i) => how it was read last: its index letter, as a series
inline Style sayStyle = Style::Words;  //how math is said (Math::Prove sets it)

struct Math {
  World& w;
  explicit Math(World& wd) : w(wd) {}

  /******************** NUMBERS IN NORMAL FORM ***********************/
  /* A number's normal form is the engine's (Rewrite.h Reduce, by Data/algebra.txt's number rules), and the proofs
     read that Ex directly (2026-12-15): a sum (Summands) of numeral multiples (MultOf) of products of factors:
     letters, powers (2ⁿ, x², (n + 1)ᵏ), and values the engine doesn't see into: a function's value f(n + 1), an
     indexed letter aᵢ, a sum Σ_{#i=a}^{n} body (its index always #i, so equal sums are equal Ex; written with the
     letter it was read with: sumLook). Work hands an expression to the engine with each value named by what it is
     (@f(1 + n)), so the engine only does arithmetic, and equal values sort alike; arithmetic on normal forms is the
     engine's too (Add, Sub, Mul, Scale, Put, PutAt). Worked-out forms are remembered until the rules change */
  struct Worked1 { bool ok = false; Ex out; std::vector<std::string> cites; };
  static inline std::unordered_map<std::string, Worked1> worked;
  static inline int workedGen = -1;
  //e's normal form; false if it isn't a number's (u a vector, 1/(n + 1), a ⊕ b with nothing told of ⊕). The rules
  //it took go to whoever is citing (Citing)
  static bool Work(const Ex& e, Ex& out) {
    if (workedGen != ruleGen) { worked.clear(); workedGen = ruleGen; }
    std::string key = ExKey(e);
    if (auto it = worked.find(key); it != worked.end()) { out = it->second.out; Cited(it->second.cites); return it->second.ok; }
    if (std::getenv("TAI_WORK")) { std::cerr << "worked " << key << "\n"; }  //FOR TESTING
    Worked1 w;
    {
      Citing in;  //what its parts took (f(n + 1)'s argument), then the engine's own steps
      std::map<std::string, Ex> named;  //@f(1 + n) => f(1 + n)
      Ex x;
      w.ok = Opaque(e, x, named);
      w.out = Ex::Num(0);
      if (w.ok) {
        auto keep = unfold;
        unfold = nullptr;  //nothing here to unfold: values are named
        std::vector<const Rule*> used;
        Ex r = Reduce(x, nullptr, &used);
        unfold = keep;
        w.ok = NumberShape(r);
        r = Numerals(r);
        for (auto& [n, v] : named) { r = Replace(r, Ex::Var(n), v); }
        w.out = r;
        for (const Rule* u : used) { Cited({RuleCite(*u)}); }
      }
      w.cites = in.got;
    }
    worked[key] = w;
    out = w.out;
    Cited(w.cites);
    return w.ok;
  }
  /* CITING THE ENGINE'S RULES. A proof's step says which rules made its expression what it is (That is k² + 4k + 4,
     by the distributivity of · over +). Whether a citation is said is the listener's (World.h LISTENER: Worth): each
     has a worth, how much it helps (citeWorth): a told definition (by the definition of f) 1; the substance the
     engine took (distributivity, rules like xᵃxᵇ = xᵃ⁺ᵇ, sums' laws, a merge's rule) 0.6; putting operands in order
     (commutativity, associativity), dropping an identity or taking an absorbing element (x + 0, x·0) 0.15, said only
     to someone who finds this mind vague; definitions that only say a notation (x − y = x + (−1)·y: its operation's
     letters are all its parts) 0.05. Counting numerals is never cited.
     PROBLEM: a proof tried and dropped (a method that failed) still counts its citations as said to the listener */
  static constexpr float CITE_DEFINED = 1, CITE_LAW = 0.6f, CITE_ORDER = 0.15f, CITE_NOTATION = 0.05f;
  static inline std::map<std::string, float> citeWorth;        //a citation's worth, by its text
  static inline std::map<std::string, std::string> citeKind;   //and its kind in the tree (Data dict: law > distributivity)
  static std::string Cite(const std::string& text, float worth, const std::string& kind = "law") { citeWorth[text] = worth; citeKind[text] = kind; return text; }
  //The kind of law a property is (distributive: distributivity); law if it has no name of its own (xᵃxᵇ = xᵃ⁺ᵇ)
  static std::string LawKind(const std::string& prop) {
    static const std::vector<std::pair<std::string, std::string>> kinds = {{"commutative", "commutativity"}, {"associative", "associativity"}, {"distributive", "distributivity"}, {"idempotent", "idempotence"}, {"identity", "identity"}, {"absorbing", "absorption"}};
    for (auto& [p, k] : kinds) { if (prop.starts_with(p)) { return k; } }
    return "law";
  }
  static std::string RuleCite(const Rule& r) {
    std::string prop = PropertyOf(r);
    //if (prop == "commutative" || prop == "associative" || prop.starts_with("identity") || prop.starts_with("absorbing")) { return ""; }
    bool order = prop == "commutative" || prop == "associative" || prop.starts_with("identity") || prop.starts_with("absorbing");
    if (r.def) {
      bool notation = true;
      for (const Ex& x : r.lhs.a) { notation &= x.IsVar(); }
      //if (notation) { return ""; }
      if (notation) { return Cite(::Cite(r), CITE_NOTATION, "definition"); }
    }
    float worth = order ? CITE_ORDER : CITE_LAW;
    std::string kind = r.def ? "definition" : LawKind(prop);
    if (!r.name.empty()) { return Cite(r.name, worth, kind); }
    if (std::string n = NameOf(r, ""); !n.empty()) { return Cite(n, worth, kind); }
    Rule p = Public(r);
    return Cite("the rule " + Formula(Ex::Op("=", {p.lhs, p.rhs})), worth, kind);
  }
  static inline std::vector<std::vector<std::string>*> citing;  //who's collecting, innermost last
  struct Citing {
    std::vector<std::string> got;
    Citing() { citing.push_back(&got); }
    ~Citing() { citing.pop_back(); }
  };
  static void Cited(const std::vector<std::string>& cs) {
    if (citing.empty()) { return; }
    for (const std::string& c : cs) { if (!c.empty() && std::ranges::find(*citing.back(), c) == citing.back()->end()) { citing.back()->push_back(c); } }
  }
  //Rules cited, as many as the listener wants said: "by the distributivity of · over + and xᵃxᵇ = xᵃ⁺ᵇ" ("" for none)
  std::string ByRules(const std::vector<std::string>& all) {
    std::vector<std::string> cs;
    for (const std::string& c : all) { if (w.Worth(c, citeWorth.contains(c) ? citeWorth[c] : CITE_LAW, citeKind.contains(c) ? citeKind[c] : "law")) { cs.push_back(c); } }
    std::string s;
    for (size_t k = 0; k < cs.size(); k++) { s += (k ? (k + 1 == cs.size() ? " and " : ", ") : "") + cs[k]; }
    return s.empty() ? "" : "by " + s;
  }
  //e with values named (Work); false if part of it isn't a number
  static bool Opaque(const Ex& e, Ex& out, std::map<std::string, Ex>& named) {
    if (e.IsNum()) { out = e; return true; }  //2.5: the engine's numeral too
    if (e.IsVar()) { if (!KindLetter(e.name).empty()) { return false; } out = e; return true; }  //u, a vector: not a number (Algebra.h)
    if (e.op == "+") {  //1 + 3 + … + (2n + 1): a sum
      std::vector<Ex> ts;
      Terms(e, ts);
      for (const Ex& x : ts) {
        if (x.op != "…") { continue; }
        Ex sum;
        return Settle(ts, sum) && Opaque(sum, out, named);
      }
    }
    if (e.op == "+" || e.op == "−" || e.op == "·" || e.op == "^" || e.op == "/" || e.op == "neg") {
      if (e.a.size() != (e.op == "neg" ? 1u : 2u)) { return false; }
      out = e;
      for (Ex& x : out.a) { if (!Opaque(x, x, named)) { return false; } }
      if (e.op == "/") {  //by a number, or by a number times powers (6ⁿ/3ⁿ = 2ⁿ): else no normal form (n/(n + 1))
        Ex b;
        if (!Work(e.a[1], b)) { return false; }
        std::vector<Ex> ts = Summands(b);
        if (ts.size() != 1) { return false; }
        Ex rest;
        if (MultOf(ts[0], &rest) == 0) { return false; }
        std::vector<Ex> fs;
        Factors(rest, fs);
        for (const Ex& f : fs) { if (!(Lit(f) || IsPower(f))) { return false; } }
      }
      return true;
    }
    Ex v;
    if (e.op == "sub") {  //aᵢ: a's value at i (a₃ is a letter)
      std::vector<Ex> idx;
      for (const Ex& x : e.a) { Ex y; if (!Work(x, y)) { return false; } idx.push_back(y); }
      v = SubEx(e.name, idx);
      if (v.IsVar()) { out = v; return true; }
    }
    else if (e.op == "of") {
      if (Ex x; Expand(e, x)) { return Opaque(x, out, named); }  //g(3, 1), g told by a formula
      Ex a;
      if (e.a.size() != 1 || !Work(e.a[0], a)) { return false; }
      v = Ex::Of(e.name, {a});
    }
    else if (e.op == "Σ") {  //its index #i, its start a number
      Ex from, to, body;
      Q f;
      if (e.a.size() != 3 || !Work(e.a[0], from) || !Lit(from, &f) || !f.Whole() || !Work(e.a[1], to) || !Work(e.a[2], body) || !Work(SubstVar(body, e.name, Ex::Var("#i")), body)) { return false; }
      v = Ex::Op("Σ", {from, to, body});
      v.name = "#i";
      if (e.name != "#i") { sumLook[SumKey(v)] = {e.name, e.v == 1}; }  //written as it was read last (not as worked: #i)
    }
    else if (Ex x; notation.IsHead(e.op) && Expand(e, x)) { return Opaque(x, out, named); }  //a ⊕ b, told
    else { return false; }
    std::string n = "@" + ExKey(v);
    named[n] = v;
    out = Ex::Var(n);
    return true;
  }
  //Numerals in one form: 0.3 is 3/10 (so equal numbers are equal Ex)
  static Ex Numerals(const Ex& e) {
    Q q;
    if (Lit(e, &q)) { return LitEx(q); }
    Ex r = e;
    for (Ex& x : r.a) { x = Numerals(x); }
    return r;
  }
  //A sum's key for how it's written: its start and body, not its end (which unfolding changes)
  static std::string SumKey(const Ex& s) { return ExKey(s.a[0]) + "|" + ExKey(s.a[2]); }
  //Is r a sum of numeral multiples of products (1/(n + 1) isn't)?
  static bool NumberShape(const Ex& r) {
    if (Lit(r) || r.IsVar()) { return true; }
    if ((r.op == "+" || r.op == "·") && r.a.size() == 2) { return NumberShape(r.a[0]) && NumberShape(r.a[1]); }
    if (r.op == "^" && r.a.size() == 2) {
      Q k;
      if (Lit(r.a[1], &k) && k.Whole() && k < 0 && r.a[0].op == "+") { return false; }
      return NumberShape(r.a[0]) && NumberShape(r.a[1]);
    }
    return false;
  }
  static Ex Replace(const Ex& e, const Ex& from, const Ex& to) {
    if (e == from) { return to; }
    Ex r = e;
    for (Ex& x : r.a) { x = Replace(x, from, to); }
    return r;
  }
  static Ex Worked(const Ex& e) {
    Ex out;
    if (!Work(e, out)) { std::cerr << "no normal form: " << ExKey(e) << "\n"; if (std::getenv("TAI_ABORT")) { std::abort(); } return Ex::Num(0); }  //FOR TESTING: TAI_ABORT
    return out;
  }
  static Ex Add(const Ex& a, const Ex& b) { return Worked(Ex::Op("+", {a, b})); }
  static Ex Minus(const Ex& a, const Ex& b) { return Worked(Ex::Op("+", {a, Ex::Op("·", {Ex::Num(-1), b})})); }
  static Ex Mul(const Ex& a, const Ex& b) { return Worked(Ex::Op("·", {a, b})); }
  static Ex Scale(const Ex& a, Q k) { return Worked(Ex::Op("·", {LitEx(k), a})); }
  static Ex AddN(const Ex& a, Q k) { return Worked(Ex::Op("+", {a, LitEx(k)})); }
  static Ex Plus(const std::string& l, Q k) { return AddN(Ex::Var(l), k); }  //m + 1
  //Letter l put as by: x => 2k + 1 (in function values too: f of x => f of 2k + 1; 2ⁿ, n = 3: 8)
  static Ex Put(const Ex& e, const std::string& l, const Ex& by) { return Worked(SubstVar(e, l, by)); }
  //A value put as by: f of m => m times m
  static Ex PutAt(const Ex& e, const Ex& v, const Ex& by) { return Worked(Replace(e, v, by)); }

  /* Reading a normal form */
  static void Summands(const Ex& e, std::vector<Ex>& out) {
    if (e.op == "+" && e.a.size() == 2) { Summands(e.a[0], out); Summands(e.a[1], out); return; }
    Q q;
    if (Lit(e, &q) && q == 0) { return; }
    out.push_back(e);
  }
  static std::vector<Ex> Summands(const Ex& e) { std::vector<Ex> out; Summands(e, out); return out; }
  static void Factors(const Ex& t, std::vector<Ex>& out) {
    if (t.op == "·" && t.a.size() == 2) { Factors(t.a[0], out); Factors(t.a[1], out); return; }
    out.push_back(t);
  }
  //A term's numeral multiplier (3 of 3k²); rest: what it multiplies (k², or 1)
  static Q MultOf(const Ex& t, Ex* rest = nullptr) {
    std::vector<Ex> fs;
    Factors(t, fs);
    Q k = 1;
    Ex r;
    bool any = false;
    for (const Ex& f : fs) {
      Q q;
      if (Lit(f, &q)) { k = k * q; continue; }
      r = any ? Ex::Op("·", {r, f}) : f;
      any = true;
    }
    if (rest) { *rest = any ? r : Ex::Num(1); }
    return k;
  }
  static bool IsZero(const Ex& e) { Q q; return Lit(e, &q) && q == 0; }
  static bool IsConst(const Ex& e) { return Lit(e); }
  //The number alone in it (3 of 2k + 3), exactly; Whole: its whole part
  static Q ConstOf(const Ex& e) {
    Q c = 0;
    for (const Ex& t : Summands(e)) { Q q; if (Lit(t, &q)) { c = c + q; } }
    return c;
  }
  static long long WholeOf(const Ex& e) { Q q = ConstOf(e); return q.n / q.d; }
  static bool AllWhole(const Ex& e) { for (const Ex& t : Summands(e)) { if (!MultOf(t).Whole()) { return false; } } return true; }
  //Is every multiplier a whole multiple of k? q: e over k
  static bool Divides(const Ex& e, long long k, Ex& q) {
    if (!k) { return false; }
    for (const Ex& t : Summands(e)) {
      Q v = MultOf(t);
      if (!v.Whole() || !(v / Q(k)).Whole()) { return false; }
    }
    q = Scale(e, Q(1) / Q(k));
    return true;
  }
  //The letters, in values' arguments too (f(n): n), not a sum's own index
  static std::set<std::string> FreeLetters(const Ex& e) { std::set<std::string> out; VarsOf(e, out); return out; }
  //A power that's one factor: 2ⁿ, x⁻¹, (n + 1)¹³ (x² is x twice)
  static bool IsPower(const Ex& x) {
    if (x.op != "^" || x.a.size() != 2) { return false; }
    Q k;
    return !(Lit(x.a[1], &k) && k.Whole() && k > 0 && k <= 64 && (x.a[0].IsVar() || IsValue(x.a[0])));
  }
  static bool IsValue(const Ex& x) { return x.op == "of" || x.op == "Σ" || x.op == "sub" || IsPower(x); }
  //The values among e's factors (not inside another's argument), each once, in the order of their keys
  static std::vector<Ex> ValuesIn(const Ex& e) {
    std::map<std::string, Ex> by;
    std::function<void(const Ex&)> walk = [&](const Ex& x) {
      if (IsValue(x)) { by[FactorKey(x)] = x; return; }
      if (x.op == "+" || x.op == "·" || x.op == "^") { for (const Ex& y : x.a) { walk(y); } }
    };
    walk(e);
    std::vector<Ex> out;
    for (auto& [k, v] : by) { out.push_back(v); }
    return out;
  }
  static bool HasValue(const Ex& e, const Ex& v) { for (const Ex& x : ValuesIn(e)) { if (x == v) { return true; } } return false; }
  //Is e exactly one value (f of m)? v: it
  static bool ValueAlone(const Ex& e, Ex* v = nullptr) {
    if (!IsValue(e)) { return false; }
    if (v) { *v = e; }
    return true;
  }
  //v's multiplier if v is only ever alone in a term (3 f of m, not f of m times m); false if not
  static bool Linear(const Ex& e, const Ex& v, Q& k) {
    k = 0;
    for (const Ex& t : Summands(e)) {
      Ex rest;
      Q q = MultOf(t, &rest);
      if (!HasValue(t, v)) { continue; }
      if (!(rest == v)) { return false; }
      k = q;
    }
    return true;
  }
  //What a value is a value of: f(n): f; a sum: Σ; its argument (a sum's: its end)
  static Ex ArgOf(const Ex& v) { return v.op == "Σ" ? v.a[1] : v.a.empty() ? Ex::Num(0) : v.a[0]; }

  /* Its terms in a fixed order, for writing: a term is its multiplier and its factors (x² as x twice), sorted by
     name (letters, then powers, indexed letters, function values, sums); terms by their factors, the number alone
     first (as a sum of products is read) */
  static std::string FactorKey(const Ex& x) {
    if (x.IsVar()) { return x.name; }
    if (IsPower(x)) { return "@^" + ExKey(x); }
    if (x.op == "sub") { return "@_" + x.name + ExKey(x); }
    if (x.op == "of") { return "@" + x.name + "(" + ExKey(x); }
    return "@Σ" + ExKey(x);
  }
  struct Mono { std::vector<std::string> keys; std::vector<Ex> fs; Q k; };
  static std::vector<Mono> Monos(const Ex& e) {
    std::vector<Mono> out;
    for (const Ex& t : Summands(e)) {
      Mono m;
      Ex rest;
      m.k = MultOf(t, &rest);
      std::vector<Ex> fs;
      if (!Lit(rest)) { Factors(rest, fs); }
      for (const Ex& f : fs) {
        Q n;
        if (f.op == "^" && !IsPower(f) && Lit(f.a[1], &n)) { for (long long c = 0; c < n.n; c++) { m.fs.push_back(f.a[0]); } }
        else { m.fs.push_back(f); }
      }
      std::ranges::stable_sort(m.fs, [](const Ex& a, const Ex& b) { return FactorKey(a) < FactorKey(b); });
      for (const Ex& f : m.fs) { m.keys.push_back(FactorKey(f)); }
      out.push_back(m);
    }
    std::ranges::stable_sort(out, [](const Mono& a, const Mono& b) { return a.keys < b.keys; });
    return out;
  }

  /******************** EXPRESSIONS ***********************/
  static uint32_t Num(long long v) { return MkSym(syms.Get(std::to_string(v))); }
  static uint32_t LetterTerm(const std::string& l) { return MkSym(syms.Get(l + "*")); }
  //A letter standing for a number: x*, k* (one letter, said as a name), x₀*, α* (written), ?1 (a rule's variable)
  static bool LetterName(const std::string& n) {
    if (n.empty()) { return false; }
    if (n.size() > 1 && n[0] == '#' && LetterName(n.substr(1))) { return true; }  //#i: how many i runs over (Notation.h FAMILIES)
    int k;
    uint32_t cp = CodeAt(n, 0, k);
    if (!(cp < 0x80 && std::isalpha((unsigned char)cp)) && !Greek(cp)) { return false; }
    for (size_t i = k; i < n.size();) {  //x₀, x_i
      int m;
      uint32_t c2 = CodeAt(n, i, m);
      if (Sub(c2)) { i += m; continue; }
      if (c2 == '_' && i + 1 < n.size()) { return true; }
      return false;
    }
    return true;
  }
  static bool IsLetter(uint32_t t, std::string& l) {
    Term x = World::T(t);
    if (x.k != TK::Sym) { return false; }
    std::string n = World::Name(t);
    if (n.starts_with("?")) { l = n; return true; }
    bool star = n.ends_with("*");
    while (n.ends_with("*")) { n.pop_back(); }
    //if (n.size() != 1 || !std::isalpha((unsigned char)n[0]) || n == "a" || n == "i") { return false; }
    if (!LetterName(n) || (!star && (n == "a" || n == "i"))) { return false; }  //a, i (said): words; a*, i* (written): letters
    if (x.s && World::BranchOf(t) != "noun") { return false; }
    l = n;
    return true;
  }
  static std::string Op(uint32_t h) {
    std::string n = tree.Name(World::NodeOf(h));
    return World::BranchOf(h) == "operator" ? n : "";
  }
  //of(the(sum), and(A, B)) => plus, A, B; "" if t isn't one
  static std::string OfPhrase(uint32_t t, std::vector<uint32_t>& parts) {
    if (World::T(t).k != TK::App || World::Arity(t) != 2) { return ""; }
    uint32_t n = World::Arg(t, 1), a = World::Arg(t, 2), kn = 0;
    if (World::Name(World::Head(t)) == "POSSESSIVE") { kn = a; a = n; }  //in normal form: POSSESSIVE(and(x, y), sum)
    else if (World::Name(World::Head(t)) == "of" && World::T(n).k == TK::App && World::Arity(n) == 1 && World::Name(World::Head(n)) == "the") { kn = World::Arg(n, 1); }
    else { return ""; }
    std::string k = tree.Name(World::NodeOf(kn));
    std::string op = k == "sum" ? "plus" : k == "product" ? "times" : k == "difference" ? "minus" : "";
    if (op.empty()) { return ""; }
    parts.clear();
    if (World::T(a).k == TK::App && World::Name(World::Head(a)) == "and") { for (int i = 1; i <= World::Arity(a); i++) { parts.push_back(World::Arg(a, i)); } }
    else { parts.push_back(a); }
    return op;
  }
  static bool IsWitness(uint32_t t) {
    return World::T(t).k == TK::App && World::Arity(t) == 1 && World::Name(World::Head(t)) == "some" && tree.Name(World::NodeOf(World::Arg(t, 1))) == "number";
  }
  static Ex Apply(const std::string& op, const Ex& a, const Ex& b) { return op == "plus" ? Add(a, b) : op == "minus" ? Minus(a, b) : Mul(a, b); }
  /*(before 2026-12-15: on Poly)
  static Poly Apply(const std::string& op, const Poly& a, const Poly& b) { return op == "plus" ? a + b : op == "minus" ? a - b : a * b; }
  */
  static std::string Sign(const std::string& op) { return op == "plus" ? "+" : op == "minus" ? "−" : "·"; }  //said => written
  /* An expression is said flat, so its parse is only an order of words: two times k plus one is (two times k) plus
     one, though parsed times(2, plus(k, 1)). It's read again from that order (Flatten): times binds first, then
     plus and minus left to right. A function's value (f of X, f a letter) takes as its argument, by default, all up
     to the next function said: p of m plus n is p(m + n), p of m times p of n is p(m) times p(n). In a definition's
     right side (below: what's defined, n plus one) it takes the longest that's smaller, as a definition works down:
     f of n plus two times n plus one is f(n) + 2n + 1. What was written (+(n*, 1): Notation.h) has its structure
     already: one piece, read as it is (StructEx).
     PROBLEM: pauses would settle it (f of n, plus one); speech can't be read back yet */
  struct Tok { int k = 0; uint32_t t = 0; std::string s; };  //k: 0 a number said (t), 1 an operator (s: plus), 2 a function (s: f, said f of)
  static void Flatten(uint32_t t, std::vector<Tok>& out) {
    if (World::T(t).k == TK::App && World::Arity(t) == 2) {
      if (std::string op = Op(World::Head(t)); !op.empty()) {
        Flatten(World::Arg(t, 1), out);
        out.push_back({1, 0, op});
        Flatten(World::Arg(t, 2), out);
        return;
      }
      std::string f;
      if (World::Name(World::Head(t)) == "of" && IsLetter(World::Arg(t, 1), f) && !f.starts_with("?")) {
        out.push_back({2, 0, f});
        Flatten(World::Arg(t, 2), out);
        return;
      }
    }
    out.push_back({0, t, ""});
  }
  //A term built from a written formula (Notation.h): its head is the notation's (+, ^, Σ, ⊕, \dsum)
  static bool Written(uint32_t t) { return World::T(t).k == TK::App && World::T(World::Head(t)).k == TK::Sym && notation.IsHead(World::Name(World::Head(t))); }
  static bool StructEx(uint32_t t, Ex& e) {
    std::string h = World::Name(World::Head(t));
    std::vector<Ex> a;
    bool named = h == "Σ" || h == "sub" || h == "fam";  //its first part is a letter: the index, or the letter indexed
    for (int i = (named ? 2 : 1); i <= World::Arity(t); i++) {
      Ex x;
      if (!ExOf(World::Arg(t, i), x)) { return false; }
      a.push_back(x);
    }
    e = Ex::Op(h, a);
    if (h == "Σ") {
      std::string l;
      if (World::Arity(t) != 4 || !IsLetter(World::Arg(t, 1), l)) { return false; }
      e.name = l;
    }
    if (h == "sub" || h == "fam") {
      std::string l;
      if (!IsLetter(World::Arg(t, 1), l)) { return false; }
      e.name = l;
      if (h == "sub") { e = SubEx(l, e.a); }
    }
    return true;
  }
  //One number said or written: 3, x, some number, the sum of x and y, n² + 1, fib(n)
  static bool Leaf(uint32_t t, Ex& e) {
    std::string l;
    double v;
    if (World::IsNumeral(t) && NumberToken(World::Name(t), v) && v == (long long)v) { e = Ex::Num((long long)v); return true; }
    if (std::string w = World::T(t).k == TK::Sym ? World::Name(t) : ""; w.find('.') != std::string::npos && ReadFormula(w, e) && e.IsNum()) { return true; }  //2.5, written
    if (IsWitness(t)) { e = Ex::Var("#"); return true; }
    if (IsLetter(t, l)) { e = Ex::Var(l); return true; }
    if (World::T(t).k == TK::Sym && World::Name(t) == "…") { e = Ex::Op("…", {}); return true; }
    if (Written(t)) { return StructEx(t, e); }
    if (World::T(t).k == TK::App && World::Arity(t) == 2 && World::Name(World::Head(t)) == "of" && World::T(World::Arg(t, 1)).k == TK::Sym) {  //fib(n), f(x, y)
      std::string f = World::Name(World::Arg(t, 1));
      while (f.ends_with("*")) { f.pop_back(); }
      uint32_t arg = World::Arg(t, 2);
      if (f.empty() || World::T(World::Arg(t, 1)).s) { return false; }
      e = Ex::Of(f, {});
      bool tuple = World::T(arg).k == TK::App && World::Name(World::Head(arg)) == "tuple";
      for (int i = 1; i <= (tuple ? World::Arity(arg) : 1); i++) {
        Ex x;
        if (!ExOf(tuple ? World::Arg(arg, i) : arg, x)) { return false; }
        e.a.push_back(x);
      }
      return true;
    }
    std::vector<uint32_t> parts;
    if (std::string op = OfPhrase(t, parts); !op.empty() && parts.size() >= 2) {
      if (!ExOf(parts[0], e)) { return false; }
      for (int i = 1; i < parts.size(); i++) {
        Ex q;
        if (!ExOf(parts[i], q)) { return false; }
        e = Ex::Op(Sign(op), {e, q});
      }
      return true;
    }
    return false;
  }
  struct Seq { const std::vector<Tok>& v; const Ex* below = nullptr; };
  static bool SeqSum(const Seq& s, int& i, int end, Ex& p) {
    if (!SeqProd(s, i, end, p)) { return false; }
    while (i < end && s.v[i].k == 1 && s.v[i].s != "times") {
      std::string op = s.v[i++].s;
      Ex q;
      if (!SeqProd(s, i, end, q)) { return false; }
      p = Ex::Op(Sign(op), {p, q});
    }
    return true;
  }
  static bool SeqProd(const Seq& s, int& i, int end, Ex& p) {
    if (!SeqFactor(s, i, end, p)) { return false; }
    while (i < end && s.v[i].k == 1 && s.v[i].s == "times") {
      i++;
      Ex q;
      if (!SeqFactor(s, i, end, q)) { return false; }
      p = Ex::Op("·", {p, q});
    }
    return true;
  }
  static bool SeqFactor(const Seq& s, int& i, int end, Ex& p) {
    if (i >= end) { return false; }
    const Tok& t = s.v[i];
    if (t.k == 0) { i++; return Leaf(t.t, p); }
    if (t.k != 2) { return false; }
    int a = i + 1, e = end;
    for (int j = a + 1; j < end; j++) { if (s.v[j].k == 2) { e = j - 1; break; } }  //up to the next function said
    if (s.below) {  //a definition's right side: the longest argument smaller than what's defined
      for (int x = end; x > a; x--) {
        if ((x < end && s.v[x].k != 1) || s.v[x - 1].k != 0) { continue; }
        int k = a;
        Ex q, qp;
        if (!SeqSum(s, k, x, q) || k != x || !Eval(q, qp)) { continue; }
        Ex d = Minus(*s.below, qp);
        if (IsConst(d) && WholeOf(d) > 0) { e = x; break; }
      }
    }
    int k = a;
    Ex q;
    if (e <= a || !SeqSum(s, k, e, q) || k != e) { return false; }
    i = e;
    //p = Ex::Of(t.s, {q});
    p = q.op == "tuple" ? Ex::Of(t.s, q.a) : Ex::Of(t.s, {q});  //x(m, n): its arguments, not one tuple
    return true;
  }
  /* t as an expression (said: read flat; written: as it is); false if t isn't one */
  static bool ExOf(uint32_t t, Ex& e, const Ex* below = nullptr) {
    std::vector<Tok> v;
    Flatten(t, v);
    Seq s{v, below};
    int i = 0;
    return SeqSum(s, i, v.size(), e) && i == v.size();
  }
  /* t's normal form; false if t isn't an expression */
  static bool ToNum(uint32_t t, Ex& p, const Ex* below = nullptr) {
    Ex e;
    return ExOf(t, e, below) && Eval(e, p);
  }
  /*(before 2026-12-15: on Poly)
  static bool ToPoly(uint32_t t, Poly& p, const Poly* below = nullptr) {
    Ex e;
    return ExOf(t, e, below) && Eval(e, p);
  }
  */
  /* Before Ex (2026-12-15): read straight to Poly
  static bool Leaf(uint32_t t, Poly& p) {
    std::string l;
    double v;
    if (World::IsNumeral(t) && NumberToken(World::Name(t), v) && v == (long long)v) { p = Poly::Num((long long)v); return true; }
    if (IsWitness(t)) { p = Poly::Letter("#"); return true; }
    if (IsLetter(t, l)) { p = Poly::Letter(l); return true; }
    std::vector<uint32_t> parts;
    if (std::string op = OfPhrase(t, parts); !op.empty() && parts.size() >= 2) {
      if (!ToPoly(parts[0], p)) { return false; }
      for (int i = 1; i < parts.size(); i++) {
        Poly q;
        if (!ToPoly(parts[i], q)) { return false; }
        p = Apply(op, p, q);
      }
      return true;
    }
    return false;
  }
  (SeqSum, SeqProd, SeqFactor as above, building Poly: Apply(op, p, q), p * q, Poly::App(t.s, q))
  static bool ToPoly(uint32_t t, Poly& p, const Poly* below = nullptr) {
    std::vector<Tok> v;
    Flatten(t, v);
    Seq s{v, below};
    int i = 0;
    return SeqSum(s, i, v.size(), p) && i == v.size();
  }
  */
  /* An expression's normal form: sums, differences, products; powers to a number (n² = n times n); division where
     it's exact; a told symbol by its definition (Notation.h Expand); a sum (Σ, or a series: 1 + 2 + … + n) as a
     function value (SUMS). False if it has no normal form (a vector, 2ⁿ) */
  static long long Pow10(int k) { long long r = 1; while (k-- > 0) { r *= 10; } return r; }
  /* The arithmetic is the engine's (Poly::Work): what it can't see into is named first, one opaque factor each
     (Atoms): a function's value f(n + 1), an indexed letter aᵢ, a sum Σ (SUMS); a told symbol is its definition
     (Notation.h Expand); a series (1 + 3 + … + (2n + 1)) a sum. Division only by what has an inverse here (a
     number, powers: 6ⁿ/3ⁿ), else it isn't a normal form (n/(n + 1)) */
  static bool Eval(const Ex& e, Ex& p) { return Work(e, p); }
  /*(before 2026-12-15: on Poly)
  static bool Eval(const Ex& e, Poly& p) {
    Ex x;
    return Atoms(e, x) && Poly::Work(x, p);
  }
  */
  /*(before 2026-12-15: values named for Poly (now Opaque))
  static bool Atoms(const Ex& e, Ex& out) {
    if (e.IsNum()) { out = e; return true; }  //2.5: the engine's numeral too
    if (e.IsVar()) { if (!KindLetter(e.name).empty()) { return false; } out = e; return true; }  //u, a vector: not a number (Algebra.h)
    if (e.op == "+") {  //1 + 3 + … + (2n + 1): a sum
      std::vector<Ex> ts;
      Terms(e, ts);
      for (const Ex& x : ts) {
        if (x.op != "…") { continue; }
        Ex sum;
        return Settle(ts, sum) && Atoms(sum, out);
      }
    }
    if (e.op == "+" || e.op == "−" || e.op == "·" || e.op == "^" || e.op == "/" || e.op == "neg") {
      if (e.a.size() != (e.op == "neg" ? 1u : 2u)) { return false; }
      out = e;
      for (Ex& x : out.a) { if (!Atoms(x, x)) { return false; } }
      if (e.op == "/") {  //by a number, or by powers (6ⁿ/3ⁿ = 2ⁿ)
        Poly b, inv;
        if (!Poly::Work(out.a[1], b) || (!(b.Const() && b.Coef() != 0) && !Poly::Inverse(b, inv))) { return false; }
      }
      return true;
    }
    Poly p;
    if (e.op == "sub") {  //aᵢ: a's value at i (a function of its index); several: each index marked by place (‹1›, ‹2›)
      Poly arg;
      for (size_t k = 0; k < e.a.size(); k++) {
        Poly x;
        if (!Eval(e.a[k], x)) { return false; }
        arg = arg + (e.a.size() == 1 ? x : x * Poly::Letter("‹" + std::to_string(k + 1) + "›"));
      }
      p = Poly::App("_" + e.name, arg);
    }
    else if (e.op == "of") {
      if (Ex x; Expand(e, x)) { return Atoms(x, out); }  //g(3, 1), g told by a formula
      Poly a;
      if (e.a.size() != 1 || !Eval(e.a[0], a)) { return false; }
      p = Poly::App(e.name, a);
    }
    else if (e.op == "Σ") {
      Poly from, to, body;
      if (e.a.size() != 3 || !Eval(e.a[0], from) || !from.Const() || !Eval(e.a[1], to) || !Eval(e.a[2], body)) { return false; }
      body = body.Subst(e.name, Poly::Letter("#i"));
      std::string n = "Σ" + std::to_string(from.Value()) + "[" + body.Key() + "]";
      sumDefs[n] = {e.name, body, from.Value(), e.v == 1};  //written as it was read last
      p = Poly::App(n, to);
    }
    else if (Ex x; notation.IsHead(e.op) && Expand(e, x)) { return Atoms(x, out); }  //a ⊕ b, told
    else { return false; }
    out = Poly::ToEx(p);  //one factor (a₃ by its name)
    return true;
  }
  */
  /*(old: Eval worked each operation by Poly's own arithmetic)
  static bool Eval(const Ex& e, Poly& p) {
    //if (e.IsNum()) { p = Poly::Num(e.v); return true; }
    if (e.IsNum()) { p = Poly::Num(e.name.empty() ? Q(e.v) : Q(e.v, Pow10(std::stoi(e.name)))); return true; }  //2.5: 25 tenths
    //if (e.IsVar()) { p = Poly::Letter(e.name); return true; }
    if (e.IsVar()) { if (!KindLetter(e.name).empty()) { return false; } p = Poly::Letter(e.name); return true; }  //u, a vector: not a number (Algebra.h)
    if (e.op == "+" || e.op == "−" || e.op == "·") {
      if (e.op == "+") {  //1 + 3 + … + (2n + 1): a sum
        std::vector<Ex> ts;
        Terms(e, ts);
        for (const Ex& x : ts) {
          if (x.op != "…") { continue; }
          Ex sum;
          return Settle(ts, sum) && Eval(sum, p);
        }
      }
      Poly a, b;
      if (e.a.size() != 2 || !Eval(e.a[0], a) || !Eval(e.a[1], b)) { return false; }
      p = e.op == "+" ? a + b : e.op == "−" ? a - b : a * b;
      return true;
    }
    if (e.op == "neg") { Poly a; if (!Eval(e.a[0], a)) { return false; } p = a * -1; return true; }
    if (e.op == "^") {
      Poly b, x;
      //if (!Eval(e.a[0], b) || !Eval(e.a[1], x) || !x.Const() || x.Value() < 0 || x.Value() > 64) { return false; }
      //if (!Eval(e.a[0], b) || !Eval(e.a[1], x) || !x.Const() || !x.Coef().Whole() || x.Value() > 64 || x.Value() < -64) { return false; }
      if (!Eval(e.a[0], b) || !Eval(e.a[1], x)) { return false; }
      if (!x.Const() || !x.Coef().Whole()) { return Poly::Pow(b, x, p); }  //2ⁿ, x^(k+1), 4^(1/2) (Poly POWERS)
      if (x.Value() > 64 || x.Value() < -64) { return false; }
      if (x.Value() < 0) {  //2⁻¹ = 1/2: a number's only
        if (!b.Const() || b.Coef() == 0) { return false; }
        b = Poly::Num(Q(1) / b.Coef());
      }
      p = Poly::Num(1);
      for (long long k = 0; k < std::abs(x.Value()); k++) { p = p * b; }
      return true;
    }
    if (e.op == "/") {  //by a number: a fraction (n/2); by an expression with letters: not a normal form
      Poly a, b;
      //return Eval(e.a[0], a) && Eval(e.a[1], b) && b.Const() && a.Divides(b.Value(), p);
      //if (!Eval(e.a[0], a) || !Eval(e.a[1], b) || !b.Const() || b.Coef() == 0) { return false; }
      if (!Eval(e.a[0], a) || !Eval(e.a[1], b)) { return false; }
      Poly inv;
      if (b.Const() && b.Coef() != 0) { inv = Poly::Num(Q(1) / b.Coef()); }
      else if (!Poly::Inverse(b, inv)) { return false; }  //by powers: 6ⁿ/3ⁿ = 2ⁿ
      p = a * inv;
      return true;
    }
    if (e.op == "sub") {  //aᵢ: a's value at i (a function of its index); several: each index marked by place (‹1›, ‹2›)
      Poly arg;
      for (size_t k = 0; k < e.a.size(); k++) {
        Poly x;
        if (!Eval(e.a[k], x)) { return false; }
        arg = arg + (e.a.size() == 1 ? x : x * Poly::Letter("‹" + std::to_string(k + 1) + "›"));
      }
      p = Poly::App("_" + e.name, arg);
      return true;
    }
    if (e.op == "of") {
      if (Ex x; Expand(e, x)) { return Eval(x, p); }  //g(3, 1), g told by a formula
      Poly a;
      if (e.a.size() != 1 || !Eval(e.a[0], a)) { return false; }
      p = Poly::App(e.name, a);
      return true;
    }
    if (e.op == "Σ") {
      Poly from, to, body;
      if (e.a.size() != 3 || !Eval(e.a[0], from) || !from.Const() || !Eval(e.a[1], to) || !Eval(e.a[2], body)) { return false; }
      body = body.Subst(e.name, Poly::Letter("#i"));
      std::string n = "Σ" + std::to_string(from.Value()) + "[" + body.Key() + "]";
      sumDefs[n] = {e.name, body, from.Value(), e.v == 1};  //written as it was read last
      p = Poly::App(n, to);
      return true;
    }
    Ex x;
    if (notation.IsHead(e.op) && Expand(e, x)) { return Eval(x, p); }  //a ⊕ b, told
    return false;
  }
  */
  static void Terms(const Ex& e, std::vector<Ex>& out) {  //a + b + c, left to right
    if (e.op == "+") { Terms(e.a[0], out); out.push_back(e.a[1]); } else { out.push_back(e); }
  }
  /* A series as a sum: 1 + 3 + 5 + … + (2n + 1) is Σ_{i=0}^{n} (2i + 1). The last term says the body (the letter
     the first lacks is where the index goes: 2i + 1, up to n); the start is the index giving the first term (a
     number, or a letter of it: f(a) + … + f(N) from a), checked against the terms before the ellipsis. Numbers
     alone (1 + 2 + … + 100): the first two terms' step */
  static bool Settle(const std::vector<Ex>& ts, Ex& out) {
    int dots = -1;
    for (int k = 0; k < ts.size(); k++) { if (ts[k].op == "…") { if (dots >= 0) { return false; } dots = k; } }
    if (dots < 1 || dots != (int)ts.size() - 2) { return false; }
    auto vars = [](const Ex& x) { std::set<std::string> ls; VarsOf(x, ls); return ls; };
    std::set<std::string> all;
    for (const Ex& x : ts) { for (const std::string& l : vars(x)) { all.insert(l); } }
    std::string var;
    for (const char* c : {"i", "j", "k", "m", "r", "s", "t"}) { if (!all.contains(c)) { var = c; break; } }
    if (var.empty()) { return false; }
    const Ex& last = ts.back();
    std::set<std::string> lv = vars(last), fv = vars(ts[0]), fresh;
    for (const std::string& l : lv) { if (!fv.contains(l)) { fresh.insert(l); } }
    auto same = [](const Ex& a, const Ex& b) { Ex x, y; return Eval(a, x) && Eval(b, y) && x == y; };
    if (fresh.size() == 1) {
      std::string bound = *fresh.begin();
      Ex body = SubstVar(last, bound, Ex::Var(var));
      std::vector<Ex> starts;
      for (long long c = -1; c <= 20; c++) { starts.push_back(Ex::Num(c)); }
      for (const std::string& l : fv) { starts.push_back(Ex::Var(l)); }
      for (const Ex& c : starts) {
        bool ok = true;
        for (int k = 0; k < dots && ok; k++) {
          Ex at = k == 0 ? c : c.IsNum() ? Ex::Num(c.v + k) : Ex::Op("+", {c, Ex::Num(k)});
          ok = same(SubstVar(body, var, at), ts[k]);
        }
        if (!ok) { continue; }
        out = Ex::Op("Σ", {c, Ex::Var(bound), body});
        out.name = var;
        out.v = 1;
        return true;
      }
      return false;
    }
    Ex t0, t1, tl;
    if (!fresh.empty() || dots < 2 || !Eval(ts[0], t0) || !Eval(ts[1], t1) || !Eval(last, tl) || !IsConst(t0)) { return false; }
    Ex d = Minus(t1, t0), n;
    if (!IsConst(d) || !WholeOf(d) || !Divides(Minus(tl, t0), WholeOf(d), n) || !IsConst(n) || WholeOf(n) < 0) { return false; }
    out = Ex::Op("Σ", {Ex::Num(0), Ex::Num(WholeOf(n)), NumberEx(Add(t0, Scale(Ex::Var(var), WholeOf(d))))});
    out.name = var;
    out.v = 1;
    return true;
  }
  static void VarsOf(const Ex& e, std::set<std::string>& out) {  //the letters (not functions, not a sum's own index)
    if (e.IsVar()) { out.insert(e.name); }
    std::set<std::string> in;
    for (const Ex& x : e.a) { VarsOf(x, in); }
    if (e.op == "Σ") { in.erase(e.name); }
    out.insert(in.begin(), in.end());
  }
  //An expression as a term (a meaning): +(n*, 1), of(f*, n*), Σ(i*, 1, n*, i*), ⊕(x*, y*)
  static uint32_t TermOf(const Ex& e) {
    if (e.IsNum() && !e.name.empty()) { return MkSym(syms.Get(WriteEx(e, Style::Ascii))); }  //2.5
    if (e.IsNum()) { return e.v < 0 ? MkApp(MkSym(syms.Get("neg")), {Num(-e.v)}) : Num(e.v); }
    if (e.IsVar()) { return LetterTerm(e.name); }
    if (e.op == "…") { return MkSym(syms.Get("…")); }
    if (e.op == "sub" || e.op == "fam") {  //sub(a*, i*), fam(i*, 1, n*, body): the letter (or index) first
      std::vector<uint32_t> a{LetterTerm(e.name)};
      for (const Ex& x : e.a) { a.push_back(TermOf(x)); }
      return MkApp(MkSym(syms.Get(e.op)), a);
    }
    if (e.op == "of") {
      uint32_t f = LetterName(e.name) ? LetterTerm(e.name) : MkSym(syms.Get(e.name + "*"));
      std::vector<uint32_t> a;
      for (const Ex& x : e.a) { a.push_back(TermOf(x)); }
      return MkApp(World::Word("of", "preposition"), {f, a.size() == 1 ? a[0] : MkApp(MkSym(syms.Get("tuple")), a)});
    }
    std::vector<uint32_t> a;
    if (e.op == "Σ") { a.push_back(LetterTerm(e.name)); }
    for (const Ex& x : e.a) { a.push_back(TermOf(x)); }
    return MkApp(MkSym(syms.Get(e.op)), a);
  }
  /* A written relation as a statement: a = b is being (a is b), a > b greater than, a ≥ b at least, a ≠ b not */
  static uint32_t StatementOf(const Ex& e) {
    uint32_t l = TermOf(e.a[0]), r = TermOf(e.a[1]);
    //if (e.op == ">" || e.op == "<") { r = MkApp(World::Word("than", "preposition"), {MkSym(syms.Get(e.op == ">" ? "greater*" : "less*")), r}); }
    if (e.op == ">" || e.op == "<") { r = MkApp(World::Word("than", "preposition"), {Comparing(e.op == ">"), r}); }
    else if (e.op == "≥" || e.op == "≤") { r = MkApp(World::Word("at", "preposition"), {MkSym(syms.Get(e.op == "≥" ? "least*" : "most*")), r}); }
    else if (e.op == "≠") { r = MkApp(World::Word("not"), {r}); }
    return World::Present(MkApp(World::Word("be", "action"), {l, r}));  //as said: be(...), being the concept
  }
  static Ex NumEx(Q k) { return k.Whole() ? Ex::Num(k.n) : Ex::Op("/", {Ex::Num(k.n), Ex::Num(k.d)}); }  //1/2: as written
  //A normal form written: highest degree first, letters before function values, n·n as n²
  static Ex NumberEx(const Ex& p) {
    std::vector<Mono> all = Monos(p), ms;
    if (all.empty()) { return Ex::Num(0); }
    for (const Mono& m : all) { if (!m.fs.empty()) { ms.push_back(m); } }
    std::ranges::stable_sort(ms, [](const Mono& a, const Mono& b) { return a.fs.size() > b.fs.size(); });
    for (const Mono& m : all) { if (m.fs.empty()) { ms.push_back(m); } }
    bool allNeg = true;
    for (size_t i = 0; i + 1 < ms.size(); i++) { allNeg &= ms[i].k < 0; }
    if (ms.size() > 1 && allNeg && ms.back().fs.empty() && ms.back().k > 0) { std::rotate(ms.begin(), ms.end() - 1, ms.end()); }  //1 − 1/10ᵏ, not −1/10ᵏ + 1
    Ex e;
    bool first = true;
    for (const Mono& m : ms) {
      Q v = m.k;
      Ex x = MonoEx(m.fs, v < 0 ? -v : v);
      if (first) { e = v < 0 ? (x.IsNum() ? Ex::Num(-x.v) : Ex::Op("neg", {x})) : x; first = false; continue; }
      e = Ex::Op(v < 0 ? "−" : "+", {e, x});
    }
    return e;
  }
  /* Powers as they'd be written: prime bases with one exponent joined (2ᵏ5ᵏ = 10ᵏ), a whole multiple taken into
     the base (2²ⁿ = 4ⁿ), the multiplier folded in where it's a power of the base (4·2ⁿ = 2ⁿ⁺², 1/10 · 10⁻ᵏ = 10⁻ᵏ⁻¹),
     negative exponents under the line (10⁻ᵏ: 1/10ᵏ). up: factors written over the line, down: under it */
  static void WritePowers(std::vector<Ex>& fs, Q& k, std::vector<Ex>& up, std::vector<Ex>& down) {
    struct Group { Q base = 1; Ex exp; };
    std::map<std::string, Group> gs;  //by the exponent's key once its whole content is taken out
    std::vector<Ex> keep;
    for (const Ex& x : fs) {
      if (!IsPower(x)) { keep.push_back(x); continue; }
      Ex b = x.a[0], e = x.a[1];
      Q bq;
      bool whole = AllWhole(e) && !IsZero(e);
      if (!Lit(b, &bq) || !bq.Whole() || !whole) { up.push_back(ValueEx(x)); continue; }
      long long g = 0;
      std::vector<Ex> ts = Summands(e);
      for (const Ex& t : ts) { Q v = MultOf(t); g = std::gcd(g, v.n < 0 ? -v.n : v.n); }
      if (FirstMult(e) < 0) { g = -g; }  //exponent's first term positive: 2⁻ᵏ is (1/2)ᵏ
      Ex r = Scale(e, Q(1) / Q(g));
      Q bg = 1;
      for (long long i = 0; i < std::abs(g); i++) { bg = bg * bq; }
      if (g < 0) { bg = Q(1) / bg; }
      Group& gr = gs[ExKey(r)];
      gr.base = gr.base * bg;
      gr.exp = r;
    }
    fs = keep;
    for (auto& [key, gr] : gs) {
      Ex e = gr.exp;
      Q b = gr.base;
      if (b == 1) { continue; }
      bool under = b.n == 1;  //(1/10)ᵏ: 10ᵏ under the line
      long long B = under ? b.d : b.n;
      if (b.n != 1 && b.d != 1) { up.push_back(Ex::Op("^", {NumEx(b), NumberEx(e)})); continue; }
      while (B > 1) {  //the multiplier's own powers of B folded in: 4·2ⁿ = 2ⁿ⁺²
        if (!under && k.n % B == 0) { k = Q(k.n / B, k.d); e = AddN(e, 1); continue; }
        if (under && k.d % B == 0) { k = Q(k.n, k.d / B); e = AddN(e, 1); continue; }
        break;
      }
      (under ? down : up).push_back(Ex::Op("^", {Ex::Num(B), NumberEx(e)}));
    }
  }
  //The multiplier of e's first term as the normal form's map ordered them (letters' terms before the number alone)
  static Q FirstMult(const Ex& e) {
    std::vector<Mono> ms = Monos(e);
    return ms.empty() ? Q(0) : ms[0].k;
  }
  static Ex MonoEx(const std::vector<Ex>& m, Q k) {
    std::vector<Ex> up, down;
    std::vector<Ex> pf = m;
    WritePowers(pf, k, up, down);
    if (!up.empty() || !down.empty()) {  //with powers: the rest, then powers; under the line what's negative
      Ex top = MonoEx(pf, Q(k.n < 0 ? -k.n : k.n));
      bool one = top.IsNum() && top.v == 1;
      for (const Ex& x : up) { top = one ? x : Ex::Op("·", {top, x}); one = false; }
      if (k.n < 0) { top = Ex::Op("neg", {top}); }
      Ex bot = Ex::Num(k.d);
      bool none = k.d == 1;
      for (const Ex& x : down) { bot = none ? x : Ex::Op("·", {bot, x}); none = false; }
      return none ? top : Ex::Op("/", {top, bot});
    }
    std::vector<Ex> fs;
    for (const Ex& x : m) { if (!IsValue(x)) { fs.push_back(x); } }
    for (const Ex& x : m) { if (IsValue(x)) { fs.push_back(x); } }
    Ex e;
    bool any = false;
    for (size_t i = 0; i < fs.size();) {
      size_t j = i;
      while (j < fs.size() && fs[j] == fs[i]) { j++; }
      Ex f = IsValue(fs[i]) ? ValueEx(fs[i]) : fs[i];
      if (j - i > 1) { f = Ex::Op("^", {f, Ex::Num(j - i)}); }
      e = any ? Ex::Op("·", {e, f}) : f;
      any = true;
      i = j;
    }
    if (!any) { return NumEx(k); }
    if (!k.Whole()) { return Ex::Op("/", {k.n == 1 ? e : Ex::Op("·", {Ex::Num(k.n), e}), Ex::Num(k.d)}); }  //3n/2
    return k == 1 ? e : Ex::Op("·", {Ex::Num(k.n), e});
  }
  //A value written: f(m + 1), aᵢ, 2ⁿ, or a sum: Σ_{i=1}^{m+1} i (as it was read: 1 + 2 + … + (m + 1))
  static Ex ValueEx(const Ex& v) {
    if (IsPower(v)) { return Ex::Op("^", {NumberEx(v.a[0]), NumberEx(v.a[1])}); }  //2ⁿ
    if (v.op == "sub") {
      std::vector<Ex> idx;
      for (const Ex& x : v.a) { idx.push_back(NumberEx(x)); }
      return SubEx(v.name, idx);
    }
    if (v.op == "of") {
      Ex r = v;
      for (Ex& x : r.a) { x = NumberEx(x); }
      return r;
    }
    if (v.op != "Σ") { return v; }
    SumLook look;
    if (auto it = sumLook.find(SumKey(v)); it != sumLook.end()) { look = it->second; }
    std::string var = look.var.empty() ? "i" : look.var;
    std::set<std::string> ls = FreeLetters(v.a[1]);
    for (const char* c : {"i", "j", "k", "m", "r", "s", "t"}) { if (!ls.contains(var)) { break; } var = c; }
    Ex e = Ex::Op("Σ", {NumberEx(v.a[0]), NumberEx(v.a[1]), NumberEx(SubstVar(v.a[2], "#i", Ex::Var(var)))});
    e.name = var;
    e.v = look.series ? 1 : 0;  //written as a series (Unseries) unless a told notation takes it
    return e;
  }
  /*(before 2026-12-15: writing Poly)
  //A normal form written: highest degree first, letters before function values, n·n as n²
  static Ex FromPoly(const Poly& p) {
    if (p.c.empty()) { return Ex::Num(0); }
    std::vector<std::pair<Mono, Q>> ms;
    for (auto& [m, v] : p.c) { if (!m.empty()) { ms.push_back({m, v}); } }
    std::ranges::stable_sort(ms, [](auto& a, auto& b) { return a.first.size() > b.first.size(); });
    if (p.c.contains({})) { ms.push_back({{}, p.c.at({})}); }
    bool allNeg = true;
    for (size_t i = 0; i + 1 < ms.size(); i++) { allNeg &= ms[i].second < 0; }
    if (ms.size() > 1 && allNeg && ms.back().first.empty() && ms.back().second > 0) { std::rotate(ms.begin(), ms.end() - 1, ms.end()); }  //1 − 1/10ᵏ, not −1/10ᵏ + 1
    Ex e;
    bool first = true;
    for (auto& [m, v] : ms) {
      Ex x = MonoEx(m, v < 0 ? -v : v);
      if (first) { e = v < 0 ? (x.IsNum() ? Ex::Num(-x.v) : Ex::Op("neg", {x})) : x; first = false; continue; }
      e = Ex::Op(v < 0 ? "−" : "+", {e, x});
    }
    return e;
  }
  (* Powers as they'd be written: prime bases with one exponent joined (2ᵏ5ᵏ = 10ᵏ), a whole multiple taken into
     the base (2²ⁿ = 4ⁿ), the multiplier folded in where it's a power of the base (4·2ⁿ = 2ⁿ⁺², 1/10 · 10⁻ᵏ = 10⁻ᵏ⁻¹),
     negative exponents under the line (10⁻ᵏ: 1/10ᵏ). up: factors written over the line, down: under it *)
  static void WritePowers(std::vector<std::string>& fs, Q& k, std::vector<Ex>& up, std::vector<Ex>& down) {
    struct Group { Q base = 1; Poly exp; };
    std::map<std::string, Group> gs;  //by the exponent's key once its whole content is taken out
    std::vector<std::string> keep;
    for (const std::string& x : fs) {
      if (!Poly::IsPow(x)) { keep.push_back(x); continue; }
      Poly b = Poly::Base(x), e = Poly::Exp(x);
      bool whole = e.Whole() && !e.c.empty();
      if (!b.Const() || !b.Coef().Whole() || !whole) { up.push_back(AppEx(x)); continue; }
      long long g = 0;
      for (auto& [m, v] : e.c) { g = std::gcd(g, v.n < 0 ? -v.n : v.n); }
      if (e.c.begin()->second < 0) { g = -g; }  //exponent's first term positive: 2⁻ᵏ is (1/2)ᵏ
      Poly r = e * (Q(1) / Q(g));
      Q bg = 1;
      for (long long i = 0; i < std::abs(g); i++) { bg = bg * b.Coef(); }
      if (g < 0) { bg = Q(1) / bg; }
      Group& gr = gs[r.Key()];
      gr.base = gr.base * bg;
      gr.exp = r;
    }
    fs = keep;
    for (auto& [key, gr] : gs) {
      Poly e = gr.exp;
      Q b = gr.base;
      if (b == 1) { continue; }
      bool under = b.n == 1;  //(1/10)ᵏ: 10ᵏ under the line
      long long B = under ? b.d : b.n;
      if (b.n != 1 && b.d != 1) { up.push_back(Ex::Op("^", {NumEx(b), FromPoly(e)})); continue; }
      while (B > 1) {  //the multiplier's own powers of B folded in: 4·2ⁿ = 2ⁿ⁺²
        if (!under && k.n % B == 0) { k = Q(k.n / B, k.d); e = e + Poly::Num(1); continue; }
        if (under && k.d % B == 0) { k = Q(k.n, k.d / B); e = e + Poly::Num(1); continue; }
        break;
      }
      (under ? down : up).push_back(Ex::Op("^", {Ex::Num(B), FromPoly(e)}));
    }
  }
  static Ex MonoEx(const Mono& m, Q k) {
    std::vector<Ex> up, down;
    std::vector<std::string> pf(m.begin(), m.end());
    WritePowers(pf, k, up, down);
    if (!up.empty() || !down.empty()) {  //with powers: the rest, then powers; under the line what's negative
      Ex top = MonoEx(Mono(pf.begin(), pf.end()), Q(k.n < 0 ? -k.n : k.n));
      bool one = top.IsNum() && top.v == 1;
      for (const Ex& x : up) { top = one ? x : Ex::Op("·", {top, x}); one = false; }
      if (k.n < 0) { top = Ex::Op("neg", {top}); }
      Ex bot = Ex::Num(k.d);
      bool none = k.d == 1;
      for (const Ex& x : down) { bot = none ? x : Ex::Op("·", {bot, x}); none = false; }
      return none ? top : Ex::Op("/", {top, bot});
    }
    std::vector<std::string> fs;
    for (const std::string& x : m) { if (!Poly::IsApp(x)) { fs.push_back(x); } }
    for (const std::string& x : m) { if (Poly::IsApp(x)) { fs.push_back(x); } }
    Ex e;
    bool any = false;
    for (size_t i = 0; i < fs.size();) {
      size_t j = i;
      while (j < fs.size() && fs[j] == fs[i]) { j++; }
      Ex f = Poly::IsApp(fs[i]) ? AppEx(fs[i]) : Ex::Var(fs[i]);
      if (j - i > 1) { f = Ex::Op("^", {f, Ex::Num(j - i)}); }
      e = any ? Ex::Op("·", {e, f}) : f;
      any = true;
      i = j;
    }
    //if (!any) { return Ex::Num(k); }
    //return k == 1 ? e : Ex::Op("·", {Ex::Num(k), e});
    if (!any) { return NumEx(k); }
    if (!k.Whole()) { return Ex::Op("/", {k.n == 1 ? e : Ex::Op("·", {Ex::Num(k.n), e}), Ex::Num(k.d)}); }  //3n/2
    return k == 1 ? e : Ex::Op("·", {Ex::Num(k.n), e});
  }
  static Ex AppEx(const std::string& a) {  //f(m + 1), or a sum: Σ_{i=1}^{m+1} i (as it was read: 1 + 2 + … + (m + 1))
    std::string f = Poly::Fn(a);
    Poly arg = Poly::Arg(a);
    if (Poly::IsPow(a)) { return Ex::Op("^", {FromPoly(Poly::Base(a)), FromPoly(Poly::Exp(a))}); }  //2ⁿ
    if (f.starts_with("_")) {  //aᵢ, a_{ij}: its indices back from their places
      std::vector<Ex> idx;
      for (int k = 1;; k++) {
        std::string mark = "‹" + std::to_string(k) + "›";
        Poly at;
        for (auto& [m, v] : arg.c) {
          auto it = std::ranges::find(m, mark);
          if (it == m.end()) { continue; }
          Mono rest = m;
          rest.erase(rest.begin() + (it - m.begin()));
          at.c[rest] = v;
        }
        if (at.c.empty()) { break; }
        idx.push_back(FromPoly(at));
      }
      if (idx.empty()) { idx.push_back(FromPoly(arg)); }
      return SubEx(f.substr(1), idx);
    }
    auto it = sumDefs.find(f);
    if (it == sumDefs.end()) { return Ex::Of(f, {FromPoly(arg)}); }
    const SumDef& d = it->second;
    std::string var = d.var;
    std::set<std::string> ls = arg.Letters();
    for (const char* c : {"i", "j", "k", "m", "r", "s", "t"}) { if (!ls.contains(var)) { break; } var = c; }
    Ex e = Ex::Op("Σ", {Ex::Num(d.from), FromPoly(arg), FromPoly(d.body.Subst("#i", Poly::Letter(var)))});
    e.name = var;
    e.v = d.series ? 1 : 0;  //written as a series (Unseries) unless a told notation takes it
    return e;
  }
  */
  /* Written, a sum is first a sum (a series read: Σ, so a told notation can take it: Fold), then a series again if
     it was read as one: body(a) + body(a + 1) + … + body(n), or listed when there are few */
  static Ex Seriesed(const Ex& e) {
    Ex r = e;
    for (Ex& x : r.a) { x = Seriesed(x); }
    if (r.op != "+") { return r; }
    std::vector<Ex> ts;
    Terms(r, ts);
    Ex sum;
    for (const Ex& x : ts) { if (x.op == "…") { return Settle(ts, sum) ? sum : r; } }
    return r;
  }
  static Ex Unseries(const Ex& e) {
    Ex r = e;
    for (Ex& x : r.a) { x = Unseries(x); }
    Ex body, to, from;
    if (r.op != "Σ" || r.v != 1 || !Eval(r.a[2], body) || !Eval(r.a[1], to) || !Eval(r.a[0], from) || !IsConst(from)) { return r; }
    long long a = WholeOf(from);
    auto at = [&](const Ex& x) { return NumberEx(Put(body, r.name, x)); };
    if (IsConst(to) && WholeOf(to) <= a + 2) {  //few enough to list
      if (WholeOf(to) < a) { return Ex::Num(0); }
      Ex s = at(Ex::Num(a));
      for (long long c = a + 1; c <= WholeOf(to); c++) { s = Ex::Op("+", {s, at(Ex::Num(c))}); }
      return s;
    }
    return Ex::Op("+", {Ex::Op("+", {Ex::Op("+", {at(Ex::Num(a)), at(Ex::Num(a + 1))}), Ex::Op("…", {})}), at(to)});
  }
  /* Before reading again from the order said (2026-12-14): kept for reference
  static bool ToPolyTree(uint32_t t, Poly& p) {
    std::string l;
    double v;
    if (World::IsNumeral(t) && NumberToken(World::Name(t), v) && v == (long long)v) { p = Poly::Num((long long)v); return true; }
    if (IsWitness(t)) { p = Poly::Letter("#"); return true; }
    if (IsLetter(t, l)) { p = Poly::Letter(l); return true; }
    std::vector<uint32_t> parts;
    if (std::string op = OfPhrase(t, parts); !op.empty() && parts.size() >= 2) {
      if (!ToPoly(parts[0], p)) { return false; }
      for (int i = 1; i < parts.size(); i++) {
        Poly q;
        if (!ToPoly(parts[i], q)) { return false; }
        p = Apply(op, p, q);
      }
      return true;
    }
    if (World::T(t).k != TK::App || World::Arity(t) != 2) { return false; }
    std::string op = Op(World::Head(t));
    if (op.empty()) { return false; }
    uint32_t a = World::Arg(t, 1), b = World::Arg(t, 2);
    if (op == "times" && World::T(b).k == TK::App && World::Arity(b) == 2 && (Op(World::Head(b)) == "plus" || Op(World::Head(b)) == "minus")) {  //flat: times first
      return ToPoly(MkApp(World::Head(b), {MkApp(World::Head(t), {a, World::Arg(b, 1)}), World::Arg(b, 2)}), p);
    }
    Poly x, y;
    if (!ToPoly(a, x) || !ToPoly(b, y)) { return false; }
    p = Apply(op, x, y);
    return true;
  }
  */
  //A letter, or a function's value: of(f*, plus(n*, 1))
  static uint32_t FactorTerm(const Ex& x) {
    if (!IsValue(x)) { return LetterTerm(x.name); }
    if (x.op != "of") { return TermOf(ValueEx(x)); }  //a sum, a power, aᵢ: as written
    return MkApp(World::Word("of", "preposition"), {LetterTerm(x.name), NumberTerm(x.a[0])});
  }
  /*(before 2026-12-15: on Poly)
  static uint32_t FactorTerm(const std::string& x) {
    if (!Poly::IsApp(x)) { return LetterTerm(x); }
    if (sumDefs.contains(Poly::Fn(x)) || Poly::IsPow(x)) { return TermOf(AppEx(x)); }  //a sum, a power: as written
    return MkApp(World::Word("of", "preposition"), {LetterTerm(Poly::Fn(x)), ToTerm(Poly::Arg(x))});
  }
  */
  //A product of letters times k, as a term: times(2, times(k, m))
  static uint32_t NumTerm(Q k) { return k.Whole() ? Num(k.n) : TermOf(NumEx(k)); }  //a fraction: as written (1 / 2)
  static uint32_t MonoTerm(const std::vector<Ex>& m, Q k) {
    uint32_t t = 0, times = World::Word("times", "operator");
    for (const Ex& x : m) { t = t ? MkApp(times, {t, FactorTerm(x)}) : FactorTerm(x); }
    if (!t) { return NumTerm(k); }
    return k == 1 ? t : MkApp(times, {NumTerm(k), t});
  }
  /*(before 2026-12-15: on Poly)
  static uint32_t MonoTerm(const Mono& m, Q k) {
    uint32_t t = 0, times = World::Word("times", "operator");
    //for (const std::string& x : m) { t = t ? MkApp(times, {t, LetterTerm(x)}) : LetterTerm(x); }
    for (const std::string& x : m) { t = t ? MkApp(times, {t, FactorTerm(x)}) : FactorTerm(x); }
    if (!t) { return NumTerm(k); }
    return k == 1 ? t : MkApp(times, {NumTerm(k), t});
  }
  */
  //p as a term, letters first, said flat: two times k plus two times m plus one
  static uint32_t NumberTerm(const Ex& p) {
    std::vector<Mono> all = Monos(p), ms;
    if (all.empty()) { return Num(0); }
    for (const Mono& m : all) { if (!m.fs.empty()) { ms.push_back(m); } }
    std::ranges::stable_sort(ms, [](const Mono& a, const Mono& b) { return a.fs.size() > b.fs.size(); });  //highest degree first: k times k plus two times k
    for (const Mono& m : all) { if (m.fs.empty()) { ms.push_back(m); } }
    uint32_t t = 0;
    for (const Mono& m : ms) {
      Q v = m.k;
      if (!t) { t = v < 0 && !m.fs.empty() ? MkApp(World::Word("minus", "operator"), {Num(0), MonoTerm(m.fs, -v)}) : MonoTerm(m.fs, v); continue; }
      t = MkApp(World::Word(v < 0 ? "minus" : "plus", "operator"), {t, MonoTerm(m.fs, v < 0 ? -v : v)});
    }
    return t;
  }
  /*(before 2026-12-15: on Poly)
  static uint32_t ToTerm(const Poly& p) {
    if (p.c.empty()) { return Num(0); }
    std::vector<std::pair<Mono, Q>> ms;
    for (auto& [m, v] : p.c) { if (!m.empty()) { ms.push_back({m, v}); } }
    std::ranges::stable_sort(ms, [](auto& a, auto& b) { return a.first.size() > b.first.size(); });  //highest degree first: k times k plus two times k
    if (p.c.contains({})) { ms.push_back({{}, p.c.at({})}); }
    uint32_t t = 0;
    for (auto& [m, v] : ms) {
      if (!t) { t = v < 0 && !m.empty() ? MkApp(World::Word("minus", "operator"), {Num(0), MonoTerm(m, -v)}) : MonoTerm(m, v); continue; }
      t = MkApp(World::Word(v < 0 ? "minus" : "plus", "operator"), {t, MonoTerm(m, v < 0 ? -v : v)});
    }
    return t;
  }
  */
  //Several numbers as one: the sum of k and m (one: itself)
  static uint32_t SumTerm(const std::vector<uint32_t>& parts) {
    if (parts.size() == 1) { return parts[0]; }
    return MkApp(World::Word("of", "preposition"), {MkApp(World::Word("the", "determiner"), {World::Word("sum", "noun")}), World::And(parts)});
  }
  /* k times q, q said as one number: two times the sum of k and m (not two times k plus m); with some taken away,
     the difference of what's added and what's taken: two times the difference of j and the sum of k and m */
  static uint32_t Factored(long long k, const Ex& q) {
    std::vector<uint32_t> pos, neg;
    std::vector<Mono> ms = Monos(q);
    std::ranges::stable_sort(ms, [](const Mono& a, const Mono& b) { return a.fs.size() > b.fs.size(); });  //highest degree first
    for (const Mono& m : ms) { if (!m.fs.empty()) { (m.k > 0 ? pos : neg).push_back(MonoTerm(m.fs, m.k < 0 ? -m.k : m.k)); } }
    if (Q v = ConstOf(q); v != 0) { (v > 0 ? pos : neg).push_back(NumTerm(v < 0 ? -v : v)); }
    uint32_t inner = NumberTerm(q);
    if (!pos.empty() && neg.empty() && pos.size() > 1) { inner = SumTerm(pos); }
    else if (!pos.empty() && !neg.empty()) { inner = MkApp(World::Word("of", "preposition"), {MkApp(World::Word("the", "determiner"), {World::Word("difference", "noun")}), MkApp(World::Word("and", "conjunction"), {SumTerm(pos), SumTerm(neg)})}); }
    return k == 1 ? inner : MkApp(World::Word("times", "operator"), {Num(k), inner});
  }
  /*(before 2026-12-15: on Poly)
  static uint32_t Factored(long long k, const Poly& q) {
    std::vector<uint32_t> pos, neg;
    std::vector<std::pair<Mono, Q>> ms(q.c.begin(), q.c.end());
    std::ranges::stable_sort(ms, [](auto& a, auto& b) { return a.first.size() > b.first.size(); });  //highest degree first
    //for (auto& [m, v] : q.c) { if (!m.empty()) { (v > 0 ? pos : neg).push_back(MonoTerm(m, v < 0 ? -v : v)); } }
    for (auto& [m, v] : ms) { if (!m.empty()) { (v > 0 ? pos : neg).push_back(MonoTerm(m, v < 0 ? -v : v)); } }
    if (q.c.contains({})) { Q v = q.c.at({}); (v > 0 ? pos : neg).push_back(NumTerm(v < 0 ? -v : v)); }
    uint32_t inner = ToTerm(q);
    if (!pos.empty() && neg.empty() && pos.size() > 1) { inner = SumTerm(pos); }
    else if (!pos.empty() && !neg.empty()) { inner = MkApp(World::Word("of", "preposition"), {MkApp(World::Word("the", "determiner"), {World::Word("difference", "noun")}), MkApp(World::Word("and", "conjunction"), {SumTerm(pos), SumTerm(neg)})}); }
    return k == 1 ? inner : MkApp(World::Word("times", "operator"), {Num(k), inner});
  }
  */

  /******************** DEFINITIONS ***********************/
  /* A told definition with a witness: adj (even) is k times some number plus d (2, 0). unfold: being adj gives
     the number (if x is even, x is two times some number); fold: the shape makes adj (if x is two times some
     number, x is even). Both: if and only if */
  struct Def { uint32_t adj = 0; long long k = 0, d = 0; bool unfold = false, fold = false; };
  std::vector<Def> Defs() const {
    std::vector<Def> out;
    auto shape = [](uint32_t x, long long& k, long long& d) {  //k times # plus d
      Ex p;
      if (!ToNum(x, p) || !FreeLetters(p).contains("#") || FreeLetters(p).size() != 1 || !AllWhole(p)) { return false; }
      k = 0;
      for (const Mono& m : Monos(p)) {
        if (m.fs.size() > 1) { return false; }
        if (m.fs.size() == 1 && m.fs[0] == Ex::Var("#")) { k = m.k.n; }
      }
      d = WholeOf(p);
      return k > 0 && d >= 0 && d < k;
    };
    auto being = [](uint32_t t, uint32_t& who, uint32_t& what) {
      bool neg = false;
      uint32_t c = World::Untensed(t, neg);
      if (neg || World::T(c).k != TK::App || World::Arity(c) != 2 || tree.Name(World::NodeOf(World::Head(c))) != "being") { return false; }
      who = World::Arg(c, 1);
      what = World::Arg(c, 2);
      return true;
    };
    for (auto [r, sure] : w.Rules()) {
      if (!sure.Believed()) { continue; }
      uint32_t w1, x1, w2, x2;
      if (!being(World::Arg(r, 1), w1, x1) || !being(World::Arg(r, 2), w2, x2) || w1 != w2) { continue; }
      long long k, d;
      bool adj1 = World::BranchOf(x1) == "adjective", adj2 = World::BranchOf(x2) == "adjective";
      Def df;
      if (adj1 && shape(x2, k, d)) { df = {x1, k, d, false, true}; }       //x is even if x is 2k
      else if (adj2 && shape(x1, k, d)) { df = {x2, k, d, true, false}; }  //x is 2k if x is even
      else { continue; }
      bool merged = false;
      for (Def& o : out) { if (o.adj == df.adj && o.k == df.k && o.d == df.d) { o.unfold |= df.unfold; o.fold |= df.fold; merged = true; } }
      if (!merged) { out.push_back(df); }
    }
    return out;
  }
  const Def* DefOf(const std::vector<Def>& ds, uint32_t adj) const {
    for (const Def& d : ds) { if (d.adj == adj) { return &d; } }
    return nullptr;
  }

  /******************** RECURSION ***********************/
  /* A function told by its values (f a letter): at numbers (f of zero is zero) and a step down (f of n plus one is
     f of n plus two times n plus one): f(x + s) from values below it. Its definition is the order it works down in,
     which is the induction that fits it (INDUCTION).
     PROBLEM: only one argument, stepping down by a number; f of n minus one, two arguments (a of m and n),
     structures other than numbers (lists, trees: their constructors told) aren't read yet */
  //struct FnDef { std::string fn, x; long long s = 0; Poly body; std::map<long long, Poly> base; };
  struct FnDef { std::string fn, x; long long s = 0; Ex body = Ex::Num(0); std::map<long long, Ex> base; };
  std::map<std::string, FnDef> Fns() const {
    std::map<std::string, FnDef> out;
    for (const Fact& f : w.facts) {
      if (!f.sure.Believed()) { continue; }
      bool neg = false;
      uint32_t c = World::Untensed(f.term, neg);
      if (neg || World::T(c).k != TK::App || World::Arity(c) != 2 || tree.Name(World::NodeOf(World::Head(c))) != "being") { continue; }
      uint32_t l = World::Arg(c, 1), r = World::Arg(c, 2);
      std::vector<Tok> v;
      Flatten(l, v);
      Ex lp, rp, at;
      if (v.empty() || v[0].k != 2 || !ToNum(l, lp) || !ValueAlone(lp, &at) || at.op != "of") { continue; }
      Ex a = ArgOf(at);
      FnDef& d = out[at.name];
      d.fn = at.name;
      if (IsConst(a)) {  //f of zero is zero
        if (ToNum(r, rp)) { d.base[WholeOf(a)] = rp; }
        continue;
      }
      std::set<std::string> ls = FreeLetters(a);  //f of n plus s
      if (ls.size() != 1 || !IsConst(Minus(a, Ex::Var(*ls.begin()))) || WholeOf(a) <= 0 || !ToNum(r, rp, &a)) { continue; }
      d.x = *ls.begin();
      d.s = WholeOf(a);
      d.body = rp;
    }
    return out;
  }
  //Is v a value with a definition to unfold (f told by its values; a sum, by its own recursion)? How far it steps down
  static bool Defined(const Ex& v, const std::map<std::string, FnDef>& fs) { return v.op == "Σ" || (v.op == "of" && fs.contains(v.name)); }
  static long long StrideOf(const Ex& v, const std::map<std::string, FnDef>& fs) { return v.op == "Σ" ? 1 : fs.at(v.name).s; }
  /*(before 2026-12-15: on Poly)
  std::map<std::string, FnDef> Fns() const {
    std::map<std::string, FnDef> out;
    for (const Fact& f : w.facts) {
      if (!f.sure.Believed()) { continue; }
      bool neg = false;
      uint32_t c = World::Untensed(f.term, neg);
      if (neg || World::T(c).k != TK::App || World::Arity(c) != 2 || tree.Name(World::NodeOf(World::Head(c))) != "being") { continue; }
      uint32_t l = World::Arg(c, 1), r = World::Arg(c, 2);
      std::vector<Tok> v;
      Flatten(l, v);
      Poly lp, rp;
      std::string at;
      if (v.empty() || v[0].k != 2 || !ToPoly(l, lp) || !lp.IsAtom(at)) { continue; }
      Poly a = Poly::Arg(at);
      FnDef& d = out[Poly::Fn(at)];
      d.fn = Poly::Fn(at);
      if (a.Const()) {  //f of zero is zero
        if (ToPoly(r, rp)) { d.base[a.Value()] = rp; }
        continue;
      }
      std::set<std::string> ls = a.Letters();  //f of n plus s
      if (ls.size() != 1 || !(a - Poly::Letter(*ls.begin())).Const() || a.Value() <= 0 || !ToPoly(r, rp, &a)) { continue; }
      d.x = *ls.begin();
      d.s = a.Value();
      d.body = rp;
    }
    for (auto& [n, sd] : sumDefs) {  //sums read (SUMS): S(t + 1) = S(t) + body(t + 1), S(a) = body(a), S(a − 1) = 0
      FnDef& d = out[n];
      d.fn = n;
      d.x = "#t";
      d.s = 1;
      d.body = Poly::App(n, Poly::Letter("#t")) + sd.body.Subst("#i", Poly::Letter("#t") + Poly::Num(1));
      d.base[sd.from] = sd.body.Subst("#i", Poly::Num(sd.from));
      if (sd.from >= 1) { d.base[sd.from - 1] = Poly{}; }
    }
    return out;
  }
  */
  /* Function values worked out by their definitions: at a number, to the end (f of three: nine); at something plus
     s or more, down to below it (f of m plus one: f of m plus two times m plus one). by: the functions used */
  static Ex Unfold(const Ex& p, const std::map<std::string, FnDef>& fs, std::set<std::string>* by = nullptr) {
    Ex cur = p;
    for (int round = 0; round < 256; round++) {
      bool any = false;
      for (const Ex& v : ValuesIn(cur)) {
        Ex put, arg = ArgOf(v);
        std::string name;
        if (v.op == "Σ") {  //S(a) = body(a), S(a − 1) = 0, S(t + 1) = S(t) + body(t + 1)
          long long from = WholeOf(v.a[0]);
          if (IsConst(arg) && WholeOf(arg) == from) { put = Put(v.a[2], "#i", Ex::Num(from)); }
          else if (IsConst(arg) && from >= 1 && WholeOf(arg) == from - 1) { put = Ex::Num(0); }
          else if (WholeOf(arg) >= 1) { Ex below = v; below.a[1] = AddN(arg, -1); put = Add(below, Put(v.a[2], "#i", arg)); }
          else { continue; }
          name = "Σ";
        }
        else if (v.op == "of" && fs.contains(v.name)) {
          const FnDef& d = fs.at(v.name);
          if (IsConst(arg) && d.base.contains(WholeOf(arg))) { put = d.base.at(WholeOf(arg)); }
          else if (d.s > 0 && WholeOf(arg) >= d.s) { put = Put(d.body, d.x, AddN(arg, -d.s)); }
          else { continue; }
          name = d.fn;
        }
        else { continue; }
        cur = PutAt(cur, v, put);
        if (by) { by->insert(name); }
        any = true;
        break;
      }
      if (!any) { break; }
    }
    return cur;
  }
  /*(before 2026-12-15: on Poly)
  static Poly Unfold(const Poly& p, const std::map<std::string, FnDef>& fs, std::set<std::string>* by = nullptr) {
    Poly cur = p;
    for (int round = 0; round < 256; round++) {
      bool any = false;
      for (const std::string& a : cur.Apps()) {
        auto it = fs.find(Poly::Fn(a));
        if (it == fs.end()) { continue; }
        const FnDef& d = it->second;
        Poly arg = Poly::Arg(a), put;
        if (arg.Const() && d.base.contains(arg.Value())) { put = d.base.at(arg.Value()); }
        else if (d.s > 0 && arg.Value() >= d.s) { put = d.body.Subst(d.x, arg - Poly::Num(d.s)); }
        else { continue; }
        cur = cur.SubstApp(a, put);
        if (by) { by->insert(d.fn); }
        any = true;
        break;
      }
      if (!any) { break; }
    }
    return cur;
  }
  */
  bool HasFns(const Ex& p, const std::map<std::string, FnDef>& fs) const {
    for (const Ex& v : ValuesIn(p)) { if (Defined(v, fs)) { return true; } }
    return false;
  }
  /*(before 2026-12-15: on Poly)
  bool HasFns(const Poly& p, const std::map<std::string, FnDef>& fs) const {
    for (const std::string& a : p.Apps()) { if (fs.contains(Poly::Fn(a))) { return true; } }
    return false;
  }
  */
  /* Is p at least zero (more than zero: strict), each letter a whole number from its least (low)? Put each letter
     as its least plus a number (m: three plus m), every multiplier is then at least zero. why: the letters whose
     least mattered */
  static bool NonNeg(const Ex& p, const std::map<std::string, long long>& low, bool strict, std::set<std::string>* why = nullptr) {
    Ex q = p;
    int t = 0;
    for (const Ex& v : ValuesIn(p)) {  //bᴱ, b ≥ 1 a whole number, E at least 0: one plus some number
      if (!IsPower(v)) { return false; }
      Q b;
      if (!Lit(v.a[0], &b) || !b.Whole() || b < 1) { return false; }
      for (const Ex& x : Summands(v.a[1])) { if (MultOf(x) < 0) { return false; } }
      q = PutAt(q, v, Plus("#t" + std::to_string(t++), 1));
    }
    std::set<std::string> ls = FreeLetters(p);
    for (auto& [l, v] : low) {
      if (!v || !ls.contains(l)) { continue; }
      q = Put(q, l, Plus(l, v));
      if (why) { why->insert(l); }
    }
    for (const Ex& x : Summands(q)) { if (MultOf(x) < 0) { return false; } }
    return !strict || WholeOf(q) > 0;
  }
  /*(before 2026-12-15: on Poly)
  static bool NonNeg(const Poly& p, const std::map<std::string, long long>& low, bool strict, std::set<std::string>* why = nullptr) {
    //if (!p.Apps().empty()) { return false; }
    Poly q = p;
    int t = 0;
    for (const std::string& a : p.Apps()) {  //bᴱ, b ≥ 1 a whole number, E at least 0: one plus some number
      if (!Poly::IsPow(a)) { return false; }
      Poly b = Poly::Base(a), e = Poly::Exp(a);
      if (!b.Const() || !b.Coef().Whole() || b.Value() < 1) { return false; }
      for (auto& [m, v] : e.c) { if (v < 0) { return false; } }
      q = q.SubstApp(a, Poly::Num(1) + Poly::Letter("#t" + std::to_string(t++)));
    }
    for (auto& [l, v] : low) {
      if (!v || !p.Letters().contains(l)) { continue; }
      q = q.Subst(l, Poly::Letter(l) + Poly::Num(v));
      if (why) { why->insert(l); }
    }
    for (auto& [m, v] : q.c) { if (v < 0) { return false; } }
    return !strict || q.Value() > 0;
  }
  */

  /******************** PROOFS ***********************/
  /* What's to be shown: expr (in letters) is adj, or isn't (neg); hyps: what each letter is (x: even). said: the
     expression as said (the sum of x and y) */
  struct Goal {
    Ex expr = Ex::Num(0);  //in normal form (the engine's)
    uint32_t said = 0, adj = 0;
    bool neg = false;
    char rel = 0;                                         //0: expr is adj; '=': is rhs; '>': greater than rhs; 'g': at least rhs (less, at most: the sides swapped)
    Ex rhs = Ex::Num(0);
    uint32_t rsaid = 0;
    std::vector<std::string> whyL, whyR;                  //the engine's rules its sides' normal forms took
    std::map<std::string, long long> low;                 //a letter's least (n is at least three: 3; more than two: 3)
    std::vector<std::pair<std::string, uint32_t>> hyps;  //letter => adjective, in order
    std::vector<std::string> intro;                       //how the letters were taken (Let x and y be even numbers)
  };
  std::vector<std::string> steps;  //the proof, said
  std::set<std::string> used;      //letters taken
  static std::string Say(uint32_t t) { Speaker sp; bool ok; return sp.Say(t, ok); }
  //Written math keeps its letters' case (F(n) isn't f(n)): only words are capitalized
  static std::string Capital(std::string s) { if (!s.empty() && !Notated()) { s[0] = std::toupper((unsigned char)s[0]); } return s; }
  static std::string Lower(std::string s) { if (!s.empty() && !Notated() && !(s.size() > 1 && s[0] == 'I' && s[1] == ' ')) { s[0] = std::tolower((unsigned char)s[0]); } return s; }
  static std::string Bare(std::string s) { if (!s.empty() && (s.back() == '.' || s.back() == '?')) { s.pop_back(); } return s; }
  static uint32_t Is(uint32_t who, uint32_t what) { return World::Present(MkApp(World::Word("being", "action"), {who, what})); }
  static std::string Adj(uint32_t a) { return tree.Name(World::NodeOf(a)); }  //even
  //An expression said alone: two times the sum of k and m (as said after "x is"); written: 2(k + m)
  //static std::string Expr(uint32_t t) { std::string s = Bare(Say(Is(LetterTerm("x"), t))); return s.size() > 5 ? s.substr(5) : s; }
  static std::string Expr(uint32_t t) {
    if (!Notated() && HasWritten(t)) { if (Ex e; ExOf(t, e)) { if (uint32_t sp = Spoken(e)) { t = sp; } else { return Formula(e); } } }  //n² said: n times n
    if (Notated() || HasWritten(t)) { if (Ex e; ExOf(t, e)) { return Formula(e); } }
    std::string s = Bare(Say(Is(LetterTerm("x"), t)));
    return s.size() > 5 ? s.substr(5) : s;
  }
  /* Written math as it's said, so it reads back flat (EXPRESSIONS): times first, then plus and minus left to right;
     a sum inside a product or after minus is said as one (two times the sum of n and one); a function's value goes
     last in a sum or product (it takes all after it: n plus f of n, not f of n plus n); n² is n times n. 0 if it
     can't be said (Σ, a vector, 2ⁿ) */
  static uint32_t Spoken(const Ex& e) {
    auto word = [](const char* w) { return World::Word(w, "operator"); };
    auto loose = [](const Ex& x) { return x.op == "+" || x.op == "−"; };
    auto ends = [](const Ex& x) { return x.op == "of"; };  //takes what's after it
    auto one = [&](const Ex& x) -> uint32_t {  //said as one number: the sum of a and b
      if (!loose(x)) { return Spoken(x); }
      uint32_t a = Spoken(x.a[0]), b = Spoken(x.a[1]);
      if (!a || !b) { return 0; }
      return MkApp(World::Word("of", "preposition"), {MkApp(World::Word("the", "determiner"), {World::Word(x.op == "+" ? "sum" : "difference", "noun")}), World::And({a, b})});
    };
    if (e.IsNum()) { return e.v < 0 ? 0 : Num(e.v); }
    if (e.IsVar()) { return LetterTerm(e.name); }
    if (e.op == "of") {
      //uint32_t a = e.a.size() == 1 ? Spoken(e.a[0]) : 0;
      uint32_t a = e.a.size() == 1 ? Spoken(e.a[0]) : 0;
      if (e.a.size() > 1) {  //x of a and b
        std::vector<uint32_t> parts;
        for (const Ex& x : e.a) { if (uint32_t y = Spoken(x)) { parts.push_back(y); } else { return 0; } }
        a = World::And(parts);
      }
      return a && LetterName(e.name) ? MkApp(World::Word("of", "preposition"), {LetterTerm(e.name), a}) : 0;
    }
    if (e.op == "+" || e.op == "·") {
      Ex a = e.a[0], b = e.a[1];
      if ((ends(a) && !ends(b)) || (e.op == "+" && a.op == "+" && ends(a.a[1]))) { std::swap(a, b); }  //f(n) + 1: one plus f of n
      if (ends(a) && !ends(b)) { return 0; }  //p of m times p of n: up to the next function said
      uint32_t x = e.op == "·" ? one(a) : Spoken(a), y = e.op == "·" || loose(b) ? one(b) : Spoken(b);
      return x && y ? MkApp(word(e.op == "+" ? "plus" : "times"), {x, y}) : 0;
    }
    if (e.op == "−") {
      if (ends(e.a[0])) { return one(e); }  //f(n) − 1: the difference of f of n and one
      uint32_t x = Spoken(e.a[0]), y = one(e.a[1]);
      return x && y ? MkApp(word("minus"), {x, y}) : 0;
    }
    if (e.op == "^" && e.a[1].IsNum() && e.a[1].v >= 2 && e.a[1].v <= 4) {
      Ex p = e.a[0];
      for (long long k = 1; k < e.a[1].v; k++) { p = Ex::Op("·", {p, e.a[0]}); }
      return Spoken(p);
    }
    return 0;
  }
  static bool HasWritten(uint32_t t) {
    if (Written(t) || (World::T(t).k == TK::Sym && World::Name(t) == "…")) { return true; }
    if (World::T(t).k != TK::App) { return false; }
    for (int i = 1; i <= World::Arity(t); i++) { if (HasWritten(World::Arg(t, i))) { return true; } }
    return false;
  }

  /******************** SAYING ***********************/
  /* Proofs are said in sayStyle: Words (two times k plus one), or written: Text (2k + 1), TeX (\(2k + 1\), for
     MathJax), Ascii (2k + 1, n^2). The steps keep their words (Suppose, so, because); what they say of numbers is
     written: x is two times k => x = 2k, is at least => ≥. A told notation is written the user's way (Fold) */
  static bool Notated() { return sayStyle != Style::Words; }
  static std::string Formula(const Ex& e) {
    bool folds = false;
    for (const UserForm& f : userForms) { folds |= f.fold; }
    Ex x = Unseries(Fold(folds ? Seriesed(e) : e));
    std::string s = WriteEx(x, sayStyle == Style::Words ? Style::Text : sayStyle);
    return sayStyle == Style::TeX ? "\\(" + s + "\\)" : s;
  }
  static std::string Lt(const std::string& l) { return Notated() ? Formula(Ex::Var(l)) : l; }  //a letter
  static std::string Eq(const std::string& a, const std::string& b) { return a + (Notated() ? " = " : " is ") + b; }
  //a relation written: = ≠ > ≤ ≥ < (yes: as it is; else its opposite: not greater than is at most)
  static std::string RelSign(char rel, bool yes = true) {
    std::string h = rel == '=' ? (yes ? "=" : "≠") : rel == '>' ? (yes ? ">" : "≤") : (yes ? "≥" : "<");
    MathWriter mw{sayStyle};
    return " " + mw.Sym(h) + " ";
  }
  static std::string AtLeast(const std::string& a, const std::string& b) { return a + (Notated() ? RelSign('g') : " is at least ") + b; }
  //k times q plus d, q one number: two times the sum of k and m plus one; written 2(k + m) + 1
  static std::string FactorStr(long long k, const Ex& q, long long d) {
    if (Notated()) {
      Ex e = NumberEx(q);
      if (k != 1) { e = Ex::Op("·", {Ex::Num(k), e}); }
      if (d) { e = Ex::Op("+", {e, Ex::Num(d)}); }
      return Formula(e);
    }
    uint32_t f = d ? MkApp(World::Word("plus", "operator"), {Factored(k, q), Num(d)}) : Factored(k, q);
    return Bare(Lower(Say(Is(LetterTerm("x"), f))).substr(5));
  }
  /*(before 2026-12-15: on Poly)
  static std::string FactorStr(long long k, const Poly& q, long long d) {
    if (Notated()) {
      Ex e = FromPoly(q);
      if (k != 1) { e = Ex::Op("·", {Ex::Num(k), e}); }
      if (d) { e = Ex::Op("+", {e, Ex::Num(d)}); }
      return Formula(e);
    }
    uint32_t f = d ? MkApp(World::Word("plus", "operator"), {Factored(k, q), Num(d)}) : Factored(k, q);
    return Bare(Lower(Say(Is(LetterTerm("x"), f))).substr(5));
  }
  */
  static std::string QStr(const Ex& q) { return Notated() ? Formula(NumberEx(q)) : Expr(Factored(1, q)); }  //the sum of k and m; k + m
  /*(before 2026-12-15: on Poly)
  static std::string QStr(const Poly& q) { return Notated() ? Formula(FromPoly(q)) : Expr(Factored(1, q)); }  //the sum of k and m; k + m
  */
  //x is even (said: X is even, as Speak.h says it)
  static std::string IsAdj(const std::string& l, uint32_t adj) { return Notated() ? Lt(l) + " is " + Adj(adj) : Bare(Lower(Say(Is(LetterTerm(l), adj)))); }
  //Several things joined: x, y and z
  static std::string Joined(const std::vector<std::string>& xs) {
    std::string s;
    for (int i = 0; i < xs.size(); i++) { s += (i ? i + 1 == xs.size() ? " and " : ", " : "") + xs[i]; }
    return s;
  }
  //TeX: \(a\) = \(b\) => \(a = b\) (one formula where only a relation came between)
  static std::string MergeTex(std::string s) {
    static const std::set<std::string> joins = {"=", ">", "<", "\\ge", "\\le", "\\ne", "+", "-"};
    for (size_t p = s.find("\\)"); p != std::string::npos; p = s.find("\\)", p + 1)) {
      size_t q = s.find("\\(", p + 2);
      if (q == std::string::npos) { break; }
      std::string mid = s.substr(p + 2, q - p - 2), core = mid;
      while (!core.empty() && core.front() == ' ') { core.erase(0, 1); }
      while (!core.empty() && core.back() == ' ') { core.pop_back(); }
      if (!joins.contains(core)) { continue; }
      s.replace(p, q + 2 - p, mid);
    }
    return s;
  }
  std::string Fresh() {
    for (const char* l : {"k", "m", "j", "n", "p", "q", "r", "s", "t", "u", "v"}) { if (KindLetter(l).empty() && used.insert(l).second) { return l; } }
    return "z";
  }

  /* Shows g (or its opposite): 1 shown, 0 shown false, -1 not shown. Steps are said as it goes */
  int Show(const Goal& g, int depth = 0) {
    std::vector<Def> ds = Defs();
    const Def* gd = DefOf(ds, g.adj);
    if (!gd || !gd->fold) { steps.push_back("I do not know what makes a number " + Adj(g.adj) + "."); return -1; }
    Ex e = g.expr;
    //std::string name = Lower(Bare(Say(g.said ? g.said : NumberTerm(g.expr))));
    std::string name = Notated() ? (g.said ? Expr(g.said) : SayP(g.expr)) : Lower(Bare(Say(g.said ? g.said : NumberTerm(g.expr))));
    std::vector<std::string> mine;  //this branch's steps (cases put theirs in order)
    Citing put;  //the rules putting the supposed in took
    for (auto& [l, adj] : g.hyps) {  //unfold what's supposed: x is even, so x is two times some number k
      const Def* hd = DefOf(ds, adj);
      if (!hd || !hd->unfold) { continue; }
      std::string k = Fresh();
      Ex by = AddN(Scale(Ex::Var(k), hd->k), hd->d);
      e = Put(e, l, by);
      if (Notated()) { steps.push_back(Eq(Lt(l), SayP(by)) + " for some number " + Lt(k) + ", because " + IsAdj(l, adj) + "."); continue; }
      steps.push_back(Bare(Say(Is(LetterTerm(l), NumberTerm(by)))) + " for some number " + k + ", because " + Lower(Say(Is(LetterTerm(l), adj))));
    }
    std::string putBy = ByRules(put.got);
    if (!(e == g.expr)) { steps.push_back("So " + Eq(name, SayP(e)) + (putBy.empty() ? "" : ", " + putBy) + "."); }  //put as the supposed say
    Ex q;
    if (Divides(AddN(e, -gd->d), gd->k, q)) {  //direct: the goal's shape
      std::string qs = QStr(q);
      //if (!(Poly::Num(gd->d) + q * gd->k == e) || e.Const() || q.c.size() > 1 || true) { steps.push_back("That is " + Bare(Lower(Say(Is(LetterTerm("x"), f))).substr(5)) + ", and " + qs + " is a number, so " + name + " is " + Adj(g.adj) + "."); }
      std::string fs = FactorStr(gd->k, q, gd->d);
      if (fs == SayP(e)) { steps.push_back(Capital(qs) + " is a number, so " + name + " is " + Adj(g.adj) + "."); }  //already in its shape: two times k times y
      else { steps.push_back("That is " + fs + ", and " + qs + " is a number, so " + name + " is " + Adj(g.adj) + "."); }
      if (g.neg) { steps.push_back("So it is not true that " + name + " is not " + Adj(g.adj) + "."); return 0; }
      return 1;
    }
    for (const Def& o : ds) {  //contradiction: it has another remainder of the same multiplier (odd, not even)
      if (o.adj == g.adj || o.k != gd->k || !o.fold || o.d == gd->d || !Divides(AddN(e, -o.d), o.k, q)) { continue; }
      steps.push_back("That is " + FactorStr(o.k, q, o.d) + ", so " + name + " is " + Adj(o.adj) + ".");
      std::string j = Fresh();
      long long diff = o.d - gd->d;
      Ex gap = Minus(Ex::Var(j), q);  //k j + d = k q + o.d => k (j - q) = o.d - d
      if (diff < 0) { diff = -diff; gap = Minus(q, Ex::Var(j)); }  //said the way round that's positive
      steps.push_back("Suppose " + name + " were " + Adj(g.adj) + ": then it would be " + SayP(AddN(Scale(Ex::Var(j), gd->k), gd->d)) + " for some number " + Lt(j) +
                      ", and " + FactorStr(gd->k, gap, 0) + " would be " + Expr(Num(diff)) +
                      ". But " + Expr(Num(diff)) + " is not " + Expr(Num(gd->k)) + " times any whole number.");
      steps.push_back("So " + name + " is not " + Adj(g.adj) + ".");
      return g.neg ? 1 : 0;
    }
    if (depth < 2) {  //cases: a letter nothing is said of, each remainder the definitions cover
      std::set<std::string> free = FreeLetters(g.expr);
      for (auto& [l, adj] : g.hyps) { free.erase(l); }
      std::vector<const Def*> cover;
      for (const Def& o : ds) { if (o.k == gd->k && o.unfold) { cover.push_back(&o); } }
      std::set<long long> rems;
      for (const Def* o : cover) { rems.insert(o->d); }
      if (!free.empty() && rems.size() == (size_t)gd->k) {
        std::string l = *free.begin();
        std::string all;
        for (int i = 0; i < cover.size(); i++) { all += (i ? i + 1 == cover.size() ? " or " : ", " : "") + Adj(cover[i]->adj); }
        steps.push_back("Every number is " + all + ", so take each case.");
        int got = 1;
        for (const Def* o : cover) {
          Goal c = g;
          c.hyps.push_back({l, o->adj});
          steps.push_back("Suppose " + Lt(l) + " is " + Adj(o->adj) + ".");
          int r = Show(c, depth + 1);
          if (r < 0) { return -1; }
          if (r != 1) { got = r; }
        }
        steps.push_back("In every case, " + name + " is " + (g.neg ? "not " : "") + Adj(g.adj) + ".");
        return got;
      }
    }
    steps.push_back("I could not show that " + name + " is " + (g.neg ? "not " : "") + Adj(g.adj) + ".");
    return -1;
  }
  /*(before 2026-12-15: on Poly)
  int Show(const Goal& g, int depth = 0) {
    std::vector<Def> ds = Defs();
    const Def* gd = DefOf(ds, g.adj);
    if (!gd || !gd->fold) { steps.push_back("I do not know what makes a number " + Adj(g.adj) + "."); return -1; }
    Poly e = g.expr;
    //std::string name = Lower(Bare(Say(g.said ? g.said : ToTerm(g.expr))));
    std::string name = Notated() ? (g.said ? Expr(g.said) : SayP(g.expr)) : Lower(Bare(Say(g.said ? g.said : ToTerm(g.expr))));
    std::vector<std::string> mine;  //this branch's steps (cases put theirs in order)
    for (auto& [l, adj] : g.hyps) {  //unfold what's supposed: x is even, so x is two times some number k
      const Def* hd = DefOf(ds, adj);
      if (!hd || !hd->unfold) { continue; }
      std::string k = Fresh();
      Poly by = Poly::Letter(k) * hd->k + Poly::Num(hd->d);
      e = e.Subst(l, by);
      if (Notated()) { steps.push_back(Eq(Lt(l), SayP(by)) + " for some number " + Lt(k) + ", because " + IsAdj(l, adj) + "."); continue; }
      steps.push_back(Bare(Say(Is(LetterTerm(l), ToTerm(by)))) + " for some number " + k + ", because " + Lower(Say(Is(LetterTerm(l), adj))));
    }
    if (!(e == g.expr)) { steps.push_back("So " + Eq(name, SayP(e)) + "."); }  //put as the supposed say
    Poly q;
    if ((e - Poly::Num(gd->d)).Divides(gd->k, q)) {  //direct: the goal's shape
      std::string qs = QStr(q);
      //if (!(Poly::Num(gd->d) + q * gd->k == e) || e.Const() || q.c.size() > 1 || true) { steps.push_back("That is " + Bare(Lower(Say(Is(LetterTerm("x"), f))).substr(5)) + ", and " + qs + " is a number, so " + name + " is " + Adj(g.adj) + "."); }
      std::string fs = FactorStr(gd->k, q, gd->d);
      if (fs == SayP(e)) { steps.push_back(Capital(qs) + " is a number, so " + name + " is " + Adj(g.adj) + "."); }  //already in its shape: two times k times y
      else { steps.push_back("That is " + fs + ", and " + qs + " is a number, so " + name + " is " + Adj(g.adj) + "."); }
      if (g.neg) { steps.push_back("So it is not true that " + name + " is not " + Adj(g.adj) + "."); return 0; }
      return 1;
    }
    for (const Def& o : ds) {  //contradiction: it has another remainder of the same multiplier (odd, not even)
      if (o.adj == g.adj || o.k != gd->k || !o.fold || o.d == gd->d || !(e - Poly::Num(o.d)).Divides(o.k, q)) { continue; }
      steps.push_back("That is " + FactorStr(o.k, q, o.d) + ", so " + name + " is " + Adj(o.adj) + ".");
      std::string j = Fresh();
      long long diff = o.d - gd->d;
      Poly gap = Poly::Letter(j) - q;  //k j + d = k q + o.d => k (j - q) = o.d - d
      if (diff < 0) { diff = -diff; gap = q - Poly::Letter(j); }  //said the way round that's positive
      steps.push_back("Suppose " + name + " were " + Adj(g.adj) + ": then it would be " + SayP(Poly::Letter(j) * gd->k + Poly::Num(gd->d)) + " for some number " + Lt(j) +
                      ", and " + FactorStr(gd->k, gap, 0) + " would be " + Expr(Num(diff)) +
                      ". But " + Expr(Num(diff)) + " is not " + Expr(Num(gd->k)) + " times any whole number.");
      steps.push_back("So " + name + " is not " + Adj(g.adj) + ".");
      return g.neg ? 1 : 0;
    }
    if (depth < 2) {  //cases: a letter nothing is said of, each remainder the definitions cover
      std::set<std::string> free = g.expr.Letters();
      for (auto& [l, adj] : g.hyps) { free.erase(l); }
      std::vector<const Def*> cover;
      for (const Def& o : ds) { if (o.k == gd->k && o.unfold) { cover.push_back(&o); } }
      std::set<long long> rems;
      for (const Def* o : cover) { rems.insert(o->d); }
      if (!free.empty() && rems.size() == (size_t)gd->k) {
        std::string l = *free.begin();
        std::string all;
        for (int i = 0; i < cover.size(); i++) { all += (i ? i + 1 == cover.size() ? " or " : ", " : "") + Adj(cover[i]->adj); }
        steps.push_back("Every number is " + all + ", so take each case.");
        int got = 1;
        for (const Def* o : cover) {
          Goal c = g;
          c.hyps.push_back({l, o->adj});
          steps.push_back("Suppose " + Lt(l) + " is " + Adj(o->adj) + ".");
          int r = Show(c, depth + 1);
          if (r < 0) { return -1; }
          if (r != 1) { got = r; }
        }
        steps.push_back("In every case, " + name + " is " + (g.neg ? "not " : "") + Adj(g.adj) + ".");
        return got;
      }
    }
    steps.push_back("I could not show that " + name + " is " + (g.neg ? "not " : "") + Adj(g.adj) + ".");
    return -1;
  }
  */

  /******************** INDUCTION ***********************/
  /* One method for every induction: well-founded induction along the order the definitions work down in (each
     value from values below it, and every way down ends: the numbers are well-ordered). From that order:
       the start      a premise's least (if n is at least three: from three), else zero
       the stride     how far a definition steps down (g of n plus two is g of n plus two: two at a time, so two
                      starting cases, and each step supposes both values below it: strong induction)
       the letter     what the definitions' arguments step on (p of m plus n: n); the other letters stay any
                      number, the same in the supposition (p of m plus k is p of m times p of k)
     Shown at each start; then supposed below n (for some number m) and shown at n (m plus the stride), its values
     unfolded down to those supposed (f of m plus one: f of m plus two times m plus one), and the supposition used:
       is        a value supposed is put for what it is (f of m: m times m); else both sides grow alike
       even      what's supposed has a number (two times j): the step's value is that plus what it grew by
       greater   the value grows by at least what it's compared with grows by; a value supposed greater than
                 something is at least it (p of m is at least m plus one)
     A start that fails at numbers alone is a counter-example: the statement is false; when the step can't be shown,
     the next numbers are tried for one (f of n plus one is f of n plus two: f of one is two, not one times one).
     PROBLEM: numbers only; structures (lists, trees) need their constructors told and terms for them
     PROBLEM: one letter; pairs in order (lexicographic: m, then n) aren't tried
     PROBLEM: a stronger statement isn't looked for when the step fails (strengthening the supposition) */
  static uint32_t SwapLetter(uint32_t t, const std::string& v, uint32_t to) {
    std::string l;
    if (IsLetter(t, l)) { return l == v ? to : t; }
    if (World::T(t).k != TK::App) { return t; }
    std::vector<uint32_t> a;
    for (int i = 1; i <= World::Arity(t); i++) { a.push_back(SwapLetter(World::Arg(t, i), v, to)); }
    return MkApp(World::Head(t), a);
  }
  //static std::string SayP(const Poly& p) { return Expr(ToTerm(p)); }
  static std::string SayP(const Ex& p) { return Notated() ? Formula(NumberEx(p)) : Expr(NumberTerm(p)); }
  /*(before 2026-12-15: on Poly)
  static std::string SayP(const Poly& p) { return Notated() ? Formula(FromPoly(p)) : Expr(ToTerm(p)); }
  */
  std::string Rel(const Goal& g, bool yes = true) const {
    if (!g.rel) { return std::string(g.neg != !yes ? " is not " : " is ") + Adj(g.adj); }
    if (Notated()) { return RelSign(g.rel, yes); }
    if (g.rel == '=') { return yes ? " is " : " is not "; }
    if (g.rel == '>') { return yes ? " is greater than " : " is not greater than "; }
    return yes ? " is at least " : " is less than ";
  }
  //What's said with v put as at; written, put in the expression (its brackets kept: (k + 1)²)
  static std::string SaidAt(uint32_t t, const std::string& v, const Ex* at) {
    if (Ex e; Notated() && ExOf(t, e)) { return Formula(at ? SubstVar(e, v, NumberEx(*at)) : e); }
    return Expr(at ? SwapLetter(t, v, NumberTerm(*at)) : t);
  }
  /*(before 2026-12-15: on Poly)
  static std::string SaidAt(uint32_t t, const std::string& v, const Poly* at) {
    if (Ex e; Notated() && ExOf(t, e)) { return Formula(at ? SubstVar(e, v, FromPoly(*at)) : e); }
    return Expr(at ? SwapLetter(t, v, ToTerm(*at)) : t);
  }
  */
  std::string Left(const Goal& g, const std::string& v = "", const Ex* at = nullptr) const {
    if (Notated()) { return g.said ? SaidAt(g.said, v, at) : SayP(at ? Put(g.expr, v, *at) : g.expr); }
    uint32_t t = g.said ? g.said : NumberTerm(g.expr);
    return Expr(at ? SwapLetter(t, v, NumberTerm(*at)) : t);
  }
  /*(before 2026-12-15: on Poly)
  std::string Left(const Goal& g, const std::string& v = "", const Poly* at = nullptr) const {
    if (Notated()) { return g.said ? SaidAt(g.said, v, at) : SayP(at ? g.expr.Subst(v, *at) : g.expr); }
    uint32_t t = g.said ? g.said : ToTerm(g.expr);
    return Expr(at ? SwapLetter(t, v, ToTerm(*at)) : t);
  }
  */
  std::string Right(const Goal& g, const std::string& v = "", const Ex* at = nullptr) const {
    if (Notated()) { return g.rsaid ? SaidAt(g.rsaid, v, at) : SayP(at ? Put(g.rhs, v, *at) : g.rhs); }
    uint32_t t = g.rsaid ? g.rsaid : NumberTerm(g.rhs);
    return Expr(at ? SwapLetter(t, v, NumberTerm(*at)) : t);
  }
  /*(before 2026-12-15: on Poly)
  std::string Right(const Goal& g, const std::string& v = "", const Poly* at = nullptr) const {
    if (Notated()) { return g.rsaid ? SaidAt(g.rsaid, v, at) : SayP(at ? g.rhs.Subst(v, *at) : g.rhs); }
    uint32_t t = g.rsaid ? g.rsaid : ToTerm(g.rhs);
    return Expr(at ? SwapLetter(t, v, ToTerm(*at)) : t);
  }
  */
  //g with v put as at, said: f of m is m times m
  std::string SayAt(const Goal& g, const std::string& v, const Ex& at) const { return Left(g, v, &at) + Rel(g) + (g.rel ? Right(g, v, &at) : ""); }
  /*(before 2026-12-15: on Poly)
  std::string SayAt(const Goal& g, const std::string& v, const Poly& at) const { return Left(g, v, &at) + Rel(g) + (g.rel ? Right(g, v, &at) : ""); }
  */
  //The letter to step on: said (by induction on n), else what the definitions' arguments step on, else the bounded or first free letter
  //Is there a power with a letter in its exponent (2ⁿ)? Its letter, else ""
  static std::string PowerLetter(const Ex& p) {
    for (const Ex& a : ValuesIn(p)) {
      if (!IsPower(a)) { continue; }
      std::set<std::string> ls = FreeLetters(a.a[1]);
      if (!ls.empty()) { return *ls.rbegin(); }
    }
    return "";
  }
  /*(before 2026-12-15: on Poly)
  static std::string PowerLetter(const Poly& p) {
    for (const std::string& a : p.Apps()) {
      if (!Poly::IsPow(a)) { continue; }
      std::set<std::string> ls = Poly::Exp(a).Letters();
      if (!ls.empty()) { return *ls.rbegin(); }
    }
    return "";
  }
  */
  std::string InductionLetter(const Goal& g, const std::map<std::string, FnDef>& fs) const {
    std::string v;
    for (const Ex* p : {&g.expr, &g.rhs}) {
      for (const Ex& a : ValuesIn(*p)) {
        if (!Defined(a, fs)) { continue; }
        for (const std::string& l : FreeLetters(ArgOf(a))) { if (l > v) { v = l; } }
      }
    }
    if (!v.empty()) { return v; }
    for (const Ex* p : {&g.expr, &g.rhs}) { if (std::string l = PowerLetter(*p); !l.empty()) { return l; } }  //2ⁿ ≥ n + 1: on n
    for (auto& [l, lo] : g.low) { return l; }
    std::set<std::string> free = FreeLetters(g.expr);
    for (const std::string& l : FreeLetters(g.rhs)) { free.insert(l); }
    for (auto& [l, a] : g.hyps) { free.erase(l); }
    return free.empty() ? "" : *free.begin();
  }
  /*(before 2026-12-15: on Poly)
  std::string InductionLetter(const Goal& g, const std::map<std::string, FnDef>& fs) const {
    std::string v;
    for (const Poly* p : {&g.expr, &g.rhs}) {
      for (const std::string& a : p->Apps()) {
        if (!fs.contains(Poly::Fn(a))) { continue; }
        for (const std::string& l : Poly::Arg(a).Letters()) { if (l > v) { v = l; } }
      }
    }
    if (!v.empty()) { return v; }
    for (const Poly* p : {&g.expr, &g.rhs}) { if (std::string l = PowerLetter(*p); !l.empty()) { return l; } }  //2ⁿ ≥ n + 1: on n
    for (auto& [l, lo] : g.low) { return l; }
    std::set<std::string> free = g.expr.Letters();
    for (const std::string& l : g.rhs.Letters()) { free.insert(l); }
    for (auto& [l, a] : g.hyps) { free.erase(l); }
    return free.empty() ? "" : *free.begin();
  }
  */
  //1 shown, 0 shown false (the step fails at numbers alone), -1 not shown. Steps are said as it goes
  int Induct(const Goal& g, const std::string& v) {
    std::map<std::string, FnDef> fs = Fns();
    std::map<std::string, long long> low = g.low;
    long long a = low.contains(v) ? low[v] : 0, s = 1;
    for (const Ex* p : {&g.expr, &g.rhs}) {
      for (const Ex& ap : ValuesIn(*p)) {
        if (Defined(ap, fs) && FreeLetters(ArgOf(ap)).contains(v)) { s = std::max(s, StrideOf(ap, fs)); }
      }
    }
    std::vector<Def> ds = Defs();
    const Def* gd = nullptr;
    if (!g.rel) {
      gd = DefOf(ds, g.adj);
      if (!gd || !gd->fold || g.neg) { steps.push_back("I do not know what makes a number " + Adj(g.adj) + "."); return -1; }
    }
    std::string ls = Left(g), rs = g.rel ? Right(g) : "";
    auto holds = [&](const Ex& L, const Ex& R) {
      if (g.rel == '=') { return L == R ? 1 : IsConst(Minus(L, R)) ? 0 : -1; }
      if (g.rel) { return NonNeg(Minus(L, R), low, g.rel == '>') ? 1 : IsConst(Minus(L, R)) ? 0 : -1; }
      Ex q;
      return Divides(AddN(L, -gd->d), gd->k, q) ? 1 : IsConst(L) ? 0 : -1;
    };
    steps.push_back("By induction on " + Lt(v) + (a ? ", from " + Expr(Num(a)) : "") + ".");
    for (long long c = a; c < a + s; c++) {  //the starts
      Ex L = Unfold(Put(g.expr, v, Ex::Num(c)), fs), R = g.rel ? Unfold(Put(g.rhs, v, Ex::Num(c)), fs) : Ex::Num(0);
      int r = holds(L, R);
      std::string when = "When " + Eq(Lt(v), Expr(Num(c))) + ", " + Eq(ls, SayP(L));
      if (g.rel == '=' && Notated()) { when += (r == 1 ? " and " : " but ") + Eq(rs, SayP(R)); }
      else if (g.rel == '=') { when += r == 1 ? ", and so is " + rs : ", but " + rs + " is " + SayP(R); }
      else if (g.rel) { when += " and " + Eq(rs, SayP(R)) + ", and " + SayP(L) + Rel(g, r == 1) + SayP(R); }
      else { when += ", which" + Rel(g, r == 1); }
      steps.push_back(when + ".");
      if (r == 0) { return 0; }
      if (r < 0) { steps.push_back("I could not show that " + SayAt(g, v, Ex::Num(c)) + "."); return -1; }
    }
    std::string m = Fresh();  //below: m, then m plus the stride
    low.erase(v);
    low[m] = a;
    std::vector<Ex> IL, IR;
    std::vector<std::string> said;
    std::string sup;
    for (long long i = 0; i < s; i++) {
      Ex at = Plus(m, i);
      IL.push_back(Unfold(Put(g.expr, v, at), fs));
      IR.push_back(g.rel ? Unfold(Put(g.rhs, v, at), fs) : Ex::Num(0));
      said.push_back(Lower(SayAt(g, v, at)));
      sup += (i ? " and " : "") + said.back();
    }
    //sup = "Suppose " + sup + ", for some number " + m + (a ? " that is at least " + Expr(Num(a)) : "");
    if (Notated()) { sup = "Suppose " + sup + ", for some number " + (a ? AtLeast(Lt(m), Expr(Num(a))) : Lt(m)); }
    else { sup = "Suppose " + sup + ", for some number " + m + (a ? " that is at least " + Expr(Num(a)) : ""); }
    Ex at = Plus(m, s);
    std::set<std::string> by;
    std::vector<std::string> citeL, citeR;  //the engine's rules each side took
    Ex L, R = Ex::Num(0);
    { Citing c; L = Unfold(Put(g.expr, v, at), fs, &by); citeL = c.got; }
    if (g.rel) { Citing c; R = Unfold(Put(g.rhs, v, at), fs, &by); citeR = c.got; }
    auto also = [this](const std::string& before, const std::vector<std::string>& cs) {  //", by the definition of f" + " and the distributivity of · over +"
      std::string r = ByRules(cs);
      if (r.empty()) { return before; }
      return before.empty() ? ", " + r : before + " and " + r.substr(3);
    };
    std::string defs;
    //for (const std::string& f : by) { defs += (defs.empty() ? ", by the definition of " : " and of ") + f; }
    //for (const std::string& f : by) { defs += (defs.empty() ? ", by the definition of " : " and of ") + (f == "Σ" ? std::string("the sum") : Lt(f)); }
    for (const std::string& f : by) {  //as the listener wants (World.h LISTENER)
      std::string fn = f == "Σ" ? std::string("the sum") : Lt(f);
      if (w.Worth("the definition of " + fn, CITE_DEFINED, "definition")) { defs += (defs.empty() ? ", by the definition of " : " and of ") + fn; }
    }
    std::string when = "When " + Eq(Lt(v), SayP(at)) + ", ";
    std::string fail = "I could not show that " + SayAt(g, v, at) + ".";
    auto counter = [&]() {  //the step not shown: a number past the starts where it fails, if there's no other letter
      std::set<std::string> ls2 = FreeLetters(g.expr);
      for (const std::string& l : FreeLetters(g.rhs)) { ls2.insert(l); }
      if (ls2.size() != 1) { return false; }
      for (long long c = a + s; c < a + s + 12; c++) {
        Ex L = Unfold(Put(g.expr, v, Ex::Num(c)), fs), R = g.rel ? Unfold(Put(g.rhs, v, Ex::Num(c)), fs) : Ex::Num(0);
        if (holds(L, R) != 0) { continue; }
        steps.push_back(fail.substr(0, fail.size() - 1) + ", so I tried the next numbers.");
        std::string say = "When " + Eq(Lt(v), Expr(Num(c))) + ", " + Eq(ls, SayP(L));
        if (g.rel) { say += ", but " + Eq(rs, SayP(R)) + ", and " + SayP(L) + Rel(g, false) + SayP(R); }
        else { say += ", which" + Rel(g, false); }
        steps.push_back(say + ".");
        return true;
      }
      return false;
    };
    if (g.rel == '=') {
      Ex L2 = L, R2 = R;
      std::string because;
      Citing putIn;  //what putting the supposed in took
      for (long long i = 0; i < s; i++) {  //a value supposed, put for what it is
        Ex atom, put;
        if (ValueAlone(IL[i], &atom)) { put = IR[i]; }
        else if (ValueAlone(IR[i], &atom)) { put = IL[i]; }
        else { continue; }
        if (!HasValue(L2, atom) && !HasValue(R2, atom)) { continue; }
        L2 = PutAt(L2, atom, put);
        R2 = PutAt(R2, atom, put);
        because += (because.empty() ? "" : " and ") + said[i];
      }
      steps.push_back(sup + ".");
      steps.push_back(when + Eq(ls, SayP(L)) + also(defs, citeL) + ".");
      if (L2 == R2) {
        std::string pb = ByRules(putIn.got);
        if (!because.empty()) { steps.push_back("That is " + SayP(L2) + ", because " + because + (pb.empty() ? "" : ", " + pb) + "."); }
        std::string rb = ByRules(citeR);
        steps.push_back("And " + Eq(rs, SayP(R2)) + " too" + (rb.empty() ? "" : ", " + rb) + ".");
        return 1;
      }
      for (long long i = 0; i < s; i++) {  //both grow alike
        if (!IsZero(Minus(Minus(L, R), Minus(IL[i], IR[i])))) { continue; }
        Ex from = Plus(m, i);
        steps.push_back("So from " + SayP(from) + " to " + SayP(at) + ", " + ls + " and " + rs + " both grow by " + SayP(Minus(L, IL[i])) + ", and stay the same.");
        return 1;
      }
      if (counter()) { return 0; }
      steps.push_back(fail);
      return -1;
    }
    if (!g.rel) {  //even: what's supposed has a number
      for (long long i = 0; i < s; i++) {
        Ex atom;
        Ex W = AddN(Scale(Ex::Var("#w"), gd->k), gd->d), e2, grew = Minus(L, IL[i]), q;
        bool alone = ValueAlone(IL[i], &atom) && HasValue(L, atom);
        std::vector<std::string> citeE;
        { Citing c; e2 = alone ? PutAt(L, atom, W) : Add(W, grew); citeE = c.got; }
        if (!Divides(AddN(e2, -gd->d), gd->k, q)) { continue; }
        std::string j = Fresh();
        W = Put(W, "#w", Ex::Var(j));
        e2 = Put(e2, "#w", Ex::Var(j));
        q = Put(q, "#w", Ex::Var(j));
        Ex below = Plus(m, i);
        steps.push_back(sup + ": then " + Eq(Lower(Left(g, v, &below)), SayP(W)) + " for some number " + Lt(j) + ".");
        bool pos = true;
        for (const Ex& t : Summands(grew)) { pos &= MultOf(t) > 0; }
        if (alone || !pos) { steps.push_back(when + Eq(ls, SayP(L)) + also(defs, citeL) + "."); }
        else if (Notated()) { steps.push_back(when + Eq(ls, Formula(Ex::Op("+", {NumberEx(IL[i]), NumberEx(grew)}))) + defs + "."); }
        else { steps.push_back(when + ls + " is " + Expr(MkApp(World::Word("plus", "operator"), {NumberTerm(IL[i]), NumberTerm(grew)})) + defs + "."); }
        std::string fstr = FactorStr(gd->k, q, gd->d), qs = QStr(q);
        std::string eb = ByRules(citeE);
        steps.push_back("That is " + SayP(e2) + ", because " + Eq(Lower(Left(g, v, &below)), SayP(W)) + (eb.empty() ? "" : ", " + eb) + ".");
        if (fstr == SayP(e2)) { steps.push_back(Capital(qs) + " is a number, so " + ls + " is " + Adj(g.adj) + "."); }
        else { steps.push_back("That is " + fstr + ", and " + qs + " is a number, so " + ls + " is " + Adj(g.adj) + "."); }
        return 1;
      }
      steps.push_back(sup + ".");
      if (counter()) { return 0; }
      steps.push_back(fail);
      return -1;
    }
    for (long long i = 0; i < s; i++) {  //greater, at least: grows by at least what it's compared with grows by
      Ex dL = Minus(L, IL[i]), dR = Minus(R, IR[i]), G = Minus(dL, dR);
      std::set<std::string> why;
      std::string bound;
      bool ok = NonNeg(G, low, false, &why);
      for (long long j = 0; !ok && j < s; j++) {  //a value supposed greater than something is at least it
        Ex atom;
        Q k;
        if (!ValueAlone(IL[j], &atom) || !Linear(G, atom, k) || k <= 0) { continue; }
        Ex G2 = PutAt(G, atom, AddN(IR[j], g.rel == '>' ? 1 : 0));
        why.clear();
        if (NonNeg(G2, low, false, &why)) { ok = true; bound = said[j]; }
      }
      if (!ok) { continue; }
      Ex from = Plus(m, i);
      steps.push_back(sup + ".");
      std::vector<std::string> both = citeL;
      for (const std::string& c : citeR) { if (std::ranges::find(both, c) == both.end()) { both.push_back(c); } }
      steps.push_back(when + Eq(ls, SayP(L)) + " and " + Eq(rs, SayP(R)) + also(defs, both) + ".");
      steps.push_back("So from " + SayP(from) + " to " + SayP(at) + ", " + ls + " grows by " + SayP(dL) + " and " + rs + (IsZero(dR) ? " does not grow." : " by " + SayP(dR) + "."));
      std::string because = bound;
      for (const std::string& l : why) { because += (because.empty() ? "" : " and ") + AtLeast(Lt(l), Expr(Num(low[l]))); }
      steps.push_back(AtLeast(Capital(SayP(dL)), SayP(dR)) + (because.empty() ? "" : ", because " + because) + ".");
      steps.push_back("So " + ls + " stays " + (g.rel == '>' ? "greater than " : "at least ") + rs + ".");
      return 1;
    }
    steps.push_back(sup + ".");
    if (counter()) { return 0; }
    steps.push_back(fail);
    return -1;
  }
  /*(before 2026-12-15: on Poly)
  int Induct(const Goal& g, const std::string& v) {
    std::map<std::string, FnDef> fs = Fns();
    std::map<std::string, long long> low = g.low;
    long long a = low.contains(v) ? low[v] : 0, s = 1;
    for (const Poly* p : {&g.expr, &g.rhs}) {
      for (const std::string& ap : p->Apps()) {
        if (fs.contains(Poly::Fn(ap)) && Poly::Arg(ap).Letters().contains(v)) { s = std::max(s, fs.at(Poly::Fn(ap)).s); }
      }
    }
    std::vector<Def> ds = Defs();
    const Def* gd = nullptr;
    if (!g.rel) {
      gd = DefOf(ds, g.adj);
      if (!gd || !gd->fold || g.neg) { steps.push_back("I do not know what makes a number " + Adj(g.adj) + "."); return -1; }
    }
    std::string ls = Left(g), rs = g.rel ? Right(g) : "";
    auto holds = [&](const Poly& L, const Poly& R) {
      if (g.rel == '=') { return L == R ? 1 : (L - R).Const() ? 0 : -1; }
      if (g.rel) { return NonNeg(L - R, low, g.rel == '>') ? 1 : (L - R).Const() ? 0 : -1; }
      Poly q;
      return (L - Poly::Num(gd->d)).Divides(gd->k, q) ? 1 : L.Const() ? 0 : -1;
    };
    steps.push_back("By induction on " + Lt(v) + (a ? ", from " + Expr(Num(a)) : "") + ".");
    for (long long c = a; c < a + s; c++) {  //the starts
      Poly L = Unfold(g.expr.Subst(v, Poly::Num(c)), fs), R = g.rel ? Unfold(g.rhs.Subst(v, Poly::Num(c)), fs) : Poly{};
      int r = holds(L, R);
      std::string when = "When " + Eq(Lt(v), Expr(Num(c))) + ", " + Eq(ls, SayP(L));
      if (g.rel == '=' && Notated()) { when += (r == 1 ? " and " : " but ") + Eq(rs, SayP(R)); }
      else if (g.rel == '=') { when += r == 1 ? ", and so is " + rs : ", but " + rs + " is " + SayP(R); }
      else if (g.rel) { when += " and " + Eq(rs, SayP(R)) + ", and " + SayP(L) + Rel(g, r == 1) + SayP(R); }
      else { when += ", which" + Rel(g, r == 1); }
      steps.push_back(when + ".");
      if (r == 0) { return 0; }
      if (r < 0) { steps.push_back("I could not show that " + SayAt(g, v, Poly::Num(c)) + "."); return -1; }
    }
    std::string m = Fresh();  //below: m, then m plus the stride
    low.erase(v);
    low[m] = a;
    std::vector<Poly> IL, IR;
    std::vector<std::string> said;
    std::string sup;
    for (long long i = 0; i < s; i++) {
      Poly at = Poly::Letter(m) + Poly::Num(i);
      IL.push_back(Unfold(g.expr.Subst(v, at), fs));
      IR.push_back(g.rel ? Unfold(g.rhs.Subst(v, at), fs) : Poly{});
      said.push_back(Lower(SayAt(g, v, at)));
      sup += (i ? " and " : "") + said.back();
    }
    //sup = "Suppose " + sup + ", for some number " + m + (a ? " that is at least " + Expr(Num(a)) : "");
    if (Notated()) { sup = "Suppose " + sup + ", for some number " + (a ? AtLeast(Lt(m), Expr(Num(a))) : Lt(m)); }
    else { sup = "Suppose " + sup + ", for some number " + m + (a ? " that is at least " + Expr(Num(a)) : ""); }
    Poly at = Poly::Letter(m) + Poly::Num(s);
    std::set<std::string> by;
    Poly L = Unfold(g.expr.Subst(v, at), fs, &by), R = g.rel ? Unfold(g.rhs.Subst(v, at), fs, &by) : Poly{};
    std::string defs;
    //for (const std::string& f : by) { defs += (defs.empty() ? ", by the definition of " : " and of ") + f; }
    for (const std::string& f : by) { defs += (defs.empty() ? ", by the definition of " : " and of ") + (sumDefs.contains(f) ? std::string("the sum") : Lt(f)); }
    std::string when = "When " + Eq(Lt(v), SayP(at)) + ", ";
    std::string fail = "I could not show that " + SayAt(g, v, at) + ".";
    auto counter = [&]() {  //the step not shown: a number past the starts where it fails, if there's no other letter
      std::set<std::string> ls2 = g.expr.Letters();
      for (const std::string& l : g.rhs.Letters()) { ls2.insert(l); }
      if (ls2.size() != 1) { return false; }
      for (long long c = a + s; c < a + s + 12; c++) {
        Poly L = Unfold(g.expr.Subst(v, Poly::Num(c)), fs), R = g.rel ? Unfold(g.rhs.Subst(v, Poly::Num(c)), fs) : Poly{};
        if (holds(L, R) != 0) { continue; }
        steps.push_back(fail.substr(0, fail.size() - 1) + ", so I tried the next numbers.");
        std::string say = "When " + Eq(Lt(v), Expr(Num(c))) + ", " + Eq(ls, SayP(L));
        if (g.rel) { say += ", but " + Eq(rs, SayP(R)) + ", and " + SayP(L) + Rel(g, false) + SayP(R); }
        else { say += ", which" + Rel(g, false); }
        steps.push_back(say + ".");
        return true;
      }
      return false;
    };
    if (g.rel == '=') {
      Poly L2 = L, R2 = R;
      std::string because;
      for (long long i = 0; i < s; i++) {  //a value supposed, put for what it is
        std::string atom;
        Poly put;
        if (IL[i].IsAtom(atom)) { put = IR[i]; }
        else if (IR[i].IsAtom(atom)) { put = IL[i]; }
        else { continue; }
        if (!L2.Apps().contains(atom) && !R2.Apps().contains(atom)) { continue; }
        L2 = L2.SubstApp(atom, put);
        R2 = R2.SubstApp(atom, put);
        because += (because.empty() ? "" : " and ") + said[i];
      }
      steps.push_back(sup + ".");
      steps.push_back(when + Eq(ls, SayP(L)) + defs + ".");
      if (L2 == R2) {
        if (!because.empty()) { steps.push_back("That is " + SayP(L2) + ", because " + because + "."); }
        steps.push_back("And " + Eq(rs, SayP(R2)) + " too.");
        return 1;
      }
      for (long long i = 0; i < s; i++) {  //both grow alike
        if (!((L - R) - (IL[i] - IR[i])).c.empty()) { continue; }
        Poly from = Poly::Letter(m) + Poly::Num(i);
        steps.push_back("So from " + SayP(from) + " to " + SayP(at) + ", " + ls + " and " + rs + " both grow by " + SayP(L - IL[i]) + ", and stay the same.");
        return 1;
      }
      if (counter()) { return 0; }
      steps.push_back(fail);
      return -1;
    }
    if (!g.rel) {  //even: what's supposed has a number
      for (long long i = 0; i < s; i++) {
        std::string atom;
        Poly W = Poly::Letter("#w") * gd->k + Poly::Num(gd->d), e2, grew = L - IL[i], q;
        bool alone = IL[i].IsAtom(atom) && L.Apps().contains(atom);
        e2 = alone ? L.SubstApp(atom, W) : W + grew;
        if (!(e2 - Poly::Num(gd->d)).Divides(gd->k, q)) { continue; }
        std::string j = Fresh();
        W = W.Subst("#w", Poly::Letter(j));
        e2 = e2.Subst("#w", Poly::Letter(j));
        q = q.Subst("#w", Poly::Letter(j));
        Poly below = Poly::Letter(m) + Poly::Num(i);
        steps.push_back(sup + ": then " + Eq(Lower(Left(g, v, &below)), SayP(W)) + " for some number " + Lt(j) + ".");
        bool pos = true;
        for (auto& [mo, k] : grew.c) { pos &= k > 0; }
        if (alone || !pos) { steps.push_back(when + Eq(ls, SayP(L)) + defs + "."); }
        else if (Notated()) { steps.push_back(when + Eq(ls, Formula(Ex::Op("+", {FromPoly(IL[i]), FromPoly(grew)}))) + defs + "."); }
        else { steps.push_back(when + ls + " is " + Expr(MkApp(World::Word("plus", "operator"), {ToTerm(IL[i]), ToTerm(grew)})) + defs + "."); }
        std::string fstr = FactorStr(gd->k, q, gd->d), qs = QStr(q);
        steps.push_back("That is " + SayP(e2) + ", because " + Eq(Lower(Left(g, v, &below)), SayP(W)) + ".");
        if (fstr == SayP(e2)) { steps.push_back(Capital(qs) + " is a number, so " + ls + " is " + Adj(g.adj) + "."); }
        else { steps.push_back("That is " + fstr + ", and " + qs + " is a number, so " + ls + " is " + Adj(g.adj) + "."); }
        return 1;
      }
      steps.push_back(sup + ".");
      if (counter()) { return 0; }
      steps.push_back(fail);
      return -1;
    }
    for (long long i = 0; i < s; i++) {  //greater, at least: grows by at least what it's compared with grows by
      Poly dL = L - IL[i], dR = R - IR[i], G = dL - dR;
      std::set<std::string> why;
      std::string bound;
      bool ok = NonNeg(G, low, false, &why);
      for (long long j = 0; !ok && j < s; j++) {  //a value supposed greater than something is at least it
        std::string atom;
        Q k;
        if (!IL[j].IsAtom(atom) || !G.Linear(atom, k) || k <= 0) { continue; }
        Poly G2 = G.SubstApp(atom, IR[j] + Poly::Num(g.rel == '>' ? 1 : 0));
        why.clear();
        if (NonNeg(G2, low, false, &why)) { ok = true; bound = said[j]; }
      }
      if (!ok) { continue; }
      Poly from = Poly::Letter(m) + Poly::Num(i);
      steps.push_back(sup + ".");
      steps.push_back(when + Eq(ls, SayP(L)) + " and " + Eq(rs, SayP(R)) + defs + ".");
      steps.push_back("So from " + SayP(from) + " to " + SayP(at) + ", " + ls + " grows by " + SayP(dL) + " and " + rs + (dR.c.empty() ? " does not grow." : " by " + SayP(dR) + "."));
      std::string because = bound;
      for (const std::string& l : why) { because += (because.empty() ? "" : " and ") + AtLeast(Lt(l), Expr(Num(low[l]))); }
      steps.push_back(AtLeast(Capital(SayP(dL)), SayP(dR)) + (because.empty() ? "" : ", because " + because) + ".");
      steps.push_back("So " + ls + " stays " + (g.rel == '>' ? "greater than " : "at least ") + rs + ".");
      return 1;
    }
    steps.push_back(sup + ".");
    if (counter()) { return 0; }
    steps.push_back(fail);
    return -1;
  }
  */
  /* An equation or comparison with no function to step on: equal normal forms; or the difference at least zero,
     each letter put as its least plus a number (n: three plus n) */
  int Direct(const Goal& g) {
    std::string ls = Left(g), rs = Right(g);
    std::vector<std::string> sides = g.whyL, diffWhy;  //the rules reading the sides took; and their difference
    for (const std::string& c : g.whyR) { if (std::ranges::find(sides, c) == sides.end()) { sides.push_back(c); } }
    Ex d;
    { Citing c; d = Minus(g.expr, g.rhs); diffWhy = sides; Cited(c.got); for (const std::string& x : c.got) { if (std::ranges::find(diffWhy, x) == diffWhy.end()) { diffWhy.push_back(x); } } }
    std::string by = ByRules(sides), dby = ByRules(diffWhy);
    if (g.rel == '=') {
      if (IsZero(d) && Notated()) { steps.push_back(Eq(ls, SayP(g.expr)) + " and " + Eq(rs, SayP(g.rhs)) + (by.empty() ? "" : ", " + by) + "."); return 1; }
      if (IsZero(d)) { steps.push_back(Capital(ls) + " is " + SayP(g.expr) + ", and so is " + rs + (by.empty() ? "" : ", " + by) + "."); return 1; }
      steps.push_back(Eq(Capital(ls), SayP(g.expr)) + ", but " + Eq(rs, SayP(g.rhs)) + ".");
      if (IsConst(d)) { return 0; }
      steps.push_back("I could not show that " + Eq(ls, rs) + ".");
      return -1;
    }
    std::set<std::string> why;
    if (!NonNeg(d, g.low, g.rel == '>', &why)) {
      if (IsConst(d)) { steps.push_back(Capital(ls) + Rel(g, false) + rs + "."); return 0; }
      steps.push_back("I could not show that " + ls + Rel(g) + rs + ".");
      return -1;
    }
    //ls minus rs: written as one expression (n² − 2n, x − (y + 1))
    std::string diff = ls + " minus " + rs;
    if (Ex a, b; Notated() && ExOf(g.said ? g.said : NumberTerm(g.expr), a) && ExOf(g.rsaid ? g.rsaid : NumberTerm(g.rhs), b)) { diff = Formula(Ex::Op("−", {a, b})); }
    bool shown = SayP(d) != diff;
    if (shown) { steps.push_back(Eq(Capital(diff), SayP(d)) + (dby.empty() ? "" : ", " + dby) + "."); }
    if (!why.empty()) {
      Ex q = d;
      std::string put;
      for (const std::string& l : why) {
        std::string j = Fresh();
        q = Put(q, l, Plus(j, g.low.at(l)));
        put += std::string(put.empty() ? "" : " and ") + Eq(Lt(l), SayP(Plus(j, g.low.at(l)))) + " for some number " + Lt(j);
      }
      steps.push_back(Capital(put) + ", so " + Eq(diff, SayP(q)) + ".");
      shown = true;
    }
    std::string pows;  //why a power counts as at least one: 3ⁿ ≥ 1
    for (const Ex& a : ValuesIn(d)) {
      if (!IsPower(a)) { continue; }
      //std::string w = AtLeast(Formula(AppEx(a)), Expr(Num(1)));
      Ex pw = ValueEx(a), zero = Ex::Op("^", {pw.a[0], Ex::Num(0)});  //3ⁿ ≥ 3⁰ = 1: a base at least one, an exponent at least zero
      std::string w = Notated() ? Formula(Ex::Op("≥", {pw, zero})) + " and " + Formula(Ex::Op("=", {zero, Ex::Num(1)})) : AtLeast(Formula(pw), Expr(Num(1)));
      if (pows.find(w) == std::string::npos) { pows += (pows.empty() ? "" : " and ") + w; }
    }
    std::string that = shown ? std::string("That") : Capital(diff);
    steps.push_back(that + " is " + (g.rel == '>' ? "more than " : "at least ") + Expr(Num(0)) + (pows.empty() ? "" : ", because " + pows) + ", so " + ls + Rel(g) + rs + ".");
    return 1;
  }
  /*(before 2026-12-15: on Poly)
  int Direct(const Goal& g) {
    std::string ls = Left(g), rs = Right(g);
    Poly d = g.expr - g.rhs;
    if (g.rel == '=') {
      if (d.c.empty() && Notated()) { steps.push_back(Eq(ls, SayP(g.expr)) + " and " + Eq(rs, SayP(g.rhs)) + "."); return 1; }
      if (d.c.empty()) { steps.push_back(Capital(ls) + " is " + SayP(g.expr) + ", and so is " + rs + "."); return 1; }
      steps.push_back(Eq(Capital(ls), SayP(g.expr)) + ", but " + Eq(rs, SayP(g.rhs)) + ".");
      if (d.Const()) { return 0; }
      steps.push_back("I could not show that " + Eq(ls, rs) + ".");
      return -1;
    }
    std::set<std::string> why;
    if (!NonNeg(d, g.low, g.rel == '>', &why)) {
      if (d.Const()) { steps.push_back(Capital(ls) + Rel(g, false) + rs + "."); return 0; }
      steps.push_back("I could not show that " + ls + Rel(g) + rs + ".");
      return -1;
    }
    //ls minus rs: written as one expression (n² − 2n, x − (y + 1))
    std::string diff = ls + " minus " + rs;
    if (Ex a, b; Notated() && ExOf(g.said ? g.said : ToTerm(g.expr), a) && ExOf(g.rsaid ? g.rsaid : ToTerm(g.rhs), b)) { diff = Formula(Ex::Op("−", {a, b})); }
    bool shown = SayP(d) != diff;
    if (shown) { steps.push_back(Eq(Capital(diff), SayP(d)) + "."); }
    if (!why.empty()) {
      Poly q = d;
      std::string put;
      for (const std::string& l : why) {
        std::string j = Fresh();
        q = q.Subst(l, Poly::Letter(j) + Poly::Num(g.low.at(l)));
        put += std::string(put.empty() ? "" : " and ") + Eq(Lt(l), SayP(Poly::Letter(j) + Poly::Num(g.low.at(l)))) + " for some number " + Lt(j);
      }
      steps.push_back(Capital(put) + ", so " + Eq(diff, SayP(q)) + ".");
      shown = true;
    }
    std::string pows;  //why a power counts as at least one: 3ⁿ ≥ 1
    for (const std::string& a : d.Apps()) {
      if (!Poly::IsPow(a)) { continue; }
      //std::string w = AtLeast(Formula(AppEx(a)), Expr(Num(1)));
      Ex pw = AppEx(a), zero = Ex::Op("^", {pw.a[0], Ex::Num(0)});  //3ⁿ ≥ 3⁰ = 1: a base at least one, an exponent at least zero
      std::string w = Notated() ? Formula(Ex::Op("≥", {pw, zero})) + " and " + Formula(Ex::Op("=", {zero, Ex::Num(1)})) : AtLeast(Formula(pw), Expr(Num(1)));
      if (pows.find(w) == std::string::npos) { pows += (pows.empty() ? "" : " and ") + w; }
    }
    std::string that = shown ? std::string("That") : Capital(diff);
    steps.push_back(that + " is " + (g.rel == '>' ? "more than " : "at least ") + Expr(Num(0)) + (pows.empty() ? "" : ", because " + pows) + ", so " + ls + Rel(g) + rs + ".");
    return 1;
  }
  */

  /******************** STATEMENTS ***********************/
  //Let m and n be any numbers.
  static std::string AnyNumbers(const std::set<std::string>& ls) {
    std::string s;
    int i = 0;
    for (const std::string& l : ls) { s += (i ? i + 1 == ls.size() ? " and " : ", " : "") + Lt(l); i++; }
    return "Let " + s + (ls.size() > 1 ? " be any numbers." : " be any number.");
  }
  /* Comparing numbers (Parser.h ADJECTIVE SENSES): COMPARATIVE(great@magnitude) is greater, of numbers; a magnitude
     adjective high on its scale is >, low <. 1, -1, or 0 if c isn't one (greater* as guessed is read below) */
  static int Magnitude(uint32_t c) {
    if (World::T(c).k != TK::App || World::Arity(c) != 1 || World::Name(World::Head(c)) != "COMPARATIVE") { return 0; }
    uint32_t n = World::NodeOf(World::Arg(c, 1)), m = World::Concept("magnitude");
    if (!n || !m || !tree.IsAnc(n, m)) { return 0; }
    return tree.Flag(n, "high") ? 1 : tree.Flag(n, "low") ? -1 : 0;
  }
  //greater (more: true) or less, said of numbers: COMPARATIVE(great@magnitude), less* while less has no magnitude sense
  static uint32_t Comparing(bool more) {
    uint32_t n = more ? World::Concept("great@magnitude") : 0;
    if (!n) { return MkSym(syms.Get(more ? "greater*" : "less*")); }
    uint32_t c = tree.nodes[n].name;
    return MkApp(MkSym(syms.Get("COMPARATIVE")), {MkWord(tree.senses[c].sym, c)});
  }
  /* A comparison said as what something is: than(greater, F) (greater, more, bigger: '>'; less, smaller: '<'), or
     an amount word's range (at least three: 3..4.5..9 'g'; more than three: 3..4.8..9 '>', its typical a little
     higher; at most three: 0..2.4..3 'l'; less than, under three: 0..2.1..3 '<'). r: what it's compared with.
     PROBLEM: a range has no open end, so more than and at least differ only by their typical value (dict.bin) */
  bool Compare(uint32_t x, char& rel, uint32_t& r) const {
    auto plain = [](std::string n) { while (n.ends_with("*")) { n.pop_back(); } return n; };
    if (World::T(x).k == TK::App && World::Arity(x) == 2 && World::Name(World::Head(x)) == "than") {
      if (int m = Magnitude(World::Arg(x, 1))) { rel = m > 0 ? '>' : '<'; r = World::Arg(x, 2); return true; }  //greater: great@magnitude
      std::string c = plain(World::Name(World::Arg(x, 1)));
      if (c == "greater" || c == "more" || c == "bigger" || c == "larger") { rel = '>'; }
      else if (c == "less" || c == "smaller" || c == "fewer") { rel = '<'; }
      else { return false; }
      r = World::Arg(x, 2);
      return true;
    }
    if (World::T(x).k == TK::App && World::Arity(x) == 2 && World::Name(World::Head(x)) == "at") {  //written: n ≥ m, at(least*, m)
      std::string c = plain(World::Name(World::Arg(x, 1)));
      if (c != "least" && c != "most") { return false; }
      rel = c == "least" ? 'g' : 'l';
      r = World::Arg(x, 2);
      return true;
    }
    if (World::T(x).k != TK::Sym) { return false; }
    std::string n = World::Name(x);
    std::vector<double> v;
    for (size_t p = 0; p <= n.size();) {
      size_t q = n.find("..", p);
      std::string part = n.substr(p, q == std::string::npos ? std::string::npos : q - p);
      char* end = nullptr;
      double d = std::strtod(part.c_str(), &end);
      if (part.empty() || *end) { return false; }
      v.push_back(d);
      if (q == std::string::npos) { break; }
      p = q + 2;
    }
    if (v.size() != 3) { return false; }
    double lo = v[0], typ = v[1], hi = v[2];
    auto heard = [&](const char* wd) {  //more, more than (one token)
      for (const std::string& h : w.heard) { if (h == wd || h.starts_with(std::string(wd) + " ")) { return true; } }
      return false;
    };
    //if (lo > 0 && std::abs(typ - 1.5 * lo) < 1e-6 && std::abs(hi - 3 * lo) < 1e-6 && lo == (long long)lo) { rel = heard("more") ? '>' : 'g'; r = Num((long long)lo); return true; }
    //if (lo == 0 && std::abs(typ - 0.7 * hi) < 1e-6 && hi == (long long)hi) { rel = heard("less") || heard("fewer") ? '<' : 'l'; r = Num((long long)hi); return true; }
    (void)heard;
    if (lo > 0 && std::abs(hi - 3 * lo) < 1e-6 && lo == (long long)lo && (std::abs(typ - 1.5 * lo) < 1e-6 || std::abs(typ - 1.6 * lo) < 1e-6)) {
      rel = std::abs(typ - 1.6 * lo) < 1e-6 ? '>' : 'g';
      r = Num((long long)lo);
      return true;
    }
    if (lo == 0 && hi == (long long)hi && hi > 0 && (std::abs(typ - 0.7 * hi) < 1e-6 || std::abs(typ - 0.8 * hi) < 1e-6)) {
      rel = std::abs(typ - 0.8 * hi) < 1e-6 ? 'l' : '<';
      r = Num((long long)hi);
      return true;
    }
    return false;
  }
  /* What's to be proved, from its meaning:
       E is ADJ / E is not ADJ                  x plus y is even (letters: any numbers)
       if P1 and P2, E is ADJ                   if x is even and y is even, x plus y is even
       the sum of two ADJ numbers is ADJ        of(the(sum), two(even(PLURAL(number))))
       the product of an ADJ number and a number
     false if t isn't one */
  bool Statement(uint32_t t, Goal& g) {
    std::vector<uint32_t> premises;
    if (World::IsRule(t)) {
      premises = World::Conjuncts(World::Arg(t, 2));
      t = World::Unthen(World::Arg(t, 1));
    }
    bool neg = false;
    uint32_t c = World::Untensed(t, neg);
    if (World::T(c).k != TK::App || World::Arity(c) != 2 || tree.Name(World::NodeOf(World::Head(c))) != "being") { return false; }
    uint32_t e = World::Arg(c, 1), adj = World::Arg(c, 2);
    if (World::T(adj).k == TK::App && World::Arity(adj) == 1 && World::Name(World::Head(adj)) == "not") { neg = !neg; adj = World::Arg(adj, 1); }
    //if (World::BranchOf(adj) != "adjective") { return false; }
    g = {};
    char rel = 0;
    uint32_t other = 0;
    Ex op;
    if (World::BranchOf(adj) == "adjective") { g.adj = adj; }
    else if (Compare(adj, rel, other)) {}
    else if (ToNum(adj, op)) { rel = '='; other = adj; }
    else { return false; }
    //g.adj = adj;
    g.neg = neg;
    std::vector<uint32_t> bounds;  //n is at least three
    for (uint32_t p : premises) {  //x is even
      bool n2 = false;
      uint32_t pc = World::Untensed(p, n2);
      std::string l;
      //if (n2 || World::T(pc).k != TK::App || World::Arity(pc) != 2 || !IsLetter(World::Arg(pc, 1), l) || World::BranchOf(World::Arg(pc, 2)) != "adjective") { return false; }
      if (n2 || World::T(pc).k != TK::App || World::Arity(pc) != 2 || !IsLetter(World::Arg(pc, 1), l)) { return false; }
      char pr = 0;
      uint32_t at = 0;
      Ex ap;
      if (World::BranchOf(World::Arg(pc, 2)) == "adjective") { g.hyps.push_back({l, World::Arg(pc, 2)}); continue; }
      if (!Compare(World::Arg(pc, 2), pr, at) || (pr != '>' && pr != 'g') || !ToNum(at, ap) || !IsConst(ap)) { return false; }
      g.low[l] = std::max(g.low[l], WholeOf(ap) + (pr == '>' ? 1 : 0));
      bounds.push_back(p);
    }
    if (rel) {  //f of n is n times n, n times n is greater than two times n
      if (neg) { return false; }
      if (rel == '<' || rel == 'l') { std::swap(e, other); rel = rel == '<' ? '>' : 'g'; }
      { Citing c; if (!ToNum(e, g.expr)) { return false; } g.whyL = c.got; }
      { Citing c; if (!ToNum(other, g.rhs)) { return false; } g.whyR = c.got; }
      bool fns = !ValuesIn(g.expr).empty() || !ValuesIn(g.rhs).empty() || HasWritten(e) || HasWritten(other);  //1 + 2 + … + 10 = 55, 2³ = 8: worked out here (Proof)
      if ((FreeLetters(g.expr).empty() && FreeLetters(g.rhs).empty() && !fns) || FreeLetters(g.expr).contains("#") || FreeLetters(g.rhs).contains("#")) { return false; }  //six is two times three: worked out (World.h)
      g.rel = rel;
      g.said = e;
      g.rsaid = other;
      std::set<std::string> free = FreeLetters(g.expr);
      for (const std::string& l : FreeLetters(g.rhs)) { free.insert(l); }
      for (const std::string& l : free) { used.insert(l); }
      for (auto& [l, a] : g.hyps) { free.erase(l); }
      for (auto& [l, v] : g.low) { free.erase(l); }
      if (!free.empty()) { g.intro.push_back(AnyNumbers(free)); }
      std::string sup;
      for (int i = 0; i < g.hyps.size(); i++) { sup += (sup.empty() ? "" : " and ") + IsAdj(g.hyps[i].first, g.hyps[i].second); }
      for (uint32_t b : bounds) { sup += (sup.empty() ? "" : " and ") + (Notated() || HasWritten(b) ? StatementStr(b) : Bare(Lower(Say(b)))); }
      if (!sup.empty()) { g.intro.push_back("Suppose " + sup + "."); }
      return true;
    }
    std::vector<uint32_t> parts;
    if (std::string op = OfPhrase(e, parts); !op.empty()) {  //the sum of two even numbers
      std::vector<std::pair<uint32_t, int>> kinds;  //adjective (0: any number), how many
      for (uint32_t p : parts) {
        if (World::T(p).k != TK::App || World::Arity(p) != 1) { return false; }
        std::string d = World::Name(World::Head(p));
        double cnt = 1;
        if (!(d == "a" || d == "an" || d == "any" || (World::IsNumeral(World::Head(p)) && NumberToken(d, cnt)))) { return false; }
        uint32_t n = World::Arg(p, 1), a = 0;
        if (World::T(n).k == TK::App && World::Arity(n) == 1 && World::BranchOf(World::Head(n)) == "adjective") { a = World::Head(n); n = World::Arg(n, 1); }
        if (World::T(n).k == TK::App && World::Arity(n) == 1 && World::Name(World::Head(n)) == "PLURAL") { n = World::Arg(n, 1); }
        if (tree.Name(World::NodeOf(n)) != "number") { return false; }
        kinds.push_back({a, (int)cnt});
      }
      std::vector<std::string> ls;
      Ex p = Ex::Num(0);
      std::string intro;
      for (auto& [a, n] : kinds) {
        std::string these;
        for (int i = 0; i < n; i++) {
          std::string l;  //a letter nothing's told of (not x if x is a vector here)
          for (const char* c : {"x", "y", "z"}) { if (l.empty() && KindLetter(c).empty() && used.insert(c).second) { l = c; } }
          if (l.empty()) { l = Fresh(); }
          Ex lp = Ex::Var(l);
          p = ls.empty() ? lp : Apply(op, p, lp);
          ls.push_back(l);
          if (a) { g.hyps.push_back({l, a}); }
          these += (i ? i + 1 == n ? " and " : ", " : "") + Lt(l);
        }
        std::string kind = (a ? Adj(a) + " " : "") + (n > 1 ? "numbers" : "number");
        intro += std::string(intro.empty() ? "Let " : " and let ") + these + (n > 1 ? " be " : " be " + std::string(a && std::string("aeiou").find(Adj(a)[0]) != std::string::npos ? "an " : "a ")) + kind;
      }
      g.expr = p;
      g.intro.push_back(intro + ".");
      std::vector<uint32_t> lt;
      for (const std::string& l : ls) { lt.push_back(LetterTerm(l)); }
      std::string noun = op == "plus" ? "sum" : op == "times" ? "product" : "difference";
      g.said = MkApp(World::Word("of", "preposition"), {MkApp(World::Word("the", "determiner"), {World::Word(noun, "noun")}), MkApp(World::Word("and", "conjunction"), lt)});
      return true;
    }
    if (!ToNum(e, g.expr) || FreeLetters(g.expr).contains("#") || FreeLetters(g.expr).empty()) { return false; }  //six is even: worked out (World.h)
    for (const std::string& l : FreeLetters(g.expr)) { used.insert(l); }
    g.said = e;
    std::set<std::string> free = FreeLetters(g.expr);
    for (auto& [l, a] : g.hyps) { free.erase(l); }
    if (!free.empty() && g.hyps.empty()) { g.intro.push_back(AnyNumbers(free)); }  //x times x plus x is even: for any number x
    if (!g.hyps.empty()) {
      std::string s;
      for (int i = 0; i < g.hyps.size(); i++) { s += (i ? i + 1 == g.hyps.size() ? " and " : ", " : "") + IsAdj(g.hyps[i].first, g.hyps[i].second); }
      g.intro.push_back("Suppose " + s + ".");
    }
    return true;
  }
  /*(before 2026-12-15: on Poly)
  bool Statement(uint32_t t, Goal& g) {
    std::vector<uint32_t> premises;
    if (World::IsRule(t)) {
      premises = World::Conjuncts(World::Arg(t, 2));
      t = World::Unthen(World::Arg(t, 1));
    }
    bool neg = false;
    uint32_t c = World::Untensed(t, neg);
    if (World::T(c).k != TK::App || World::Arity(c) != 2 || tree.Name(World::NodeOf(World::Head(c))) != "being") { return false; }
    uint32_t e = World::Arg(c, 1), adj = World::Arg(c, 2);
    if (World::T(adj).k == TK::App && World::Arity(adj) == 1 && World::Name(World::Head(adj)) == "not") { neg = !neg; adj = World::Arg(adj, 1); }
    //if (World::BranchOf(adj) != "adjective") { return false; }
    g = {};
    char rel = 0;
    uint32_t other = 0;
    Poly op;
    if (World::BranchOf(adj) == "adjective") { g.adj = adj; }
    else if (Compare(adj, rel, other)) {}
    else if (ToPoly(adj, op)) { rel = '='; other = adj; }
    else { return false; }
    //g.adj = adj;
    g.neg = neg;
    std::vector<uint32_t> bounds;  //n is at least three
    for (uint32_t p : premises) {  //x is even
      bool n2 = false;
      uint32_t pc = World::Untensed(p, n2);
      std::string l;
      //if (n2 || World::T(pc).k != TK::App || World::Arity(pc) != 2 || !IsLetter(World::Arg(pc, 1), l) || World::BranchOf(World::Arg(pc, 2)) != "adjective") { return false; }
      if (n2 || World::T(pc).k != TK::App || World::Arity(pc) != 2 || !IsLetter(World::Arg(pc, 1), l)) { return false; }
      char pr = 0;
      uint32_t at = 0;
      Poly ap;
      if (World::BranchOf(World::Arg(pc, 2)) == "adjective") { g.hyps.push_back({l, World::Arg(pc, 2)}); continue; }
      if (!Compare(World::Arg(pc, 2), pr, at) || (pr != '>' && pr != 'g') || !ToPoly(at, ap) || !ap.Const()) { return false; }
      g.low[l] = std::max(g.low[l], ap.Value() + (pr == '>' ? 1 : 0));
      bounds.push_back(p);
    }
    if (rel) {  //f of n is n times n, n times n is greater than two times n
      if (neg) { return false; }
      if (rel == '<' || rel == 'l') { std::swap(e, other); rel = rel == '<' ? '>' : 'g'; }
      if (!ToPoly(e, g.expr) || !ToPoly(other, g.rhs)) { return false; }
      bool fns = !g.expr.Apps().empty() || !g.rhs.Apps().empty() || HasWritten(e) || HasWritten(other);  //1 + 2 + … + 10 = 55, 2³ = 8: worked out here (Proof)
      if ((g.expr.Letters().empty() && g.rhs.Letters().empty() && !fns) || g.expr.Letters().contains("#") || g.rhs.Letters().contains("#")) { return false; }  //six is two times three: worked out (World.h)
      g.rel = rel;
      g.said = e;
      g.rsaid = other;
      std::set<std::string> free = g.expr.Letters();
      for (const std::string& l : g.rhs.Letters()) { free.insert(l); }
      for (const std::string& l : free) { used.insert(l); }
      for (auto& [l, a] : g.hyps) { free.erase(l); }
      for (auto& [l, v] : g.low) { free.erase(l); }
      if (!free.empty()) { g.intro.push_back(AnyNumbers(free)); }
      std::string sup;
      for (int i = 0; i < g.hyps.size(); i++) { sup += (sup.empty() ? "" : " and ") + IsAdj(g.hyps[i].first, g.hyps[i].second); }
      for (uint32_t b : bounds) { sup += (sup.empty() ? "" : " and ") + (Notated() || HasWritten(b) ? StatementStr(b) : Bare(Lower(Say(b)))); }
      if (!sup.empty()) { g.intro.push_back("Suppose " + sup + "."); }
      return true;
    }
    std::vector<uint32_t> parts;
    if (std::string op = OfPhrase(e, parts); !op.empty()) {  //the sum of two even numbers
      std::vector<std::pair<uint32_t, int>> kinds;  //adjective (0: any number), how many
      for (uint32_t p : parts) {
        if (World::T(p).k != TK::App || World::Arity(p) != 1) { return false; }
        std::string d = World::Name(World::Head(p));
        double cnt = 1;
        if (!(d == "a" || d == "an" || d == "any" || (World::IsNumeral(World::Head(p)) && NumberToken(d, cnt)))) { return false; }
        uint32_t n = World::Arg(p, 1), a = 0;
        if (World::T(n).k == TK::App && World::Arity(n) == 1 && World::BranchOf(World::Head(n)) == "adjective") { a = World::Head(n); n = World::Arg(n, 1); }
        if (World::T(n).k == TK::App && World::Arity(n) == 1 && World::Name(World::Head(n)) == "PLURAL") { n = World::Arg(n, 1); }
        if (tree.Name(World::NodeOf(n)) != "number") { return false; }
        kinds.push_back({a, (int)cnt});
      }
      std::vector<std::string> ls;
      Poly p;
      std::string intro;
      for (auto& [a, n] : kinds) {
        std::string these;
        for (int i = 0; i < n; i++) {
          std::string l = used.insert("x").second ? "x" : used.insert("y").second ? "y" : used.insert("z").second ? "z" : Fresh();
          Poly lp = Poly::Letter(l);
          p = ls.empty() ? lp : Apply(op, p, lp);
          ls.push_back(l);
          if (a) { g.hyps.push_back({l, a}); }
          these += (i ? i + 1 == n ? " and " : ", " : "") + Lt(l);
        }
        std::string kind = (a ? Adj(a) + " " : "") + (n > 1 ? "numbers" : "number");
        intro += std::string(intro.empty() ? "Let " : " and let ") + these + (n > 1 ? " be " : " be " + std::string(a && std::string("aeiou").find(Adj(a)[0]) != std::string::npos ? "an " : "a ")) + kind;
      }
      g.expr = p;
      g.intro.push_back(intro + ".");
      std::vector<uint32_t> lt;
      for (const std::string& l : ls) { lt.push_back(LetterTerm(l)); }
      std::string noun = op == "plus" ? "sum" : op == "times" ? "product" : "difference";
      g.said = MkApp(World::Word("of", "preposition"), {MkApp(World::Word("the", "determiner"), {World::Word(noun, "noun")}), MkApp(World::Word("and", "conjunction"), lt)});
      return true;
    }
    if (!ToPoly(e, g.expr) || g.expr.Letters().contains("#") || g.expr.Letters().empty()) { return false; }  //six is even: worked out (World.h)
    for (const std::string& l : g.expr.Letters()) { used.insert(l); }
    g.said = e;
    std::set<std::string> free = g.expr.Letters();
    for (auto& [l, a] : g.hyps) { free.erase(l); }
    if (!free.empty() && g.hyps.empty()) { g.intro.push_back(AnyNumbers(free)); }  //x times x plus x is even: for any number x
    if (!g.hyps.empty()) {
      std::string s;
      for (int i = 0; i < g.hyps.size(); i++) { s += (i ? i + 1 == g.hyps.size() ? " and " : ", " : "") + IsAdj(g.hyps[i].first, g.hyps[i].second); }
      g.intro.push_back("Suppose " + s + ".");
    }
    return true;
  }
  */

  /* A statement written: n² + n is even, f(n) = n², n² > 2n if n ≥ 3 (words where it isn't math) */
  std::string StatementStr(uint32_t t) const {
    if (World::IsRule(t)) {
      std::vector<std::string> ps;
      for (uint32_t p : World::Conjuncts(World::Arg(t, 2))) { ps.push_back(StatementStr(p)); }
      return StatementStr(World::Unthen(World::Arg(t, 1))) + " if " + Joined(ps);
    }
    bool neg = false;
    uint32_t c = World::Untensed(t, neg);
    if (World::T(c).k == TK::App && World::Arity(c) == 2 && tree.Name(World::NodeOf(World::Head(c))) == "being") {
      uint32_t l = World::Arg(c, 1), r = World::Arg(c, 2);
      Ex le;
      if (ExOf(l, le)) {
        std::string ls = Notated() ? Formula(le) : Expr(l);
        if (World::T(r).k == TK::App && World::Arity(r) == 1 && World::Name(World::Head(r)) == "not") { neg = !neg; r = World::Arg(r, 1); }
        if (World::BranchOf(r) == "adjective") { return ls + (neg ? " is not " : " is ") + Adj(r); }
        char rel;
        uint32_t o;
        static const std::map<char, std::string> said = {{'>', " is greater than "}, {'g', " is at least "}, {'<', " is less than "}, {'l', " is at most "}};
        if (Compare(r, rel, o) && !neg) {
          if (!Notated()) { return ls + said.at(rel) + Expr(o); }
          if (rel == '<' || rel == 'l') { return ls + RelSign(rel == '<' ? 'g' : '>', false) + Expr(o); }
          return ls + RelSign(rel) + Expr(o);
        }
        if (Ex re; ExOf(r, re)) { return ls + (Notated() ? RelSign('=', !neg) + Formula(re) : (neg ? " is not " : " is ") + Expr(r)); }
      }
    }
    return Bare(Say(t));
  }
  /* Notations told (Notation.h UserForm): a fact lhs = rhs, lhs a new symbol or command over letters (x ⊕ y,
     \dsum{x=a, N, f(x)}); a series on the right is a sum, its index the letter lhs binds (x) */
  /* What's been told about written operations: definitions (userForms: x ⊕ y = x + y + 1, a structure's operation
     by its parts, g(x, y) = x² + y) and laws (Algebra.h: x ⊕ y = y ⊕ x) */
  void Forms() const {
    userForms.clear();
    laws.clear();
    told.clear();
    for (const Fact& f : w.facts) {
      if (!f.sure.Believed()) { continue; }
      bool neg = false;
      uint32_t c = World::Untensed(f.term, neg);
      //if (neg || World::T(c).k != TK::App || World::Arity(c) != 2 || tree.Name(World::NodeOf(World::Head(c))) != "being" || !Written(World::Arg(c, 1))) { continue; }
      if (neg || World::T(c).k != TK::App || World::Arity(c) != 2 || tree.Name(World::NodeOf(World::Head(c))) != "being") { continue; }
      UserForm u;
      if (!ExOf(World::Arg(c, 1), u.lhs) || !ExOf(World::Arg(c, 2), u.rhs)) { continue; }
      bool plainFn = u.lhs.op == "of" && !u.lhs.a.empty();  //g(x, y) = x² + y: g by a formula (not by its values: FnDefs)
      std::set<std::string> args;
      for (const Ex& x : u.lhs.a) { plainFn &= x.IsVar() && !KindLetter(x.name).size() && args.insert(x.name).second; }
      std::function<bool(const Ex&)> uses = [&](const Ex& x) { if (x.op == "of" && x.name == u.lhs.name) { return true; } for (const Ex& y : x.a) { if (uses(y)) { return true; } } return false; };
      plainFn &= !uses(u.rhs);
      if (!Written(World::Arg(c, 1)) && !plainFn) { continue; }
      LettersOf(u.lhs, u.metas);
      if (plainFn) { u.metas.erase(u.lhs.name); }  //g(x, y): g is g, its arguments the pattern's
      Law law;
      auto tell = [&]() {  //a law for the engine (Rewrite.h): either way, cited by its property's name
        Rule r;
        r.lhs = u.lhs;
        r.rhs = u.rhs;
        r.metas = law.metas.empty() ? u.metas : law.metas;  //x ∘ e = x: e is an element, not a letter to match
        r.any = true;
        r.from = "told";
        r.name = NameOf(r, "");
        told.push_back(r);
      };
      if (Classify(u.lhs, u.rhs, u.metas, law)) { laws.push_back(law); tell(); continue; }  //x ⊕ y = y ⊕ x
      //if (notation.Head(u.lhs.op) && notation.Head(u.lhs.op)->kind != "infix") { continue; }  //+, ^: not told
      //if (u.lhs.op == "+" || u.lhs.op == "−" || u.lhs.op == "·" || u.lhs.op == "/" || u.lhs.op == "^") { continue; }
      bool standard = (notation.Head(u.lhs.op) && notation.Head(u.lhs.op)->kind != "infix") || u.lhs.op == "+" || u.lhs.op == "−" || u.lhs.op == "·" || u.lhs.op == "/" || u.lhs.op == "^";
      bool told = !standard && u.lhs.op != "of";
      bool structural = IsStructure(u.lhs);  //(a₁ … aₙ) + (b₁ … bₙ): + on vectors
      if (!told && !structural && !plainFn) {  //an identity of told things: a rule, big side to small
        std::function<bool(const Ex&)> algebraic = [&](const Ex& x) { if (!IsArith(x.op) && !x.IsNum() && !x.IsVar()) { return true; } for (const Ex& y : x.a) { if (algebraic(y)) { return true; } } return false; };
        if ((algebraic(u.lhs) || algebraic(u.rhs)) && Orient(u.lhs, u.rhs, u.metas, law)) { laws.push_back(law); tell(); }
        continue;
      }
      std::vector<Ex> ts;
      Terms(u.rhs, ts);
      Ex sum;
      if (ts.size() > 2 && Settle(ts, sum)) {  //f(a) + f(a+1) + ... + f(N): a sum, its index lhs's own letter
        std::set<std::string> free;
        VarsOf(u.rhs, free);
        for (const std::string& l : u.metas) {
          if (free.contains(l) || l == sum.name) { continue; }
          bool fn = false;
          std::function<void(const Ex&)> look = [&](const Ex& x) { if (x.op == "of" && x.name == l) { fn = true; } for (const Ex& y : x.a) { look(y); } };
          look(u.lhs);
          if (fn) { continue; }
          if (structural) { break; }  //a₁b₁ + … + aₙbₙ: its own index
          sum.a[2] = SubstVar(sum.a[2], sum.name, Ex::Var(l));
          sum.name = l;
          break;
        }
        u.rhs = sum;
        u.rhs.v = 0;
      }
      if (!u.fold) { u.rhs = Seriesed(u.rhs); }  //(a₁ + … + aₙ)/n: the series inside a sum too
      //u.fold = !(u.rhs.op == "+" || u.rhs.op == "−" || u.rhs.op == "·" || u.rhs.op == "/" || u.rhs.op == "^" || u.rhs.op == "neg" || u.rhs.IsNum() || u.rhs.IsVar());
      u.fold = told && !(u.rhs.op == "+" || u.rhs.op == "−" || u.rhs.op == "·" || u.rhs.op == "/" || u.rhs.op == "^" || u.rhs.op == "neg" || u.rhs.IsNum() || u.rhs.IsVar());
      {  //its own indices named apart: a letter of what it's used on isn't taken for one (k[B] in [a_{ij}]·[b_{jk}]: k isn't the column)
        std::set<std::string> binders;
        std::function<void(const Ex&)> look = [&](const Ex& x) { if ((x.op == "fam" || x.op == "Σ") && u.metas.contains(x.name)) { binders.insert(x.name); } for (const Ex& y : x.a) { look(y); } };
        look(u.lhs);
        look(u.rhs);
        for (const std::string& n : binders) {
          std::string to = "⟪" + n + "⟫";
          u.lhs = RenameAll(u.lhs, n, to);
          u.rhs = RenameAll(u.rhs, n, to);
          u.metas.erase(n);
          u.metas.insert(to);
        }
      }
      userForms.push_back(u);
    }
    {  //laws learned from other definitions (another context) no longer hold
      std::string key;
      for (const UserForm& u : userForms) { key += WriteEx(u.lhs, Style::Ascii) + "=" + WriteEx(u.rhs, Style::Ascii) + ";"; }
      if (key != learnedFor) { learned.clear(); learnedFor.clear(); }
    }
    Rank();  //the engine's order: told distributive laws rank their operations
  }

  /******************** ALGEBRA ***********************/
  /*(retired 2026-12-15 with Algebra.h NormOld: numbers are the engine's like everything else)
  (* A number's normal form for Algebra.h (numberForm): what Poly can't take apart (a ⊕ b told no definition, a
     product of vectors) is one atom; sums over the same range are one sum (MergeSums) *)
  static bool NumberForm(const Ex& e, Ex& out) {
    std::vector<std::pair<std::string, Ex>> atoms;
    std::function<Ex(const Ex&)> atomize = [&](const Ex& x) -> Ex {
      if (!IsArith(x.op) && !x.IsNum() && !x.IsVar() && x.op != "…") {
        for (auto& [n, a] : atoms) { if (a == x) { return Ex::Var(n); } }
        atoms.push_back({"⟦" + std::to_string(atoms.size()) + "⟧", x});
        return Ex::Var(atoms.back().first);
      }
      Ex y = x;
      for (Ex& z : y.a) { z = atomize(z); }
      return y;
    };
    Poly p;
    if (!Eval(atomize(e), p)) { return false; }
    out = FromPoly(MergeSums(p));
    for (auto& [n, x] : atoms) { out = SubstVar(out, n, x); }
    return true;
  }
  (* Sums over the same range as one, what multiplies each taken inside (k·Σ_j f + Σ_j g = Σ_j (kf + g)): so equal
     sums written apart are one form *)
  static Poly MergeSums(const Poly& p) {
    std::map<std::string, std::pair<Poly, std::string>> groups;  //from|end => body so far, an end's function value
    Poly rest;
    for (auto& [m, v] : p.c) {
      int at = -1, n = 0;
      for (int k = 0; k < m.size(); k++) { if (Poly::IsApp(m[k]) && sumDefs.contains(Poly::Fn(m[k]))) { at = k; n++; } }
      if (n != 1) { rest.c[m] = v; continue; }
      const SumDef& sd = sumDefs.at(Poly::Fn(m[at]));
      Poly factor = Poly::Num(v);
      for (int k = 0; k < m.size(); k++) { if (k != at) { factor = factor * Poly::Letter(m[k]); } }
      std::string key = std::to_string(sd.from) + "|" + Poly::Arg(m[at]).Key();
      auto& g = groups[key];
      g.first = g.first + factor * sd.body;
      g.second = m[at];
    }
    for (auto& [key, g] : groups) {
      if (g.first.c.empty()) { continue; }
      const SumDef& sd = sumDefs.at(Poly::Fn(g.second));
      std::string n = "Σ" + std::to_string(sd.from) + "[" + g.first.Key() + "]";
      if (!sumDefs.contains(n)) { sumDefs[n] = {sd.var, g.first, sd.from, false}; }
      rest = rest + Poly::App(n, Poly::Arg(g.second));
    }
    return rest;
  }
  */
  /* What is (1 2) + (3 4)? simplify ...: its normal form (Algebra.h Norm). An equation Poly can't take (structures,
     operations told by laws) proved by both sides' normal forms; letters of a kind as a general one (Generic).
     false: not for this (Poly's proofs go on) */
  bool Algebraic(uint32_t t, bool asked, std::vector<std::string>& out) {
    bool neg = false;
    uint32_t c = World::Untensed(t, neg);
    //numberForm = NumberForm;
    normWhy.clear();
    sizeEq.clear();
    auto reasons = [&]() {
      std::string s;
      for (size_t k = 0; k < normWhy.size(); k++) { s += (k ? (k + 1 == normWhy.size() ? " and " : ", ") : "") + normWhy[k]; }
      return s.empty() ? "" : ", by " + s;
    };
    uint32_t x = 0;
    if (asked && !neg && World::T(c).k == TK::App && World::Arity(c) == 2 && tree.Name(World::NodeOf(World::Head(c))) == "being" && World::Name(World::Arg(c, 2)) == "what") { x = World::Arg(c, 1); }
    if (!asked && World::T(t).k == TK::App && World::Arity(t) == 2 && World::Name(World::Head(t)).starts_with("simplify")) { x = World::Arg(t, 2); }  //simplify (x ⊕ 0) ⊕ y
    if (x) {
      Ex e;
      if (!HasWritten(x) || !ExOf(x, e)) { return false; }
      //Ex n = Sized(Normal(e));
      UseLearned(e);
      Ex n = Normal(e);
      //if (HasSum(n)) { normWhy.clear(); n = NormalOld(e); }  //sums over indices: the older normal form (Algebra.h NormOld)
      //else { n = Present(Simplest(n)); }
      n = HasSum(n) ? Present(n) : Present(Simplest(n));  //sums: by the engine's sum laws (Data/algebra.txt)
      if (Ex p; Eval(e, p) && !HasSum(e)) { n = NumberEx(p); }  //a number: the engine's form written as numbers are (10ᵏ, 2ⁿ⁺¹, 1/10ᵏ)
      n = Sized(n);
      out.push_back(Capital(Eq(Formula(e), Formula(n))) + reasons() + ".");
      return true;
    }
    if (neg || World::T(c).k != TK::App || World::Arity(c) != 2 || tree.Name(World::NodeOf(World::Head(c))) != "being") { return false; }
    Ex L, R;
    Ex pl, pr;
    if (!HasWritten(c) || !ExOf(World::Arg(c, 1), L) || !ExOf(World::Arg(c, 2), R)) { return false; }
    if (Eval(L, pl) && Eval(R, pr)) { return false; }  //numbers: Poly's proofs
    std::vector<std::pair<std::string, Ex>> said;
    Ex GL = Generic(L, &said), GR = Generic(R, &said);
    //Ex NL = Norm(GL), NR = Norm(GR);
    //Ex NL = Normal(GL), NR = Normal(GR);
    Ex NL = Normal(GL);
    std::string whyL = reasons();
    normWhy.clear();
    Ex NR = Normal(GR);
    std::string whyR = reasons();
    //if (false && !(NL == NR) && (HasSum(NL) || HasSum(NR))) {  //sums over indices: the older normal form (Algebra.h NormOld): no longer needed
    //  normWhy.clear();
    //  NL = NormalOld(GL);
    //  whyL = reasons();
    //  normWhy.clear();
    //  NR = NormalOld(GR);
    //  whyR = reasons();
    //}
    NL = Present(NL);
    NR = Present(NR);
    NL = Sized(NL);
    NR = Sized(NR);
    std::string lets;
    for (auto& [l, g] : said) { lets += (lets.empty() ? "" : " and ") + Eq(Formula(Ex::Var(l)), Formula(Sized(g))); }
    if (!lets.empty()) { out.push_back("Let " + lets + "."); }
    bool left = !(NL == GL && said.empty());
    if (left) { out.push_back(Capital(Eq(Formula(L), Formula(NL))) + whyL + "."); }
    if (!(NR == GR && said.empty())) { out.push_back(Capital(Eq(Formula(R), Formula(NR))) + whyR + (NL == NR && left && whyR.empty() ? " too" : "") + "."); }
    Ex st = Ex::Op("=", {L, R});
    if (NL == NR) { out.push_back("So " + Lower(Formula(st)) + "."); return true; }
    out.push_back("I could not show that " + Lower(Formula(st)) + ": " + Formula(NL) + (Notated() ? " ≠ " : " is not ") + Formula(NR) + " as far as I can rewrite them.");
    return true;
  }
  /*(before 2026-12-15: on Poly)
  bool Algebraic(uint32_t t, bool asked, std::vector<std::string>& out) {
    bool neg = false;
    uint32_t c = World::Untensed(t, neg);
    //numberForm = NumberForm;
    normWhy.clear();
    sizeEq.clear();
    auto reasons = [&]() {
      std::string s;
      for (size_t k = 0; k < normWhy.size(); k++) { s += (k ? (k + 1 == normWhy.size() ? " and " : ", ") : "") + normWhy[k]; }
      return s.empty() ? "" : ", by " + s;
    };
    uint32_t x = 0;
    if (asked && !neg && World::T(c).k == TK::App && World::Arity(c) == 2 && tree.Name(World::NodeOf(World::Head(c))) == "being" && World::Name(World::Arg(c, 2)) == "what") { x = World::Arg(c, 1); }
    if (!asked && World::T(t).k == TK::App && World::Arity(t) == 2 && World::Name(World::Head(t)).starts_with("simplify")) { x = World::Arg(t, 2); }  //simplify (x ⊕ 0) ⊕ y
    if (x) {
      Ex e;
      if (!HasWritten(x) || !ExOf(x, e)) { return false; }
      //Ex n = Sized(Normal(e));
      UseLearned(e);
      Ex n = Normal(e);
      //if (HasSum(n)) { normWhy.clear(); n = NormalOld(e); }  //sums over indices: the older normal form (Algebra.h NormOld)
      //else { n = Present(Simplest(n)); }
      n = HasSum(n) ? Present(n) : Present(Simplest(n));  //sums: by the engine's sum laws (Data/algebra.txt)
      if (Poly p; Eval(e, p) && !HasSum(e)) { n = FromPoly(p); }  //a number: the engine's form written as numbers are (10ᵏ, 2ⁿ⁺¹, 1/10ᵏ)
      n = Sized(n);
      out.push_back(Capital(Eq(Formula(e), Formula(n))) + reasons() + ".");
      return true;
    }
    if (neg || World::T(c).k != TK::App || World::Arity(c) != 2 || tree.Name(World::NodeOf(World::Head(c))) != "being") { return false; }
    Ex L, R;
    Poly pl, pr;
    if (!HasWritten(c) || !ExOf(World::Arg(c, 1), L) || !ExOf(World::Arg(c, 2), R)) { return false; }
    if (Eval(L, pl) && Eval(R, pr)) { return false; }  //numbers: Poly's proofs
    std::vector<std::pair<std::string, Ex>> said;
    Ex GL = Generic(L, &said), GR = Generic(R, &said);
    //Ex NL = Norm(GL), NR = Norm(GR);
    //Ex NL = Normal(GL), NR = Normal(GR);
    Ex NL = Normal(GL);
    std::string whyL = reasons();
    normWhy.clear();
    Ex NR = Normal(GR);
    std::string whyR = reasons();
    //if (false && !(NL == NR) && (HasSum(NL) || HasSum(NR))) {  //sums over indices: the older normal form (Algebra.h NormOld): no longer needed
    //  normWhy.clear();
    //  NL = NormalOld(GL);
    //  whyL = reasons();
    //  normWhy.clear();
    //  NR = NormalOld(GR);
    //  whyR = reasons();
    //}
    NL = Present(NL);
    NR = Present(NR);
    NL = Sized(NL);
    NR = Sized(NR);
    std::string lets;
    for (auto& [l, g] : said) { lets += (lets.empty() ? "" : " and ") + Eq(Formula(Ex::Var(l)), Formula(Sized(g))); }
    if (!lets.empty()) { out.push_back("Let " + lets + "."); }
    bool left = !(NL == GL && said.empty());
    if (left) { out.push_back(Capital(Eq(Formula(L), Formula(NL))) + whyL + "."); }
    if (!(NR == GR && said.empty())) { out.push_back(Capital(Eq(Formula(R), Formula(NR))) + whyR + (NL == NR && left && whyR.empty() ? " too" : "") + "."); }
    Ex st = Ex::Op("=", {L, R});
    if (NL == NR) { out.push_back("So " + Lower(Formula(st)) + "."); return true; }
    out.push_back("I could not show that " + Lower(Formula(st)) + ": " + Formula(NL) + (Notated() ? " ≠ " : " is not ") + Formula(NR) + " as far as I can rewrite them.");
    return true;
  }
  */

  /* LEARNING AN ALGEBRA (Rewrite.h Explore): for each kind with operations told by definitions (vector: + and ·),
     the laws they obey, found on examples and proved through general structures; kept as rules (learned) until the
     definitions change. Lines: the laws (with their names), then what held on the examples but wasn't proved */
  static inline std::string learnedFor;  //the definitions the learned rules were found from
  //Letters of a defined structure's kind in e (u + v with u, v vectors): the laws of its operations learned first, to use
  void UseLearned(const Ex& e) {
    std::set<std::string> ls;
    LettersIn(e, ls);
    for (const std::string& l : ls) {
      std::string k = KindLetter(l);
      if (k.empty() || k == "number") { continue; }
      for (const UserForm& u : userForms) { if (IsStructure(u.lhs) && ExKind(u.lhs.a.empty() ? u.lhs : u.lhs.a.back()) == k) { Learn(false); return; } }
    }
  }
  std::vector<std::string> Learn(bool say, int most = 5) {
    Forms();
    std::string key;
    for (const UserForm& u : userForms) { key += WriteEx(u.lhs, Style::Ascii) + "=" + WriteEx(u.rhs, Style::Ascii) + ";"; }
    std::vector<std::string> out;
    if (key == learnedFor && !say) { return out; }
    learned.clear();
    learnedFor = key;
    Rank();
    std::map<std::string, std::set<std::string>> opsOf;  //kind => operations defined on it
    for (const UserForm& u : userForms) {
      if (u.lhs.a.size() != 2 || u.lhs.op == "of" || !IsStructure(u.lhs)) { continue; }
      for (const Ex& x : u.lhs.a) { std::string k = ExKind(x); if (!k.empty() && k != "number" && !ShapeOf(k).empty()) { opsOf[k].insert(u.lhs.op); } }
    }
    auto sample = [](const std::string& kind, std::mt19937& rng, Ex& x) {
      std::uniform_int_distribution<int> d(-5, 7);
      if (kind == "number") { x = Ex::Num(d(rng)); return true; }
      std::string shape = ShapeOf(kind);
      if (shape == "vec") { x = Ex::Op("vec", {Ex::Num(d(rng)), Ex::Num(d(rng)), Ex::Num(d(rng))}); return true; }
      if (shape == "mat") { x = Ex::Op("mat", {Ex::Op("row", {Ex::Num(d(rng)), Ex::Num(d(rng))}), Ex::Op("row", {Ex::Num(d(rng)), Ex::Num(d(rng))})}); return true; }
      return false;
    };
    auto prove = [&](const Ex& a, const Ex& b, std::vector<std::string>& steps) {
      struct Aside { std::vector<Rule> keep; Aside() { keep.swap(learned); Rank(); } ~Aside() { keep.swap(learned); Rank(); } } aside;  //proved from the definitions alone (0u = 𝟎 would fold 𝟎's meaning back)
      sizeEq.clear();
      std::vector<std::pair<std::string, Ex>> said;
      Ex ga = Generic(a, &said), gb = Generic(b, &said);
      Ex na = Normal(ga), nb = Normal(gb);
      //if (!(Sized(na) == Sized(nb)) && (HasSum(na) || HasSum(nb))) { na = NormalOld(ga); nb = NormalOld(gb); }
      na = Normal(Sized(na));  //sizes matched equal (#u, #v) named as one, then put in order again (sums by their ends)
      nb = Normal(Sized(nb));
      if (std::getenv("TAI_EXPLORE")) { std::cerr << "  " << ExKey(ga) << " => " << ExKey(na) << "\n  " << ExKey(gb) << " => " << ExKey(nb) << "\n"; }  //FOR TESTING
      if (!(na == nb)) { return false; }
      steps.push_back(Formula(a) + " = " + Formula(Present(na)) + " = " + Formula(b));
      return true;
    };
    unfold = ::Unfold;
    for (auto& [kind, ops] : opsOf) {
      Discovery d = Explore(kind, std::vector<std::string>(ops.begin(), ops.end()), sample, prove, most);
      if (!say) { continue; }
      std::map<std::string, std::string> keep = letterKinds;  //written with u, v, w of the kind (u(vw) grouped)
      for (const std::string& v : {"u", "v", "w"}) { letterKinds[v] = kind; }
      for (const std::string& v : {"k", "j"}) { letterKinds.erase(v); }
      out.push_back("On " + PluralOf(kind) + " (" + std::to_string(d.terms) + " terms tried):");
      for (const Rule& r : d.laws) { out.push_back("  " + Formula(r.lhs) + " = " + Formula(r.rhs) + (r.name.empty() ? "" : "   (" + r.name + ")")); }
      for (const Rule& r : d.guesses) { out.push_back("  " + Formula(r.lhs) + " = " + Formula(r.rhs) + "   (held on examples, not proved)"); }
      letterKinds = keep;
    }
    learnedFor = key;
    return out;
  }
  //An expression's normal form written in st (Algebra.h: told definitions and laws): (1 2) + (3 4) => (4 6); "" if t isn't one
  std::string Simplify(uint32_t t, Style st) {
    Style before = sayStyle;
    sayStyle = st;
    Forms();
    //numberForm = NumberForm;
    sizeEq.clear();
    Ex e;
    //std::string out = ExOf(t, e) ? Formula(Sized(Normal(e))) : "";
    std::string out;
    if (ExOf(t, e)) {
      UseLearned(e);
      Ex n = Normal(e);
      n = HasSum(n) ? Present(n) : Present(Simplest(n));
      if (Ex p; Eval(e, p) && !HasSum(e)) { n = NumberEx(p); }  //a number: written as numbers are
      out = Formula(Sized(n));
    }
    sayStyle = before;
    return out;
  }
  /*(before 2026-12-15: on Poly)
  std::string Simplify(uint32_t t, Style st) {
    Style before = sayStyle;
    sayStyle = st;
    Forms();
    //numberForm = NumberForm;
    sizeEq.clear();
    Ex e;
    //std::string out = ExOf(t, e) ? Formula(Sized(Normal(e))) : "";
    std::string out;
    if (ExOf(t, e)) {
      UseLearned(e);
      Ex n = Normal(e);
      n = HasSum(n) ? Present(n) : Present(Simplest(n));
      if (Poly p; Eval(e, p) && !HasSum(e)) { n = FromPoly(p); }  //a number: written as numbers are
      out = Formula(Sized(n));
    }
    sayStyle = before;
    return out;
  }
  */
  //t written in st: an expression (2(k + m)), a statement (n² ≥ 2n if n ≥ 3), prove that ...; "" if it isn't math
  std::string Notate(uint32_t t, Style st) {
    Style before = sayStyle;
    sayStyle = st;
    Forms();
    std::string out;
    uint32_t u = t;
    bool cmd = World::T(u).k == TK::App && World::Arity(u) == 1 && World::Name(World::Head(u)) == "COMMAND";
    if (cmd) { u = World::Arg(u, 1); }
    if (cmd && World::T(u).k == TK::App && World::Arity(u) == 2 && tree.Name(World::NodeOf(World::Head(u))) == "proving") { u = World::Arg(u, 2); }
    if (Ex e; ExOf(u, e)) { out = Notated() ? Formula(e) : Expr(u); }
    else {
      bool neg = false;
      uint32_t c = World::IsRule(u) ? 0 : World::Untensed(u, neg);
      bool being = c && World::T(c).k == TK::App && World::Arity(c) == 2 && tree.Name(World::NodeOf(World::Head(c))) == "being";
      Ex le;
      if (World::IsRule(u) || (being && ExOf(World::Arg(c, 1), le))) { out = StatementStr(u); }
    }
    if (!out.empty() && cmd) { out = "prove that " + out; }
    if (sayStyle == Style::TeX) { out = MergeTex(out); }
    sayStyle = before;
    return out;
  }

  //An amount word's range heard as more / less than (more than two: 2..3..6, said back as at least two) put as greater / less than
  uint32_t Strict(uint32_t t) const {
    char rel;
    uint32_t r;
    //if (World::T(t).k == TK::Sym && Compare(t, rel, r) && (rel == '>' || rel == '<')) { return MkApp(World::Word("than", "preposition"), {MkSym(syms.Get(rel == '>' ? "greater*" : "less*")), r}); }
    if (World::T(t).k == TK::Sym && Compare(t, rel, r) && (rel == '>' || rel == '<')) { return MkApp(World::Word("than", "preposition"), {Comparing(rel == '>'), r}); }
    if (World::T(t).k != TK::App) { return t; }
    std::vector<uint32_t> a;
    for (int i = 1; i <= World::Arity(t); i++) { a.push_back(Strict(World::Arg(t, i))); }
    return MkApp(World::Head(t), a);
  }
  /* A proof of t (a statement, or prove(you, S)): its steps, then the verdict. Empty if t isn't mathematical */
  Style style = Style::Words;  //how the proof is said (Auto: written if it was asked in writing: a formula heard)
  std::vector<std::string> Prove(uint32_t t) {
    Style before = sayStyle;
    sayStyle = style;
    if (style == Style::Auto) {
      sayStyle = Style::Words;
      for (const std::string& h : w.heard) { if (IsFormula(h)) { sayStyle = Style::Text; } }
    }
    Forms();
    std::vector<std::string> out = Proof(t);
    if (sayStyle == Style::TeX) { for (std::string& x : out) { x = MergeTex(x); } }
    sayStyle = before;
    return out;
  }
  std::vector<std::string> Proof(uint32_t t) {
    steps.clear();
    used.clear();
    bool asked = World::T(t).k == TK::App && World::Arity(t) == 1 && World::Name(World::Head(t)) == "QUESTION";
    if (World::T(t).k == TK::App && World::Arity(t) == 1 && (World::Name(World::Head(t)) == "COMMAND" || asked)) { t = World::Arg(t, 1); }
    if (World::T(t).k == TK::App && World::Arity(t) == 2 && tree.Name(World::NodeOf(World::Head(t))) == "proving") { t = World::Arg(t, 2); }
    if (std::vector<std::string> a; Algebraic(t, asked, a)) { return a; }  //structures, laws, what is ...? (Algebra.h)
    bool induct = false;  //by induction, by induction on n
    std::string on;
    bool n0 = false;
    if (uint32_t u = World::Untensed(t, n0); !n0 && u != t && World::T(u).k == TK::App && World::Arity(u) == 2 && World::Name(World::Head(u)) == "by") {  //in normal form: PRESENT(by(being(...), induction))
      t = MkApp(World::Head(t), {World::Arg(u, 1)});
      t = MkApp(World::Word("by", "preposition"), {t, World::Arg(u, 2)});
    }
    if (World::T(t).k == TK::App && World::Arity(t) == 2 && World::Name(World::Head(t)) == "by") {
      uint32_t how = World::Arg(t, 2);
      if (World::T(how).k == TK::App && World::Arity(how) == 2 && World::Name(World::Head(how)) == "on") { IsLetter(World::Arg(how, 2), on); how = World::Arg(how, 1); }
      std::string hn = World::Name(how);
      while (hn.ends_with("*")) { hn.pop_back(); }
      if (hn != "induction") { return {}; }
      induct = true;
      t = World::Arg(t, 1);
    }
    Goal g;
    if (std::getenv("TAI_MATH")) { std::cerr << "PROVE " << TermStr(t) << " induct " << induct << "\n"; }  //FOR TESTING
    if (!Statement(t, g)) { return {}; }
    std::vector<Def> ds = Defs();
    std::map<std::string, FnDef> fs = Fns();
    if (std::getenv("TAI_MATH")) { std::cerr << "GOAL rel " << (int)g.rel << " fns " << fs.size() << " heard"; for (auto& h : w.heard) { std::cerr << " [" << h << "]"; } std::cerr << "\n"; }  //FOR TESTING
    bool rec = HasFns(g.expr, fs) || HasFns(g.rhs, fs);
    //Powers with a letter exponent: a comparison or a kind (2ⁿ ≥ n + 1, 3ⁿ − 1 is even) is shown by induction on it,
    //if it isn't shown directly; equations are equal normal forms
    if (!rec && g.rel != '=' && (!PowerLetter(g.expr).empty() || !PowerLetter(g.rhs).empty())) {
      rec = !(g.rel && NonNeg(Minus(g.expr, g.rhs), g.low, g.rel == '>'));
    }
    //if (const Def* d = DefOf(ds, g.adj); !d || !d->fold) { return {}; }  //nothing told of what makes one: answered otherwise
    if (const Def* d = DefOf(ds, g.adj); !g.rel && (!d || !d->fold)) { return {}; }  //nothing told of what makes one: answered otherwise
    steps = g.intro;
    //int r = Show(g);
    int r = -1;
    if (g.rel && FreeLetters(g.expr).empty() && FreeLetters(g.rhs).empty()) {  //no letters: worked out (f(3) = 9, 1 + 2 + … + 10 = 55)
      Ex L = Unfold(g.expr, fs), R = Unfold(g.rhs, fs);
      if (!IsConst(L) || !IsConst(R)) { return {}; }
      r = g.rel == '=' ? L == R : NonNeg(Minus(L, R), {}, g.rel == '>');
      steps = {Eq(Capital(Left(g)), SayP(L)) + (Right(g) == SayP(R) ? "" : " and " + Eq(Right(g), SayP(R))) + (r ? "" : ", and " + SayP(L) + Rel(g, false) + SayP(R)) + "."};
    }
    else if (induct || rec) {  //INDUCTION: the other letters are any numbers
      std::string v = on.empty() ? InductionLetter(g, fs) : on;
      if (v.empty()) { return {}; }
      steps.clear();
      std::set<std::string> others = FreeLetters(g.expr);
      for (const std::string& l : FreeLetters(g.rhs)) { others.insert(l); }
      others.erase(v);
      for (auto& [l, a] : g.hyps) { others.erase(l); }
      for (auto& [l, lo] : g.low) { others.erase(l); }
      if (!others.empty()) { steps.push_back(AnyNumbers(others)); }
      r = Induct(g, v);
    }
    else if (g.rel) { r = Direct(g); }
    else { r = Show(g); }
    if (r < 0) { return steps; }
    if (asked) { steps.insert(steps.begin(), r == 1 ? "Yes." : "No."); }
    //t = Strict(t);  //needless once more than has its own range: said back as more than
    bool written = Notated() || HasWritten(t);
    std::string s = written ? StatementStr(t) : Say(t);
    if (World::IsRule(t) && !written) { s = Say(MkApp(World::Head(t), {World::Unthen(World::Arg(t, 1)), World::Arg(t, 2)})); }
    steps.push_back(r == 1 ? "So " + Lower(Bare(s)) + "." : "So it is not true that " + Lower(Bare(s)) + ".");
    return steps;
  }
  /*(before 2026-12-15: on Poly)
  std::vector<std::string> Proof(uint32_t t) {
    steps.clear();
    used.clear();
    bool asked = World::T(t).k == TK::App && World::Arity(t) == 1 && World::Name(World::Head(t)) == "QUESTION";
    if (World::T(t).k == TK::App && World::Arity(t) == 1 && (World::Name(World::Head(t)) == "COMMAND" || asked)) { t = World::Arg(t, 1); }
    if (World::T(t).k == TK::App && World::Arity(t) == 2 && tree.Name(World::NodeOf(World::Head(t))) == "proving") { t = World::Arg(t, 2); }
    if (std::vector<std::string> a; Algebraic(t, asked, a)) { return a; }  //structures, laws, what is ...? (Algebra.h)
    bool induct = false;  //by induction, by induction on n
    std::string on;
    bool n0 = false;
    if (uint32_t u = World::Untensed(t, n0); !n0 && u != t && World::T(u).k == TK::App && World::Arity(u) == 2 && World::Name(World::Head(u)) == "by") {  //in normal form: PRESENT(by(being(...), induction))
      t = MkApp(World::Head(t), {World::Arg(u, 1)});
      t = MkApp(World::Word("by", "preposition"), {t, World::Arg(u, 2)});
    }
    if (World::T(t).k == TK::App && World::Arity(t) == 2 && World::Name(World::Head(t)) == "by") {
      uint32_t how = World::Arg(t, 2);
      if (World::T(how).k == TK::App && World::Arity(how) == 2 && World::Name(World::Head(how)) == "on") { IsLetter(World::Arg(how, 2), on); how = World::Arg(how, 1); }
      std::string hn = World::Name(how);
      while (hn.ends_with("*")) { hn.pop_back(); }
      if (hn != "induction") { return {}; }
      induct = true;
      t = World::Arg(t, 1);
    }
    Goal g;
    if (std::getenv("TAI_MATH")) { std::cerr << "PROVE " << TermStr(t) << " induct " << induct << "\n"; }  //FOR TESTING
    if (!Statement(t, g)) { return {}; }
    std::vector<Def> ds = Defs();
    std::map<std::string, FnDef> fs = Fns();
    if (std::getenv("TAI_MATH")) { std::cerr << "GOAL rel " << (int)g.rel << " fns " << fs.size() << " heard"; for (auto& h : w.heard) { std::cerr << " [" << h << "]"; } std::cerr << "\n"; }  //FOR TESTING
    bool rec = HasFns(g.expr, fs) || HasFns(g.rhs, fs);
    //Powers with a letter exponent: a comparison or a kind (2ⁿ ≥ n + 1, 3ⁿ − 1 is even) is shown by induction on it,
    //if it isn't shown directly; equations are equal normal forms
    if (!rec && g.rel != '=' && (!PowerLetter(g.expr).empty() || !PowerLetter(g.rhs).empty())) {
      rec = !(g.rel && NonNeg(g.expr - g.rhs, g.low, g.rel == '>'));
    }
    //if (const Def* d = DefOf(ds, g.adj); !d || !d->fold) { return {}; }  //nothing told of what makes one: answered otherwise
    if (const Def* d = DefOf(ds, g.adj); !g.rel && (!d || !d->fold)) { return {}; }  //nothing told of what makes one: answered otherwise
    steps = g.intro;
    //int r = Show(g);
    int r = -1;
    if (g.rel && g.expr.Letters().empty() && g.rhs.Letters().empty()) {  //no letters: worked out (f(3) = 9, 1 + 2 + … + 10 = 55)
      Poly L = Unfold(g.expr, fs), R = Unfold(g.rhs, fs);
      if (!L.Const() || !R.Const()) { return {}; }
      r = g.rel == '=' ? L == R : NonNeg(L - R, {}, g.rel == '>');
      steps = {Eq(Capital(Left(g)), SayP(L)) + (Right(g) == SayP(R) ? "" : " and " + Eq(Right(g), SayP(R))) + (r ? "" : ", and " + SayP(L) + Rel(g, false) + SayP(R)) + "."};
    }
    else if (induct || rec) {  //INDUCTION: the other letters are any numbers
      std::string v = on.empty() ? InductionLetter(g, fs) : on;
      if (v.empty()) { return {}; }
      steps.clear();
      std::set<std::string> others = g.expr.Letters();
      for (const std::string& l : g.rhs.Letters()) { others.insert(l); }
      others.erase(v);
      for (auto& [l, a] : g.hyps) { others.erase(l); }
      for (auto& [l, lo] : g.low) { others.erase(l); }
      if (!others.empty()) { steps.push_back(AnyNumbers(others)); }
      r = Induct(g, v);
    }
    else if (g.rel) { r = Direct(g); }
    else { r = Show(g); }
    if (r < 0) { return steps; }
    if (asked) { steps.insert(steps.begin(), r == 1 ? "Yes." : "No."); }
    //t = Strict(t);  //needless once more than has its own range: said back as more than
    bool written = Notated() || HasWritten(t);
    std::string s = written ? StatementStr(t) : Say(t);
    if (World::IsRule(t) && !written) { s = Say(MkApp(World::Head(t), {World::Unthen(World::Arg(t, 1)), World::Arg(t, 2)})); }
    steps.push_back(r == 1 ? "So " + Lower(Bare(s)) + "." : "So it is not true that " + Lower(Bare(s)) + ".");
    return steps;
  }
  */
};

/******************** FORMULAS ***********************/
/* A formula token ($n² + n$: Token.h) as the lexicon has it: a relation is a statement (S: f(n) = n², n ≥ 3), an
   expression one thing (NP: n² + n, so n² + n is even reads as words do) */
inline void FormulaItems(const std::string& s, std::vector<LexItem>& items) {
  Ex e;
  if (!ReadFormula(s, e)) { return; }
  static const std::set<std::string> rels = {"=", "≠", "<", ">", "≤", "≥"};
  if (rels.contains(e.op)) { items.push_back({CAT_S, Math::StatementOf(e), 1, "formula"}); }
  else { items.push_back({CAT_NP, Math::TermOf(e), 1, "formula"}); }
}
inline bool formulaHooked = (formulaItems = FormulaItems, true);
/* What a told sentence says a letter is (Notation.h LETTER KINDS), so later formulas read it so: let p be a function,
   p is a function, x is a number (or an integer, a real number, a variable), p(0) = 1 (defined by its values) */
inline void NoteLetters(uint32_t t) {
  if (World::T(t).k != TK::App) { return; }
  for (int i = 1; i <= World::Arity(t); i++) { NoteLetters(World::Arg(t, i)); }
  if (World::Arity(t) != 2 || tree.Name(World::NodeOf(World::Head(t))) != "being") { return; }
  uint32_t l = World::Arg(t, 1), r = World::Arg(t, 2);
  std::string x;
  if (World::T(l).k == TK::App && World::Arity(l) == 2 && World::Name(World::Head(l)) == "of" && Math::IsLetter(World::Arg(l, 1), x)) {
    letterKinds[x] = "function";  //p(0) = 1
    return;
  }
  std::vector<std::string> xs;  //u, or u and v (PLURAL(vector*))
  std::function<bool(uint32_t)> letters = [&](uint32_t y) {
    std::string z;
    if (Math::IsLetter(y, z)) { xs.push_back(z); return true; }
    if (World::T(y).k != TK::App || World::Name(World::Head(y)) != "and") { return false; }
    for (int i = 1; i <= World::Arity(y); i++) { if (!letters(World::Arg(y, i))) { return false; } }
    return true;
  };
  if (!letters(l) || World::T(r).k != TK::App || World::Arity(r) != 1) { return; }  //a(kind), PLURAL(kind)
  if (xs.size() > 1) {
    for (const std::string& z : xs) { NoteLetters(MkApp(World::Head(t), {Math::LetterTerm(z), MkApp(MkSym(syms.Get("a")), {World::Arg(r, 1)})})); }
    return;
  }
  x = xs[0];
  std::string kind = TermStr(World::Arg(r, 1));
  //if (kind.starts_with("function")) { letterKinds[x] = 'f'; }
  if (kind.starts_with("function")) { letterKinds[x] = "function"; return; }
  for (const char* w : {"number", "integer", "variable", "constant", "scalar"}) { if (kind.find(w) != std::string::npos) { letterKinds[x] = "number"; return; } }
  std::string noun;  //vector*, PLURAL(matrix*): the noun, its stars off
  for (char c : kind) { if (std::isalpha((unsigned char)c)) { noun += c; } else if (!noun.empty() && noun != "PLURAL") { break; } else { noun.clear(); } }
  if (!noun.empty() && noun != "PLURAL") { letterKinds[x] = noun; }
}
/* Written math as the Speaker says it (Speak.h): as written (Text), so it reads back the same; an expression with
   the notation's heads, or a relation with one in it (f(n+1) = f(n) + 1, n ≥ 3) */
inline bool SayWritten(uint32_t t, bool clause, std::string& out) {
  auto atLeast = [](uint32_t c) {  //n ≥ 3: at(least*, 3) is only ever written
    if (World::T(c).k != TK::App || World::Arity(c) != 2) { return false; }
    uint32_t r = World::Arg(c, 2);
    return World::T(r).k == TK::App && World::Arity(r) == 2 && World::Name(World::Head(r)) == "at" && (World::Name(World::Arg(r, 1)) == "least*" || World::Name(World::Arg(r, 1)) == "most*");
  };
  if (!Math::HasWritten(t) && !(clause && atLeast(t))) { return false; }
  Style before = sayStyle;
  sayStyle = Style::Text;
  Ex e;
  bool ok = false;
  if (!clause) { ok = Math::ExOf(t, e); }
  else if (World::T(t).k == TK::App && World::Arity(t) == 2 && tree.Name(World::NodeOf(World::Head(t))) == "being") {
    uint32_t l = World::Arg(t, 1), r = World::Arg(t, 2);
    std::string op = "=";
    if (World::T(r).k == TK::App && World::Arity(r) == 2) {
      std::string h = World::Name(World::Head(r)), c = World::Name(World::Arg(r, 1));
      //if (h == "than" && (c == "greater*" || c == "less*")) { op = c == "greater*" ? ">" : "<"; r = World::Arg(r, 2); }
      if (int m = h == "than" ? Math::Magnitude(World::Arg(r, 1)) : 0) { op = m > 0 ? ">" : "<"; r = World::Arg(r, 2); }
      else if (h == "than" && (c == "greater*" || c == "less*")) { op = c == "greater*" ? ">" : "<"; r = World::Arg(r, 2); }
      else if (h == "at" && (c == "least*" || c == "most*")) { op = c == "least*" ? "≥" : "≤"; r = World::Arg(r, 2); }
    }
    Ex a, b;
    if (Math::ExOf(l, a) && Math::ExOf(r, b)) { e = Ex::Op(op, {a, b}); ok = true; }
  }
  if (ok) { out = Math::Formula(e); }
  sayStyle = before;
  return ok;
}
inline bool sayHooked = (sayWritten = SayWritten, true);
