#pragma once
#include <optional>
#include "Code.h"
#include "Does.h"

/******************** PROGRAMS WHOSE NAMES HOLD ANYTHING ***********************/
/* A program's meaning (Code.h) made into instructions of the machine for values that know their kind (Values.h), as Program.h
   does for the one whose kinds are told beforehand. Which of the two is for a language is the tree's: its dynamic typing.
   What differs between such languages is in their rows' concepts (open-sum-of, loose-sum-of), their rules (names are a
   block's, or a function's by being set there) and their library: what each built-in thing is called, and what's said when
   something goes wrong (Data/code/<language> library.txt)
     CAUGHT  a variable a function inside uses is kept in a cell both hold. Which are is only known once those are read: so
             each use of a variable is remembered, and put right when its function ends (Seal) */

#define LOOSE_DOINGS(X) \
  X(Whole, "whole-program") X(Block, "block-of") X(Nothing, "do-nothing") X(Declare, "declare") X(DeclareAll, "declare-all") X(DeclareHoisted, "declare-for-function") \
  X(Define, "define-function") X(DefineGen, "define-generator") X(DefineKind, "define-class") X(Under, "under-kinds") X(KindValue, "class-of") \
  X(Method, "method-of") X(GenMethod, "generating-method") X(StillMethod, "kinds-method") X(GivenMethod, "kind-given-method") X(KindsMember, "kinds-member") X(ReadBy, "read-by") X(SetBy, "set-by") X(MemberStarts, "member-starts") \
  X(Param, "parameter") X(RestParam, "rest-parameter") X(NamedRest, "named-rest-parameter") X(NamedFrom, "named-from-here") X(FunctionOf, "function-of") X(OwnFunction, "own-function-of") X(OwnGen, "own-generator-of") \
  X(NamesOfAll, "names-of-all") X(NamesRound, "names-from-round") X(UseModules, "use-modules") X(UseFrom, "use-from-module") X(KnownAs, "known-as") \
  X(If, "if-then") X(While, "while-loop") X(Until, "until-loop") X(For, "for-loop") X(DoWhile, "do-then-while") X(ForEach, "for-each") X(ForNames, "for-each-name") X(Unless, "unless-stopped") \
  X(Break, "stop-loop") X(BreakNamed, "stop-loop-named") X(Continue, "next-round") X(ContinueNamed, "next-round-of") X(LoopNamed, "loop-named") X(Choose, "choose-by-value") X(FromHere, "from-here") X(FromOther, "from-here-otherwise") X(StopChoose, "stop-choosing") \
  X(Return, "give-back") X(Throw, "throw-error") X(Again, "throw-again") X(Try, "try-and-catch") X(Caught_, "when-caught") X(KindCaught, "when-kind-caught") X(AllWent, "when-all-went") X(Finally, "finally-do") X(HasToBe, "has-to-be-so") \
  X(Give, "give-out") X(GiveAll, "give-out-all") X(Take, "take-away") X(Set, "set-to") X(SetEach, "set-each-to") X(Change, "change-by") X(Before, "value-before") X(After, "value-after") \
  X(Show, "show") X(CallOf, "call") X(CallIf, "call-if-there") X(StartAbove, "start-above") X(CallAbove, "call-above") X(New, "make-new") X(NothingFrom, "nothing-from") X(InTurn, "in-turn") X(OneOr, "one-or-other") \
  X(And, "both-true") X(Or, "either-true") X(IfNothing, "or-if-nothing") X(Not, "not-true") X(Always, "always-true") X(Never, "never-true") X(Nowhere, "nowhere") X(This, "this-thing") X(AnyKind, "any-kind") X(Constant, "constant") X(SaidToBe, "said-to-be") \
  X(Element, "element-of") X(ElementIf, "element-if-there") X(MemberOf, "member-of") X(MemberIf, "member-if-there") X(Slice, "slice-of") X(Compared, "compared-in-turn") \
  X(ListOf, "list-of") X(FixedOf, "fixed-list-of") X(SetOf_, "set-of") X(MapOf, "map-of") X(ObjectOf, "object-of") X(NamedPair, "named-pair") X(PairOf, "pair-of") X(AllOf_, "all-of") X(LeftOut, "left-out") X(CountUp, "loose-count-up") X(NamedKind, "named-class-of") X(AllNamed, "all-named-of") X(GivenAs, "given-as") X(OrElse, "or-else") \
  X(ListThrough, "list-through") X(MapThrough, "map-through") X(SetThrough, "set-through") X(GenThrough, "generator-through") X(Going_, "going-through") X(WhereSo, "where-so") \
  X(Woven, "woven-text") X(ShownCode, "shown-as-code") X(TextOf, "text-made-of") X(ByForm, "by-form") X(Together, "texts-together") X(SortName, "name-of-sort") X(MadeBy, "is-made-by") X(NameIn, "has-name-in") X(Joined_, "joined-texts") \
  X(Name, "") X(Number, "") X(TextIs, "") X(None, "")

struct ToValues {
  enum class Do {
    #define X(id, key) id,
    LOOSE_DOINGS(X)
    #undef X
  };
  //What two values come to, and one, by concept. The shared ones as numbers without end
  static const std::map<std::string, int>& Bins() {
    using namespace dyn;
    static const std::map<std::string, int> m = {
      {"sum-of", B_ADD}, {"difference-of", B_SUB}, {"product-of", B_MUL}, {"remainder-of", B_MOD}, {"equal-to", B_EQ}, {"unequal-to", B_NE}, {"less-than", B_LT}, {"more-than", B_GT}, {"at-most", B_LE}, {"at-least", B_GE},
      {"open-sum-of", B_ADD}, {"open-difference-of", B_SUB}, {"open-product-of", B_MUL}, {"true-quotient-of", B_DIV}, {"quotient-down", B_FLOOR}, {"remainder-down", B_MOD}, {"open-power-of", B_POW}, {"matrix-product-of", B_MATMUL},
      {"open-bits-in-either", B_OR}, {"open-bits-in-one", B_XOR}, {"open-bits-in-both", B_AND}, {"open-bits-moved-up", B_SHL}, {"open-bits-moved-down", B_SHR},
      {"open-equal-to", B_EQ}, {"open-unequal-to", B_NE}, {"open-less-than", B_LT}, {"open-more-than", B_GT}, {"open-at-most", B_LE}, {"open-at-least", B_GE},
      {"is-one-of", B_IN}, {"is-none-of", B_NIN}, {"is-the-same-as", B_SAME}, {"is-not-the-same-as", B_NSAME},
      {"loose-sum-of", B_LADD}, {"loose-difference-of", B_LSUB}, {"loose-product-of", B_LMUL}, {"loose-quotient-of", B_LDIV}, {"loose-remainder-of", B_LMOD}, {"loose-power-of", B_LPOW},
      {"loose-bits-in-either", B_LOR}, {"loose-bits-in-one", B_LXOR}, {"loose-bits-in-both", B_LAND}, {"loose-bits-moved-up", B_LSHL}, {"loose-bits-moved-down", B_LSHR}, {"loose-bits-moved-down-unsigned", B_LUSHR},
      {"strictly-equal-to", B_LEQ}, {"strictly-unequal-to", B_LNE}, {"loosely-equal-to", B_LLIKE}, {"loosely-unequal-to", B_LUNLIKE}, {"loose-less-than", B_LLT}, {"loose-more-than", B_LGT}, {"loose-at-most", B_LLE}, {"loose-at-least", B_LGE},
      {"has-name-in", B_LIN}};
    return m;
  }
  static const std::map<std::string, int>& Uns() {
    using namespace dyn;
    static const std::map<std::string, int> m = {{"negative-of", U_NEG}, {"open-negative-of", U_NEG}, {"open-positive-of", U_POS}, {"open-bits-flipped", U_FLIP}, {"loose-negative-of", U_LNEG}, {"loose-number-of", U_LPOS}, {"loose-bits-flipped", U_LFLIP}};
    return m;
  }

  struct Var {
    std::string name;
    int slot = 0;
    bool caught = false, fixed = false, param = false;
    std::vector<int> uses, fresh, again;  //LOAD and STORE; where it starts (CLEAR); where a round's own copy is made
  };
  struct Ctx {  //what a jump out has to go through
    enum { LOOP, CHOICE, TRYING, FINAL } k = LOOP;
    std::string name;
    bool walks = false;                   //something gone through is on the stack
    std::vector<int> outs, nexts;
    uint32_t fin = 0;
    std::vector<int> handling;
  };
  struct Fn {
    dyn::Proto p;
    Fn* up = nullptr;
    std::vector<std::unique_ptr<Var>> vars;
    std::vector<std::map<std::string, Var*>> scopes;
    std::map<std::string, int> caught;
    std::vector<std::string> caughtnames;
    std::set<std::string> all, round;     //names told to be everyone's, or from round it
    std::vector<Ctx> ctx;
    std::vector<int> handling;            //slots of errors being seen to
    std::map<std::string, int>* kind = nullptr;  //the names of the kind being told, and
    int kindslot = -1;                    //where it is
    std::string fields;                   //JavaScript: what sets a new thing's members, "" none
    std::string first;                    //the first parameter: the object a method is given
  };

  const Program& prog;
  CodeLang& lang;
  bool blocks, given, decimals;           //names are a block's; a method is given its object; every number is a decimal
  dyn::Code code;
  dyn::Names names;
  std::string err;
  std::vector<int> lines;
  std::unordered_map<uint32_t, Do> does;
  std::unordered_map<uint32_t, int> bins, uns;
  std::map<std::pair<int, uint32_t>, int> met;
  std::map<std::string, int> nameat;
  std::map<std::pair<int, std::string>, int> constat;
  std::vector<std::unique_ptr<Fn>> fns;
  Fn* f = nullptr;
  int item = 0, line = 0, kindsmade = 0;

  static bool Loose(uint32_t node) { return CORE(dynamic_typing) && CodeLang::Fact(node, CORE(typing)) == CORE(dynamic_typing); }

  ToValues(const Program& p, CodeLang& l) : prog(p), lang(l) {
    blocks = l.rules.contains("names are a block's");
    given = l.rules.contains("a method is given its object");
    #define X(id, key) if (const uint32_t c = key[0] ? CodeLang::Concept(key) : 0) { does[c] = Do::id; }
    LOOSE_DOINGS(X)
    #undef X
    for (const auto& [k, v] : Bins()) { bins[CodeLang::Concept(k)] = v; }
    for (const auto& [k, v] : Uns()) { uns[CodeLang::Concept(k)] = v; }
    names = NamesOf(l);
    decimals = names.decimals;
  }

  /******************** WHAT THINGS ARE CALLED ***********************/
  /* A line of the library: function len = how-many-in; method text, list upper = in-capitals; property list length = ...;
     constant Math.PI = 3.14; kind ValueError under Exception; kind list of list by list-from; error no such name =
     NameError: name '%1' is not defined; role text = __str__; module math; calls 1000; heeds value-for 1: no more
     than so many of what it's given */
  static dyn::Names NamesOf(const CodeLang& l) {
    dyn::Names n;
    n.decimals = l.rules.contains("every number is a decimal");
    n.units = l.rules.contains("letters are counted in 16 bits");
    n.lenient = l.rules.contains("what isn't there is undefined");
    n.laid = l.rules.contains("values are shown laid out");
    n.first = l.rules.contains("whole-numbered names come first");
    n.empty = l.rules.contains("what's empty isn't so");
    const auto it = l.libs.find("");
    if (it == l.libs.end()) { return n; }
    for (const std::string& line : it->second) {
      const size_t sp = line.find(' '), eq = line.find(" = ");
      const std::string what = line.substr(0, sp), rest = sp == std::string::npos ? "" : line.substr(sp + 1), left = eq == std::string::npos ? rest : line.substr(sp + 1, eq - sp - 1), right = eq == std::string::npos ? "" : line.substr(eq + 3);
      if (what == "function") { n.functions[left] = right; }
      else if (what == "constant") { n.constants[left] = right; }
      else if (what == "role") { n.roles[left] = right; }
      else if (what == "module") { n.modules.insert(left); }
      else if (what == "heeds") { n.heeds[rest.substr(0, rest.find(' '))] = std::atoi(rest.substr(rest.rfind(' ') + 1).c_str()); }
      else if (what == "calls") { n.calls = std::atoi(rest.c_str()); }
      else if (what == "error") { const size_t c = right.find(": "); n.errors[left] = {right.substr(0, c), c == std::string::npos ? "" : right.substr(c + 2)}; }
      else if (what == "method" || what == "property") {
        const size_t w = left.rfind(' ');
        std::stringstream ks(left.substr(0, w));
        for (std::string k; std::getline(ks, k, ',');) { (what == "method" ? n.methods : n.properties)[CodeLang::Trim(k)][left.substr(w + 1)] = right; }
      }
      else if (what == "kind") {
        dyn::Names::Kind k;
        std::stringstream w(rest);
        w >> k.name;
        for (std::string x; w >> x;) { std::string v; w >> v; if (x == "under") { k.above = v; } if (x == "by") { k.made = v; } if (x == "of") { std::ranges::replace(v, '-', ' '); k.holds = v; } }
        n.kinds.push_back(k);
      }
    }
    return n;
  }

  /* A library's doings by their concept: len(xs) => how-many-in(xs), xs.append(v) => add-last(xs, v), where can has a way to
     say it and the word can mean nothing else: no name of the program's own, and of whatever kind xs is, the same. Dressed: back */
  static std::string Key(uint32_t t) { const Term x = terms.Get(CodeLang::HeadOf(t)); return x.k == TK::Sym && x.s ? tree.Name(tree.senses[x.s].node) : ""; }  //the concept at its head, "" for a name or a number
  static uint32_t Plain(uint32_t t, const dyn::Names& n, const std::function<bool(uint32_t, bool)>& can) {
    std::set<std::string> own;
    std::function<void(uint32_t)> told = [&](uint32_t x) {  //every name something is called in it
      const std::vector<uint32_t> a = Args(x);
      static const std::set<std::string> naming = {"define-function", "define-generator", "define-class", "declare", "declare-for-function", "parameter", "rest-parameter", "set-to", "method-of", "generating-method", "kinds-method", "kinds-member", "kind-given-method", "read-by", "set-by", "member-starts", "named-pair", "known-as", "for-each", "going-through", "when-kind-caught", "when-caught"};
      if (!a.empty() && naming.contains(Key(x))) { std::function<void(uint32_t)> all = [&](uint32_t y) { if (const std::string r = Raw(y); !r.empty()) { own.insert(r); } if (!Args(y).empty() && Key(y) != "member-of" && Key(y) != "call") { for (uint32_t z : Args(y)) { all(z); } } else if (Key(y) == "member-of") { own.insert(Raw(Args(y)[1])); } }; all(Key(x) == "when-kind-caught" ? a[1] : a[0]); }
      if (Key(x) == "use-from-module") { for (size_t i = 1; i < a.size(); i++) { own.insert(Raw(a[i])); } }
      for (uint32_t y : a) { told(y); }
    };
    told(t);
    bool value = false;  //whether what it gives is used
    //What gives yes or no by itself; anything else asked about only counts as it
    std::function<bool(uint32_t)> truth = [&](uint32_t x) -> bool {
      const std::string k = Key(x);
      const std::vector<uint32_t> a = Args(x);
      if (k == "either-true" || k == "both-true") { return truth(a[0]) && truth(a[1]); }
      for (const char* e : {"equal-to", "less-than", "more-than", "at-most", "at-least"}) { if (k.ends_with(e)) { return true; } }
      static const std::set<std::string> all = {"always-true", "never-true", "not-true", "is-so", "is-one-of", "is-none-of", "is-the-same-as", "is-not-the-same-as", "has-name-in", "is-made-by", "compared-in-turn"};
      return all.contains(k);
    };
    auto told1 = [](const std::string& k) { return k.starts_with("declare") || k.starts_with("define-") || k.starts_with("use-") || k == "read-by" || k == "set-by" || k == "kinds-method" || k == "kind-given-method"; };  //no doing: never alone under an if
    const uint32_t so = CodeLang::Concept("is-so"), first = CodeLang::Concept("first-that-is-so"), second = CodeLang::Concept("second-if-first-is-so");
    std::function<uint32_t(uint32_t)> asked = [&](uint32_t x) -> uint32_t {  //where a yes or no is wanted
      const std::string k = Key(x);
      std::vector<uint32_t> a = Args(x);
      if (x == first || x == second || a.empty()) { return truth(x) ? x : MkApp(so, {x}); }
      if (k == "either-true" || k == "both-true" || k == "first-that-is-so" || k == "second-if-first-is-so") { return MkApp(CodeLang::Concept(k == "either-true" || k == "first-that-is-so" ? "either-true" : "both-true"), {asked(a[0]), asked(a[1])}); }
      return truth(x) ? x : MkApp(so, {x});
    };
    auto known = [&](const std::string& d, const std::vector<uint32_t>& a) { const uint32_t c = CodeLang::Concept(d), y = c ? MkApp(c, a) : 0; return y && can(y, value) ? y : 0; };
    std::function<uint32_t(uint32_t)> go = [&](uint32_t x) -> uint32_t {
      std::vector<uint32_t> a = Args(x);
      if (a.empty()) { return x; }
      const std::string h = Key(x);
      const bool was = value, group = h == "block-of" || h == "whole-program" || h == "choose-by-value" || h == "loop-named" || Bodied(x);
      const int used = h == "for-loop" ? 1 : h == "for-each" || h == "for-each-name" ? 1 : h == "if-then" || h == "while-loop" || h == "until-loop" || h == "choose-by-value" ? 0 : -1;  //which of a group's parts is a value
      for (int i = 0; i < a.size(); i++) { value = !group || i == used; a[i] = go(a[i]); }
      value = was;
      if (Bodied(x)) { for (uint32_t& y : a) { if (Key(y) == "block-of" && Args(y).size() == 1 && !told1(Key(Args(y)[0]))) { y = Args(y)[0]; } } }  //a block of one thing is that thing
      if (h == "if-then" || h == "while-loop" || h == "until-loop" || h == "one-or-other" || h == "not-true" || h == "where-so" || h == "has-to-be-so") { a[0] = asked(a[0]); }
      if ((h == "for-loop" || h == "do-then-while") && a.size() > 1) { a[1] = asked(a[1]); }
      if ((h == "either-true" || h == "both-true") && a.size() == 2 && !(truth(a[0]) && truth(a[1]))) { return MkApp(h == "either-true" ? first : second, a); }
      const uint32_t same = MkApp(terms.Get(x).args[0], a);
      if (Key(x) != "call" || std::ranges::any_of(a, [](uint32_t y) { return Key(y) == "given-as" || Key(y) == "all-of" || Key(y) == "all-named-of"; })) { return same; }
      std::string f = Raw(a[0]);
      if (Key(a[0]) == "member-of") {
        const std::vector<uint32_t> m = Args(a[0]);
        const std::string w = Raw(m[1]);
        f = Raw(m[0]).empty() ? "" : Raw(m[0]) + "." + w;
        if (!n.functions.contains(f) || own.contains(Raw(m[0]))) {  //xs.append(v)
          std::set<std::string> does;
          for (const auto& [k, by] : n.methods) { if (const auto it = by.find(w); it != by.end()) { does.insert(it->second); } }
          a[0] = m[0];
          const uint32_t c = does.size() == 1 && !own.contains(w) ? known(*does.begin(), a) : 0;
          return c ? c : same;
        }
      }
      const auto it = n.functions.find(f);
      std::string d = it == n.functions.end() ? "" : it->second;
      if (d.empty()) { for (const auto& k : n.kinds) { if (k.name == f) { d = k.made; } } }
      const uint32_t c = d.empty() || own.contains(f) ? 0 : known(d, {a.begin() + 1, a.end()});
      return c ? c : same;
    };
    return go(t);
  }
  //What has something done in it
  static bool Bodied(uint32_t t) {
    static const std::set<std::string> all = {"define-function", "define-generator", "method-of", "generating-method", "kinds-method", "kind-given-method", "read-by", "set-by", "function-of", "own-function-of", "own-generator-of", "define-class", "if-then", "while-loop", "until-loop", "for-loop", "for-each", "for-each-name", "do-then-while", "try-and-catch", "when-caught", "when-kind-caught", "when-all-went", "finally-do", "unless-stopped"};
    return all.contains(Key(t));
  }
  static uint32_t Dressed(uint32_t t, const dyn::Names& n, const std::set<uint32_t>& can, const std::function<bool(uint32_t)>& said) {
    std::vector<uint32_t> a = Args(t);
    const std::string d = Key(t);
    for (uint32_t& y : a) { y = Dressed(y, n, can, said); }
    const uint32_t h = terms.Get(t).k == TK::App ? terms.Get(t).args[0] : t;
    if (!a.empty() && Bodied(t) && !said(MkApp(h, a))) {  //its one thing in a block, where there has to be one
      std::vector<uint32_t> b = a;
      for (uint32_t& y : b) { if (y == b.back() && Key(y) != "block-of") { y = MkApp(CodeLang::Concept("block-of"), {y}); } }
      if (said(MkApp(h, b))) { a = b; }
    }
    if (d == "is-so" && a.size() == 1 && !can.contains(h)) { return a[0]; }
    if (d == "first-that-is-so") { return MkApp(CodeLang::Concept("either-true"), a); }
    if (d == "second-if-first-is-so") { return MkApp(CodeLang::Concept("both-true"), a); }
    if (terms.Get(t).k != TK::App || can.contains(h) || !CodeLang::Raw(h).empty()) { return a.empty() ? t : MkApp(h, a); }
    auto name = [](const std::string& s) { return MkSym(syms.Get(s)); };
    auto dotted = [&](const std::string& s) { const size_t p = s.find('.'); return p == std::string::npos ? name(s) : MkApp(CodeLang::Concept("member-of"), {name(s.substr(0, p)), name(s.substr(p + 1))}); };
    const uint32_t call = CodeLang::Concept("call");
    auto of = [&](uint32_t f, size_t from) { std::vector<uint32_t> b{f}; b.insert(b.end(), a.begin() + from, a.end()); return MkApp(call, b); };
    std::string best;
    for (const auto& [w, does] : n.functions) { if (does == d && (best.empty() || w.size() < best.size())) { best = w; } }
    if (best.empty()) { for (const auto& k : n.kinds) { if (k.made == d) { best = k.name; } } }
    if (const Term x = terms.Get(h); best.empty() && x.s) {  //show: its narrower one, show-line
      for (const auto& [w, does] : n.functions) { const uint32_t c = CodeLang::Concept(does); if (c && tree.IsAnc(tree.senses[terms.Get(c).s].node, tree.senses[x.s].node) && (best.empty() || w.size() < best.size())) { best = w; } }
    }
    if (!best.empty()) { return of(dotted(best), 0); }
    for (const auto& [k, by] : n.methods) { for (const auto& [w, does] : by) { if (does == d && (best.empty() || w.size() < best.size())) { best = w; } } }
    return !best.empty() && !a.empty() ? of(MkApp(CodeLang::Concept("member-of"), {a[0], name(best)}), 1) : MkApp(h, a);
  }
  /******************** THE MEANING ***********************/
  static std::vector<uint32_t> Args(uint32_t t) { const Term x = terms.Get(t); return x.k == TK::App ? std::vector<uint32_t>(x.args.begin() + 1, x.args.end()) : std::vector<uint32_t>(); }
  static std::string Raw(uint32_t t) { return CodeLang::Raw(t); }
  Do What(uint32_t t) const {
    if (auto it = does.find(CodeLang::HeadOf(t)); it != does.end()) { return it->second; }
    const std::string s = Raw(t);
    if (s.empty()) { return Do::None; }
    return std::isdigit((unsigned char)s[0]) ? Do::Number : s[0] == '"' ? Do::TextIs : Do::Name;
  }
  bool Is(uint32_t t, Do d) const { return What(t) == d; }
  bool Fail(const std::string& s) { if (err.empty()) { err = (line ? "line " + std::to_string(line) + ": " : "") + s; } return false; }
  bool Cannot(uint32_t t) { return Fail("I have no way to do " + TermStr(CodeLang::HeadOf(t)) + " in " + lang.name); }
  void Doing(uint32_t t) {
    const auto it = prog.lines.find({item, t});
    if (it != prog.lines.end()) { int& n = met[{item, t}]; if (n < int(it->second.size())) { line = it->second[n++]; } }
    if (lines.empty() || lines.back() != line) { lines.push_back(line); }
  }
  std::string TextIn(uint32_t t) const { std::string o; const std::string s = Raw(t); if (s.size() >= 2) { CodeLang c; c.Holds(s.substr(1, s.size() - 2), o); } return o; }

  /******************** INSTRUCTIONS ***********************/
  int Put(dyn::Op o, int a = 0, int b = 0) {
    if (lines.empty()) { lines.push_back(line); }
    f->p.code.push_back({o, a, b});
    f->p.at.push_back(int(lines.size()) - 1);
    return int(f->p.code.size()) - 1;
  }
  int Here() const { return int(f->p.code.size()); }
  void To(int at) { f->p.code[at].a = Here(); }
  int Named(const std::string& s) { const auto [it, fresh] = nameat.try_emplace(s, int(code.names.size())); if (fresh) { code.names.push_back(s); } return it->second; }
  int Const(const dyn::Const& c, const std::string& key) { const auto [it, fresh] = constat.try_emplace({int(c.k), key}, int(code.consts.size())); if (fresh) { code.consts.push_back(c); } return it->second; }
  bool PutText(const std::string& s) { Put(dyn::CONST, Const({dyn::TEXT, s}, s)); return true; }
  bool PutNumber(const std::string& s) {
    if (decimals || s.find_first_of(".e") != std::string::npos) { const double d = std::strtod(s.c_str(), nullptr); Put(dyn::CONST, Const({dyn::DECIMAL, "", d}, s)); }
    else { Put(dyn::CONST, Const({dyn::WHOLE, s}, s)); }
    return true;
  }
  bool PutTruth(bool b) { Put(dyn::CONST, Const({dyn::TRUTH, "", double(b)}, b ? "1" : "0")); return true; }
  bool PutNothing() { Put(dyn::CONST, Const({dyn::NOTHING}, "")); return true; }
  int Temp() { return f->p.slots++; }
  void Wrong(const std::string& what, const std::string& of = "") { Put(dyn::WRONG, Named(what), Named(of)); }

  /******************** NAMES ***********************/
  Var* Add(const std::string& n, bool fixed = false, bool start = true) {
    auto& s = f->scopes.back();
    if (auto it = s.find(n); it != s.end()) { return it->second; }
    f->vars.push_back(std::make_unique<Var>());
    Var* v = f->vars.back().get();
    v->name = n;
    v->slot = Temp();
    v->fixed = fixed;
    if (start) { v->fresh.push_back(Put(dyn::CLEAR, v->slot)); }
    return s[n] = v;
  }
  static Var* In(const Fn& g, const std::string& n) { for (int i = int(g.scopes.size()) - 1; i >= 0; i--) { if (auto it = g.scopes[i].find(n); it != g.scopes[i].end()) { return it->second; } } return nullptr; }
  Fn* Root() const { return fns[0].get(); }
  //Which caught one n is in g, -1 if nothing round it has it
  int Catch(Fn& g, const std::string& n) {
    if (auto it = g.caught.find(n); it != g.caught.end()) { return it->second; }
    if (!g.up) { return -1; }
    std::pair<bool, int> from;
    Var* v = g.all.contains(n) ? nullptr : In(*g.up, n);
    if (g.up == Root() && !v) { v = In(*Root(), n); }
    if (v) { v->caught = true; from = {true, v->slot}; }
    else { const int k = Catch(*g.up, n); if (k < 0) { return -1; } from = {false, k}; }
    g.p.caught.push_back(from);
    return g.caught[n] = int(g.p.caught.size()) - 1;
  }
  bool Load(const std::string& n) {
    if (f->kind && f->kind->contains(n)) { Put(dyn::LOAD, f->kindslot, Named(n)); Put(dyn::MEMBER, Named(n)); return true; }
    if (Var* v = In(*f, n); v && !f->all.contains(n) && !f->round.contains(n)) { v->uses.push_back(Put(dyn::LOAD, v->slot, Named(n))); return true; }
    if (const int k = Catch(*f, n); k >= 0) { Put(dyn::UP, k, Named(n)); return true; }
    Put(dyn::USE, Named(n));
    return true;
  }
  bool Known(const std::string& n) { return In(*f, n) || Catch(*f, n) >= 0; }
  bool Store(const std::string& n, bool start = false) {  //( x -- )
    if (f->kind) { (*f->kind)[n] = 1; const int t = Temp(); Put(dyn::STORE, t); Put(dyn::LOAD, f->kindslot, Named(n)); Put(dyn::LOAD, t, Named(n)); Put(dyn::OWN, Named(n)); Put(dyn::POP); return true; }
    Var* v = f->all.contains(n) || f->round.contains(n) ? nullptr : In(*f, n);
    if (!v && !blocks && f == Root()) { v = Add(n, false, false); }
    if (v) {
      if (v->fixed && !start) { Put(dyn::POP); Wrong("constant", n); return true; }
      v->uses.push_back(Put(dyn::STORE, v->slot, Named(n)));
      return true;
    }
    int k = Catch(*f, n);
    if (k < 0) {  //set without being declared: everyone's
      Fn* was = f;
      f = Root();
      auto keep = std::move(f->scopes);
      f->scopes.clear();
      f->scopes.push_back(std::move(keep[0]));
      Add(n, false, false);
      keep[0] = std::move(f->scopes[0]);
      f->scopes = std::move(keep);
      f = was;
      if (f == Root()) { return Store(n, start); }
      k = Catch(*f, n);
    }
    for (Fn* g = f->up; g; g = g->up) { if (Var* w = In(*g, n)) { if (w->fixed) { Put(dyn::POP); Wrong("constant", n); return true; } break; } }
    Put(dyn::SETUP, k, Named(n));
    return true;
  }
  void Begin(const std::string& name) {
    fns.push_back(std::make_unique<Fn>());
    Fn* g = fns.back().get();
    g->up = f;
    g->p.name = name;
    g->scopes.emplace_back();
    f = g;
  }
  //Its instructions put right for what turned out to be caught. Gives which function it is
  int Seal() {
    for (const auto& v : f->vars) {
      auto& c = f->p.code;
      for (int i : v->again) { if (!v->caught) { c[i] = {dyn::JMP, i + 1}; } }
      if (!v->caught) { continue; }
      for (int i : v->uses) { c[i].op = c[i].op == dyn::LOAD ? dyn::LOADC : dyn::STOREC; }
      for (int i : v->fresh) { c[i] = {dyn::NEWC, v->slot, 0}; }
      if (v->param) { f->p.cells.push_back(v->slot); }
      else if (v->fresh.empty()) { f->p.cells.push_back(v->slot); }
    }
    int at = 0;
    for (int i = 0; i < int(fns.size()); i++) { if (fns[i].get() == f) { at = i; } }
    f = f->up;
    return at;
  }

  /* What's declared straight in these, before they're done: a block's names, or all a function sets (into: those of blocks
     inside too, but not of functions inside) */
  void NamesIn(uint32_t t, bool deep, std::vector<std::pair<std::string, bool>>& out) const {
    const Do d = What(t);
    const auto a = Args(t);
    auto targets = [&](auto&& self, uint32_t x, bool fixed) -> void {
      const Do k = What(x);
      if (k == Do::Name) { out.push_back({Raw(x), fixed}); }
      else if (k == Do::ListOf || k == Do::FixedOf || k == Do::ObjectOf || k == Do::AllOf_) { for (uint32_t y : Args(x)) { self(self, y, fixed); } }
      else if (k == Do::OrElse) { self(self, Args(x)[0], fixed); }
      else if (k == Do::NamedPair || k == Do::PairOf) { self(self, Args(x)[1], fixed); }
    };
    if (blocks) {
      if (d == Do::Declare && !deep) { targets(targets, a[0], Is(a[1], Do::Constant)); }
      if (d == Do::DeclareHoisted && deep) { targets(targets, a[0], false); }
      if ((d == Do::Define || d == Do::DefineGen || d == Do::DefineKind) && !deep) { out.push_back({Raw(a[0]), false}); }
      if (d == Do::DeclareAll) { for (uint32_t x : a) { NamesIn(x, deep, out); } }
      if (deep) { switch (d) { case Do::Block: case Do::If: case Do::While: case Do::DoWhile: case Do::For: case Do::ForEach: case Do::ForNames: case Do::LoopNamed: case Do::Choose: case Do::Try: case Do::Caught_: case Do::Finally: for (uint32_t x : a) { NamesIn(x, true, out); } break; default: break; } }
      return;
    }
    switch (d) {
      case Do::Define: case Do::DefineGen: case Do::DefineKind: out.push_back({Raw(a[0]), false}); return;
      case Do::ReadBy: case Do::StillMethod: case Do::GivenMethod: out.push_back({Raw(a[0]), false}); return;
      case Do::FunctionOf: case Do::OwnFunction: case Do::GenThrough: return;
      case Do::ListThrough: case Do::MapThrough: case Do::SetThrough: return;
      case Do::Set: case Do::ForEach: case Do::Declare: targets(targets, a[0], false); break;
      case Do::SetEach: for (int i = 1; i < a.size(); i++) { targets(targets, a[i], false); } break;
      case Do::Change: targets(targets, a[1], false); break;
      case Do::Take: for (uint32_t x : a) { targets(targets, x, false); } break;
      case Do::KindCaught: if (Is(a[1], Do::Name)) { out.push_back({Raw(a[1]), false}); } break;
      case Do::UseModules: for (uint32_t x : a) { out.push_back({Raw(Is(x, Do::KnownAs) ? Args(x)[1] : x), false}); } return;
      case Do::UseFrom: for (int i = 1; i < a.size(); i++) { out.push_back({Raw(Is(a[i], Do::KnownAs) ? Args(a[i])[1] : a[i]), false}); } return;
      default: break;
    }
    for (uint32_t x : a) { NamesIn(x, deep, out); }
  }
  void Told(uint32_t t, std::set<std::string>& all, std::set<std::string>& round) const {  //global, nonlocal
    const Do d = What(t);
    if (d == Do::Define || d == Do::DefineKind || d == Do::FunctionOf) { return; }
    for (uint32_t x : Args(t)) { if (d == Do::NamesOfAll) { all.insert(Raw(x)); } else if (d == Do::NamesRound) { round.insert(Raw(x)); } else { Told(x, all, round); } }
  }
  bool Gives(uint32_t t) const {  //does it give out one after another?
    const Do d = What(t);
    if (d == Do::Give || d == Do::GiveAll) { return true; }
    if (d == Do::Define || d == Do::DefineKind || d == Do::FunctionOf || d == Do::GenThrough) { return false; }
    for (uint32_t x : Args(t)) { if (Gives(x)) { return true; } }
    return false;
  }
  //A block's own names, and the functions told in it, before anything's done
  bool Open(const std::vector<uint32_t>& ts) {
    f->scopes.emplace_back();
    if (!blocks) { return true; }
    std::vector<std::pair<std::string, bool>> ns;
    for (uint32_t t : ts) { NamesIn(t, false, ns); }
    for (const auto& [n, fixed] : ns) { Add(n, fixed); }
    for (uint32_t t : ts) { if (Is(t, Do::Define) || Is(t, Do::DefineGen)) { if (!Define(t)) { return false; } } }
    return true;
  }
  void Close() { f->scopes.pop_back(); }

  /******************** FUNCTIONS ***********************/
  struct How { bool own = false, plain = false, gives = false; const char* start = ""; };
  //( -- function )
  bool Function(const std::string& name, const std::vector<uint32_t>& ps, uint32_t body, How how, const std::string& self = "", const std::string& fields = "", bool above = false, bool sets = false) {
    std::vector<std::pair<std::string, uint32_t>> late;  //JavaScript's: worked out each time it's called
    std::vector<uint32_t> spare;
    Begin(name);
    Fn* g = f;
    dyn::Proto& p = g->p;
    p.own = how.own;
    p.plain = how.plain;
    p.gives = how.gives;
    std::vector<std::pair<uint32_t, int>> parts;
    bool byname = false;
    auto var = [&](const std::string& n) {
      if (g->scopes.back().contains(n)) { Fail("two parameters are called " + n); }
      g->vars.push_back(std::make_unique<Var>());
      Var* v = g->vars.back().get();
      v->name = n;
      v->slot = Temp();
      v->param = true;
      g->scopes.back()[n] = v;
      return v;
    };
    uint32_t rest = 0, named = 0;
    for (uint32_t x : ps) {
      const auto a = Args(x);
      const Do d = What(x);
      if (d == Do::NamedFrom) { byname = true; continue; }
      if (d == Do::RestParam) { rest = a[0]; byname = true; continue; }
      if (d == Do::NamedRest) { named = a[0]; continue; }
      if (d != Do::Param) { return Cannot(x); }
      const bool plain = Is(a[0], Do::Name);
      const int k = int(p.params.size());
      p.params.push_back(plain ? Raw(a[0]) : "\x01" + std::to_string(k));
      Var* v = var(p.params.back());
      if (k == 0) { g->first = p.params[0]; }
      if (!byname) { p.ordered++; }
      if (a.size() > 2) { if (blocks) { late.push_back({v->name, a[2]}); } else { p.spare.push_back(k); spare.push_back(a[2]); } }
      else if (p.needed == k) { p.needed++; }
      if (!plain) { parts.push_back({a[0], v->slot}); }
    }
    if (rest) { p.rest = var(Is(rest, Do::Name) ? Raw(rest) : "\x01rest")->slot; if (!Is(rest, Do::Name)) { parts.push_back({rest, p.rest}); } }
    if (blocks && how.own && Mentions(body, "arguments") && !g->scopes.back().contains("arguments")) { p.all = var("arguments")->slot; }
    if (named) { p.named = var(Raw(named))->slot; }
    for (const auto& [n, v] : late) { Var* x = In(*g, n); const int j = Put(dyn::JSET, 0, x->slot); if (!Val(v, n)) { return false; } x->uses.push_back(Put(dyn::STORE, x->slot, Named(n))); To(j); }
    for (const auto& [t, s] : parts) {
      std::vector<std::pair<std::string, bool>> ns;
      NamesIn(MkApp(CodeLang::Concept("declare"), {t, CodeLang::Concept("any-kind")}), false, ns);
      for (const auto& [n, x] : ns) { Add(n); }
      Put(dyn::LOAD, s);
      if (!Target(t, true)) { return false; }
    }
    std::vector<std::pair<std::string, bool>> ns;
    if (blocks) { NamesIn(body, true, ns); }
    else {
      Told(body, g->all, g->round);
      if (!Is(body, Do::Return)) { NamesIn(body, true, ns); } else { for (uint32_t x : Args(body)) { NamesIn(x, true, ns); } }
    }
    for (const auto& [n, x] : ns) { if (!g->all.contains(n) && !g->round.contains(n) && !In(*g, n)) { Add(n); if (blocks) { Put(dyn::BLANK); Store(n, true); } } }
    g->fields = fields;
    const uint32_t round = within;
    within = body;
    if (watch) { for (uint32_t x : ps) { const auto a = Args(x); if (!a.empty() && Is(a[0], Do::Name)) { Load(Raw(a[0])); Watch(a[0]); Put(dyn::POP); } } }
    if (!fields.empty() && !above) { Put(dyn::SELF); Put(dyn::CALLM, 0, Named(fields)); Put(dyn::POP); }
    if (sets) { for (uint32_t m : Args(body)) { if (!FieldSet(m)) { return false; } } }
    else if (Is(body, Do::Block) && blocks) { const auto b = Args(body); if (!Open(b)) { return false; } for (uint32_t x : b) { if (!Doit(x)) { return false; } } Close(); }
    else if (!Doit(body)) { return false; }
    within = round;
    if (Is(body, Do::Return) && Args(body).size() == 1) {} else { Put(dyn::BLANK); Put(dyn::RETURN); }
    const int at = Seal();
    for (uint32_t v : spare) { if (!Val(v)) { return false; } }
    Put(dyn::FUNCTION, at, int(spare.size()));
    return err.empty();
  }
  static bool Mentions(uint32_t t, const std::string& n) { if (Raw(t) == n) { return true; } for (uint32_t x : Args(t)) { if (Mentions(x, n)) { return true; } } return false; }
  static std::vector<uint32_t> Params(uint32_t t) { return Args(t); }
  bool Define(uint32_t t) {
    Doing(t);
    const auto a = Args(t);
    const bool gen = Is(t, Do::DefineGen);
    return Function(Raw(a[0]), Params(a[2]), a[3], {given ? false : true, !gen && !given, gen || (!blocks && Gives(a[3]))}) && Store(Raw(a[0]), true);
  }
  bool FieldSet(uint32_t m) {  //x = 1; in a kind
    const auto a = Args(m);
    Put(dyn::SELF);
    if (a.size() > 1) { if (!Val(a[1], Raw(a[0]))) { return false; } } else { Put(dyn::BLANK); }
    Put(dyn::SETMEMBER, Named(Raw(a[0])));
    return true;
  }

  /******************** KINDS ***********************/
  //( -- kind )
  bool KindMade(const std::string& name, std::vector<uint32_t> ms) {
    uint32_t above = 0;
    if (!ms.empty() && Is(ms[0], Do::Under)) { const auto u = Args(ms[0]); if (u.size() > 1) { return Fail("a kind under several others isn't something I can do yet"); } if (!u.empty()) { above = u[0]; } ms.erase(ms.begin()); }
    if (above) { if (!Val(above)) { return false; } } else { PutNothing(); }
    Put(dyn::KINDOF, Named(name));
    const int k = Temp();
    Put(dyn::STORE, k);
    if (given) {  //what's in it is done, its names the kind's
      std::map<std::string, int> own;
      auto* was = std::exchange(f->kind, &own);
      const int slot = std::exchange(f->kindslot, k);
      bool ok = true;
      for (uint32_t m : ms) { ok = ok && KindPart(m); }
      f->kind = was;
      f->kindslot = slot;
      Put(dyn::LOAD, k, Named(name));
      return ok;
    }
    std::vector<uint32_t> fields;
    std::string fname;
    uint32_t maker = 0;
    const std::string start = names.roles.contains("start") ? names.roles.at("start") : "";
    f->scopes.emplace_back();  //its own name is had inside it
    if (!name.empty()) { Add(name, true); Put(dyn::LOAD, k, Named(name)); Store(name, true); }
    for (uint32_t m : ms) { if (Is(m, Do::MemberStarts)) { fields.push_back(m); } if (Is(m, Do::Method) && Raw(Args(m)[0]) == start) { maker = m; } }
    auto own = [&](const std::string& n, int how) { const int t = Temp(); Put(dyn::STORE, t); Put(dyn::LOAD, k, Named(n)); Put(dyn::LOAD, t, Named(n)); Put(dyn::OWN, Named(n), how); Put(dyn::POP); };
    if (!fields.empty()) {
      fname = "\x01" + std::to_string(kindsmade++);
      if (!Function(fname, {}, MkApp(CodeLang::Concept("block-of"), fields), {true}, "", "", false, true)) { return false; }
      own(fname, 0);
      if (!maker) {  //one that only does that
        Begin(start);
        f->p.own = true;
        if (above) { f->p.rest = Temp(); Put(dyn::LOAD, f->p.rest, Named("args")); Put(dyn::MAPOF, 0, dyn::Table::DICT); Put(dyn::CALLUPX, 0, -1); Put(dyn::POP); }
        Put(dyn::SELF);
        Put(dyn::CALLM, 0, Named(fname));
        Put(dyn::RETURN);
        const int at = Seal();
        Put(dyn::FUNCTION, at, 0);
        own(start, 0);
      }
    }
    for (uint32_t m : ms) {
      const auto a = Args(m);
      Doing(m);
      switch (What(m)) {
        case Do::Nothing: case Do::MemberStarts: break;
        case Do::KindsMember: if (!Val(a[1], Raw(a[0]))) { return false; } own(Raw(a[0]), 0); break;
        case Do::Method: case Do::GenMethod: if (!Function(Raw(a[0]), Params(a[1]), a[2], {true, false, Is(m, Do::GenMethod)}, "", m == maker ? fname : "", above != 0)) { return false; } own(Raw(a[0]), 0); break;
        case Do::StillMethod: if (!Function(Raw(a[0]), Params(a[1]), a[2], {true})) { return false; } own(Raw(a[0]), 1); break;
        case Do::ReadBy: if (!Function(Raw(a[0]), {}, a[1], {true})) { return false; } own(Raw(a[0]), 2); break;
        case Do::SetBy: if (!Function(Raw(a[0]), Params(a[1]), a[2], {true})) { return false; } own(Raw(a[0]), 3); break;
        default: return Cannot(m);
      }
    }
    Close();
    Put(dyn::LOAD, k, Named(name));
    return err.empty();
  }
  bool KindPart(uint32_t m) {  //a statement in a kind, where its names are the kind's
    const auto a = Args(m);
    Doing(m);
    auto own = [&](const std::string& n, int how) { (*f->kind)[n] = 1; const int t = Temp(); Put(dyn::STORE, t); Put(dyn::LOAD, f->kindslot, Named(n)); Put(dyn::LOAD, t, Named(n)); Put(dyn::OWN, Named(n), how); Put(dyn::POP); };
    auto fun = [&](uint32_t name, uint32_t ps, uint32_t body) { auto* was = std::exchange(f->kind, nullptr); Fn* g = f; const bool ok = Function(Raw(name), Params(ps), body, {false, false, Gives(body)}); g->kind = was; return ok; };  //PROBLEM: a default of a method's can't be a name of the kind's
    switch (What(m)) {
      case Do::Block: for (uint32_t x : a) { if (!KindPart(x)) { return false; } } return true;
      case Do::Define: if (!fun(a[0], a[2], a[3])) { return false; } own(Raw(a[0]), 0); return true;
      case Do::ReadBy: if (!fun(a[0], a[1], a[2])) { return false; } own(Raw(a[0]), 2); return true;
      case Do::SetBy: if (!fun(a[1], a[2], a[3])) { return false; } own(Raw(a[1]), 3); return true;
      case Do::StillMethod: if (!fun(a[0], a[1], a[2])) { return false; } own(Raw(a[0]), 1); return true;
      case Do::GivenMethod: if (!fun(a[0], a[1], a[2])) { return false; } own(Raw(a[0]), 4); return true;
      default: return Doit(m);
    }
  }

  /******************** DOING ***********************/
  //Out of the loop or choice at c: what's between is left as it should be
  bool Leave(int c, bool stop) {
    const auto all = f->ctx;
    const auto h = f->handling;
    bool ok = true;
    for (int i = int(all.size()) - 1; i > c && ok; i--) {
      if (all[i].k == Ctx::TRYING || all[i].k == Ctx::FINAL) { Put(dyn::TRIED); }
      if (c >= 0 && all[i].k == Ctx::LOOP && all[i].walks) { Put(dyn::POP); }
      if (all[i].k == Ctx::FINAL) { f->ctx.resize(i); f->handling = all[i].handling; ok = Doit(all[i].fin); }
    }
    if (f->ctx.size() < all.size()) { const auto outs = f->ctx; f->ctx = all; for (int i = 0; i < int(outs.size()); i++) { f->ctx[i].outs = outs[i].outs; f->ctx[i].nexts = outs[i].nexts; } }
    f->handling = h;
    if (c >= 0) { const int j = Put(dyn::JMP); (stop ? f->ctx[c].outs : f->ctx[c].nexts).push_back(j); }
    return ok;
  }
  int Nearest(bool choice, const std::string& name) { for (int i = int(f->ctx.size()) - 1; i >= 0; i--) { if (name.empty() ? f->ctx[i].k == Ctx::LOOP || (choice && f->ctx[i].k == Ctx::CHOICE) : f->ctx[i].name == name && f->ctx[i].k == Ctx::LOOP) { return i; } } return -1; }
  void Outs(const std::vector<int>& v) { for (int i : v) { To(i); } }
  bool Loop(uint32_t t, const std::string& name, uint32_t otherwise) {
    const auto a = Args(t);
    const Do d = What(t);
    if (d == Do::ForEach || d == Do::ForNames) {
      f->scopes.emplace_back();
      if (!Val(a[1])) { return false; }
      Put(d == Do::ForNames ? dyn::NAMESOF : dyn::ITERATE);
      const int top = Here(), next = Put(dyn::NEXT);
      f->ctx.push_back({Ctx::LOOP, name, true});
      if (blocks && (Is(a[0], Do::Declare) || Is(a[0], Do::DeclareHoisted))) {
        std::vector<std::pair<std::string, bool>> ns;
        NamesIn(a[0], false, ns);
        for (const auto& [n, x] : ns) { Add(n, x); }
        if (!Target(Args(a[0])[0], true)) { return false; }
      }
      else if (!Target(a[0], false)) { return false; }
      if (!Doit(a[2])) { return false; }
      const Ctx c = f->ctx.back();
      f->ctx.pop_back();
      Outs(c.nexts);
      Put(dyn::JMP, top);
      if (c.outs.empty()) { To(next); if (otherwise && !Doit(otherwise)) { return false; } }
      else { Outs(c.outs); Put(dyn::POP); const int j = Put(dyn::JMP); To(next); if (otherwise && !Doit(otherwise)) { return false; } To(j); }
      Close();
      return true;
    }
    std::vector<Var*> own;
    if (d == Do::For) {
      if (!Open({a[0]}) || !Doit(a[0])) { return false; }
      for (auto& [n, v] : f->scopes.back()) { own.push_back(v); }
    }
    const int top = Here();
    int out = -1;
    if (d != Do::DoWhile && !Is(a[d == Do::For ? 1 : 0], Do::Always)) { if (!Val(a[d == Do::For ? 1 : 0])) { return false; } out = Put(d == Do::Until ? dyn::JT : dyn::JF); }
    f->ctx.push_back({Ctx::LOOP, name});
    if (!Doit(a[d == Do::For ? 3 : d == Do::DoWhile ? 0 : 1])) { return false; }
    const Ctx c = f->ctx.back();
    f->ctx.pop_back();
    Outs(c.nexts);
    if (d == Do::DoWhile) { if (!Val(a[1])) { return false; } Put(dyn::JT, top); }
    else {
      for (Var* v : own) { v->again.push_back(Put(dyn::NEWC, v->slot, 1)); }  //a round's own
      if (d == Do::For && !Doit(a[2])) { return false; }
      Put(dyn::JMP, top);
    }
    if (out >= 0) { To(out); }
    if (otherwise && !Doit(otherwise)) { return false; }
    Outs(c.outs);
    if (d == Do::For) { Close(); }
    return true;
  }
  bool Trying(uint32_t t) {
    auto a = Args(t);
    uint32_t fin = 0, went = 0;
    const uint32_t body = a[0];
    a.erase(a.begin());
    if (!a.empty() && Is(a.back(), Do::Finally)) { fin = Args(a.back())[0]; a.pop_back(); }
    if (!a.empty() && Is(a.back(), Do::AllWent)) { went = Args(a.back())[0]; a.pop_back(); }
    int f1 = -1;
    if (fin) { f1 = Put(dyn::TRY); f->ctx.push_back({.k = Ctx::FINAL, .fin = fin, .handling = f->handling}); }
    std::vector<int> done;
    if (!a.empty()) {
      const int h = Put(dyn::TRY);
      f->ctx.push_back({Ctx::TRYING});
      if (!Doit(body)) { return false; }
      f->ctx.pop_back();
      Put(dyn::TRIED);
      if (went && !Doit(went)) { return false; }
      done.push_back(Put(dyn::JMP));
      To(h);
      const int e = Temp();
      Put(dyn::STORE, e);
      f->handling.push_back(e);
      bool every = false;
      for (uint32_t w : a) {
        const auto b = Args(w);
        const bool kinded = Is(w, Do::KindCaught);
        Doing(w);
        int skip = -1;
        f->scopes.emplace_back();
        if (kinded) {
          Put(dyn::LOAD, e, Named("e"));
          if (!Val(b[0])) { return false; }
          Put(dyn::FITS);
          Put(dyn::SWAP);
          Put(dyn::POP);
          skip = Put(dyn::JF);
          if (Is(b[1], Do::Name)) { Put(dyn::LOAD, e, Named("e")); Store(Raw(b[1])); }
        }
        else if (!Is(b[0], Do::AnyKind)) {
          std::vector<std::pair<std::string, bool>> ns;
          NamesIn(MkApp(CodeLang::Concept("declare"), {b[0], CodeLang::Concept("any-kind")}), false, ns);
          for (const auto& [n, x] : ns) { Add(n); }
          Put(dyn::LOAD, e, Named("e"));
          if (!Target(b[0], true)) { return false; }
        }
        if (!Doit(b.back())) { return false; }
        if (kinded && !blocks && Is(b[1], Do::Name)) { if (Var* v = In(*f, Raw(b[1]))) { v->fresh.push_back(Put(dyn::CLEAR, v->slot)); } }  //its name is gone after
        Close();
        done.push_back(Put(dyn::JMP));
        if (skip >= 0) { To(skip); } else { every = true; }
      }
      if (!every) { Put(dyn::LOAD, e, Named("e")); Put(dyn::AGAIN); }
      f->handling.pop_back();
    }
    else if (!Doit(body)) { return false; }
    Outs(done);
    if (fin) {
      f->ctx.pop_back();
      Put(dyn::TRIED);
      if (!Doit(fin)) { return false; }
      const int j = Put(dyn::JMP);
      To(f1);
      const int e = Temp();
      Put(dyn::STORE, e);
      if (!Doit(fin)) { return false; }
      Put(dyn::LOAD, e, Named("e"));
      Put(dyn::AGAIN);
      To(j);
    }
    return true;
  }
  bool Doit(uint32_t t) {
    if (!err.empty()) { return false; }
    const Do d = What(t);
    const auto a = Args(t);
    if (d != Do::Block && d != Do::DeclareAll) { Doing(t); }
    switch (d) {
      case Do::Nothing: case Do::NamesOfAll: case Do::NamesRound: return true;
      case Do::Block: {
        if (!blocks) { for (uint32_t x : a) { if (!Doit(x)) { return false; } } return true; }
        if (!Open(a)) { return false; }
        for (uint32_t x : a) { if (!Doit(x)) { return false; } }
        Close();
        return true;
      }
      case Do::DeclareAll: for (uint32_t x : a) { if (!Doit(x)) { return false; } } return true;
      case Do::Declare: case Do::DeclareHoisted:
        if (a.size() > 2) { return Val(a[2], Is(a[0], Do::Name) ? Raw(a[0]) : "") && Target(a[0], true); }
        if (blocks && d == Do::Declare) { Put(dyn::BLANK); return Target(a[0], true); }
        return true;
      case Do::Define: case Do::DefineGen: return blocks || Define(t);  //PROBLEM: one told alone under an if isn't had (JavaScript)
      case Do::DefineKind: return KindMade(Raw(a[0]), {a.begin() + 1, a.end()}) && Store(Raw(a[0]), true);
      case Do::StillMethod: case Do::ReadBy: case Do::GivenMethod: case Do::SetBy: return Fail("that's only for what's in a kind");
      case Do::UseModules: for (uint32_t x : a) { const bool as = Is(x, Do::KnownAs); Put(dyn::USE, Named(Raw(as ? Args(x)[0] : x)), 1); Store(Raw(as ? Args(x)[1] : x)); } return true;
      case Do::UseFrom: for (int i = 1; i < a.size(); i++) { const bool as = Is(a[i], Do::KnownAs); Put(dyn::USE, Named(Raw(a[0])), 1); Put(dyn::MEMBER, Named(Raw(as ? Args(a[i])[0] : a[i]))); Store(Raw(as ? Args(a[i])[1] : a[i])); } return true;
      case Do::If: {
        if (!Val(a[0])) { return false; }
        const int no = Put(dyn::JF);
        if (!Doit(a[1])) { return false; }
        if (a.size() < 3) { To(no); return true; }
        const int j = Put(dyn::JMP);
        To(no);
        if (!Doit(a[2])) { return false; }
        To(j);
        return true;
      }
      case Do::While: case Do::Until: case Do::For: case Do::DoWhile: case Do::ForEach: case Do::ForNames: return Loop(t, "", 0);
      case Do::Unless: return Loop(a[0], "", a[1]);
      case Do::LoopNamed: { const Do k = What(a[1]); if (k != Do::While && k != Do::For && k != Do::DoWhile && k != Do::ForEach && k != Do::ForNames) { return Fail("only a loop can be named so"); } return Loop(a[1], Raw(a[0]), 0); }
      case Do::Break: case Do::Continue: case Do::StopChoose: case Do::BreakNamed: case Do::ContinueNamed: {
        const bool stop = d != Do::Continue && d != Do::ContinueNamed;
        const int c = Nearest(stop, a.empty() ? "" : Raw(a[0]));
        return c < 0 ? Fail("there's no loop here to " + std::string(stop ? "stop" : "go on with")) : Leave(c, stop);
      }
      case Do::Choose: {
        if (!Val(a[0])) { return false; }
        const int x = Temp();
        Put(dyn::STORE, x);
        const std::vector<uint32_t> in(a.begin() + 1, a.end());
        if (!Open(in)) { return false; }
        std::vector<int> to(in.size(), -1);
        for (int i = 0; i < in.size(); i++) { if (Is(in[i], Do::FromHere)) { Put(dyn::LOAD, x, Named("x")); if (!Val(Args(in[i])[0])) { return false; } Put(dyn::BIN, dyn::B_LEQ); to[i] = Put(dyn::JT); } }
        const int none = Put(dyn::JMP);
        int other = -1;
        f->ctx.push_back({Ctx::CHOICE});
        for (int i = 0; i < in.size(); i++) {
          if (to[i] >= 0) { To(to[i]); }
          else if (Is(in[i], Do::FromOther)) { other = Here(); }
          else if (!Doit(in[i])) { return false; }
        }
        const Ctx c = f->ctx.back();
        f->ctx.pop_back();
        Outs(c.outs);
        f->p.code[none].a = other >= 0 ? other : Here();
        Close();
        return true;
      }
      case Do::Return: {
        if (f == Root()) { return Fail("there's nothing here to give back from"); }
        if (a.empty()) { Put(dyn::BLANK); } else if (!Val(a[0])) { return false; }
        if (!Leave(-1, true)) { return false; }
        Put(dyn::RETURN);
        return true;
      }
      case Do::Throw: if (!Val(a[0])) { return false; } if (a.size() > 1) { if (!Val(a[1])) { return false; } Put(dyn::POP); } Put(dyn::THROW); return true;
      case Do::Again: if (f->handling.empty()) { Wrong("nothing to throw again"); return true; } Put(dyn::LOAD, f->handling.back(), Named("e")); Put(dyn::AGAIN); return true;
      case Do::Try: return Trying(t);
      case Do::HasToBe: { if (!Val(a[0])) { return false; } const int j = Put(dyn::JT); if (a.size() > 1 && !Val(a[1])) { return false; } Put(dyn::ASSERT, a.size() > 1); To(j); return true; }
      case Do::Take: for (uint32_t x : a) { if (!TakeAway(x)) { return false; } } return true;
      case Do::Show: { std::string say; for (const auto& [n, k] : names.functions) { if (k == "show-line") { say = n; } } for (uint32_t x : a) { if (!Val(x)) { return false; } } Put(dyn::PRINT, int(a.size())); return true; }
      case Do::Set: {
        const Do k = What(a[0]);
        if (blocks && k == Do::MemberOf) { const auto b = Args(a[0]); if (!Val(b[0]) || !Val(a[1])) { return false; } Put(dyn::SETMEMBER, Named(Raw(b[1]))); return true; }
        if (blocks && k == Do::Element) { const auto b = Args(a[0]); if (!Val(b[0]) || !Val(b[1]) || !Val(a[1])) { return false; } Put(dyn::SETITEM); return true; }
        return Val(a[1], k == Do::Name ? Raw(a[0]) : "") && Target(a[0], false);
      }
      case Do::SetEach: { if (!Val(a[0])) { return false; } for (int i = 1; i < a.size(); i++) { if (i + 1 < a.size()) { Put(dyn::DUP); } if (!Target(a[i], false)) { return false; } } return true; }
      case Do::Change: return Changed(t, 0);
      case Do::Before: case Do::After: if (Is(a[0], Do::Change)) { return Changed(a[0], 0); } if (Is(a[0], Do::Take)) { return Doit(a[0]); } break;
      default: break;
    }
    if (!Val(t)) { return false; }
    Put(dyn::POP);
    return true;
  }
  bool TakeAway(uint32_t x) {
    const auto a = Args(x);
    if (Is(x, Do::MemberOf)) { if (!Val(a[0])) { return false; } Put(dyn::DELMEMBER, Named(Raw(a[1]))); return true; }
    if (Is(x, Do::Element)) {
      if (!Val(a[0])) { return false; }
      if (Is(a[1], Do::Slice)) { for (uint32_t y : Args(a[1])) { if (!Val(y)) { return false; } } Put(dyn::DELSLICE); return true; }
      if (!Val(a[1])) { return false; }
      Put(dyn::DELITEM);
      return true;
    }
    if (Is(x, Do::Name)) { Var* v = In(*f, Raw(x)); if (!v) { return Fail("only a name set here can be taken away"); } v->uses.push_back(Put(dyn::LOAD, v->slot, Named(Raw(x)))); Put(dyn::POP); v->fresh.push_back(Put(dyn::CLEAR, v->slot)); return true; }
    if (Is(x, Do::FixedOf) || Is(x, Do::ListOf)) { for (uint32_t y : a) { if (!TakeAway(y)) { return false; } } return true; }
    return Fail("that's nothing that can be taken away");
  }
  //( x -- ) into a name, a place, or parts of it each into its own. start: it's being declared
  bool Target(uint32_t t, bool start) {
    const auto a = Args(t);
    switch (What(t)) {
      case Do::Name: return Store(Raw(t), start);
      case Do::LeftOut: Put(dyn::POP); return true;
      case Do::MemberOf: if (!Val(a[0])) { return false; } Put(dyn::SWAP); Put(dyn::SETMEMBER, Named(Raw(a[1]))); return true;
      case Do::Element: {
        const int x = Temp();
        Put(dyn::STORE, x);
        if (!Val(a[0])) { return false; }
        const bool part = Is(a[1], Do::Slice);
        if (part) { for (uint32_t y : Args(a[1])) { if (!Val(y)) { return false; } } } else if (!Val(a[1])) { return false; }
        Put(dyn::LOAD, x, Named("x"));
        Put(part ? dyn::SETSLICE : dyn::SETITEM);
        return true;
      }
      case Do::OrElse: { const int x = Temp(); Put(dyn::STORE, x); const int j = Put(dyn::JSET, 0, x); if (!Val(a[1], Is(a[0], Do::Name) ? Raw(a[0]) : "")) { return false; } Put(dyn::STORE, x); To(j); Put(dyn::LOAD, x, Named("x")); return Target(a[0], start); }
      case Do::ListOf: case Do::FixedOf: {
        int rest = -1;
        for (int i = 0; i < a.size(); i++) { if (Is(a[i], Do::AllOf_)) { if (rest >= 0) { return Fail("only one can take the rest"); } rest = i; } }
        Put(dyn::UNPACK, int(a.size()), rest);
        for (uint32_t x : a) { if (!Target(Is(x, Do::AllOf_) ? Args(x)[0] : x, start)) { return false; } }
        return true;
      }
      case Do::ObjectOf: {
        std::vector<std::string> had;
        for (uint32_t x : a) {
          if (Is(x, Do::AllOf_)) { for (const std::string& n : had) { PutText(n); } Put(dyn::REST, int(had.size())); if (!Target(Args(x)[0], start)) { return false; } continue; }
          if (Is(x, Do::PairOf)) { Put(dyn::DUP); if (!Val(Args(x)[0])) { return false; } Put(dyn::ITEM); if (!Target(Args(x)[1], start)) { return false; } continue; }  //PROBLEM: a rest after it has it too
          if (!Is(x, Do::NamedPair)) { return Cannot(x); }
          had.push_back(Raw(Args(x)[0]));
          Put(dyn::UNPACKMAP, Named(had.back()));
          if (!Target(Args(x)[1], start)) { return false; }
        }
        Put(dyn::POP);
        return true;
      }
      default: return Fail("that's nothing a value can be put in");
    }
  }
  //x += 1. want: 1 leaves what it comes to, 2 what it was
  bool Changed(uint32_t t, int want) {
    const auto a = Args(t);
    const Do d = What(a[0]), k = What(a[1]);
    const bool lazy = d == Do::And || d == Do::Or || d == Do::IfNothing;
    const bool up = d == Do::CountUp;
    if (!lazy && !up && !bins.contains(a[0])) { return Cannot(a[0]); }
    const auto p = Args(a[1]);
    int keep = want ? Temp() : -1;
    if (k == Do::Name) { Load(Raw(a[1])); }
    else if (k == Do::MemberOf) { if (!Val(p[0])) { return false; } Put(dyn::DUP); Put(dyn::MEMBER, Named(Raw(p[1]))); }
    else if (k == Do::Element && !Is(p[1], Do::Slice)) { if (!Val(p[0]) || !Val(p[1])) { return false; } Put(dyn::DUP2); Put(dyn::ITEM); }
    else { return Fail("that's nothing that can be changed"); }
    Watch(a[1]);
    if (up) { Put(dyn::UN, dyn::U_LPOS); }
    if (want == 2) { if (decimals && !up) { Put(dyn::UN, dyn::U_LPOS); } Put(dyn::DUP); Put(dyn::STORE, keep); }
    int j = -1;
    if (lazy) { j = Put(d == Do::And ? dyn::JFK : d == Do::Or ? dyn::JTK : dyn::JNK); }
    if (!Val(a[2])) { return false; }
    if (lazy) { To(j); }  //PROBLEM: what's there already is put there again
    else { Put(dyn::BIN, up ? dyn::B_LADD : bins.at(a[0]), !blocks); }
    if (want == 1) { Put(dyn::DUP); Put(dyn::STORE, keep); }
    if (k == Do::Name) { Store(Raw(a[1])); } else if (k == Do::MemberOf) { Put(dyn::SETMEMBER, Named(Raw(p[1]))); } else { Put(dyn::SETITEM); }
    if (want) { Put(dyn::LOAD, keep, Named("x")); }
    return true;
  }

  /******************** VALUES ***********************/
  std::string Said(uint32_t t) const {  //as it's written, for what's said when it can't be called
    if (Is(t, Do::Name)) { return Raw(t); }
    if (Is(t, Do::This)) { return "this"; }
    if (Is(t, Do::MemberOf)) { const std::string s = Said(Args(t)[0]); return s + "." + Raw(Args(t)[1]); }
    return Is(t, Do::CallOf) ? Said(Args(t)[0]) + "(...)" : "(intermediate value)";
  }
  void Say(int at, const std::string& s) { f->p.said[at] = s; }
  //What's given: ( -- a b c ), n of them, or a list and a map of them (x)
  bool Given(const std::vector<uint32_t>& a, bool& x) {
    x = std::ranges::any_of(a, [&](uint32_t t) { return Is(t, Do::AllOf_) || Is(t, Do::AllNamed) || Is(t, Do::GivenAs); });
    if (!x) { for (uint32_t t : a) { if (!Val(t)) { return false; } } return true; }
    Put(dyn::LISTOF, 0);
    for (uint32_t t : a) {
      if (Is(t, Do::AllNamed) || Is(t, Do::GivenAs)) { continue; }
      const bool all = Is(t, Do::AllOf_);
      if (!Val(all ? Args(t)[0] : t)) { return false; }
      Put(all ? dyn::SPREAD : dyn::APPEND);
    }
    Put(dyn::MAPOF, 0, dyn::Table::DICT);
    for (uint32_t t : a) {
      if (Is(t, Do::AllNamed)) { if (!Val(Args(t)[0])) { return false; } Put(dyn::SPREADIN); }
      if (Is(t, Do::GivenAs)) { PutText(Raw(Args(t)[0])); if (!Val(Args(t)[1])) { return false; } Put(dyn::PUTIN); }
    }
    return true;
  }
  /* a?.b.c: nothing where a is nothing, and what follows isn't looked at. ends: jumps to where it all ends */
  bool Chain(uint32_t t, std::vector<int>& ends) {
    const auto a = Args(t);
    const Do d = What(t);
    auto ifthere = [&](int under) { const int j = Put(dyn::JNK); for (int i = 0; i < under; i++) { Put(dyn::POP); } Put(dyn::BLANK); ends.push_back(Put(dyn::JMP)); To(j); };
    switch (d) {
      case Do::MemberOf: case Do::MemberIf: if (!Chain(a[0], ends)) { return false; } Watch(a[0]); if (d == Do::MemberIf) { ifthere(0); } Put(dyn::MEMBER, Named(Raw(a[1]))); return true;
      case Do::Element: case Do::ElementIf:
        if (!Chain(a[0], ends)) { return false; }
        Watch(a[0]);
        if (d == Do::ElementIf) { ifthere(0); }
        if (Is(a[1], Do::Slice)) { for (uint32_t y : Args(a[1])) { if (!Val(y)) { return false; } } Put(dyn::SLICE); return true; }
        if (!Val(a[1])) { return false; }
        Put(dyn::ITEM);
        return true;
      case Do::CallOf: case Do::CallIf: {
        const std::vector<uint32_t> g(a.begin() + 1, a.end());
        const Do h = What(a[0]);
        bool x = false;
        if ((h == Do::MemberOf || h == Do::MemberIf) && d == Do::CallOf) {
          const auto m = Args(a[0]);
          if (!Chain(m[0], ends)) { return false; }
          Watch(m[0]);
          if (h == Do::MemberIf) { ifthere(0); }
          if (!Given(g, x)) { return false; }
          Say(Put(x ? dyn::CALLMX : dyn::CALLM, x ? 0 : int(g.size()), Named(Raw(m[1]))), Said(a[0]));
          return true;
        }
        if (d == Do::CallIf && (h == Do::MemberOf || h == Do::MemberIf)) {
          const auto m = Args(a[0]);
          if (!Chain(m[0], ends)) { return false; }
          if (h == Do::MemberIf) { ifthere(0); }
          Put(dyn::DUP);
          Put(dyn::MEMBER, Named(Raw(m[1])));
          ifthere(1);
          Put(dyn::BINDTO);
        }
        else { if (!Chain(a[0], ends)) { return false; } if (d == Do::CallIf) { ifthere(0); } }
        if (blocks && h == Do::Element && d == Do::CallOf) {  //o[k](): o is this
          const auto m = Args(a[0]);
          for (int i = 0; i < 1; i++) { Put(dyn::POP); }
          if (!Val(m[0])) { return false; }  //PROBLEM: o is worked out twice
          Put(dyn::DUP);
          if (!Val(m[1])) { return false; }
          Put(dyn::ITEM);
          Put(dyn::BINDTO);
        }
        if (!Given(g, x)) { return false; }
        Say(Put(x ? dyn::CALLX : dyn::CALL, x ? 0 : int(g.size())), Said(a[0]));
        return true;
      }
      default: return Val(t);
    }
  }
  bool Through(uint32_t t) {  //[x * x for x in xs if x]
    auto a = Args(t);
    const Do d = What(t);
    const int vals = d == Do::MapThrough ? 2 : 1;
    const std::vector<uint32_t> gs(a.begin() + vals, a.end());
    if (gs.empty() || !Is(gs[0], Do::Going_)) { return Cannot(t); }
    const bool gen = d == Do::GenThrough;
    if (!Val(Args(gs[0])[1])) { return false; }  //the first is worked out outside
    Put(dyn::ITERATE);
    int to = -1;
    if (gen) {
      Begin("<genexpr>");
      f->p.gives = true;
      f->p.params = {"\x01it"};
      f->p.ordered = f->p.needed = 1;
      Temp();
      Put(dyn::LOAD, 0, Named("it"));
    }
    else { to = Temp(); const int it = Temp(); Put(dyn::STORE, it); Put(d == Do::ListThrough ? dyn::LISTOF : d == Do::SetThrough ? dyn::SETOF : dyn::MAPOF, 0, dyn::Table::DICT); Put(dyn::STORE, to); Put(dyn::LOAD, it, Named("it")); }
    auto* was = gen ? nullptr : std::exchange(f->kind, nullptr);
    f->scopes.emplace_back();
    std::vector<std::pair<std::string, bool>> ns;
    for (uint32_t g : gs) { if (Is(g, Do::Going_)) { NamesIn(MkApp(CodeLang::Concept("set-to"), {Args(g)[0], CodeLang::Concept("nowhere")}), true, ns); } }
    for (const auto& [n, x] : ns) { Add(n); }
    struct Round { int top, next; std::vector<int> skips; };
    std::vector<Round> rs;
    for (int i = 0; i < gs.size(); i++) {
      if (Is(gs[i], Do::WhereSo)) { if (!Val(Args(gs[i])[0])) { return false; } rs.back().skips.push_back(Put(dyn::JF)); continue; }
      if (i) { if (!Val(Args(gs[i])[1])) { return false; } Put(dyn::ITERATE); }
      rs.push_back({Here(), Put(dyn::NEXT), {}});
      if (!Target(Args(gs[i])[0], true)) { return false; }
    }
    if (gen) { if (!Val(a[0])) { return false; } Put(dyn::YIELD); Put(dyn::POP); }
    else {
      Put(dyn::LOAD, to, Named("it"));
      if (!Val(a[0]) || (vals > 1 && !Val(a[1]))) { return false; }
      Put(vals > 1 ? dyn::PUTIN : dyn::APPEND);
      Put(dyn::POP);
    }
    for (int i = int(rs.size()) - 1; i >= 0; i--) { Outs(rs[i].skips); Put(dyn::JMP, rs[i].top); To(rs[i].next); }
    Close();
    if (gen) {
      Put(dyn::BLANK);
      Put(dyn::RETURN);
      const int at = Seal(), it = Temp();
      Put(dyn::STORE, it);
      Put(dyn::FUNCTION, at, 0);
      Put(dyn::LOAD, it, Named("it"));
      Put(dyn::CALL, 1);
      return true;
    }
    f->kind = was;
    Put(dyn::LOAD, to, Named("it"));
    return true;
  }
  //( -- x ). as: the name it's put in, for a function without one
  /* watch: what each value was is kept too, by what it's in (a function's body, 0 outside) and its term (Values.h Seen) */
  bool watch = false;
  uint32_t within = 0;
  std::vector<std::pair<uint32_t, uint32_t>> watched;
  std::map<std::pair<uint32_t, uint32_t>, int> watchat;
  void Watch(uint32_t t) { if (!watch) { return; } const auto [it, fresh] = watchat.try_emplace({within, t}, int(watched.size())); if (fresh) { watched.push_back({within, t}); } Put(dyn::WATCH, it->second); }
  bool Val(uint32_t t, const std::string& as = "") { if (!Val1(t, as)) { return false; } Watch(t); return true; }
  bool Val1(uint32_t t, const std::string& as) {
    if (!err.empty()) { return false; }
    const Do d = What(t);
    const auto a = Args(t);
    if (const auto b = bins.find(CodeLang::HeadOf(t)); b != bins.end() && a.size() == 2) { if (!Val(a[0]) || !Val(a[1])) { return false; } Put(dyn::BIN, b->second); return true; }
    if (const auto u = uns.find(CodeLang::HeadOf(t)); u != uns.end() && a.size() == 1) { if (!Val(a[0])) { return false; } Put(dyn::UN, u->second); return true; }
    switch (d) {
      case Do::Name: return Load(Raw(t));
      case Do::Number: return PutNumber(Raw(t));
      case Do::TextIs: return PutText(TextIn(t));
      case Do::Always: return PutTruth(true);
      case Do::Never: return PutTruth(false);
      case Do::Nowhere: return PutNothing();
      case Do::This: Put(dyn::SELF); return true;
      case Do::And: case Do::Or: case Do::IfNothing: { if (!Val(a[0])) { return false; } const int j = Put(d == Do::And ? dyn::JFK : d == Do::Or ? dyn::JTK : dyn::JNK); if (!Val(a[1])) { return false; } To(j); return true; }
      case Do::Not: if (!Val(a[0])) { return false; } Put(dyn::NOT); return true;
      case Do::OneOr: { if (!Val(a[0])) { return false; } const int n = Put(dyn::JF); if (!Val(a[1])) { return false; } const int j = Put(dyn::JMP); To(n); if (!Val(a[2])) { return false; } To(j); return true; }
      case Do::InTurn: if (!Val(a[0])) { return false; } Put(dyn::POP); return Val(a[1]);
      case Do::NothingFrom: if (!Val(a[0])) { return false; } Put(dyn::POP); Put(dyn::BLANK); return true;
      case Do::Compared: {
        if (!Val(a[0])) { return false; }
        const int x = Temp();
        std::vector<int> ends;
        for (int i = 1; i < a.size(); i++) {
          if (i > 1) { ends.push_back(Put(dyn::JFK)); Put(dyn::LOAD, x, Named("x")); }
          if (!Val(Args(a[i])[0])) { return false; }
          Put(dyn::DUP);
          Put(dyn::STORE, x);
          const auto b = bins.find(CodeLang::HeadOf(a[i]));
          if (b == bins.end()) { return Cannot(a[i]); }
          Put(dyn::BIN, b->second);
        }
        Outs(ends);
        return true;
      }
      case Do::MemberOf: case Do::MemberIf: case Do::Element: case Do::ElementIf: case Do::CallOf: case Do::CallIf: { std::vector<int> ends; if (!Chain(t, ends)) { return false; } Outs(ends); return true; }
      case Do::New: { if (!Val(a[0])) { return false; } bool x = false; const std::vector<uint32_t> g(a.begin() + 1, a.end()); if (!Given(g, x)) { return false; } Say(Put(x ? dyn::NEWX : dyn::NEW, x ? 0 : int(g.size())), Said(a[0])); return true; }
      case Do::StartAbove: case Do::CallAbove: {
        const std::vector<uint32_t> g(a.begin() + (d == Do::CallAbove), a.end());
        if (given) { if (f->first.empty()) { return Fail("there's no object here to go above of"); } Load(f->first); }
        bool x = false;
        if (!Given(g, x)) { return false; }
        Say(Put(x ? dyn::CALLUPX : dyn::CALLUP, x ? 0 : int(g.size()), d == Do::CallAbove ? Named(Raw(a[0])) : -1), "(intermediate value)" + (d == Do::CallAbove ? "." + Raw(a[0]) : ""));
        if (d == Do::StartAbove && !f->fields.empty()) { Put(dyn::SELF); Put(dyn::CALLM, 0, Named(f->fields)); Put(dyn::POP); }
        return true;
      }
      case Do::FunctionOf: return Function(as.empty() ? given ? "<lambda>" : "" : given ? "<lambda>" : as, Params(a[0]), a[1], {false, false, !blocks && Gives(a[1])});
      case Do::OwnFunction: case Do::OwnGen: {
        const bool own = a.size() > 2;  //its own name is had inside it
        if (own) { f->scopes.emplace_back(); Add(Raw(a[2]), false); }
        if (!Function(own ? Raw(a[2]) : as, Params(a[0]), a[1], {true, d == Do::OwnFunction, d == Do::OwnGen})) { return false; }
        if (own) { Put(dyn::DUP); Store(Raw(a[2]), true); Close(); }
        return true;
      }
      case Do::KindValue: return KindMade(as, a);
      case Do::NamedKind: return KindMade(Raw(a[0]), {a.begin() + 1, a.end()});
      case Do::Set: return Fail("that gives no value here");
      case Do::After: case Do::Before: {
        const uint32_t s = a[0];
        const auto b = Args(s);
        if (Is(s, Do::Change)) { return Changed(s, d == Do::After ? 1 : 2); }
        if (Is(s, Do::Take)) { if (!TakeAway(b[0])) { return false; } return PutTruth(true); }
        if (!Is(s, Do::Set)) { return Cannot(t); }
        const Do k = What(b[0]);
        if (k == Do::MemberOf || k == Do::Element) {
          const auto p = Args(b[0]);
          const int x = Temp();
          if (!Val(p[0]) || (k == Do::Element && !Val(p[1])) || !Val(b[1])) { return false; }
          Put(dyn::DUP);
          Put(dyn::STORE, x);
          if (k == Do::Element) { Put(dyn::SETITEM); } else { Put(dyn::SETMEMBER, Named(Raw(p[1]))); }
          Put(dyn::LOAD, x, Named("x"));
          return true;
        }
        if (!Val(b[1], k == Do::Name ? Raw(b[0]) : "")) { return false; }
        Put(dyn::DUP);
        return Target(b[0], false);
      }
      case Do::ListOf: case Do::FixedOf: case Do::SetOf_: {
        const bool all = std::ranges::any_of(a, [&](uint32_t x) { return Is(x, Do::AllOf_); });
        if (!all && a.size() < 10000) { for (uint32_t x : a) { if (!Val(x)) { return false; } } Put(d == Do::ListOf ? dyn::LISTOF : d == Do::FixedOf ? dyn::FIXEDOF : dyn::SETOF, int(a.size())); return true; }
        Put(d == Do::SetOf_ ? dyn::SETOF : dyn::LISTOF, 0);
        for (uint32_t x : a) { const bool s = Is(x, Do::AllOf_); if (!Val(s ? Args(x)[0] : x)) { return false; } Put(s ? dyn::SPREAD : dyn::APPEND); }
        if (d == Do::FixedOf) { Put(dyn::FIX); }
        return true;
      }
      case Do::MapOf: case Do::ObjectOf: {
        Put(dyn::MAPOF, 0, d == Do::MapOf ? dyn::Table::DICT : dyn::Table::OBJECT);
        for (uint32_t x : a) {
          const auto b = Args(x);
          switch (What(x)) {
            case Do::AllOf_: if (!Val(b[0])) { return false; } Put(dyn::SPREADIN); continue;
            case Do::NamedPair: PutText(Raw(b[0])); if (!Val(b[1], Raw(b[0]))) { return false; } break;
            case Do::PairOf: if (!Val(b[0]) || !Val(b[1])) { return false; } break;
            case Do::Method: case Do::GenMethod: PutText(Raw(b[0])); if (!Function(Raw(b[0]), Params(b[1]), b[2], {true, false, Is(x, Do::GenMethod)})) { return false; } break;
            case Do::ReadBy: PutText(Raw(b[0])); if (!Function(Raw(b[0]), {}, b[1], {true})) { return false; } Put(dyn::READER); break;
            default: return Cannot(x);
          }
          Put(dyn::PUTIN);
        }
        return true;
      }
      case Do::ListThrough: case Do::MapThrough: case Do::SetThrough: case Do::GenThrough: return Through(t);
      case Do::Woven: case Do::Together: case Do::Joined_: for (uint32_t x : a) { if (!Val(x)) { return false; } } Put(dyn::WOVEN, int(a.size())); return true;
      case Do::TextOf: if (!Val(a[0])) { return false; } Put(dyn::WOVEN, 1); return true;
      case Do::ShownCode: if (!Val(a[0])) { return false; } Put(dyn::SHOWN); return true;
      case Do::ByForm: if (!Val(a[0]) || !Val(a[1])) { return false; } Put(dyn::FORMED); return true;
      case Do::SortName: if (Is(a[0], Do::Name) && !Known(Raw(a[0])) && !IsGlobal(Raw(a[0]))) { return PutText("undefined"); } if (!Val(a[0])) { return false; } Put(dyn::KINDNAME); return true;
      case Do::MadeBy: if (!Val(a[0]) || !Val(a[1])) { return false; } Put(dyn::ISA); return true;
      case Do::Give: if (a.empty()) { Put(dyn::BLANK); } else if (!Val(a[0])) { return false; } Put(dyn::YIELD); return true;
      case Do::GiveAll: { if (!Val(a[0])) { return false; } Put(dyn::ITERATE); const int top = Here(), n = Put(dyn::NEXT, 0, 1); Put(dyn::YIELD); Put(dyn::POP); Put(dyn::JMP, top); To(n); return true; }  //PROBLEM: what's sent in isn't sent on
      default: return Cannot(t);
    }
  }
  bool IsGlobal(const std::string& n) const { return names.functions.contains(n) || names.constants.contains(n) || names.modules.contains(n) || std::ranges::any_of(names.kinds, [&](const auto& k) { return k.name == n; }); }

  bool Make() {
    const auto a = Args(prog.term);
    Begin(lang.name + "'s start");
    f->p.name = "";
    if (!blocks) { std::vector<std::pair<std::string, bool>> ns; NamesIn(prog.term, true, ns); for (const auto& [n, x] : ns) { Add(n, false, false); } }
    else {
      std::vector<std::pair<std::string, bool>> ns;
      for (uint32_t t : a) { NamesIn(t, true, ns); }
      for (const auto& [n, x] : ns) { Add(n); Put(dyn::BLANK); Store(n, true); }
      for (uint32_t t : a) { NamesIn(t, false, ns); }
      for (const auto& [n, x] : ns) { Add(n, x); }
      for (item = 0; item < a.size(); item++) { if (Is(a[item], Do::Define) || Is(a[item], Do::DefineGen)) { if (!Define(a[item])) { return false; } } }
    }
    for (item = 0; item < a.size(); item++) { if (!Doit(a[item])) { return false; } }
    Put(dyn::BLANK);
    Put(dyn::RETURN);
    Seal();
    for (auto& g : fns) { code.fns.push_back(std::move(g->p)); }
    return err.empty();
  }
};
