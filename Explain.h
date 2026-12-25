#pragma once
#include <functional>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <vector>
#include "Code.h"
#include "Math.h"

/******************** EXPLAINING PROGRAMS ***********************/
/* What a program comes to, beside its steps (Code.h TONGUES says those). Two things are worked out, each a meaning (concepts
   under what-it-comes-to) that a tongue's rows say:
     PRINTED  what it printed when it was run, as what it amounts to: runs, steps, a formula's values, sums of the two before
     GIVES    what a function of whole numbers gives back: its body worked out with its parameters as letters, a loop or a
              call of itself by the closed form of its rounds. The form is shown by induction, by the engine (Rewrite.h, Math.h): it's
              the start's at round 0, and one more round makes it the next's. Then it's tried against the machine on small numbers
   What isn't found isn't said. Whole numbers are taken as having no end here, so while-it-fits is said with a formula */
struct Explain {
  using I = __int128;
  static uint32_t C(const std::string& key) { return CodeLang::Concept(key); }
  static std::string Key(uint32_t t) {  //the concept at its head, "" for a name or a number
    Term x = terms.Get(t);
    if (x.k == TK::App) { x = terms.Get(x.args[0]); }
    return x.k == TK::Sym && x.s ? tree.Name(tree.senses[x.s].node) : "";
  }
  static std::vector<uint32_t> Args(uint32_t t) { const Term x = terms.Get(t); return x.k == TK::App ? std::vector<uint32_t>(x.args.begin() + 1, x.args.end()) : std::vector<uint32_t>(); }
  static uint32_t Sym(const std::string& s) { return MkSym(syms.Get(s)); }
  static uint32_t Num(long long v) { return v < 0 ? MkApp(C("negative-of"), {Sym(std::to_string(v).substr(1))}) : Sym(std::to_string(v)); }
  static uint32_t Two(const char* key, uint32_t a, uint32_t b) { return MkApp(C(key), {a, b}); }

  /******************** FORMULAS SAID ***********************/
  //A formula of one letter, c[i] times x to the i: as a product where it's one (n times (n plus 1) divided by 2), else a sum
  static uint32_t PolyTerm(std::vector<Q> c, uint32_t x) {
    while (!c.empty() && c.back() == 0) { c.pop_back(); }
    if (c.empty()) { return Num(0); }
    long long den = 1, g = 0;
    for (const Q& q : c) { den = std::lcm(den, q.d); }
    std::vector<long long> a;
    for (const Q& q : c) { a.push_back(q.n * (den / q.d)); g = std::gcd(g, a.back()); }
    if (a.back() < 0) { g = -g; }
    for (long long& v : a) { v /= g; }
    std::vector<long long> roots, rest = a;
    for (long long r = 0; r <= 20 && rest.size() > 1;) {  //0, -1, 1, -2, 2 ...
      I v = 0;
      for (int i = rest.size() - 1; i >= 0; i--) { v = v * r + rest[i]; }
      if (v == 0) {
        std::vector<long long> q(rest.size() - 1);
        long long up = 0;
        for (int i = rest.size() - 1; i > 0; i--) { q[i - 1] = up = rest[i] + up * r; }
        rest = q;
        roots.push_back(r);
        continue;
      }
      r = r < 0 ? -r : -r - 1;
    }
    uint32_t out = 0;
    if ((rest.size() == 1 && rest[0] == 1 && (roots.size() > 1 || (roots.size() == 1 && roots[0] == 0 && g != -1))) || (rest.size() == 2 && roots.size() > 1)) {  //all of it a product
      if (g != 1) { out = Num(g); }
      for (long long r : roots) {
        const uint32_t f = r == 0 ? x : r < 0 ? Two("sum-of", x, Num(-r)) : Two("difference-of", x, Num(r));
        out = out ? Two("product-of", out, f) : f;
      }
      if (rest.size() == 2) { out = Two("product-of", out, PolyTerm({Q(rest[0]), Q(rest[1])}, x)); }
    } else {
      for (int i = a.size() - 1; i >= 0; i--) {
        long long v = a[i] * g;
        if (!v) { continue; }
        const bool neg = v < 0 && out;
        if (neg) { v = -v; }
        if (i == 1 && v == -1) { out = MkApp(C("negative-of"), {x}); continue; }
        uint32_t t = i == 0 || v != 1 ? Num(v) : 0;
        for (int j = 0; j < i; j++) { t = t ? Two("product-of", t, x) : x; }
        out = out ? Two(neg ? "difference-of" : "sum-of", out, t) : t;
      }
    }
    return den == 1 ? out : Two("quotient-of", out, Num(den));
  }

  /******************** PRINTED ***********************/
  struct Line { bool num = false; long long v = 0; std::string s; };
  static constexpr int MOST_PIECES = 10;
  static std::string Quote(const std::string& s) {
    std::string q = "\"";
    for (char c : s) { if (c == '"' || c == '\\') { q += '\\'; } q += c == '\n' ? "\\n" : std::string(1, c); }
    return q + "\"";
  }
  static std::vector<Line> LinesOf(const std::string& out) {
    std::vector<Line> ls;
    for (size_t i = 0; i < out.size();) {
      const size_t e = std::min(out.find('\n', i), out.size());
      Line l;
      l.s = out.substr(i, e - i);
      const size_t d = l.s.starts_with("-");
      l.num = l.s.size() > d && l.s.size() - d < 19 && std::all_of(l.s.begin() + d, l.s.end(), [](unsigned char c) { return std::isdigit(c); });
      if (l.num) { l.v = std::stoll(l.s); l.num = std::to_string(l.v) == l.s; }  //007 is a text
      ls.push_back(l);
      i = e + 1;
    }
    return ls;
  }
  static uint32_t Said(const Line& l) { return l.num ? Num(l.v) : Sym(Quote(l.s)); }
  //The formula of as many numbers from i as one of degree 2 or 3 fits: its values for n from a start that makes it short
  static int Formula(const std::vector<Line>& ls, int i, uint32_t& t) {
    for (int deg = 2; deg <= 3; deg++) {
      std::vector<I> d;  //differences at i
      if (i + deg >= ls.size()) { return 0; }
      std::vector<I> row;
      for (int j = 0; j <= deg; j++) { if (!ls[i + j].num || std::abs(ls[i + j].v) > 1000000000000LL) { return 0; } row.push_back(ls[i + j].v); }
      while (!row.empty()) { d.push_back(row[0]); for (int j = 0; j + 1 < row.size(); j++) { row[j] = row[j + 1] - row[j]; } row.pop_back(); }
      if (d.back() == 0) { continue; }
      int n = 0;
      for (std::vector<I> now = d; i + n < ls.size() && ls[i + n].num && now[0] == ls[i + n].v; n++) { for (int j = 0; j < deg; j++) { now[j] += now[j + 1]; } }
      if (n < deg + 3 + (deg > 2)) { continue; }
      size_t best = 0;
      for (int from : {1, 0, 2, -1}) {
        std::vector<Q> c(deg + 1, Q(0)), b = {Q(1)};  //b: (n - from)(n - from - 1).../j!
        for (int j = 0; j <= deg; j++) {
          for (int m = 0; m < b.size(); m++) { c[m] = c[m] + b[m] * Q((long long)d[j]); }
          std::vector<Q> up(b.size() + 1, Q(0));
          for (int m = 0; m < b.size(); m++) { up[m + 1] = up[m + 1] + b[m] * Q(1, j + 1); up[m] = up[m] + b[m] * Q(-from - j, j + 1); }
          b = up;
        }
        const uint32_t v = MkApp(C("values-for"), {PolyTerm(c, Sym("n")), Sym("n"), Num(from), Num(from + n - 1)});
        if (const size_t len = TermStr(v).size(); !best || len < best) { best = len; t = v; }
      }
      return n;
    }
    return 0;
  }
  //The longest thing the lines from i amount to, and how many it takes
  static int PieceAt(const std::vector<Line>& ls, int i, uint32_t& t) {
    const int N = ls.size();
    int best = 1, n = 1;
    t = Said(ls[i]);
    while (i + n < N && ls[i + n].s == ls[i].s) { n++; }
    if (n >= 3) { best = n; t = Two("repeated", Said(ls[i]), Num(n)); }
    if (!ls[i].num || i + 2 >= N || !ls[i + 1].num) { return best; }
    const I a = ls[i].v, b = ls[i + 1].v;
    const uint32_t A = Num(ls[i].v);
    auto till = [&](auto&& next) { int m = 2; while (i + m < N && ls[i + m].num && ls[i + m].v == next(m)) { m++; } return m; };
    n = till([&](int m) { return a + (b - a) * m; });
    if (b != a && n > best && n >= (b - a == 1 || a - b == 1 ? 3 : 4)) {
      const uint32_t Z = Num(ls[i + n - 1].v);
      best = n;
      t = b - a == 1 ? Two("run-up", A, Z) : a - b == 1 ? Two("run-down", A, Z) : MkApp(C("run-by-steps"), {A, Z, Num(b - a)});
    }
    if (a != 0 && b % a == 0 && b != a && b != 0 && b != -a) {
      n = till([&](int m) { return I(ls[i + m - 1].v) * (b / a); });
      if (n > best && n >= 4) { best = n; t = MkApp(C("run-by-factor"), {A, Num(ls[i + n - 1].v), Num(b / a)}); }
    }
    n = a < 0 || b < 1 ? 0 : till([&](int m) { return I(ls[i + m - 1].v) + ls[i + m - 2].v; });  //growing: its last tells where it ends
    if (n > best && n >= 6) { best = n; t = MkApp(C("run-by-sums"), {A, Num(ls[i + 1].v), Num(ls[i + n - 1].v)}); }
    uint32_t f = 0;
    if (n = Formula(ls, i, f); n > best) { best = n; t = f; }
    return best;
  }
  static uint32_t Printed(const std::string& out) {
    if (out.empty()) { return C("prints-nothing"); }
    const std::vector<Line> ls = LinesOf(out);
    std::vector<uint32_t> ps;
    for (int i = 0; i < ls.size() && ps.size() <= MOST_PIECES;) { uint32_t t; i += PieceAt(ls, i, t); ps.push_back(t); }
    if (ps.size() > MOST_PIECES) { return MkApp(C("many-lines"), {Num(ls.size()), Said(ls[0]), Said(ls.back())}); }
    return MkApp(C("prints"), ps);
  }

  /******************** GIVES ***********************/
  /* A function's body worked out with letters for its parameters. Where what's next depends on them, each way is gone in
     turn (dec: the ways taken so far, true first), so one going through is a straight line and its facts */
  struct Fact { bool zero = false; Ex e; bool so = true; };  //e is 0, or at least 0
  struct Opaque { std::string key; Ex a, b; };               //a value the algebra doesn't see into: a / b
  struct Leaf { std::vector<Fact> facts; bool ok = false, rec = false; Ex v; };
  std::map<std::string, uint32_t> funcs;                     //name => its define-function
  std::map<std::string, Opaque> opq;                         //letter => what it stands for
  std::map<std::string, uint32_t> names;                     //a parameter's letter => its name
  std::set<std::string> least0;                              //letters at least 0: rounds
  std::vector<bool> dec;
  int at = 0, made = 0, deep = 0, work = 0;
  static constexpr int MOST_WORK = 20000;                    //values worked out for one function, before it gives up
  std::vector<Fact> facts, here;                             //what the ways taken say; what holds only in this loop
  std::vector<std::map<std::string, std::optional<Ex>>> env; //scopes; nullopt: not known any more
  bool bad = false, back = false, rec = false;
  Ex ret;
  std::string self;
  uint32_t last = 0;                                         //the last claim worked out, tried or not
  std::vector<Ex> recargs;

  explicit Explain(uint32_t whole) { for (uint32_t t : Args(whole)) { if (Key(t) == "define-function") { funcs[CodeLang::Raw(Args(t)[0])] = t; } } }
  Ex Bad() { bad = true; return Ex::Num(0); }
  std::set<std::string> Letters(const Ex& e) const {  //in what an opaque one stands for too
    std::set<std::string> out;
    for (const std::string& l : Math::FreeLetters(e)) {
      out.insert(l);
      if (auto it = opq.find(l); it != opq.end()) { out.merge(Letters(it->second.a)); out.merge(Letters(it->second.b)); }
    }
    return out;
  }
  bool Has(const Ex& e, const std::string& l) const { return Letters(e).contains(l); }
  static bool Whole(const Ex& e, long long& v) { Q q; if (!Lit(e, &q) || !q.Whole()) { return false; } v = q.n; return true; }
  Ex Hide(const std::string& key, const Ex& a, const Ex& b) {
    for (auto& [l, o] : opq) { if (o.key == key && o.a == a && o.b == b) { return Ex::Var(l); } }
    const std::string l = "o" + std::to_string(made++);
    opq[l] = {key, a, b};
    return Ex::Var(l);
  }
  Ex Put(Ex e, const std::string& l, const Ex& by) {
    std::vector<std::pair<std::string, Ex>> later;
    for (const std::string& o : Math::FreeLetters(e)) {
      auto it = opq.find(o);
      if (it == opq.end() || !Has(Ex::Var(o), l)) { continue; }
      const Opaque was = it->second;
      const std::string t = "t" + std::to_string(made++);
      e = Put1(e, o, Ex::Var(t));
      later.push_back({t, Op(was.key, Put(was.a, l, by), Put(was.b, l, by))});
    }
    e = Put1(e, l, by);
    for (auto& [t, x] : later) { e = Put1(e, t, x); }
    return e;
  }
  Ex Put1(const Ex& e, const std::string& l, const Ex& by) {  //(n + 1)^k has no normal form: not known
    Ex out;
    return Math::Work(SubstVar(e, l, by), out) ? out : Bad();
  }

  //Is e at least 0 (zero: 0), by what's known? 1, 0, -1 not known
  bool NotNeg(const Ex& e) const {
    for (const Ex& t : Math::Summands(e)) {
      Ex r;
      if (Math::MultOf(t, &r).n < 0) { return false; }
      std::vector<Ex> fs;
      Math::Factors(r, fs);
      for (const Ex& f : fs) { Q q; if (!(Lit(f, &q) ? q.n >= 0 : f.IsVar() && least0.contains(f.name))) { return false; } }
    }
    return true;
  }
  static Ex Less(const Ex& e) { return Math::AddN(Math::Scale(e, -1), -1); }  //not at least 0: -e - 1 is
  int Known(bool zero, const Ex& e) const {
    long long v;
    if (Whole(e, v)) { return zero ? v == 0 : v >= 0; }
    auto least = [&](const Ex& x) {
      if (NotNeg(x)) { return true; }
      for (const auto* fs : {&facts, &here}) {
        for (const Fact& f : *fs) {
          if (f.zero ? f.so && (NotNeg(Math::Minus(x, f.e)) || NotNeg(Math::Add(x, f.e))) : NotNeg(Math::Minus(x, f.so ? f.e : Less(f.e)))) { return true; }
        }
      }
      return false;
    };
    if (!zero) { return least(e) ? 1 : least(Less(e)) ? 0 : -1; }
    for (const auto* fs : {&facts, &here}) { for (const Fact& f : *fs) { if (f.zero && (f.e == e || f.e == Math::Scale(e, -1))) { return f.so; } } }
    return least(Math::AddN(e, -1)) || least(Math::AddN(Math::Scale(e, -1), -1)) ? 0 : -1;
  }
  bool Decide(bool zero, const Ex& e) {
    if (bad) { return false; }
    if (const int k = Known(zero, e); k >= 0) { return k; }
    for (const std::string& l : Letters(e)) { if (!opq.contains(l) && !names.contains(l)) { bad = true; return false; } }  //it changes from round to round
    if (at == dec.size()) { dec.push_back(true); }
    facts.push_back({zero, e, dec[at]});
    return dec[at++];
  }

  /* Values */
  //Few enough parts, and small enough numbers, to go on with: past that it's no explanation, and the engine's own numbers would overflow
  static bool Small(const Ex& e) {
    const std::vector<Ex> ts = Math::Summands(e);
    return ts.size() <= 24 && std::ranges::all_of(ts, [](const Ex& t) { const Q m = Math::MultOf(t); return std::abs(m.n) < 1000000000 && m.d < 1000000; });
  }
  Ex Op(const std::string& key, const Ex& a, const Ex& b) {
    long long x, y;
    if (!Small(a) || !Small(b)) { return Bad(); }
    const bool nums = Whole(a, x) && Whole(b, y);
    if (key == "sum-of") { return Math::Add(a, b); }
    if (key == "difference-of") { return Math::Minus(a, b); }
    if (key == "product-of") { return Math::Mul(a, b); }
    if (key == "quotient-of" || key == "remainder-of") {
      if (Whole(b, y) && y == 0) { return Bad(); }
      if (nums) { return Ex::Num(key == "quotient-of" ? x / y : x % y); }
      return Hide(key, a, b);
    }
    if (key == "product-from") {
      if (Math::Minus(b, a) == Ex::Num(-1)) { return Ex::Num(1); }
      if (Whole(a, x) && x == 2) { return Op(key, Ex::Num(1), b); }
      if (nums && y < 20 && x >= 0) { long long p = 1; for (long long i = x; i <= y; i++) { p *= i; } return Ex::Num(p); }
      return Hide(key, a, b);
    }
    if (key == "bits-in-both" || key == "bits-in-either" || key == "bits-in-one") {
      if (nums) { return Ex::Num(key == "bits-in-both" ? x & y : key == "bits-in-either" ? x | y : x ^ y); }
      return Hide(key, a, b);
    }
    return Bad();
  }
  std::optional<Ex>* Find(const std::string& n) {
    for (int i = env.size() - 1; i >= 0; i--) { if (auto it = env[i].find(n); it != env[i].end()) { return &it->second; } }
    return nullptr;
  }
  static bool IsTruth(uint32_t t) { static const std::set<std::string> T = {"equal-to", "unequal-to", "less-than", "more-than", "at-most", "at-least", "both-true", "either-true", "not-true", "always-true", "never-true"}; return T.contains(Key(t)); }
  //A comparison as something at least 0, or 0; so: or not. false: it isn't one
  bool Compared(uint32_t t, bool& zero, Ex& e, bool& so) {
    const std::string k = Key(t);
    const std::vector<uint32_t> a = Args(t);
    so = true;
    if (k == "never-true") { zero = true; so = false; e = Ex::Num(0); return true; }
    if (k == "always-true") { zero = true; e = Ex::Num(0); return true; }
    if (k == "both-true" || k == "either-true") { return false; }
    if (k == "not-true") { if (!Compared(a[0], zero, e, so)) { return false; } so = !so; return true; }
    if (!IsTruth(t)) { zero = true; so = false; e = Value(t); return !bad; }
    const Ex x = Value(a[0]), y = Value(a[1]);
    if (bad) { return false; }
    zero = k == "equal-to" || k == "unequal-to";
    if (zero) { so = k == "equal-to"; e = Math::Minus(x, y); }
    else { e = k == "less-than" ? Math::AddN(Math::Minus(y, x), -1) : k == "more-than" ? Math::AddN(Math::Minus(x, y), -1) : k == "at-most" ? Math::Minus(y, x) : Math::Minus(x, y); }
    return true;
  }
  bool Truth(uint32_t t) {
    const std::string k = Key(t);
    const std::vector<uint32_t> a = Args(t);
    if (k == "both-true") { return Truth(a[0]) && Truth(a[1]); }
    if (k == "either-true") { return Truth(a[0]) || Truth(a[1]); }
    if (k == "not-true") { return !Truth(a[0]); }
    bool zero = false, so = true;
    Ex e;
    if (bad || !Compared(t, zero, e, so)) { bad = true; return false; }
    return Decide(zero, e) == so;
  }
  Ex Value(uint32_t t) {
    if (bad || ++work > MOST_WORK) { return Bad(); }
    const std::string raw = CodeLang::Raw(t), k = Key(t);
    const std::vector<uint32_t> a = Args(t);
    if (!raw.empty()) {
      if (std::isdigit((unsigned char)raw[0])) { return raw.size() < 19 && std::ranges::all_of(raw, [](unsigned char c) { return std::isdigit(c); }) ? Ex::Num(std::stoll(raw)) : Bad(); }
      const auto* v = Find(raw);
      return v && *v ? **v : Bad();
    }
    if (IsTruth(t)) { return Ex::Num(Truth(t)); }
    if (k == "negative-of") { return Math::Scale(Value(a[0]), -1); }
    if (k == "one-or-other") { return Value(a[Truth(a[0]) ? 1 : 2]); }
    if (k == "in-turn") { Value(a[0]); return Value(a[1]); }
    if (k == "value-before" || k == "value-after") {
      if (Key(a[0]) != "change-by") { return Bad(); }
      const Ex was = Value(Args(a[0])[1]);
      Do(a[0]);
      return k == "value-before" ? was : Value(Args(a[0])[1]);
    }
    if (k == "call") { return Call(a); }
    if (a.size() != 2) { return Bad(); }
    const Ex x = Value(a[0]), y = Value(a[1]);
    return bad ? Ex::Num(0) : Op(k, x, y);
  }
  //A whole number of the one size this function's numbers all have
  std::string size = "signed-64";
  bool Plain64(uint32_t type) const { return Key(type) == size; }
  static int BitsOf(const std::string& k) { return k == "signed-64" ? 64 : k == "signed-32" ? 32 : 0; }
  Ex Call(const std::vector<uint32_t>& a) {
    const std::string f = CodeLang::Raw(a[0]);
    std::vector<Ex> v;
    for (int i = 1; i < a.size(); i++) { v.push_back(Value(a[i])); }
    if (bad || !funcs.contains(f)) { return Bad(); }
    if (f == self) {
      if (deep != 1 || rec && recargs != v) { return Bad(); }
      rec = true;
      recargs = v;
      return Ex::Var("r");
    }
    return Body(f, v);
  }
  //What function f gives back for these
  Ex Body(const std::string& f, const std::vector<Ex>& v) {
    const std::vector<uint32_t> d = Args(funcs[f]), ps = Args(d[2]);
    if (deep > 6 || ps.size() != v.size() || !Plain64(d[1])) { return Bad(); }
    auto was = std::move(env);
    env.assign(1, {});
    for (int i = 0; i < ps.size(); i++) { if (!Plain64(Args(ps[i])[1])) { bad = true; } env[0][CodeLang::Raw(Args(ps[i])[0])] = v[i]; }
    deep++;
    if (!bad) { Do(d[3]); }
    deep--;
    env = std::move(was);
    const Ex out = back ? ret : Ex::Num(0);  //its end reached: 0 (Machine.h)
    back = false;
    return out;
  }

  /* Doing */
  void Set(uint32_t x, const Ex& v) {
    auto* p = CodeLang::Raw(x).empty() ? nullptr : Find(CodeLang::Raw(x));
    if (!p) { bad = true; return; }
    *p = v;
  }
  void Do(uint32_t t) {
    if (++work > MOST_WORK) { bad = true; }
    if (bad || back) { return; }
    const std::string k = Key(t);
    const std::vector<uint32_t> a = Args(t);
    if (k == "block-of") { env.push_back({}); for (uint32_t x : a) { Do(x); } env.pop_back(); }
    else if (k == "declare-all") { for (uint32_t x : a) { Do(x); } }
    else if (k == "declare") {
      if (!Plain64(a[1])) { bad = true; return; }
      const Ex v = a.size() > 2 ? Value(a[2]) : Ex::Num(0);
      env.back()[CodeLang::Raw(a[0])] = v;
    }
    else if (k == "set-to") { const Ex v = Value(a[1]); Set(a[0], v); }
    else if (k == "change-by") { const Ex v = Value(a[2]), x = Value(a[1]); if (!bad) { Set(a[1], Op(Key(a[0]), x, v)); } }
    else if (k == "if-then") { if (const bool so = Truth(a[0]); !bad && (so || a.size() > 2)) { Within(a[so ? 1 : 2]); } }
    else if (k == "while-loop" || k == "until-loop") { Loop(a[0], k == "until-loop", a[1], 0); }
    else if (k == "do-then-while") {
      std::map<std::string, int> ch;
      if (!Changed(a[0], ch)) { bad = true; return; }
      Within(a[0]);
      Loop(a[1], false, a[0], 0);
    }
    else if (k == "for-loop") { env.push_back({}); Do(a[0]); Loop(a[1], false, a[3], a[2]); env.pop_back(); }
    else if (k == "give-back") { ret = a.empty() ? Bad() : Value(a[0]); back = true; }
    else if (k == "do-nothing") {}
    else if (k == "show" || k == "stop-loop" || k == "next-round" || k == "match-on") { bad = true; }
    else { Value(t); }
  }
  void Within(uint32_t t) { env.push_back({}); Do(t); env.pop_back(); }

  //What's changed in t, how many times each; false if it leaves other than at its end
  static bool Changed(uint32_t t, std::map<std::string, int>& out) {
    const std::string k = Key(t);
    const std::vector<uint32_t> a = Args(t);
    if (k == "give-back" || k == "stop-loop" || k == "next-round") { return false; }
    if (k == "set-to") { out[CodeLang::Raw(a[0])]++; }
    if (k == "change-by") { out[CodeLang::Raw(a[1])]++; }
    for (uint32_t x : a) { if (!Changed(x, out)) { return false; } }
    return true;
  }
  //By what x goes up each round, where it's a step on its own at the top of the round
  static bool Steady(uint32_t t, const std::string& x, long long& d) {
    const std::string k = Key(t);
    const std::vector<uint32_t> a = Args(t);
    if (k == "block-of") { for (uint32_t y : a) { if (Steady(y, x, d)) { return true; } } return false; }
    if (k != "change-by" || CodeLang::Raw(a[1]) != x) { return false; }
    const std::string n = CodeLang::Raw(a[2]);
    if (n.empty() || !std::isdigit((unsigned char)n[0]) || n.size() > 9 || (Key(a[0]) != "sum-of" && Key(a[0]) != "difference-of")) { return false; }
    d = Key(a[0]) == "sum-of" ? std::stoll(n) : -std::stoll(n);
    return true;
  }
  /* What x is after k rounds, x0 before any, s after one if it was the letter s: found by its differences (a sum of the
     rounds' numbers), or as a power or a product, then shown by induction on k (Holds) */
  bool Closed(const Ex& s, const std::string& l, const Ex& x0, const std::string& k, Ex& out) {
    for (const std::string& o : Math::FreeLetters(s)) { if (opq.contains(o) && (Has(Ex::Var(o), l) || Has(Ex::Var(o), k))) { return false; } }
    if (!Small(s) || !Small(x0) || Raised(s, k) || Raised(s, l)) { return false; }
    const Ex a = Put(s, l, Ex::Num(0)), b = Math::Minus(Put(s, l, Ex::Num(1)), a), K = Ex::Var(k);
    if (Math::Add(Math::Mul(b, Ex::Var(l)), a) != s) { return false; }
    long long c;
    if (Has(b, k)) {  //times the round's own number: k + c, or c - k
      const Ex b0 = Put(b, k, Ex::Num(0));
      if (!Math::IsZero(a)) { return false; }
      if (b == Math::Add(b0, K)) { out = Math::Mul(x0, Op("product-from", b0, Math::AddN(b, -1))); }
      else if (b == Math::Minus(b0, K)) { out = Math::Mul(x0, Op("product-from", Math::AddN(b, 1), b0)); }
      else { return false; }
      return !bad && (Whole(b0, c) ? c > 0 : true);  //one more round is one more number in it: what product-from means
    }
    if (b == Ex::Num(1)) {
      std::vector<Ex> row;
      for (int i = 0; i <= 7; i++) { row.push_back(Put(a, k, Ex::Num(i))); }
      out = x0;
      Ex choose = K;  //k over i + 1
      for (int i = 0; i <= 6 && !std::ranges::all_of(row, Math::IsZero); i++) {
        out = Math::Add(out, Math::Mul(row[0], choose));
        for (int j = 0; j + 1 < row.size(); j++) { row[j] = Math::Minus(row[j + 1], row[j]); }
        row.pop_back();
        choose = Math::Scale(Math::Mul(choose, Math::AddN(K, -(i + 1))), Q(1, i + 2));
        if (!Small(out) || !std::ranges::all_of(row, Small)) { return false; }
      }
    }
    else if (Math::IsZero(b)) { out = Put(a, k, Math::AddN(K, -1)); }
    else if (Math::IsZero(a)) { if (b.op == "+" || !Math::Work(Ex::Op("·", {x0, Ex::Op("^", {b, K})}), out)) { return false; } }
    else if (Whole(b, c) && !Has(a, k)) {
      const Ex r = Math::Scale(a, Q(1, c - 1));
      if (!Math::Work(Ex::Op("+", {Ex::Op("·", {Math::Add(x0, r), Ex::Op("^", {b, K})}), Math::Scale(r, -1)}), out)) { return false; }
    }
    else { return false; }
    return Holds(out, s, l, x0, k) && !bad;
  }
  //Is l in a power's exponent in e (n to the power l)? Its differences never come to nothing
  static bool Raised(const Ex& e, const std::string& l) {
    if (e.op == "^" && e.a.size() == 2 && Math::FreeLetters(e.a[1]).contains(l)) { return true; }
    return std::ranges::any_of(e.a, [&](const Ex& x) { return Raised(x, l); });
  }
  bool Holds(const Ex& f, const Ex& s, const std::string& l, const Ex& x0, const std::string& k) {
    return Put(f, k, Ex::Num(0)) == x0 && Put(f, k, Math::AddN(Ex::Var(k), 1)) == Put(s, l, f);
  }
  void Loop(uint32_t q, bool until, uint32_t body, uint32_t step) {
    std::map<std::string, int> ch;
    if (bad || !Changed(body, ch) || (step && !Changed(step, ch))) { bad = true; return; }
    struct Var { Ex x0, next, form; std::string l; bool done = false; };
    std::map<std::string, Var> vs;
    const std::string k = "k" + std::to_string(made++);
    const Ex K = Ex::Var(k);
    least0.insert(k);
    for (auto& [n, times] : ch) {
      auto* p = Find(n);
      if (!p) { continue; }  //its own inside, or none: found out there
      if (!*p) { continue; }
      Var& v = vs[n];
      v.x0 = **p;
      v.l = "s" + std::to_string(made++);
      long long d = 0;
      if (times == 1 && (Steady(body, n, d) || (step && Steady(step, n, d)))) { v.done = true; v.form = Math::Add(v.x0, Math::Scale(K, d)); }
      *p = v.done ? v.form : Ex::Var(v.l);
    }
    bool zero = false, so = true;
    Ex e;
    if (!Compared(q, zero, e, so)) { bad = true; return; }
    if (until) { so = !so; }
    if (!zero && !so) { e = Less(e); so = true; }
    const size_t had = here.size();
    here.push_back({zero, e, so});
    Within(body);
    if (step) { Do(step); }
    here.resize(had);
    if (bad || back) { bad = true; return; }
    for (auto& [n, v] : vs) {
      const auto* p = Find(n);
      if (!*p) { bad = true; return; }
      v.next = **p;
      if (v.done && v.next != Put(v.form, k, Math::AddN(K, 1))) { bad = true; return; }
    }
    for (bool more = true; more;) {
      more = false;
      for (auto& [n, v] : vs) {
        if (v.done) { continue; }
        Ex s = v.next;
        bool ready = true;
        for (auto& [m, w] : vs) { if (&w != &v && Has(s, w.l)) { if (w.done) { s = Put(s, w.l, w.form); } else { ready = false; } } }
        if (ready && Closed(s, v.l, v.x0, k, v.form)) { v.done = more = true; }
        if (bad) { return; }
      }
    }
    for (auto& [n, v] : vs) { if (Has(e, v.l)) { if (!v.done) { bad = true; return; } e = Put(e, v.l, v.form); } }
    //how many rounds: e is a - b·k, and it goes on while e is at least 0 (or isn't 0)
    const Ex a = Put(e, k, Ex::Num(0));
    long long b, n;
    if (!Whole(Math::Minus(a, Put(e, k, Ex::Num(1))), b) || Math::Minus(a, Math::Scale(K, b)) != e) { bad = true; return; }
    Ex rounds = Ex::Num(0);
    if (zero && so) { if (b == 0 || Decide(true, a)) { bad = true; } }  //goes on while it's 0: once, or for ever
    else if (zero) {
      if (b != 1 && b != -1) { bad = true; return; }
      rounds = Math::Scale(a, b);
      if (!Decide(false, rounds)) { bad = true; }  //the wrong way: all round the numbers
    }
    else if (b <= 0) { if (Decide(false, a)) { bad = true; } }
    else if (b == 1) { rounds = Math::AddN(a, 1); if (!Decide(false, rounds)) { rounds = Ex::Num(0); } }
    else if (Whole(a, n)) { rounds = Ex::Num(n < 0 ? 0 : n / b + 1); }
    else { bad = true; }
    if (bad) { return; }
    for (auto& [m, v] : vs) { auto* p = Find(m); if (v.done) { *p = Put(v.form, k, rounds); } else { *p = std::nullopt; } }
    if (bad) { return; }
  }

  /* Said */
  uint32_t TermOf(const Ex& e) {
    const std::set<std::string> ls = Math::FreeLetters(e);
    if (ls.size() == 1) {  //one letter, whole powers: a product where it can be
      std::vector<Q> c;
      bool ok = true;
      for (const Ex& t : Math::Summands(e)) {
        Ex r;
        const Q m = Math::MultOf(t, &r);
        std::vector<Ex> fs;
        Math::Factors(r, fs);
        int n = 0;
        for (const Ex& f : fs) {
          long long p;
          if (f.IsVar()) { n++; } else if (f.op == "^" && f.a[0].IsVar() && Whole(f.a[1], p) && p > 0 && p < 9) { n += p; } else if (!Lit(f)) { ok = false; }
        }
        c.resize(std::max<size_t>(c.size(), n + 1), Q(0));
        c[n] = c[n] + m;
      }
      if (ok) { return PolyTerm(c, Letter(*ls.begin())); }
    }
    std::vector<std::pair<Q, std::vector<uint32_t>>> ts;  //the letters first, a number alone last
    long long den = 1;
    Q alone = 0;
    for (const Ex& t : Math::Summands(e)) {
      Ex r;
      const Q m = Math::MultOf(t, &r);
      den = std::lcm(den, m.d);
      if (Lit(r)) { alone = alone + m; continue; }
      std::vector<Ex> fs;
      Math::Factors(r, fs);
      std::vector<uint32_t> p;
      for (const Ex& f : fs) {
        long long n = 1;
        const bool times = f.op == "^" && Whole(f.a[1], n) && n > 0 && n < 5;
        uint32_t x = f.IsVar() ? Letter(f.name) : f.op == "^" ? times ? TermOf(f.a[0]) : Two("power-of", TermOf(f.a[0]), TermOf(f.a[1])) : 0;
        if (!x) { bad = true; return Num(0); }
        for (int i = 0; i < (times ? n : 1); i++) { p.push_back(x); }
      }
      ts.push_back({m, p});
    }
    std::ranges::stable_sort(ts, [](const auto& a, const auto& b) { return a.first.n > 0 && b.first.n < 0; });  //b - a, not -a + b
    uint32_t out = 0;
    for (auto& [m, p] : ts) {
      const long long n = m.n * (den / m.d), size = n < 0 && out ? -n : n;
      uint32_t t = size == 1 || size == -1 ? 0 : Num(size);
      for (uint32_t x : p) { t = t ? Two("product-of", t, x) : x; }
      if (size == -1) { t = MkApp(C("negative-of"), {t}); }
      out = out ? Two(n < 0 ? "difference-of" : "sum-of", out, t) : t;
    }
    if (const long long n = alone.n * (den / alone.d); n || !out) { out = !out ? Num(n) : Two(n < 0 ? "difference-of" : "sum-of", out, Num(n < 0 ? -n : n)); }
    return den == 1 ? out : Two("quotient-of", out, Num(den));
  }
  uint32_t Letter(const std::string& l) {
    if (auto it = names.find(l); it != names.end()) { return it->second; }
    if (auto it = opq.find(l); it != opq.end()) { const Opaque o = it->second; return Two(o.key.c_str(), TermOf(o.a), TermOf(o.b)); }
    bad = true;
    return Num(0);
  }
  //n is at least 2, a is more than b: what's added on one side, what's taken away on the other
  uint32_t TermOf(const Fact& f) {
    Ex e = f.zero || f.so ? f.e : Less(f.e);
    Ex l = Ex::Num(0), r = Ex::Num(0);
    for (const Ex& t : Math::Summands(e)) { if (Lit(t)) { continue; } if (Math::MultOf(t).n > 0) { l = Math::Add(l, t); } else { r = Math::Minus(r, t); } }
    long long c = Math::WholeOf(e);
    const bool turned = Math::IsZero(l);  //2 - n: n is at most 2
    if (turned || (Math::IsZero(r) && f.zero)) { if (turned) { std::swap(l, r); } else { c = -c; } return Two(f.zero ? f.so ? "equal-to" : "unequal-to" : "at-most", TermOf(l), Num(c)); }
    if (Math::IsZero(r)) { return Two("at-least", TermOf(l), Num(-c)); }
    if (f.zero) { return Two(f.so ? "equal-to" : "unequal-to", TermOf(l), TermOf(Math::AddN(r, -c))); }
    const bool first = *Math::FreeLetters(l).begin() < *Math::FreeLetters(r).begin();  //the parameter that comes first is said first
    if (c == -1) { return first ? Two("more-than", TermOf(l), TermOf(r)) : Two("less-than", TermOf(r), TermOf(l)); }
    return first ? Two("at-least", TermOf(l), TermOf(Math::AddN(r, -c))) : Two("at-most", TermOf(r), TermOf(Math::AddN(l, c)));
  }

  /* Trying a claim: its value for these numbers, none where it says nothing of them */
  static std::optional<I> Num1(uint32_t t, const std::map<std::string, long long>& at) {
    const std::string raw = CodeLang::Raw(t), k = Key(t);
    const std::vector<uint32_t> a = Args(t);
    if (!raw.empty()) { return std::isdigit((unsigned char)raw[0]) ? I(std::stoll(raw)) : I(at.at(raw)); }
    const auto x = Num1(a[0], at), y = a.size() > 1 ? Num1(a[1], at) : std::optional<I>(0);
    if (!x || !y) { return std::nullopt; }
    const I p = *x, q = *y;
    if (k == "negative-of") { return -p; }
    if (k == "sum-of") { return p + q; }
    if (k == "difference-of") { return p - q; }
    if (k == "product-of") { return p * q; }
    if (k == "quotient-of" || k == "remainder-of") { if (!q) { return std::nullopt; } return k == "quotient-of" ? p / q : p % q; }
    if (k == "bits-in-both") { return p & q; }
    if (k == "bits-in-either") { return p | q; }
    if (k == "bits-in-one") { return p ^ q; }
    if (k == "power-of" || k == "product-from") {
      I v = 1;
      if (k == "power-of" && q < 0) { return std::nullopt; }
      for (I i = k == "power-of" ? 1 : p; i <= q; i++) {
        v *= k == "power-of" ? p : i;
        if (v > I(1) << 62 || v < -(I(1) << 62) || i > 100000) { return std::nullopt; }  //past what the machine's numbers hold
      }
      return v;
    }
    if (k == "equal-to") { return p == q; }
    if (k == "unequal-to") { return p != q; }
    if (k == "less-than") { return p < q; }
    if (k == "more-than") { return p > q; }
    if (k == "at-most") { return p <= q; }
    if (k == "at-least") { return p >= q; }
    if (k == "both-true") { return p && q; }
    return std::nullopt;
  }
  static std::optional<I> Claimed(uint32_t claim, const std::map<std::string, long long>& at) {
    for (uint32_t c : Args(claim)) {
      const std::string k = Key(c);
      if (k == "gives-when") { const auto q = Num1(Args(c)[1], at); if (!q) { return std::nullopt; } if (*q) { return Num1(Args(c)[0], at); } }
      else if (c != Args(claim)[0] || Args(claim).size() == 1) { return Num1(k == "gives-otherwise" ? Args(c)[0] : c, at); }
    }
    return std::nullopt;
  }

  //Every way through function f
  std::vector<Leaf> Ways(const std::string& f, const std::vector<Ex>& ps) {
    std::vector<Leaf> out;
    for (dec.clear(); out.size() < 24;) {
      at = 0;
      bad = back = rec = false;
      facts.clear(); here.clear(); env.clear();
      Leaf l;
      l.v = Body(f, ps);
      l.ok = !bad;
      l.rec = rec;
      l.facts = facts;
      out.push_back(l);
      dec.resize(at);
      while (!dec.empty() && !dec.back()) { dec.pop_back(); }
      if (dec.empty()) { return out; }
      dec.back() = false;
    }
    return {};
  }
  //f calls itself with one parameter one less, down to a start: its rounds are the calls
  bool Recursion(std::vector<Leaf>& ls, const std::vector<Ex>& ps) {
    if (ls.size() != 2 || !ls[0].ok || !ls[1].ok || ls[0].rec == ls[1].rec) { return false; }
    const Leaf r = ls[ls[1].rec], b = ls[!ls[1].rec];
    int j = -1;
    for (int i = 0; i < ps.size(); i++) { if (recargs[i] == ps[i]) { continue; } if (j >= 0 || recargs[i] != Math::AddN(ps[i], -1)) { return false; } j = i; }
    if (j < 0 || r.facts.size() != 1) { return false; }
    const Fact f = r.facts[0];
    const Ex e = f.zero || f.so ? f.e : Less(f.e);
    long long c;
    if ((f.zero && f.so) || !Whole(Math::Minus(ps[j], f.zero && Math::MultOf(Math::Summands(e)[0]).n < 0 ? Math::Scale(e, -1) : e), c)) { return false; }  //p - c isn't 0, or is at least 0
    const long long start = f.zero ? c : c - 1;
    const std::string p = ps[j].name, k = "k" + std::to_string(made++);
    Ex form;
    if (!Closed(Put(r.v, p, Math::AddN(Ex::Var(k), start + 1)), "r", Put(b.v, p, Ex::Num(start)), k, form) || bad) { return false; }
    form = Put(form, k, Math::AddN(ps[j], -start));
    const Ex from = Math::AddN(ps[j], -start);
    ls = {{.facts = {{false, from, true}}, .ok = true, .v = form}, {.facts = {{false, from, false}}, .ok = !f.zero, .v = b.v}};  //below the start, a call that waits for exactly it never comes back
    return true;
  }
  static bool Same(const Fact& a, const Fact& b) { return a.zero == b.zero && a.e == b.e && a.so == b.so; }
  //What function f gives back: gives(call(f, n), cases...), 0 if it isn't found, or says no more than its one step does
  uint32_t Gives(const std::string& f, const std::function<std::optional<long long>(const std::vector<long long>&)>& run) {
    const std::vector<uint32_t> d = Args(funcs[f]), body = Args(d[3]);
    std::map<std::string, int> none;
    opq.clear(); names.clear(); least0.clear();
    self = f;
    size = Key(d[1]);
    if (!BitsOf(size)) { return 0; }
    last = 0;
    deep = work = 0;
    std::vector<Ex> ps;
    std::vector<uint32_t> args = {d[0]};
    for (uint32_t p : Args(d[2])) {
      const std::string l = "p" + std::to_string(ps.size());
      names[l] = Args(p)[0];
      args.push_back(Args(p)[0]);
      ps.push_back(Ex::Var(l));
    }
    if (body.empty() || ps.size() > 3 || !Plain64(d[1])) { return 0; }
    if (body.size() == 1 && Key(body[0]) == "give-back" && TermStr(body[0]).find(TermStr(C("call"))) == std::string::npos) { return 0; }
    std::vector<Leaf> ls = Ways(f, ps);
    bad = false;
    if (std::ranges::any_of(ls, [](const Leaf& l) { return l.rec; }) && !Recursion(ls, ps)) { return 0; }
    for (int i = 0; i + 1 < ls.size(); i++) {  //the same either way: it doesn't matter which
      Leaf &a = ls[i], &b = ls[i + 1];
      if (!a.ok || !b.ok || a.v != b.v || a.facts.size() != b.facts.size() || a.facts.empty()) { continue; }
      bool same = a.facts.back().zero == b.facts.back().zero && a.facts.back().e == b.facts.back().e;
      for (int j = 0; j + 1 < a.facts.size(); j++) { same &= Same(a.facts[j], b.facts[j]); }
      if (!same) { continue; }
      a.facts.pop_back();
      ls.erase(ls.begin() + i + 1);
      i = -1;
    }
    const bool all = std::ranges::all_of(ls, [](const Leaf& l) { return l.ok; });
    while (all && ls.size() > 1 && ls[ls.size() - 2].v == ls.back().v) { ls.erase(ls.end() - 2); }  //otherwise covers it
    std::vector<uint32_t> cs = {MkApp(C("call"), args)};
    for (int i = 0; i < ls.size(); i++) {
      if (!ls[i].ok) { continue; }
      uint32_t q = 0;
      for (const Fact& x : ls[i].facts) { if (x.so || !all) { const uint32_t t = TermOf(x); q = q ? Two("both-true", q, t) : t; } }
      const uint32_t v = TermOf(ls[i].v);
      if (all && i + 1 == ls.size()) { q = 0; }
      cs.push_back(q ? Two("gives-when", v, q) : ls.size() > 1 ? MkApp(C("gives-otherwise"), {v}) : v);
    }
    if (bad || cs.size() < 2 || cs.size() > 6) { return 0; }
    const uint32_t claim = last = MkApp(C("gives"), cs);
    if (Size(claim) > LONGEST) { last = 0; return 0; }
    //tried on small numbers: one that comes out otherwise, and nothing's said
    const std::vector<long long> tries = ps.size() < 2 ? std::vector<long long>{-7, -2, -1, 0, 1, 2, 3, 4, 5, 8, 13} : ps.size() == 2 ? std::vector<long long>{-3, -1, 0, 1, 2, 5} : std::vector<long long>{-2, 0, 1, 3};
    std::vector<int> ix(ps.size(), 0);
    for (bool more = true; more;) {
      std::map<std::string, long long> at;
      std::vector<long long> v;
      for (int i = 0; i < ps.size(); i++) { v.push_back(tries[ix[i]]); at[CodeLang::Raw(args[i + 1])] = v.back(); }
      if (const auto want = Claimed(claim, at)) { const auto got = run(v); if (!got || *got != *want) { return 0; } }
      more = false;
      for (int& i : ix) { if (++i < tries.size()) { more = true; break; } i = 0; }
    }
    return claim;
  }
  static constexpr int LONGEST = 60;  //concepts, names and numbers in a claim: past that it explains nothing
  static int Size(uint32_t t) { int n = 1; for (uint32_t a : Args(t)) { n += Size(a); } return n; }
  //Is there arithmetic in it, that could go past what the machine's numbers hold?
  static bool Grows(uint32_t t) {
    static const std::set<std::string> G = {"sum-of", "difference-of", "product-of", "power-of", "product-from"};
    if (G.contains(Key(t))) { return true; }
    for (uint32_t a : Args(t)) { if (Grows(a)) { return true; } }
    return false;
  }
};
