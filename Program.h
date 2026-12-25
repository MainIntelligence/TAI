#pragma once
#include <map>
#include <optional>
#include <string>
#include <unordered_map>
#include <vector>
#include "Code.h"
#include "Machine.h"
#include "Values.h"

/******************** PROGRAMS TO INSTRUCTIONS ***********************/
/* A program's meaning (Code.h: a term of concepts under computing) made into instructions (Machine.h), whatever language it
   was read from; worked over from MILang's compiler (MILang/Parse/OCGenerator.h). Here names are looked for and kinds of
   value checked. An operation is done just as its concept says or not at all: wrapping-sum-of goes round past 64 bits,
   sum-of has no end, which the machine can't do. How values are kept on the stack: a number as it is, a struct as a
   pointer to it, an array as a pointer to its first element */

/* C: a language whose numbers have sizes (a rule: of its rows file, Code.h) does its sums by them. What both sides become
   (Common) is told here, and its instructions stop where a sum doesn't fit. Values on the stack are kept as their kind
   holds them: a 32-bit number widened to 64 with its sign, or with 0s if it has none; a decimal as the bits of a 64-bit one,
   a 32-bit one rounded to it */

//The concepts it knows how to do: name here, key
#define DOINGS(X) \
  X(Whole, "whole-program") X(Block, "block-of") X(Declare, "declare") X(DeclareAll, "declare-all") X(Define, "define-function") \
  X(Struct, "define-struct") X(Variant, "define-variant") X(Member, "member") X(Param, "parameter") \
  X(If, "if-then") X(While, "while-loop") X(Until, "until-loop") X(For, "for-loop") X(Break, "stop-loop") X(Continue, "next-round") \
  X(Return, "give-back") X(Match, "match-on") X(When, "when-is") X(Otherwise, "otherwise") X(Nothing, "do-nothing") X(CallOf, "call") \
  X(InTurn, "in-turn") X(Show, "show") X(Set, "set-to") X(Change, "change-by") X(Before, "value-before") X(After, "value-after") \
  X(Sum, "wrapping-sum-of") X(Diff, "wrapping-difference-of") X(Prod, "wrapping-product-of") X(Quot, "quotient-toward-zero") X(Rest, "remainder-toward-zero") \
  X(Either, "bits-in-either") X(One, "bits-in-one") X(Both, "bits-in-both") X(Up, "bits-moved-up") X(Down, "bits-moved-down") \
  X(Neg, "wrapping-negative-of") X(Flip, "bits-flipped") X(Not, "not-true") X(And, "both-true") X(Or, "either-true") X(Always, "always-true") \
  X(Eq, "equal-to") X(Ne, "unequal-to") X(Lt, "less-than") X(Ge, "at-least") X(Gt, "more-than") X(Le, "at-most") \
  X(NoValue, "no-value") X(Const, "constant") X(Pointer, "pointer-to") X(Array, "array-of") \
  X(S64, "signed-64") X(N64, "unsigned-64") X(S32, "signed-32") X(N32, "unsigned-32") X(S16, "signed-16") X(N16, "unsigned-16") X(S8, "signed-8") X(N8, "unsigned-8") \
  X(Element, "element-of") X(MemberOf, "member-of") X(ValueAt, "value-at") X(Address, "address-of") X(ListOf, "list-of") \
  /*sums by the size of what's in them: in the order of PLAIN*/ \
  X(KSum, "kinded-sum-of") X(KDiff, "kinded-difference-of") X(KProd, "kinded-product-of") X(KQuot, "kinded-quotient-of") X(KRest, "kinded-remainder-of") \
  X(KEither, "kinded-bits-in-either") X(KOne, "kinded-bits-in-one") X(KBoth, "kinded-bits-in-both") X(KUp, "kinded-bits-moved-up") X(KDown, "kinded-bits-moved-down") \
  X(KEq, "kinded-equal-to") X(KNe, "kinded-unequal-to") X(KLt, "kinded-less-than") X(KGe, "kinded-at-least") X(KGt, "kinded-more-than") X(KLe, "kinded-at-most") \
  X(KNeg, "kinded-negative-of") X(KFlip, "kinded-bits-flipped") \
  X(Union, "define-union") X(Numbers, "define-numbers") X(NumberName, "number-name") X(NumbersOf, "numbers-of") X(NameKind, "name-kind") X(Nameless, "nameless") \
  X(Prototype, "declare-function") X(Kept, "kept") X(MemberStarts, "member-starts") \
  X(DoWhile, "do-then-while") X(Choose, "choose-by-number") X(FromHere, "from-here") X(FromOther, "from-here-otherwise") X(StopChoosing, "stop-choosing") \
  X(Quit, "stop-program") X(PrintBy, "print-by-form") X(OneOr, "one-or-other") X(Never, "never-true") \
  X(Truth, "yes-or-no") X(D64, "decimal-64") X(D32, "decimal-32") \
  X(Asked, "memory-asked-for") X(GivenBack, "memory-given-back") X(Resized, "memory-resized") X(Nowhere, "nowhere") \
  X(Converted, "converted-to") X(SizeOf, "size-of") X(SizeOfKind, "size-of-kind") X(CharNumber, "number-of-character") X(Joined, "joined-texts") \
  /*in the order of mach::Maths, Maths2*/ \
  X(Sqrt, "square-root-of") X(Cbrt, "cube-root-of") X(Floor, "whole-below") X(Ceil, "whole-above") X(Round, "nearest-whole") X(Trunc, "whole-part-of") \
  X(Sin, "sine-of") X(Cos, "cosine-of") X(Tan, "tangent-of") X(Asin, "arcsine-of") X(Acos, "arccosine-of") X(Atan, "arctangent-of") \
  X(Exp, "exponential-of") X(Log, "logarithm-of") X(Log2, "logarithm-2-of") X(Log10, "logarithm-10-of") \
  X(Pow, "decimal-power-of") X(Fmod, "decimal-remainder-of") X(Angle, "angle-of") X(Hypot, "longest-side-of")

struct ToMachine {
  enum struct Do : uint8_t {
    None,   //a concept it has no way to do
    Name, Number, Text, Character,
    #define X(id, key) id,
    DOINGS(X)
    #undef X
  };
  //A kind of value: a number of so many bits, or a struct; and how many pointers deep
  struct Kind {
    int prim = mach::I64, depth = 0, st = -1;
    bool cnst = false;    //can't be changed (a pointer: what it points to can't)
    bool nothing = false; //nothing at all; a pointer to it is one to anything
    bool truth = false;   //only 0 or 1
    int en = -1;          //one of an enum's numbers
    bool Struct() const { return st >= 0 && !depth; }
    bool Pointer() const { return depth > 0; }
    bool Char() const { return !depth && st < 0 && (prim == mach::I8 || prim == mach::U8); }
    bool Same(const Kind& o) const { return prim == o.prim && depth == o.depth && st == o.st && nothing == o.nothing; }
    bool Decimal() const { return !depth && st < 0 && prim >= mach::F64; }
    bool Number() const { return !depth && st < 0 && !nothing; }
    Kind At() const { Kind k = *this; k.depth--; return k; }
    Kind To() const { Kind k = *this; k.depth++; return k; }
    int Held() const { return depth ? mach::I64 : prim; }
  };
  struct Var { int i = 0; Kind kind; int count = 0; bool global = false; std::optional<int64_t> known = std::nullopt; };  //count: an array's length, 0 if it's none
  struct Field { std::string name; Kind kind; int count = 0, off = 0; };
  struct Shape {  //a struct's fields, each at a multiple of its own size; a variant holds one at a time, which is said in its first 2 bytes
    std::string name;
    std::vector<Field> fields;
    int size = 0, align = 1;
    bool variant = false;
    bool row = false;     //an array in an array: its one field is what's in it
    bool overlaid = false;  //a union: all in the same place
    bool known = true;    //false: only named so far
    int Find(const std::string& n) const { for (int i = 0; i < fields.size(); i++) { if (fields[i].name == n) { return i; } } return -1; }
  };
  struct Func { int i = 0; bool gives = false; Kind ret; std::vector<Kind> params; int from = -1; bool made = false; };  //from: the part it's first told in
  struct Label { int at = -1; std::vector<int> uses; };  //a place jumped to, maybe not yet known
  struct Loop { Label* out; Label* next; bool pick = false; };  //pick: a switch, next being the loop's it's in
  struct Place {                  //what can be changed: a variable, an array's element (its index on the stack, or in local xi), or what a pointer on the stack is to
    enum { VAR, INDEXED, MEMORY } k = VAR;
    Var var;
    int xi = -1, off = 0;
    Kind kind;
    bool OnStack() const { return k == MEMORY || (k == INDEXED && xi < 0); }
  };

  const Program& prog;
  CodeLang& lang;
  char text, character;           //what's round one in the language
  bool kinded, anyptr, texted, fixedglobals, anynumber, sonumber, first, frommain, twice, bareconst, passover;  //the language's rules
  std::vector<CodeLang::Item> items;
  std::map<std::pair<int, uint32_t>, std::vector<int>> places;  //Program.lines, definitions put in
  mach::Code code;
  std::string err;
  std::vector<int> lines;         //by what's being done (Function.at): its line, 0 not known

  std::unordered_map<uint32_t, Do> does;
  std::vector<std::map<std::string, Var>> scopes;  //the first holds the globals
  std::vector<Shape> shapes;
  std::map<std::string, int> shapeOf;
  std::map<std::string, Func> funcs;
  std::map<std::string, int> textOf;
  std::map<std::pair<int, uint32_t>, int> met;     //how many of a term have been met in an item (Line)
  std::unordered_map<uint32_t, std::optional<int64_t>> consts;
  std::map<std::string, std::pair<Kind, int>> kinds;     //names of kinds (typedef), and an array's length
  std::map<std::string, int> enumOf;
  std::vector<Kind> enums;
  std::map<std::string, std::pair<int64_t, int>> numbers;  //an enum's numbers by name, and which enum's
  std::map<uint32_t, int> shaped;                        //a struct already made, by its term
  struct Later { Var v; uint32_t init; int item; };
  std::vector<Later> later;                              //what globals start as: done first of all when it runs
  std::vector<Loop> loops;
  mach::Function fn;
  const Func* cur = nullptr;      //the function being made, none at the start
  int ret = -1;                   //its local that says where a struct it gives back goes
  int item = 0, line = 0, hidden = 0;
  int last = -1, prev = -1;       //where the last instruction starts, and the one before: -1 if something jumps past it

  ToMachine(const Program& p, CodeLang& l) : prog(p), lang(l), text(l.text), character(l.character) {
    auto rule = [&](const char* s) { return l.rules.contains(s); };
    kinded = rule("numbers have sizes");
    anyptr = rule("a pointer to anything is any pointer");
    texted = rule("texts can be pointed to as if they could change");
    fixedglobals = rule("globals start as constants");
    anynumber = rule("any number is an enum's");
    sonumber = rule("so or not is a number");
    first = rule("declared first");
    frommain = rule("starts at main");
    twice = rule("globals can be told twice");
    bareconst = rule("a constant can start as nothing");
    passover = rule("a choice can pass over what's declared");
    #define X(id, key) if (const uint32_t c = CodeLang::Concept(key)) { does[c] = Do::id; }
    DOINGS(X)
    #undef X
  }

  /******************** THE MEANING ***********************/
  static uint32_t Head(uint32_t t) { const Term& x = terms.Get(t); return x.k == TK::App ? x.args[0] : t; }
  static std::vector<uint32_t> Args(uint32_t t) { const Term& x = terms.Get(t); return x.k == TK::App ? std::vector<uint32_t>(x.args.begin() + 1, x.args.end()) : std::vector<uint32_t>(); }
  static std::string Raw(uint32_t t) { return CodeLang::Raw(t); }
  Do What(uint32_t t) const {
    if (auto it = does.find(Head(t)); it != does.end()) { return it->second; }
    const std::string s = Raw(t);
    if (s.empty()) { return Do::None; }
    return std::isdigit((unsigned char)s[0]) ? Do::Number : s[0] == text ? Do::Text : s[0] == character ? Do::Character : Do::Name;
  }
  bool Fail(const std::string& s) {
    if (err.empty()) { err = (line ? "line " + std::to_string(line) + ": " : "") + s; }
    return false;
  }
  bool Cannot(uint32_t t) { return Fail("I have no way to do " + TermStr(Head(t)) + " exactly as it's meant"); }
  //What's being done, from here on: its line, for errors
  void Doing(uint32_t t) {
    const auto it = places.find({item, t});
    if (it != places.end()) { int& n = met[{item, t}]; if (n < it->second.size()) { line = it->second[n++]; } }
    Mark(line);
  }
  void Mark(int l) { line = l; lines.push_back(l); fn.at.push_back({fn.code.size(), lines.size() - 1}); }

  /******************** NUMBERS KNOWN BEFOREHAND ***********************/
  bool Chars(uint32_t t, std::string& out) {  //what's between the quotes. PROBLEM: escapes are C's in every language (stage 7)
    if (What(t) == Do::Joined) { for (uint32_t a : Args(t)) { if (!Chars(a, out)) { return false; } } return true; }
    const std::string s = Raw(t);
    for (size_t i = 1; i + 1 < s.size(); i++) {
      if (s[i] != '\\') { out += s[i]; continue; }
      switch (s[++i]) {
        case 'n': out += '\n'; break;
        case 't': out += '\t'; break;
        case 'r': out += '\r'; break;
        case 'a': out += '\a'; break;
        case 'b': out += '\b'; break;
        case 'f': out += '\f'; break;
        case 'v': out += '\v'; break;
        case '?': out += '?'; break;
        case '0': case '1': case '2': case '3': case '4': case '5': case '6': case '7': {
          int v = 0;
          const size_t b = i;
          for (; i < b + 3 && s[i] >= '0' && s[i] <= '7'; i++) { v = v * 8 + s[i] - '0'; }
          i--;
          out += char(v);
          break;
        }
        case 'x': {
          int v = 0;
          const size_t b = ++i;
          for (; std::isxdigit((unsigned char)s[i]); i++) { v = (v * 16 + (std::isdigit((unsigned char)s[i]) ? s[i] - '0' : std::tolower(s[i]) - 'a' + 10)) & 0xFFF; }
          if (b == i || v > 255) { return Fail("\\x needs a number up to ff after it"); }
          i--;
          out += char(v);
          break;
        }
        case '\\': case '\'': case '"': out += s[i]; break;
        default: return Fail(std::string("I don't know what \\") + s[i] + " means in a text");
      }
    }
    return true;
  }
  //The number t always is, if that's known without running it
  std::optional<int64_t> Known(uint32_t t) {
    if (kinded) { return KnownKind(t); }
    if (auto it = consts.find(t); it != consts.end()) { return it->second; }
    std::optional<int64_t> v;
    const auto a = Args(t);
    const Do d = What(t);
    if (d == Do::Number) {
      uint64_t n = 0;
      bool ok = true;
      for (char c : Raw(t)) { const uint64_t k = c - '0'; ok = ok && n <= (UINT64_MAX - k) / 10; n = n * 10 + k; }
      if (ok) { v = int64_t(n); } else { Fail(Raw(t) + " is more than 64 bits hold"); }
    }
    else if (d == Do::Character) {
      std::string s;
      if (Chars(t, s)) { if (s.size() == 1) { v = (signed char)s[0]; } else { Fail(Raw(t) + " should be one character"); } }
    }
    else if (d == Do::Always) { v = 1; }
    else if (a.size() == 1 && (d == Do::Neg || d == Do::Flip || d == Do::Not)) {
      if (const auto x = Known(a[0])) { v = d == Do::Neg ? mach::Sub(0, *x) : d == Do::Flip ? ~*x : !*x; }
    }
    else if (a.size() == 2 && (Binary(d) != mach::NOP || d == Do::And || d == Do::Or)) {
      const auto x = Known(a[0]), y = Known(a[1]);
      if (x && y) {
        const int64_t l = *x, r = *y;
        switch (d) {
          case Do::Sum: v = mach::Add(l, r); break;
          case Do::Diff: v = mach::Sub(l, r); break;
          case Do::Prod: v = mach::Mul(l, r); break;
          case Do::Quot: if (r) { v = r == -1 ? mach::Sub(0, l) : l / r; } break;  //by 0: left for when it runs
          case Do::Rest: if (r) { v = r == -1 ? 0 : l % r; } break;
          case Do::Either: v = l | r; break;
          case Do::One: v = l ^ r; break;
          case Do::Both: v = l & r; break;
          case Do::Up: v = int64_t(uint64_t(l) << (r & 63)); break;
          case Do::Down: v = l >> (r & 63); break;
          case Do::And: v = l && r; break;
          case Do::Or: v = l || r; break;
          case Do::Eq: v = l == r; break;
          case Do::Ne: v = l != r; break;
          case Do::Lt: v = l < r; break;
          case Do::Ge: v = l >= r; break;
          case Do::Gt: v = l > r; break;
          case Do::Le: v = l <= r; break;
          default: break;
        }
      }
    }
    return consts[t] = v;
  }
  static mach::Op Binary(Do d) {
    switch (d) {
      case Do::Sum: return mach::ADD;    case Do::Diff: return mach::SUB; case Do::Prod: return mach::MUL;
      case Do::Quot: return mach::DIV;   case Do::Rest: return mach::REM;
      case Do::Either: return mach::OR;  case Do::One: return mach::XOR;  case Do::Both: return mach::AND;
      case Do::Up: return mach::SHL;     case Do::Down: return mach::SHR;
      case Do::Eq: return mach::EQ;      case Do::Ne: return mach::NE;    case Do::Lt: return mach::LT;
      case Do::Ge: return mach::GE;      case Do::Gt: return mach::GT;    case Do::Le: return mach::LE;
      default: return mach::NOP;
    }
  }
  static bool Comparing(mach::Op o) { return o >= mach::EQ && o <= mach::LE; }
  static bool Small(int64_t v) { return v >= INT32_MIN && v <= INT32_MAX; }

  /******************** SIZES ***********************/
  static bool Kinded(Do d) { return d >= Do::KSum && d <= Do::KFlip; }
  static Do Base(Do d) {  //the operation, its size aside
    static constexpr Do PLAIN[] = {Do::Sum, Do::Diff, Do::Prod, Do::Quot, Do::Rest, Do::Either, Do::One, Do::Both, Do::Up, Do::Down, Do::Eq, Do::Ne, Do::Lt, Do::Ge, Do::Gt, Do::Le, Do::Neg, Do::Flip};
    return Kinded(d) ? PLAIN[int(d) - int(Do::KSum)] : d;
  }
  static bool Compares(Do b) { return Comparing(Binary(b)); }
  static bool Shifts(Do b) { return b == Do::Up || b == Do::Down; }
  static bool Maths(Do d) { return d >= Do::Sqrt && d <= Do::Hypot; }
  static Kind Prim(int p) { return {.prim = p}; }
  static Kind Promote(const Kind& k) { return !k.Number() ? k : k.Decimal() || mach::SizeOf(k.prim) >= 4 ? Prim(k.prim) : Prim(mach::I32); }  //an int at least
  //What both sides of a sum become
  static Kind Common(const Kind& a, const Kind& b) {
    for (int p : {mach::F64, mach::F32}) { if (a.prim == p || b.prim == p) { return Prim(p); } }
    const int x = Promote(a).prim, y = Promote(b).prim;
    for (int p : {mach::U64, mach::I64, mach::U32}) { if (x == p || y == p) { return Prim(p); } }
    return Prim(mach::I32);
  }
  static int64_t DigitsOf(const std::string& s) { uint64_t v = 0; std::from_chars(s.data(), s.data() + s.size(), v); return int64_t(v); }
  static Kind NumberKind(const std::string& s) {  //what follows it says (Code.h Canon)
    if (s.find_first_of(".e") != std::string::npos) { return Prim(s.back() == 'f' ? mach::F32 : mach::F64); }
    return Prim(s.ends_with("ul") ? mach::U64 : s.back() == 'l' ? mach::I64 : s.back() == 'u' ? mach::U32 : mach::I32);
  }
  static int64_t Do2(Do b, int p, int64_t l, int64_t r, bool& no) {
    using namespace mach;
    Fault f = NONE;
    int64_t v = 0;
    const bool u = p == U64;
    switch (b) {
      case Do::Sum: v = Typed<ADDT>(p, l, r, f); break;
      case Do::Diff: v = Typed<SUBT>(p, l, r, f); break;
      case Do::Prod: v = Typed<MULT>(p, l, r, f); break;
      case Do::Quot: v = Typed<DIVT>(p, l, r, f); break;
      case Do::Rest: v = Typed<REMT>(p, l, r, f); break;
      case Do::Up: v = Typed<SHLT>(p, l, r, f); break;
      case Do::Down: v = Typed<SHRT>(p, l, r, f); break;
      case Do::Either: v = l | r; break;
      case Do::One: v = l ^ r; break;
      case Do::Both: v = l & r; break;
      case Do::Eq: v = l == r; break;
      case Do::Ne: v = l != r; break;
      case Do::Lt: v = u ? uint64_t(l) < uint64_t(r) : l < r; break;
      case Do::Ge: v = u ? uint64_t(l) >= uint64_t(r) : l >= r; break;
      case Do::Gt: v = u ? uint64_t(l) > uint64_t(r) : l > r; break;
      case Do::Le: v = u ? uint64_t(l) <= uint64_t(r) : l <= r; break;
      default: no = true;
    }
    no = no || f != NONE;
    return v;
  }
  //What's worked out of a term, till a name comes to mean something else (Changed)
  std::unordered_map<uint32_t, std::optional<int64_t>> knownNow;
  std::unordered_map<uint32_t, Kind> kindNow;
  void Changed() { knownNow.clear(); kindNow.clear(); }
  std::optional<int64_t> KnownKind(uint32_t t) {
    if (auto it = knownNow.find(t); it != knownNow.end()) { return it->second; }
    const auto v = KnownKind0(t);
    knownNow[t] = v;
    return v;
  }
  std::optional<int64_t> KnownKind0(uint32_t t) {
    const auto a = Args(t);
    const Do d = What(t);
    bool no = false;
    auto as = [&](uint32_t x, const Kind& to) -> std::optional<int64_t> {  //x, as to
      const Kind k = TypeOf(x);
      const auto v = Known(x);
      if (!v || !k.Number() || k.Decimal() || to.Decimal()) { return std::nullopt; }
      return to.truth ? *v != 0 : mach::Convert(k.prim, to.prim, *v, no);
    };
    switch (d) {
      case Do::Number: { const std::string s = Raw(t); if (NumberKind(s).Decimal()) { return std::nullopt; } return DigitsOf(s); }
      case Do::Character: { std::string s; if (!Chars(t, s)) { return std::nullopt; } if (s.size() != 1) { Fail(Raw(t) + " should be one character"); return std::nullopt; } return (signed char)s[0]; }
      case Do::CharNumber: return Known(a[0]);
      case Do::Always: return 1;
      case Do::Never: case Do::Nowhere: return 0;
      case Do::Name: {
        if (const Var* v = Find(Raw(t))) { return cur || !fixedglobals ? v->known : std::nullopt; }
        if (auto it = numbers.find(Raw(t)); it != numbers.end()) { return it->second.first; }
        return std::nullopt;
      }
      case Do::SizeOfKind: { Kind k; int c = 0; if (!KindOf(a[0], k, &c) || c < 0) { return std::nullopt; } return int64_t(SizeOf(k)) * std::max(c, 1); }
      case Do::SizeOf: return What(a[0]) == Do::Text || What(a[0]) == Do::Joined ? TextSize(a[0]) : int64_t(SizeOf(Whole(a[0])));
      case Do::Converted: { Kind k; if (!KindOf(a[0], k)) { return std::nullopt; } if (k.Pointer()) { const auto v = Known(a[1]); return v && !*v ? v : std::nullopt; } return k.Number() ? as(a[1], k) : std::nullopt; }
      case Do::OneOr: { const auto q = Known(a[0]); if (!q) { return std::nullopt; } const Kind k = TypeOf(t); return k.Number() ? as(a[*q ? 1 : 2], k) : std::nullopt; }
      case Do::Not: { const auto v = Known(a[0]); return v ? std::optional<int64_t>(!*v) : std::nullopt; }
      case Do::And: case Do::Or: {
        const auto x = Known(a[0]);
        if (x && (*x != 0) == (d == Do::Or)) { return d == Do::Or; }
        const auto y = Known(a[1]);
        return x && y ? std::optional<int64_t>(*y != 0) : std::nullopt;
      }
      default: break;
    }
    if (!Kinded(d)) { return std::nullopt; }
    const Do b = Base(d);
    const Kind l = TypeOf(a[0]);
    if (b == Do::Neg || b == Do::Flip) {
      const Kind k = Promote(l);
      const auto v = as(a[0], k);
      if (!v || no) { return std::nullopt; }
      const int64_t x = b == Do::Neg ? Do2(Do::Diff, k.prim, 0, *v, no) : mach::Convert(mach::I64, k.prim, ~*v, no);
      return no ? std::nullopt : std::optional<int64_t>(x);
    }
    const Kind r = TypeOf(a[1]);
    if (!l.Number() || !r.Number()) { return std::nullopt; }
    const Kind k = Shifts(b) ? Promote(l) : Common(l, r);
    const auto x = as(a[0], k), y = as(a[1], Shifts(b) ? Promote(r) : k);
    if (!x || !y || k.Decimal() || no) { return std::nullopt; }
    const int64_t v = Do2(b, k.prim, *x, *y, no);
    return no ? std::nullopt : std::optional<int64_t>(v);
  }
  int64_t TextSize(uint32_t t) { std::string s; return Chars(t, s) ? s.size() + 1 : 0; }

  //What's on the stack, of one kind, made another
  void Become(const Kind& from, const Kind& to) {
    if (!to.Number()) { return; }
    if (to.truth) {
      if (from.truth) { return; }
      if (from.Decimal()) { Literal(0); Put(mach::FEQ); Put(mach::NOT); return; }  //0 is the decimal 0 too
      Put(mach::NOT);
      Put(mach::NOT);
      return;
    }
    const int f = from.Held(), t = to.prim;
    if (f == t || from.Pointer()) { return; }
    if (f < mach::F64 && t < mach::F64) {
      const bool wider = mach::SizeOf(t) > mach::SizeOf(f);
      if (mach::SizeOf(t) == 8 || (wider && (t % 2 == 0 || f % 2 == 1))) { return; }  //it's held as wide already
    }
    if (f == mach::F32 && t == mach::F64) { return; }
    Put(mach::CONV, f, t);
  }
  //Could a value of kind from (t's) be put where one of kind to is wanted? Says why not
  bool Suits(const Kind& to, const Kind& from, uint32_t t) {
    if (to.Struct() || from.Struct()) { return to.Same(from) || Fail("it needs a " + Called(to) + ", not a " + Called(from)); }
    if (from.nothing && !from.depth) { return Fail("there's no value there"); }
    const auto n = Known(t);
    const bool zero = n && !*n && !from.Pointer();
    if (to.Pointer() && from.Pointer()) {
      if (n && !*n) { return true; }
      if (!to.Same(from) && !(to.depth == 1 && to.nothing) && !(from.depth == 1 && from.nothing && anyptr)) { return Fail("it needs a " + Called(to) + ", and a " + Called(from) + " isn't one unless it's told to be: (" + (to.nothing ? "void" : "...") + " *)"); }
      return KeepsConst(to, from);
    }
    if (to.Pointer()) { return zero || Fail("it needs a " + Called(to) + ", not a number"); }
    if (from.Pointer()) { return to.truth || Fail("a pointer isn't a number"); }
    if (to.en >= 0 && from.en != to.en && !anynumber) { return Fail("a number isn't one of an enum's unless it's told to be"); }
    return true;
  }
  //t's value onto the stack, as kind to
  bool Into(const Kind& to, uint32_t t) {
    if (!kinded) { return KeepsConst(to, TypeOf(t)) && Plain(t); }
    const Kind from = TypeOf(t);
    if (!err.empty() || !Suits(to, from, t)) { return false; }
    if (const auto n = Known(t); n && to.Number() && !to.Decimal() && from.Number() && !from.Decimal()) {
      bool no = false;
      Literal(to.truth ? *n != 0 : mach::Convert(from.prim, to.prim, *n, no));
      return true;
    }
    if (!Value(t)) { return false; }
    Become(from, to);
    return true;
  }
  //Two values of kind k on the stack, put together
  bool Together(Do b, const Kind& k) {
    using namespace mach;
    const bool u = k.prim == U64;
    if (k.Decimal()) {
      switch (b) {
        case Do::Sum: Put(FADD); break;
        case Do::Diff: Put(FSUB); break;
        case Do::Prod: Put(FMUL); break;
        case Do::Quot: Put(FDIV); break;
        case Do::Eq: Put(FEQ); return true;
        case Do::Ne: Put(FEQ); Put(NOT); return true;
        case Do::Lt: Put(FLT); return true;
        case Do::Le: Put(FLE); return true;
        case Do::Gt: Put(SWAP, 1, 2); Put(FLT); return true;
        case Do::Ge: Put(SWAP, 1, 2); Put(FLE); return true;
        default: return Fail("that's only done to whole numbers, not decimals");
      }
      if (k.prim == F32) { Put(CONV, F64, F32); }
      return true;
    }
    switch (b) {
      case Do::Sum: Put(ADDT, k.prim); break;
      case Do::Diff: Put(SUBT, k.prim); break;
      case Do::Prod: Put(MULT, k.prim); break;
      case Do::Quot: Put(DIVT, k.prim); break;
      case Do::Rest: Put(REMT, k.prim); break;
      case Do::Up: Put(SHLT, k.prim); break;
      case Do::Down: Put(SHRT, k.prim); break;
      case Do::Lt: Put(u ? LTU : LT); break;
      case Do::Ge: Put(u ? GEU : GE); break;
      case Do::Gt: Put(u ? GTU : GT); break;
      case Do::Le: Put(u ? LEU : LE); break;
      default: Put(Binary(b));
    }
    return true;
  }
  //l and r as what both become: that kind, their values on the stack
  bool Both(Do b, uint32_t l, uint32_t r, Kind& k) {
    const Kind lk = TypeOf(l), rk = TypeOf(r);
    if (!err.empty()) { return false; }
    if (lk.Struct() || rk.Struct()) { return Fail("a whole struct can't be used as a number"); }
    if (!lk.Number() || !rk.Number()) { return Fail(lk.nothing || rk.nothing ? "there's no value there" : "a pointer isn't a number"); }
    k = Shifts(b) ? Promote(lk) : Common(lk, rk);
    return Into(k, l) && Into(Shifts(b) ? Promote(rk) : k, r);
  }
  bool WithPointers(uint32_t t, Do b) {  //do they need what's done with pointers?
    const auto a = Args(t);
    const Kind l = TypeOf(a[0]), r = TypeOf(a[1]);
    if (!l.Pointer() && !r.Pointer()) { return false; }
    if (Compares(b) && l.Pointer() != r.Pointer()) { const auto n = Known(a[l.Pointer() ? 1 : 0]); if (!n || *n) { Fail("a pointer is only compared with another, or with nowhere"); } }
    for (const Kind* k : {&l, &r}) { if (k->Decimal()) { Fail("a pointer is only moved by a whole number"); } if (k->nothing && k->depth == 1 && !Compares(b)) { Fail("a pointer to anything can't be moved: how big what's there is isn't known"); } }
    return true;
  }

  /******************** INSTRUCTIONS ***********************/
  template<class... A> void Put(mach::Op op, A... a) {
    prev = last;
    last = fn.code.size();
    fn.code.push_back(op);
    (fn.code.push_back(mach::Word(a)), ...);
  }
  bool Last(mach::Op op) const { return last >= 0 && fn.code[last] == op; }
  mach::Word Drop() {  //takes the last instruction off, gives its operand
    const mach::Word v = fn.code[last + 1];
    fn.code.resize(last);
    last = prev;
    prev = -1;
    return v;
  }
  void Here(Label& l) { l.at = fn.code.size(); for (int u : l.uses) { fn.code[u] = l.at; } last = prev = -1; }
  template<class... A> void Jump(mach::Op op, Label& l, A... a) {
    Put(op, a..., l.at);
    if (l.at < 0) { l.uses.push_back(fn.code.size() - 1); }
  }
  void Literal(int64_t v) {
    if (Small(v)) { Put(mach::PUSH, v); return; }
    mach::Word w[2];
    std::memcpy(w, &v, 8);
    Put(mach::PUSHL, w[0], w[1]);
  }
  void AddConst(int64_t v) {
    if (!v) { return; }
    if (Small(v)) { Put(mach::ADDV, v); } else { Literal(v); Put(mach::ADD); }
  }
  int TakeConst() { return Last(mach::ADDV) ? Drop() : 0; }  //what was just added to a pointer, for the instruction that uses it to add
  void LoadFrom(const Kind& k) {
    const int off = TakeConst();
    if (Last(mach::LOADL) && Object(false, fn.code[last + 1]).type == mach::I64) { const int v = Drop(); Put(mach::LOADPL, v, k.Held(), off); }
    else if (Last(mach::LOADG) && Object(true, fn.code[last + 1]).type == mach::I64) { const int v = Drop(); Put(mach::LOADPG, v, k.Held(), off); }
    else { Put(mach::LOADP, k.Held(), off); }
  }
  void Load(const Var& v) { Put(v.global ? mach::LOADG : mach::LOADL, v.i); }
  void Store(const Var& v) { Put(v.global ? mach::STOG : mach::STOL, v.i); }
  void PointTo(const Var& v) { Object(v.global, v.i).pointed = true; Put(v.global ? mach::ADDRG : mach::ADDRL, v.i); }
  void Zero(const Var& v) { Put(v.global ? mach::ZEROG : mach::ZEROL, v.i); }
  mach::Object& Object(bool global, int i) { return global ? code.globals[i] : fn.objs[i]; }
  void PushText(const std::string& s) {
    const auto [it, fresh] = textOf.try_emplace(s, code.texts.size());
    if (fresh) { code.texts.push_back(s); }
    Put(mach::PUSHS, it->second);
  }

  /******************** KINDS OF VALUE ***********************/
  //A kind said: false if it isn't one. count: an array's length, -1 if it isn't said, 0 if it's no array
  bool KindOf(uint32_t t, Kind& k, int* count = nullptr) {
    const auto a = Args(t);
    switch (const Do d = What(t)) {
      case Do::Pointer:
        if (kinded && What(a[0]) == Do::Name && !kinds.contains(Raw(a[0])) && !shapeOf.contains(Raw(a[0]))) { Named(Raw(a[0])); }  //one told of later
        if (!KindOf(a[0], k)) { return false; }
        k.depth++;
        return true;
      case Do::Const: if (!KindOf(a[0], k)) { return false; } k.cnst = true; return true;
      case Do::Array: {
        if (!count) { return Fail("an array can't be there"); }
        int in = 0;
        if (!KindOf(a[0], k, kinded ? &in : nullptr)) { return false; }
        if (in < 0) { return Fail("only the first length of an array of arrays can be left out"); }
        if (in) { k = Row(k, in); }
        if (k.nothing && !k.depth) { return Fail("an array of nothing can't be"); }
        *count = -1;
        if (a.size() < 2) { return true; }
        const auto n = Known(a[1]);
        if (!n || *n < 1 || *n > mach::MOST_BYTES) { return Fail("an array's length has to be a number known beforehand, above 0"); }
        *count = *n;
        return true;
      }
      case Do::Name: {
        if (auto n = kinds.find(Raw(t)); n != kinds.end()) {
          k = n->second.first;
          if (n->second.second && !count) { return Fail("an array can't be there"); }
          if (n->second.second) { *count = n->second.second; }
          return true;
        }
        const auto it = shapeOf.find(Raw(t));
        if (it == shapeOf.end()) { return Fail("there's no type " + Raw(t)); }
        k.st = it->second;
        return true;
      }
      case Do::S64: case Do::N64: case Do::S32: case Do::N32: case Do::S16: case Do::N16: case Do::S8: case Do::N8:
        k.prim = mach::I64 + (int(d) - int(Do::S64));
        return true;
      case Do::NoValue: if (!kinded) { return Fail("nothing can be of type " + TermStr(t) + " here"); } k.nothing = true; k.prim = mach::I8; return true;
      case Do::Truth: k.prim = mach::U8; k.truth = true; return true;
      case Do::D64: k.prim = mach::F64; return true;
      case Do::D32: k.prim = mach::F32; return true;
      case Do::Struct: case Do::Union: case Do::Variant:
        if (!kinded) { return Fail("nothing can be of type " + TermStr(t) + " here"); }
        if (!shaped.contains(t) && !Shaped(t)) { return false; }
        k.st = shaped.at(t);
        return true;
      case Do::Numbers: return Numbered(t, k);
      case Do::NumbersOf: {
        const auto it = enumOf.find(Raw(a[0]));
        if (it == enumOf.end()) { return Fail("there's no enum " + Raw(a[0])); }
        k = enums[it->second];
        return true;
      }
      default: return Fail("nothing can be of type " + TermStr(t) + " here");
    }
  }
  int SizeOf(const Kind& k) const { return k.Struct() ? shapes[k.st].size : mach::SizeOf(k.Held()); }
  int AlignOf(const Kind& k) const { return k.Struct() ? shapes[k.st].align : mach::SizeOf(k.Held()); }
  //enum E { A, B = 5 };: names for numbers; one of its kind is as wide as an int, with a sign if any needs one
  bool Numbered(uint32_t t, Kind& k) {
    static_assert(mach::U32 % 2 == 1);
    if (auto it = shaped.find(t); it != shaped.end()) { k = enums[it->second]; return true; }
    const auto a = Args(t);
    const int me = enums.size();
    int64_t v = -1;
    bool less = false;
    for (int i = 1; i < a.size(); i++) {
      const auto b = Args(a[i]);
      if (b.size() > 1) { const auto n = Known(b[1]); if (!n || TypeOf(b[1]).Decimal()) { return Fail(Raw(b[0]) + " needs a whole number known beforehand"); } v = *n; } else { v++; }
      if (v < INT32_MIN || v > INT32_MAX) { return Fail(Raw(b[0]) + " is more than an enum's numbers hold"); }
      less |= v < 0;
      if (!numbers.try_emplace(Raw(b[0]), std::pair{v, me}).second) { return Fail(Raw(b[0]) + " is already a number's name"); }
      Changed();
    }
    k = Prim(less ? mach::I32 : mach::U32);
    k.en = me;
    enums.push_back(k);
    shaped[t] = me;
    if (What(a[0]) != Do::Nameless && !enumOf.try_emplace(Raw(a[0]), me).second) { return Fail("there's already an enum " + Raw(a[0])); }
    return true;
  }
  int Named(const std::string& n) {  //a struct only named so far
    Shape s;
    s.name = n;
    s.known = false;
    shapes.push_back(s);
    return shapeOf[n] = shapes.size() - 1;
  }
  Kind Row(const Kind& k, int count) {  //an array as what's in another
    for (int i = 0; i < shapes.size(); i++) { if (shapes[i].row && shapes[i].fields[0].kind.Same(k) && shapes[i].fields[0].count == count) { return {.st = i, .cnst = k.cnst}; } }
    Shape s;
    s.name = "array of " + std::to_string(count);
    s.row = true;
    s.fields = {{"", k, count, 0}};
    s.align = AlignOf(k);
    const int64_t size = int64_t(SizeOf(k)) * count;
    if (size > mach::MOST_BYTES) { Fail("an array is too big"); }
    s.size = std::min<int64_t>(size, mach::MOST_BYTES);
    shapes.push_back(s);
    return {.st = int(shapes.size()) - 1, .cnst = k.cnst};
  }
  bool IsRow(const Kind& k) const { return k.Struct() && shapes[k.st].row; }
  Kind Decay(const Kind& k) const { if (!IsRow(k)) { return k; } Kind e = shapes[k.st].fields[0].kind.To(); e.cnst |= k.cnst; return e; }  //an array is a pointer to its first
  bool Shaped(uint32_t t) {  //struct P { int x, y; P *next; };
    const auto a = Args(t);
    int me = shapes.size();
    Shape s;
    const bool noname = What(a[0]) == Do::Nameless;
    s.name = noname ? "a struct with no name" : Raw(a[0]);
    s.variant = What(t) == Do::Variant;
    s.overlaid = What(t) == Do::Union;
    s.known = false;
    if (auto it = shapeOf.find(s.name); it != shapeOf.end() && !shapes[it->second].known && !shapes[it->second].size) { me = it->second; shapes[me] = s; }
    else {
      if (!noname && !shapeOf.try_emplace(s.name, me).second) { return Fail(s.name + " is already a type"); }
      shapes.push_back(s);
    }
    shaped[t] = me;
    std::vector<uint32_t> ms;
    for (int i = 1; i < a.size(); i++) { if (What(a[i]) == Do::DeclareAll) { for (uint32_t m : Args(a[i])) { ms.push_back(m); } } else { ms.push_back(a[i]); } }
    if (ms.empty()) { return Fail(s.name + " needs something in it"); }
    int64_t at = 0;
    for (uint32_t m : ms) {
      const auto b = Args(m);
      Field f;
      f.name = Raw(b[0]);
      if (!KindOf(b[1], f.kind, &f.count)) { return false; }
      if (f.kind.nothing && !f.kind.depth) { return Fail(f.name + " can't be nothing"); }
      if (f.kind.st != me && f.kind.Struct() && !shapes[f.kind.st].known) { return Fail("what's in a " + shapes[f.kind.st].name + " isn't known yet"); }
      if (f.kind.st == me && f.kind.Struct()) { return Fail(s.name + " can't have itself in it, only a pointer to one"); }
      if (f.count < 0) { return Fail(f.name + " needs a length"); }
      if (s.Find(f.name) >= 0) { return Fail(s.name + " already has " + f.name); }
      if (s.variant && (f.count || f.kind.cnst)) { return Fail(std::string("a variant can't hold ") + (f.count ? "an array, only a struct with one" : "what can't change")); }
      const int al = AlignOf(f.kind);
      s.align = std::max(s.align, al);
      if (s.overlaid) { at = std::max(at, int64_t(SizeOf(f.kind)) * std::max(f.count, 1)); }
      else if (!s.variant) { f.off = at = (at + al - 1) / al * al; at += int64_t(SizeOf(f.kind)) * std::max(f.count, 1); }
      else { at = std::max<int64_t>(at, SizeOf(f.kind)); }
      if (at > mach::MOST_BYTES) { return Fail(s.name + " is too big"); }
      s.fields.push_back(f);
    }
    if (s.variant) {
      s.align = std::max(s.align, 2);
      for (Field& f : s.fields) { f.off = s.align; }
      at += s.align;
    }
    s.size = (at + s.align - 1) / s.align * s.align;
    s.known = true;
    Changed();
    shapes[me] = s;
    return true;
  }

  Var* Find(const std::string& n) {
    for (int i = scopes.size() - 1; i >= 0; i--) { if (auto it = scopes[i].find(n); it != scopes[i].end()) { return &it->second; } }
    return nullptr;
  }
  Var New(const std::string& n, const Kind& k, int count = 0, bool kept = false) {
    Var v{0, k, count, kept || (!cur && scopes.size() == 1)};
    if (seen) { (*seen)[{within, MkSym(syms.Get(n))}].Join(SeenOf(k, count)); }
    Changed();
    if (k.nothing && !k.depth) { Fail(n + " can't be nothing"); }
    if (k.Struct() && !shapes[k.st].known) { Fail("what's in a " + shapes[k.st].name + " isn't known"); }
    auto& objs = v.global ? code.globals : fn.objs;
    v.i = objs.size();
    const int64_t size = int64_t(SizeOf(k)) * std::max(count, 1);
    if (size > mach::MOST_BYTES) { Fail(n + " is too big"); }
    objs.push_back({.name = n, .type = k.Struct() ? int(mach::I64) : k.Held(), .count = k.Struct() ? 0 : count, .size = int(std::min<int64_t>(size, mach::MOST_BYTES)), .whole = k.Struct()});
    scopes.back()[n] = v;
    return v;
  }
  std::string Called(const Kind& k) const {
    std::string s = k.st >= 0 ? shapes[k.st].name : k.nothing ? "anything" : "number";
    if (kinded && k.st < 0 && !k.nothing) { static const char* const N[] = {"64-bit number", "64-bit number with no sign", "32-bit number", "32-bit number with no sign", "16-bit number", "16-bit number with no sign", "character", "byte", "decimal", "32-bit decimal"}; s = k.truth ? "yes or no" : N[k.prim]; }
    for (int i = 0; i < k.depth; i++) { s = "pointer to " + s; }
    return s;
  }

  //The field t is of, nullptr if there's none; quiet: only asking
  const Field* FieldOf(uint32_t t, bool& cnst, bool quiet) {
    const auto a = Args(t);
    const Kind b = TypeOf(a[0]);
    const std::string n = Raw(a[1]);
    auto no = [&](const std::string& s) { if (!quiet) { Fail(s); } return nullptr; };
    if (!b.Struct() && What(a[0]) == Do::ValueAt && !TypeOf(Args(a[0])[0]).Pointer()) { return no("only a pointer has something at it"); }
    if (!b.Struct()) { return no(b.Pointer() ? "." + n + " needs a struct, and this is a pointer" : "." + n + " needs a struct"); }
    const Shape& s = shapes[b.st];
    if (!s.known) { return no("what's in a " + s.name + " isn't known"); }
    if (s.variant) { return no("what a variant holds is only read by matching on it"); }
    const int i = s.Find(n);
    if (i < 0) { return no(s.name + " has no " + n); }
    cnst = b.cnst || s.fields[i].kind.cnst;
    return &s.fields[i];
  }
  bool IsArray(uint32_t t) {
    if (What(t) == Do::Name) { const Var* v = Find(Raw(t)); return v && v->count; }
    bool c;
    if (kinded && (What(t) == Do::Element || What(t) == Do::ValueAt)) { return IsRow(Whole(t)); }
    if (What(t) == Do::MemberOf) { const Field* f = FieldOf(t, c, true); return f && f->count; }
    return false;
  }
  //What kind of value t is, an array being a pointer to its first; no instructions made
  Kind TypeOf(uint32_t t) {
    if (!kinded) { return Whole(t); }
    if (auto it = kindNow.find(t); it != kindNow.end()) { return it->second; }
    const Kind k = Decay(Whole(t));
    return kindNow[t] = k;
  }
  bool NoName(const std::string& n) { const std::string h = kinded ? lang.HeaderOf(n) : ""; return Fail("there's no " + n + (h.empty() ? "" : ": it's in " + h)); }
  Kind OfKinds(uint32_t t, Do d, const std::vector<uint32_t>& a) {  //where numbers have sizes: before an array is a pointer
    const Kind so = sonumber ? Prim(mach::I32) : Kind{.prim = mach::U8, .truth = true}, any{.prim = mach::I8, .depth = 1, .nothing = true};
    switch (d) {
      case Do::Number: return NumberKind(Raw(t));
      case Do::Text: case Do::Joined: return {.prim = mach::I8, .depth = 1, .cnst = !texted};
      case Do::CharNumber: return Prim(mach::I32);
      case Do::Name: {
        if (const Var* v = Find(Raw(t))) { return v->count ? Row(v->kind, v->count) : v->kind; }
        if (auto it = numbers.find(Raw(t)); it != numbers.end()) { if (anynumber) { return Prim(mach::I32); } return enums[it->second.second]; }
        NoName(Raw(t));
        return Prim(mach::I32);
      }
      case Do::MemberOf: {
        bool c = false;
        const Field* f = FieldOf(t, c, true);
        if (!f) { return Prim(mach::I32); }
        Kind k = f->kind;
        const int n = f->count;
        k.cnst = k.cnst || (c && !k.Pointer());
        return n ? Row(k, n) : k;
      }
      case Do::Address: return Whole(a[0]).To();
      case Do::Before: case Do::After: { const auto b = Args(a[0]); return Whole(b[What(a[0]) == Do::Set ? 0 : 1]); }
      case Do::Always: case Do::Never: return {.prim = mach::U8, .truth = true};
      case Do::Nowhere: case Do::Asked: case Do::Resized: return any;
      case Do::SizeOf: case Do::SizeOfKind: return Prim(mach::U64);
      case Do::Converted: { Kind k; KindOf(a[0], k); return k; }
      case Do::Not: case Do::And: case Do::Or: return so;
      case Do::OneOr: {
        const Kind x = TypeOf(a[1]), y = TypeOf(a[2]);
        if (x.Number() && y.Number()) { return x.truth && y.truth && !sonumber ? x : x.en >= 0 && x.en == y.en ? x : Common(x, y); }
        if (x.Pointer() && (!y.Pointer() || Known(a[2]).value_or(1) == 0)) { return x; }
        if (y.Pointer() && (!x.Pointer() || Known(a[1]).value_or(1) == 0)) { return y; }
        if (x.Pointer() && x.depth == 1 && x.nothing) { return x; }
        Kind k = y.Pointer() && y.depth == 1 && y.nothing ? y : x;
        k.cnst = x.cnst || y.cnst;
        return k;
      }
      case Do::CallOf: { auto it = funcs.find(Raw(a[0])); return it == funcs.end() ? Prim(mach::I32) : it->second.gives ? it->second.ret : Kind{.prim = mach::I8, .nothing = true}; }
      case Do::PrintBy: return Prim(mach::I32);
      case Do::GivenBack: case Do::Quit: return {.prim = mach::I8, .nothing = true};
      default: break;
    }
    if (Maths(d)) { return Prim(mach::F64); }
    if (!Kinded(d)) { return Prim(mach::I32); }
    const Do b = Base(d);
    if (Compares(b)) { return so; }
    const Kind l = TypeOf(a[0]);
    if (b == Do::Neg || b == Do::Flip || Shifts(b)) { return Promote(l); }
    const Kind r = TypeOf(a[1]);
    if (l.Pointer() || r.Pointer()) { return l.Pointer() && r.Pointer() ? Prim(mach::I64) : l.Pointer() ? l : r; }
    return l.Number() && r.Number() ? Common(l, r) : Prim(mach::I32);
  }
  Kind Whole(uint32_t t) {
    const auto a = Args(t);
    const Do d = What(t);
    if (kinded && d != Do::Element && d != Do::ValueAt && d != Do::InTurn && d != Do::Character) { return OfKinds(t, d, a); }
    auto at = [](const Kind& k) { return k.Pointer() ? k.At() : Kind(); };
    switch (d) {
      case Do::Character: return {.prim = mach::I8};
      case Do::Text: return {.prim = mach::I8, .depth = 1, .cnst = true};
      case Do::Name: { const Var* v = Find(Raw(t)); return !v ? Kind() : v->count ? v->kind.To() : v->kind; }
      case Do::Element: case Do::ValueAt: return at(TypeOf(a[0]));
      case Do::MemberOf: {
        bool c = false;
        const Field* f = FieldOf(t, c, true);
        if (!f) { return {}; }
        Kind k = f->kind;
        k.cnst = c;
        return f->count ? k.To() : k;
      }
      case Do::Address: { const Kind k = TypeOf(a[0]); return IsArray(a[0]) ? k : k.To(); }
      case Do::Before: case Do::After: return TypeOf(Args(a[0])[1]);
      case Do::InTurn: return TypeOf(a[1]);
      case Do::Sum: case Do::Diff: {
        const Kind l = TypeOf(a[0]), r = TypeOf(a[1]);
        return l.Pointer() && r.Pointer() ? Kind() : l.Pointer() ? l : r.Pointer() ? r : Kind();
      }
      case Do::CallOf: { auto it = funcs.find(Raw(a[0])); return it == funcs.end() ? Kind() : it->second.ret; }
      default: return {};
    }
  }
  /* What each value is, for translating (Values.h Seen; Translate.h): by the body of the function it's in, 0 outside, and its term */
  std::map<std::pair<uint32_t, uint32_t>, dyn::Seen>* seen = nullptr;
  uint32_t within = 0;
  dyn::Seen SeenOf(const Kind& k, int count) const {
    dyn::Seen s;
    if (count) { s.Add('l'); s.count = s.least = count; s.of = std::make_shared<dyn::Seen>(SeenOf(k, 0)); return s; }
    if (IsRow(k)) { const Field& f = shapes[k.st].fields[0]; return SeenOf(f.kind, f.count); }
    if (k.Pointer()) {
      if (k.depth == 1 && k.st < 0 && !k.nothing && (k.prim == mach::I8 || k.prim == mach::U8)) { s.Add('s'); }  //PROBLEM: a pointer to one letter is taken for a text
      else if (k.nothing) { s.Add('n'); }
      else { s.Add('p'); s.of = std::make_shared<dyn::Seen>(SeenOf(k.At(), 0)); s.name = s.of->name; }
      return s;
    }
    if (k.Struct()) { s.Add('o'); s.name = shapes[k.st].name; return s; }
    if (k.nothing) { s.Add('u'); return s; }
    s.Add(k.truth ? 't' : k.Decimal() ? 'd' : k.Char() ? 'c' : 'w');
    s.bits = mach::SizeOf(k.prim) * 8;
    s.nosign = k.prim == mach::U64 || k.prim == mach::U32 || k.prim == mach::U16 || k.prim == mach::U8;
    return s;
  }
  void Look(uint32_t t) {
    if (!seen || !err.empty() || seen->contains({within, t})) { return; }
    const auto a = Args(t);
    const Do d = What(t);
    if (d == Do::ListOf || d == Do::Member || d == Do::MemberStarts || d == Do::None) { return; }
    const Var* v = d == Do::Name ? Find(Raw(t)) : nullptr;
    if (d == Do::Name && !v) { return; }
    const Kind k = v ? v->kind : TypeOf(t);
    if (!err.empty()) { return; }
    (*seen)[{within, t}] = SeenOf(k, v ? v->count : 0);
    if (d == Do::Before || d == Do::After) { for (uint32_t x : Args(a[0])) { if (terms.Get(x).k == TK::App || What(x) == Do::Name || What(x) == Do::Number) { Look(x); } } return; }
    for (int i = d == Do::CallOf || d == Do::Converted ? 1 : 0; i < int(a.size()) && !(d == Do::MemberOf && i) && d != Do::SizeOfKind; i++) { Look(a[i]); }
  }
  //A pointer to what can't change can't be put where it could be changed
  bool KeepsConst(const Kind& to, const Kind& from) { return !(to.Pointer() && from.Pointer() && from.cnst && !to.cnst) || Fail("this points to what can't change, so it needs a pointer that says so"); }

  /******************** VALUES ***********************/
  //A value that's no struct
  bool Plain(uint32_t t) { return TypeOf(t).Decimal() && kinded ? Fail("it needs a whole number, not a decimal") : !TypeOf(t).Struct() ? Value(t) : Fail("a whole struct can't be used as a number"); }
  bool Index(uint32_t t, uint32_t base, int size) {  //a pointer on the stack, moved by t elements of size
    const auto n = Known(t);
    bool c;
    const Field* f = What(base) == Do::MemberOf ? FieldOf(base, c, true) : nullptr;
    int most = f ? f->count : 0;  //one of a struct's own arrays: inside its block, so its length is looked at here
    if (kinded && !most && What(base) != Do::Name) { if (const Kind k = Whole(base); IsRow(k)) { most = shapes[k.st].fields[0].count; } }  //one array of several
    if (n && std::abs(*n) < (1 << 24) && (!most || (*n >= 0 && *n < most))) { AddConst(*n * size); return true; }
    if (!Plain(t)) { return false; }
    if (most) { Put(mach::WITHIN, most); }
    Put(mach::ELEM, size);
    return true;
  }
  bool PointAt(uint32_t t) {  //a pointer to t onto the stack
    Look(t);
    const auto a = Args(t);
    switch (What(t)) {
      case Do::Name: { const Var* v = Find(Raw(t)); if (!v) { return NoName(Raw(t)); } PointTo(*v); return true; }
      case Do::Element: {
        const Kind b = TypeOf(a[0]);
        if (!b.Pointer()) { return Fail("only an array or a pointer has elements"); }
        if (b.nothing && b.depth == 1) { return Fail("what a pointer to anything points at has no kind"); }
        return Value(a[0]) && Index(a[1], a[0], SizeOf(b.At()));
      }
      case Do::MemberOf: {
        bool c = false;
        const Field* f = FieldOf(t, c, false);
        if (!f || !StructAt(a[0])) { return false; }
        AddConst(f->off);
        return true;
      }
      case Do::ValueAt: {
        const Kind b = TypeOf(a[0]);
        if (b.nothing && b.depth == 1) { return Fail("what a pointer to anything points at has no kind"); }
        return b.Pointer() ? Value(a[0]) : Fail("only a pointer has something at it");
      }
      default: return Fail("only a variable, an element or a member has an address");
    }
  }
  bool StructAt(uint32_t t) { return What(t) == Do::CallOf ? Value(t) : PointAt(t); }  //where a struct is: one given back is where it was put
  bool Given(uint32_t t) {  //in a struct a function gave back?
    while (What(t) == Do::MemberOf) { t = Args(t)[0]; }
    return What(t) == Do::CallOf;
  }

  bool PlaceOf(uint32_t t, Place& p, bool indexed = true) {
    Look(t);
    const auto a = Args(t);
    switch (What(t)) {
      case Do::Name: {
        const Var* v = Find(Raw(t));
        if (!v) { return NoName(Raw(t)); }
        if (v->count) { return Fail(Raw(t) + " is a whole array: only its elements can be changed"); }
        p.var = *v;
        p.kind = v->kind;
        if (p.kind.Struct()) { p.k = Place::MEMORY; PointTo(*v); }
        return true;
      }
      case Do::Element: {
        const Var* v = What(a[0]) == Do::Name ? Find(Raw(a[0])) : nullptr;
        if (indexed && v && v->count && !v->kind.Struct()) {
          p.k = Place::INDEXED;
          p.var = *v;
          p.kind = v->kind;
          if (!Plain(a[1])) { return false; }
          if (Last(mach::LOADL)) { p.xi = Drop(); }
          return true;
        }
        break;
      }
      case Do::MemberOf:
        if (Given(t)) { return Fail("what a function gave back can't be changed"); }
        if (IsArray(t)) { return Fail(Raw(a[1]) + " is a whole array: only its elements can be changed"); }
        break;
      case Do::ValueAt: break;
      default: return Fail("only a variable, an element, a member or what a pointer is to can be changed");
    }
    if (kinded && IsArray(t)) { return Fail("a whole array can't be changed, only its elements"); }
    p.k = Place::MEMORY;
    if (!PointAt(t)) { return false; }
    p.kind = TypeOf(t);
    if (!p.kind.Struct()) { p.off = TakeConst(); }
    return true;
  }
  void LoadPlace(const Place& p) {
    const bool g = p.var.global;
    if (p.k == Place::MEMORY) { Put(mach::LOADP, p.kind.Held(), p.off); }
    else if (p.k == Place::VAR) { Load(p.var); }
    else if (p.xi >= 0) { Put(g ? mach::LOADXGI : mach::LOADXLI, p.var.i, p.xi); }
    else { Put(g ? mach::LOADXG : mach::LOADXL, p.var.i); }
  }
  void StorePlace(const Place& p) {
    const bool g = p.var.global;
    if (p.k == Place::MEMORY) { Put(mach::STOP, p.kind.Held(), p.off); }
    else if (p.k == Place::VAR) { Store(p.var); }
    else if (p.xi >= 0) { Put(g ? mach::STOXGI : mach::STOXLI, p.var.i, p.xi); }
    else { Put(g ? mach::STOXG : mach::STOXL, p.var.i); }
  }
  bool Changes(const Kind& k) { return !(k.cnst && !k.Pointer()) || Fail("it can't be changed: it's constant"); }

  //With l (of kind lk) on the stack: r, and the operation on both
  bool Operate(uint32_t op, const Kind& lk, uint32_t r) {
    const Do d = Base(does.contains(op) ? does.at(op) : Do::None);
    const mach::Op o = Binary(d);
    if (o == mach::NOP) { return Cannot(op); }
    const Kind rk = TypeOf(r);
    if (lk.Struct() || rk.Struct()) { return Fail("a whole struct can't be used as a number"); }
    const bool lp = lk.Pointer(), rp = rk.Pointer(), moves = d == Do::Sum || d == Do::Diff;
    if ((lp || rp) && !moves && !Comparing(o)) { return Fail("a pointer can only be moved, compared, or taken from another"); }
    if (const auto n = Known(r); n && !rp && std::abs(*n) < (1 << 24)) {
      if (moves) { AddConst((d == Do::Sum ? *n : -*n) * (lp ? SizeOf(lk.At()) : 1)); return true; }
      if (*n > 0 && (d == Do::Prod || d == Do::Quot || d == Do::Rest)) { Put(d == Do::Prod ? mach::MULV : d == Do::Quot ? mach::DIVV : mach::REMV, *n); return true; }
    }
    if (!Value(r)) { return false; }
    if (moves && lp && rp) {
      if (d == Do::Sum) { return Fail("two pointers can't be added"); }
      Put(mach::SUB);
      Literal(SizeOf(lk.At()));
      Put(mach::DIV);
    }
    else if (moves && rp) {
      if (d == Do::Diff) { return Fail("a pointer can't be taken from a number"); }
      Put(mach::SWAP, 1, 2);
      Put(mach::ELEM, SizeOf(rk.At()));
    }
    else if (moves && lp) {
      if (d == Do::Diff) { Put(mach::NEG); }
      Put(mach::ELEM, SizeOf(lk.At()));
    }
    else { Put(o); }
    return true;
  }
  //x += 1: changed in place; want: its value left on the stack, before or after
  enum struct Want { No, Before, After };
  bool ChangeBy(uint32_t t, Want want) {
    const auto a = Args(t);
    const Do d0 = does.contains(a[0]) ? does.at(a[0]) : Do::None, d = Base(d0);
    Place p;
    if (!PlaceOf(a[1], p, want == Want::No)) { return false; }
    if (!Changes(p.kind)) { return false; }
    if (p.kind.Struct()) { return Fail("only a whole struct can be put in one"); }
    if (Kinded(d0) && p.kind.Number()) { return KindedChange(d, p, a[2], want); }
    if (kinded && (TypeOf(a[2]).Decimal() || (p.kind.nothing && p.kind.depth == 1))) { return Fail("a pointer is only moved by a whole number, and one to anything can't be"); }
    const auto n = Known(a[2]);
    const bool moves = d == Do::Sum || d == Do::Diff, rp = TypeOf(a[2]).Pointer();
    const int64_t step = n && moves && std::abs(*n) < (1 << 24) ? (d == Do::Sum ? *n : -*n) * (p.kind.Pointer() ? SizeOf(p.kind.At()) : 1) : 0;
    const bool small = n && moves && !rp && std::abs(*n) < (1 << 24) && Small(step);
    if (p.k == Place::VAR && small) {
      if (want == Want::Before) { Load(p.var); }
      Put(p.var.global ? mach::ADDKG : mach::ADDKL, p.var.i, step);
      if (want == Want::After) { Load(p.var); }
      return true;
    }
    if (p.k == Place::MEMORY && small && want == Want::No) { Put(mach::ADDKP, p.kind.Held(), p.off, step); return true; }
    if (p.k == Place::VAR && moves && want == Want::No && !p.kind.Pointer() && !rp) {
      if (!Plain(a[2])) { return false; }
      const bool g = p.var.global, add = d == Do::Sum;
      if (Last(mach::LOADL)) { const int i = Drop(); Put(add ? (g ? mach::ADDLTOG : mach::ADDLTOL) : g ? mach::SUBLTOG : mach::SUBLTOL, p.var.i, i); }
      else { Put(add ? (g ? mach::ADDTOG : mach::ADDTOL) : g ? mach::SUBTOG : mach::SUBTOL, p.var.i); }
      return true;
    }
    if (p.OnStack()) { Put(mach::DUP); }                                          //[where where]
    LoadPlace(p);                                                                 //[where old]
    if (want == Want::Before) { Put(mach::DUP); if (p.OnStack()) { Put(mach::SWAP, 2, 3); } }  //[old where old]
    if (!Operate(a[0], p.kind, a[2])) { return false; }
    if (want == Want::After) { Put(mach::DUP); if (p.OnStack()) { Put(mach::SWAP, 2, 3); } }  //[new where new]
    StorePlace(p);
    return true;
  }

  //x += v where numbers have sizes: added as what both become, then put back as x is
  bool KindedChange(Do b, const Place& p, uint32_t v, Want want) {
    const Kind vk = TypeOf(v);
    if (!vk.Number()) { return Fail("a pointer or a struct isn't a number"); }
    const Kind k = Shifts(b) ? Promote(p.kind) : Common(p.kind, vk);
    auto keep = [&]() { Put(mach::DUP); if (p.OnStack()) { Put(mach::SWAP, 2, 3); } };
    if (p.OnStack()) { Put(mach::DUP); }
    LoadPlace(p);
    if (want == Want::Before) { keep(); }
    Become(p.kind, k);
    if (!Into(Shifts(b) ? Promote(vk) : k, v) || !Together(b, k)) { return false; }
    Become(k, p.kind);
    if (want == Want::After) { keep(); }
    StorePlace(p);
    return true;
  }
  bool SetValue(uint32_t t) {  //x = v, and its value
    const auto a = Args(t);
    Place p;
    if (!PlaceOf(a[0], p) || !Changes(p.kind)) { return false; }
    if (p.kind.Struct()) { return Fail("a whole struct set inside something else isn't done yet"); }
    if (!Into(p.kind, a[1])) { return false; }
    Put(mach::DUP);
    if (p.OnStack()) { Put(mach::SWAP, 2, 3); }
    StorePlace(p);
    return true;
  }

  /* printf: a text that says how each value after it is printed. All are worked out before any is printed */
  bool PrintBy(uint32_t t) {
    const auto a = Args(t);
    std::string f;
    if (What(a[0]) != Do::Text && What(a[0]) != Do::Joined) { return Fail("how to print has to be told by a text that's there, not one worked out"); }
    if (!Chars(a[0], f)) { return false; }
    struct Bit { std::string s; int arg = -1; Kind as; };
    std::vector<Bit> bits(1);
    int n = 1;
    for (size_t i = 0; i < f.size(); i++) {
      if (f[i] != '%') { bits.back().s += f[i]; continue; }
      if (i + 1 < f.size() && f[i + 1] == '%') { bits.back().s += '%'; i++; continue; }
      std::string form = "%", size;
      const size_t from = i;
      for (i++; i < f.size() && std::strchr("-+ #0123456789.", f[i]); i++) { form += f[i]; }
      for (; i < f.size() && std::strchr("hlzjt", f[i]); i++) { size += f[i]; }
      const std::string said = f.substr(from, i - from + 1);
      const char c = i < f.size() ? f[i] : 0;
      if (!c || !std::strchr("diuxXocsfFeEgG", c)) { return Fail("I don't know how to print by " + said); }
      if (n >= a.size()) { return Fail(said + " has nothing to print"); }
      const Kind k = TypeOf(a[n]), p = Promote(k);
      const bool dec = std::strchr("fFeEgG", c), wide = size == "l" || size == "ll" || size == "z" || size == "j" || size == "t";
      Kind as = c == 's' ? k : dec ? Prim(mach::F64) : size == "hh" ? Prim(c == 'd' || c == 'i' ? mach::I8 : mach::U8) : size == "h" ? Prim(c == 'd' || c == 'i' ? mach::I16 : mach::U16) : c == 'd' || c == 'i' || c == 'c' ? Prim(wide ? mach::I64 : mach::I32) : Prim(wide ? mach::U64 : mach::U32);
      const bool fits = c == 's' ? k.depth == 1 && k.At().Char() : dec ? k.Decimal() : p.Number() && !p.Decimal() && mach::SizeOf(p.prim) == (wide ? 8 : 4);
      if (!fits) { return Fail(said + " prints " + (c == 's' ? "a text" : dec ? "a decimal" : wide ? "a 64-bit number" : "a 32-bit number") + ", and what it's given is a " + Called(k) + ": what's then isn't defined"); }
      form += c == 'i' ? 'd' : c;
      if (!mach::IsForm(form)) { return Fail("I don't know how to print by " + said); }
      bits.push_back({form, n++, as});
      bits.push_back({});
    }
    std::vector<Var> held(a.size());
    std::function<bool(uint32_t)> quiet = [&](uint32_t x) { const Do d = What(x); if (d == Do::CallOf || d == Do::Before || d == Do::After || d == Do::Asked || d == Do::PrintBy) { return false; } for (uint32_t y : Args(x)) { if (!quiet(y)) { return false; } } return true; };
    std::vector<char> done(a.size(), 0);
    for (int i = 1; i < a.size(); i++) {
      if (quiet(a[i])) { continue; }
      const Kind k = TypeOf(a[i]);
      if (!Value(a[i])) { return false; }
      done[i] = 1;
      Store(held[i] = New("what's printed " + std::to_string(hidden++), k));
    }
    for (const Bit& b : bits) {
      if (b.arg < 0) { if (!b.s.empty()) { PushText(b.s); Put(mach::OUTS); } continue; }
      const Kind k = TypeOf(a[b.arg]);
      if (done[b.arg]) { Load(held[b.arg]); } else if (!Value(a[b.arg])) { return false; }
      if (b.s.back() != 's') { Become(k, b.as); }
      const auto [it, fresh] = textOf.try_emplace(b.s, code.texts.size());
      if (fresh) { code.texts.push_back(b.s); }
      Put(mach::OUTBY, it->second);
    }
    return true;
  }

  bool Call(uint32_t t, bool want, bool placed = false) {  //placed: where to put the struct it gives back is on the stack already
    const auto a = Args(t);
    const std::string n = Raw(a[0]);
    const auto it = funcs.find(n);
    if (it == funcs.end()) { const std::string h = lang.HeaderOf(n); return Fail("there's no function " + n + (h.empty() ? "" : ": it's in " + h)); }
    const Func f = it->second;
    if (first && item >= 0 && f.from > now) { return Fail(n + " is used before it's told of"); }
    if (a.size() - 1 != f.params.size()) { return Fail(n + " takes " + std::to_string(f.params.size()) + ", not " + std::to_string(a.size() - 1)); }
    if (want && !f.gives) { return Fail(n + " gives nothing back"); }
    if (f.ret.Struct() && !placed) { PointTo(New("what " + n + " gave back " + std::to_string(hidden++), f.ret)); }
    for (int i = 0; i < f.params.size(); i++) {
      const Kind k = TypeOf(a[i + 1]);
      if (f.params[i].Struct() ? !k.Same(f.params[i]) : k.Struct()) { return Fail(n + " needs a " + Called(f.params[i]) + ", not a " + Called(k)); }
      if (!(kinded && !k.Struct() ? Into(f.params[i], a[i + 1]) : KeepsConst(f.params[i], k) && Value(a[i + 1]))) { return false; }
    }
    Put(mach::CALL, f.i);
    if (!want && f.gives) { Put(mach::POP); }
    return true;
  }

  //t's value onto the stack
  bool Value(uint32_t t) {
    Look(t);
    if (const auto n = Known(t)) { Literal(*n); return true; }
    if (!err.empty()) { return false; }
    const auto a = Args(t);
    const Do d = What(t);
    if (kinded) { bool ok = false; if (KindedValue(t, d, a, ok)) { return ok; } }
    switch (d) {
      case Do::Joined: case Do::Text: { std::string s; if (!Chars(t, s)) { return false; } PushText(s); return true; }
      case Do::Name: {
        const Var* v = Find(Raw(t));
        if (!v) { return NoName(Raw(t)); }
        if (v->count || v->kind.Struct()) { PointTo(*v); } else { Load(*v); }
        return true;
      }
      case Do::Element: {
        const Var* v = What(a[0]) == Do::Name ? Find(Raw(a[0])) : nullptr;
        if (v && v->count && !v->kind.Struct()) { Place p; if (!PlaceOf(t, p)) { return false; } LoadPlace(p); return true; }
        [[fallthrough]];
      }
      case Do::MemberOf: case Do::ValueAt: {
        if (!PointAt(t)) { return false; }
        const Kind k = TypeOf(t);
        if (!k.Struct() && !IsArray(t)) { LoadFrom(k); }
        return true;
      }
      case Do::Address: return PointAt(a[0]);
      case Do::Before: case Do::After: return ChangeBy(a[0], d == Do::Before ? Want::Before : Want::After);
      case Do::InTurn: return Dropped(a[0]) && Value(a[1]);
      case Do::CallOf: return Call(t, true);
      case Do::Neg: case Do::Flip: case Do::Not:
        if (!Plain(a[0])) { return false; }
        if (d != Do::Not && TypeOf(a[0]).Pointer()) { return Fail("a pointer can only be moved, compared, or taken from another"); }
        Put(d == Do::Neg ? mach::NEG : d == Do::Flip ? mach::FLIP : mach::NOT);
        return true;
      case Do::And: case Do::Or: {  //the second only if the first doesn't settle it
        Label no, end;
        if (!Branch(t, false, no)) { return false; }
        Put(mach::PUSH, 1);
        Jump(mach::JMP, end);
        Here(no);
        Put(mach::PUSH, 0);
        Here(end);
        return true;
      }
      case Do::ListOf: return Fail("a list only says what an array or a struct starts as");
      default: break;
    }
    if (Binary(d) == mach::NOP) { return Cannot(t); }
    //5 + x is done as x + 5
    if ((d == Do::Sum || d == Do::Prod) && Known(a[0]) && !TypeOf(a[1]).Pointer()) { return Plain(a[1]) && Operate(Head(t), TypeOf(a[1]), a[0]); }
    return Value(a[0]) && Operate(Head(t), TypeOf(a[0]), a[1]);
  }
  //What only a language whose numbers have sizes does, or does by them. False: it's done as any language does it
  bool KindedValue(uint32_t t, Do d, const std::vector<uint32_t>& a, bool& ok) {
    auto is = [&](bool b) { ok = b; return true; };
    switch (d) {
      case Do::Number: {
        const std::string s = Raw(t);
        double v = 0;
        std::from_chars(s.data(), s.data() + s.size(), v);
        Literal(mach::Bits(s.back() == 'f' ? double(std::strtof(s.c_str(), nullptr)) : v));
        return is(true);
      }
      case Do::After: if (What(a[0]) == Do::Set) { return is(SetValue(a[0])); } return false;
      case Do::Nowhere: Literal(0); return is(true);
      case Do::Converted: {
        Kind k;
        if (!KindOf(a[0], k)) { return is(false); }
        const Kind from = TypeOf(a[1]);
        if (k.nothing && !k.depth) { return is(Fail("there's no value there")); }
        if (k.Struct() || from.Struct()) { return is(Fail("a struct can't be made something else")); }
        if (k.Pointer() != from.Pointer() && !k.truth) { return is(Fail(k.Pointer() ? "a number can't be made a pointer" : "a pointer can't be made a number")); }  //PROBLEM: C lets them: where things are isn't told here
        if (!Value(a[1])) { return is(false); }
        Become(from, k);
        return is(true);
      }
      case Do::OneOr: {
        const Kind k = TypeOf(t);
        Label no, end;
        if (k.nothing && !k.depth) { return is(Fail("there's no value there")); }
        if (!Branch(a[0], false, no) || !Into(k, a[1])) { return is(false); }
        Jump(mach::JMP, end);
        Here(no);
        if (!Into(k, a[2])) { return is(false); }
        Here(end);
        return is(true);
      }
      case Do::Asked: if (!Into(Prim(mach::U64), a[0])) { return is(false); } Put(mach::ALLOC); return is(true);
      case Do::Resized: if (!Into({.prim = mach::I8, .depth = 1, .nothing = true}, a[0]) || !Into(Prim(mach::U64), a[1])) { return is(false); } Put(mach::RESIZE); return is(true);
      case Do::PrintBy: return is(Fail("how many characters were printed isn't kept"));
      case Do::GivenBack: case Do::Quit: return is(Fail("there's no value there"));
      case Do::Not: {
        const Kind k = TypeOf(a[0]);
        if (!k.Decimal()) { return false; }
        if (!Value(a[0])) { return is(false); }
        Literal(0);
        Put(mach::FEQ);
        return is(true);
      }
      default: break;
    }
    if (Maths(d)) {
      const bool two = d >= Do::Pow;
      for (int i = 0; i <= two; i++) { if (!Into(Prim(mach::F64), a[i])) { return is(false); } }
      Put(two ? mach::MATH2 : mach::MATH, int(d) - int(two ? Do::Pow : Do::Sqrt));
      return is(true);
    }
    if (!Kinded(d)) { return false; }
    const Do b = Base(d);
    if (b == Do::Neg || b == Do::Flip) {
      const Kind k = Promote(TypeOf(a[0]));
      if (!k.Number() || (b == Do::Flip && k.Decimal())) { return is(Fail(k.Decimal() ? "a decimal's bits can't be flipped" : "a pointer or a struct isn't a number")); }
      if (!Into(k, a[0])) { return is(false); }
      if (k.Decimal()) { Put(mach::FNEG); }
      else if (b == Do::Neg) { Put(mach::NEGT, k.prim); }
      else { Put(mach::FLIP); Become(Prim(mach::I64), k); }
      return is(true);
    }
    if (WithPointers(t, b)) { return is(err.empty() && Value(a[0]) && Operate(Head(t), TypeOf(a[0]), a[1])); }
    Kind k;
    return is(err.empty() && Both(b, a[0], a[1], k) && Together(b, k));
  }
  bool Dropped(uint32_t t) {  //done for what it does, its value not wanted
    const auto a = Args(t);
    switch (What(t)) {
      case Do::PrintBy: return PrintBy(t);
      case Do::GivenBack: if (!Into({.prim = mach::I8, .depth = 1, .nothing = true}, a[0])) { return false; } Put(mach::FREE); return true;
      case Do::Quit: if (!Into(Prim(mach::I32), a[0])) { return false; } Put(mach::POP); Put(mach::QUIT); return true;
      case Do::Converted: { Kind k; if (!KindOf(a[0], k)) { return false; } if (k.nothing && !k.depth) { return Dropped(a[1]); } if (!Value(t)) { return false; } Put(mach::POP); return true; }
      case Do::OneOr: {
        Label no, end;
        if (!Branch(a[0], false, no) || !Dropped(a[1])) { return false; }
        Jump(mach::JMP, end);
        Here(no);
        if (!Dropped(a[2])) { return false; }
        Here(end);
        return true;
      }
      case Do::After: if (What(a[0]) == Do::Set) { return SetTo(Args(a[0])[0], Args(a[0])[1]); } return ChangeBy(a[0], Want::No);
      case Do::Before: return ChangeBy(a[0], Want::No);
      case Do::Change: return ChangeBy(t, Want::No);
      case Do::CallOf: return Call(t, false);
      case Do::InTurn: return Dropped(a[0]) && Dropped(a[1]);
      default: if (!Value(t)) { return false; } Put(mach::POP); return true;
    }
  }
  //To l if t is true (when), or if it isn't
  bool Branch(uint32_t t, bool when, Label& l) {
    Look(t);
    if (const auto n = Known(t)) { if ((*n != 0) == when) { Jump(mach::JMP, l); } return true; }
    if (!err.empty()) { return false; }
    const auto a = Args(t);
    const Do d = What(t);
    if (d == Do::Not) { return !TypeOf(a[0]).Struct() ? Branch(a[0], !when, l) : Fail("a whole struct can't be used as a number"); }
    if (d == Do::And || d == Do::Or) {
      if ((d == Do::And) != when) { return Branch(a[0], when, l) && Branch(a[1], when, l); }  //either settles it
      Label past;
      if (!Branch(a[0], !when, past) || !Branch(a[1], when, l)) { return false; }
      Here(past);
      return true;
    }
    const bool sized = Kinded(d) && Compares(Base(d)) && !WithPointers(t, Base(d));
    if (!err.empty()) { return false; }
    if (sized) {
      const Do b = Base(d);
      const Kind lk = TypeOf(a[0]), rk = TypeOf(a[1]), k = lk.Number() && rk.Number() ? Common(lk, rk) : Kind();
      if (k.Decimal() || (k.prim == mach::U64 && b != Do::Eq && b != Do::Ne)) { if (!Value(t)) { return false; } Jump(when ? mach::JT : mach::JF, l); return true; }
      const int j = (Binary(b) - mach::EQ) ^ (when ? 0 : 1);
      const auto n = Known(a[1]);
      if (n && rk.Number()) {
        bool no = false;
        const int64_t v = mach::Convert(rk.prim, k.prim, *n, no);
        if (Small(v)) {
          if (!Into(k, a[0])) { return false; }
          if (Last(mach::LOADL)) { const int i = Drop(); Jump(mach::Op(mach::JEQLV + j), l, i, v); } else { Jump(mach::Op(mach::JEQV + j), l, v); }
          return true;
        }
      }
      Kind got;
      if (!Both(b, a[0], a[1], got)) { return false; }
      Jump(mach::Op(mach::JEQ + j), l);
      return true;
    }
    if (const mach::Op o = Binary(Base(d)); Comparing(o)) {
      const int k = (o - mach::EQ) ^ (when ? 0 : 1);  //EQ and NE, LT and GE, GT and LE: opposites
      const Kind lk = TypeOf(a[0]);
      if (const auto n = Known(a[1]); n && Small(*n) && !lk.Struct()) {
        if (!Value(a[0])) { return false; }
        if (Last(mach::LOADL)) { const int v = Drop(); Jump(mach::Op(mach::JEQLV + k), l, v, *n); }
        else { Jump(mach::Op(mach::JEQV + k), l, *n); }
        return true;
      }
      if (!Value(a[0]) || !Operate(Head(t), lk, a[1])) { return false; }
      Drop0();  //the comparison goes into the jump
      Jump(mach::Op(mach::JEQ + k), l);
      return true;
    }
    if (kinded && TypeOf(t).Decimal()) { if (!Value(t)) { return false; } Literal(0); Put(mach::FEQ); Jump(when ? mach::JF : mach::JT, l); return true; }
    if (kinded && TypeOf(t).nothing && !TypeOf(t).depth) { return Fail("there's no value there"); }
    if (!Plain(t)) { return false; }
    Jump(when ? mach::JT : mach::JF, l);
    return true;
  }
  void Drop0() { fn.code.pop_back(); last = prev; prev = -1; }  //the last instruction, one without operands

  /******************** DECLARING ***********************/
  //init into v, off bytes in: a value of kind k, or count of them
  bool Start(const Var& v, int off, const Kind& k, int count, uint32_t init) {
    const Do d = What(init);
    const auto a = Args(init);
    auto here = [&]() { PointTo(v); AddConst(off); };
    if (count) {
      if (d == Do::ListOf) {
        if (a.size() > count) { return Fail("there's more in the list than the " + std::to_string(count) + " the array holds"); }
        for (int i = 0; i < a.size(); i++) { if (!Start(v, off + i * SizeOf(k), k, 0, a[i])) { return false; } }
        return true;
      }
      if (d != Do::Text && d != Do::Joined) { return Fail("an array starts as a list or a text"); }
      std::string s;
      if (!k.Char()) { return Fail("only an array of characters can start as a text"); }
      if (!Chars(init, s)) { return false; }
      if (s.size() > count) { return Fail("the text is longer than the array"); }
      here();
      PushText(s);
      Put(mach::COPY, std::min<int>(s.size() + 1, count));  //if it just fits, no 0 after it
      return true;
    }
    if (k.Struct()) {
      const Shape s = shapes[k.st];
      if (s.row) { return Start(v, off, s.fields[0].kind, s.fields[0].count, init); }
      if (d == Do::ListOf) {
        if (s.variant) { return Fail("a variant is set by what it holds, not by a list"); }
        if (s.overlaid && a.size() > 1) { return Fail(s.name + " holds one thing at a time"); }
        int at = 0;
        for (int i = 0; i < a.size(); i++) {
          uint32_t x = a[i];
          if (What(x) == Do::MemberStarts) {
            at = s.Find(Raw(Args(x)[0]));
            if (at < 0) { return Fail(s.name + " has no " + Raw(Args(x)[0])); }
            x = Args(x)[1];
          }
          if (at >= s.fields.size()) { return Fail("there's more in the list than " + s.name + " has"); }
          const Field f = s.fields[at++];
          if (!Start(v, off + f.off, f.kind, f.count, x)) { return false; }
        }
        if (kinded) { return true; }
        for (int i = 0; i < a.size(); i++) { const Field f = shapes[k.st].fields[i]; if (!Start(v, off + f.off, f.kind, f.count, a[i])) { return false; } }
        return true;
      }
      if (!TypeOf(init).Same(k)) { return Fail("it needs a " + s.name); }
      here();
      if (d == Do::CallOf) { return Call(init, false, true); }  //put straight there
      if (!Value(init)) { return false; }
      Put(mach::COPY, s.size);
      return true;
    }
    if (d == Do::ListOf) { return Fail("only an array or a struct starts as a list"); }
    here();
    const int o = TakeConst();
    if (!Into(k, init)) { return false; }
    Put(mach::STOP, k.Held(), o);
    return true;
  }
  //How long an array with no length said is, from what it starts as
  int LongAs(const std::string& n, uint32_t init) {
    const Do d = init ? What(init) : Do::None;
    std::string s;
    if (d == Do::Text || d == Do::Joined) { return Chars(init, s) ? s.size() + 1 : 0; }
    if (d == Do::ListOf && !Args(init).empty()) { return Args(init).size(); }
    Fail(n + " needs a length");
    return 0;
  }
  //Is t the same whenever it's worked out: what a global can start as in C?
  bool Fixed(uint32_t t) {
    const auto a = Args(t);
    const Do d = What(t);
    if (Known(t) || d == Do::Number || d == Do::Text || d == Do::Joined || d == Do::Nowhere || d == Do::Never || d == Do::Always || d == Do::SizeOf) { return true; }
    if (d == Do::Name) { const Var* v = Find(Raw(t)); return v && v->count && v->global; }
    if (d == Do::Address) { uint32_t x = a[0]; while (What(x) == Do::MemberOf || What(x) == Do::Element) { if (What(x) == Do::Element && !Known(Args(x)[1])) { return false; } x = Args(x)[0]; } const Var* v = What(x) == Do::Name ? Find(Raw(x)) : nullptr; return v && v->global; }
    if (d == Do::MemberStarts || d == Do::Converted) { return Fixed(a[1]); }
    if (d != Do::ListOf && d != Do::OneOr && d != Do::And && d != Do::Or && d != Do::Not && !Kinded(d)) { return false; }
    return std::ranges::all_of(a, [&](uint32_t x) { return Fixed(x); });
  }
  //A global, or one kept between calls: made now, what it starts as put there before anything runs
  bool Global(uint32_t t, bool kept) {
    if (What(t) == Do::DeclareAll) { for (uint32_t x : Args(t)) { if (!Global(x, kept)) { return false; } } return true; }
    if (What(t) == Do::Kept) { return Global(Args(t)[0], kept); }
    if (What(t) != Do::Declare) { return Fail("only a variable is declared like that"); }
    const auto a = Args(t);
    const std::string n = Raw(a[0]);
    const uint32_t init = a.size() > 2 ? a[2] : 0;
    Kind k;
    int count = 0;
    if (!KindOf(a[1], k, &count)) { return false; }
    if (const auto it = scopes.back().find(n); it != scopes.back().end()) {
      const Var& v = it->second;
      const bool had = std::ranges::any_of(later, [&](const Later& l) { return l.v.i == v.i; });
      if (kept || !twice || !v.kind.Same(k) || (count >= 0 && v.count != count) || (init && had)) { return Fail(n + " is already declared here"); }
      if (init) { if (fixedglobals && !Fixed(init)) { return Fail("a global starts as something known beforehand, and what " + n + " starts as isn't"); } later.push_back({v, init, item}); }
      return err.empty();
    }
    if (kinded && k.cnst && !k.Pointer() && !init && !bareconst) { return Fail(n + " is constant, so it needs a value to start with"); }
    if (count < 0) { count = LongAs(n, init); }
    if (!err.empty()) { return false; }
    const Var v = New(n, k, count, kept);
    if (init) {
      if ((fixedglobals || kept) && !Fixed(init)) { return Fail(std::string(kept ? "what's kept between calls" : "a global") + " starts as something known beforehand, and what " + n + " starts as isn't"); }
      if (k.cnst && k.Number() && !k.Decimal() && !count) { if (const auto x = Known(init); x && TypeOf(init).Number()) { bool no = false; scopes.back()[n].known = k.truth ? *x != 0 : mach::Convert(TypeOf(init).prim, k.prim, *x, no); } }
      later.push_back({v, init, item});
    }
    return err.empty();
  }
  bool Declaring(uint32_t t) {
    const auto a = Args(t);
    const std::string n = Raw(a[0]);
    const uint32_t init = a.size() > 2 ? a[2] : 0;
    Kind k;
    int count = 0;
    if (!KindOf(a[1], k, &count)) { return false; }
    if (scopes.back().contains(n)) { return Fail(n + " is already declared here"); }
    const Do d = init ? What(init) : Do::None;
    if (!count && !k.Struct()) {
      if (init && d != Do::ListOf) {  //its value first: in int x = x, the second is an outer one
        if (k.nothing && !k.depth) { return Fail(n + " can't be nothing"); }
        std::optional<int64_t> x = kinded && k.cnst && k.Number() && !k.Decimal() && TypeOf(init).Number() ? Known(init) : std::nullopt;
        if (bool no = false; x) { x = k.truth ? *x != 0 : mach::Convert(TypeOf(init).prim, k.prim, *x, no); }
        if (kinded) { New(n, k); }  //in C a name is known in what it starts as: Node *n = malloc(sizeof *n)
        if (!Into(k, init)) { return false; }
        Store(kinded ? scopes.back()[n] : New(n, k));
        scopes.back()[n].known = x;
        Changed();
        return true;
      }
      if (d == Do::ListOf) { return Fail("only an array or a struct starts as a list"); }
      if (k.cnst && !k.Pointer() && !(kinded && bareconst)) { return Fail(n + " can't be changed, so it needs a value"); }
      const Var v = New(n, k);
      if (!loops.empty()) { Zero(v); }  //everything starts at 0; again, when it's done again
      return true;
    }
    if (count < 0) {  //as long as what it starts as
      count = LongAs(n, init);
      if (!err.empty()) { return false; }
    }
    const Var v = New(n, k, count);
    if (!err.empty()) { return false; }
    if (!loops.empty() && (!init || d == Do::ListOf || d == Do::Text || d == Do::Joined)) { Zero(v); }
    return !init || Start(v, 0, k, count, init);
  }

  /******************** DOING THINGS ***********************/
  void Leave() { scopes.pop_back(); Changed(); }
  bool Within(uint32_t t) {  //with names of its own
    scopes.emplace_back();
    const bool ok = Action(t);
    Leave();
    return ok;
  }
  //Round and round while q is true (when): looked at last, one jump a round
  bool Round(uint32_t q, bool when, uint32_t body, uint32_t step) {
    const int at = line;
    Label top, next, test, out;
    const auto n = Known(q);
    if (!err.empty()) { return false; }
    const bool always = n && (*n != 0) == when;
    const bool steps = step && What(step) != Do::Nothing;
    int stepped = at;
    if (steps) { const auto it = places.find({item, step}); if (it != places.end()) { int& m = met[{item, step}]; if (m < it->second.size()) { stepped = it->second[m++]; } } }  //said before the body, done after
    if (!always) { Jump(mach::JMP, test); }
    loops.push_back({&out, &next});
    Here(top);
    if (!Within(body)) { return false; }
    Here(next);
    if (steps) { Mark(stepped); if (!Do1(step)) { return false; } }
    loops.pop_back();
    Here(test);
    Mark(at);
    if (always) { Jump(mach::JMP, top); } else if (!Branch(q, when, top)) { return false; }
    Here(out);
    return true;
  }
  bool SetTo(uint32_t to, uint32_t v) {
    if (What(to) == Do::MemberOf) {
      const auto a = Args(to);
      if (const Kind b = TypeOf(a[0]); b.Struct() && shapes[b.st].variant) { return SetVariant(to, b, v); }
    }
    Place p;
    if (!PlaceOf(to, p) || !Changes(p.kind)) { return false; }
    const Kind k = TypeOf(v);
    if (p.kind.Struct()) {
      if (!k.Same(p.kind)) { return Fail("it needs a " + shapes[p.kind.st].name); }
      if (What(v) == Do::CallOf) { return Call(v, false, true); }
      if (!Value(v)) { return false; }
      Put(mach::COPY, shapes[p.kind.st].size);
      return true;
    }
    if (!Into(p.kind, v)) { return false; }
    StorePlace(p);
    return true;
  }
  //v.n = 3: the value, then which it is (once it's worked out, so nothing sees one without the other)
  bool SetVariant(uint32_t to, const Kind& b, uint32_t v) {
    const auto a = Args(to);
    const Shape s = shapes[b.st];
    const int i = s.Find(Raw(a[1]));
    if (i < 0) { return Fail(s.name + " can't hold a " + Raw(a[1])); }
    if (b.cnst) { return Fail("it can't be changed: it's constant"); }
    if (Given(a[0])) { return Fail("what a function gave back can't be changed"); }
    const Field f = s.fields[i];
    const Kind k = TypeOf(v);
    if (f.kind.Struct() && !k.Same(f.kind)) { return Fail("it needs a " + shapes[f.kind.st].name); }
    if (!StructAt(a[0])) { return false; }
    Put(mach::DUP);
    AddConst(f.off);
    if (f.kind.Struct()) { if (!Value(v)) { return false; } Put(mach::COPY, shapes[f.kind.st].size); }
    else {
      const int o = TakeConst();
      if (!KeepsConst(f.kind, k) || !Plain(v)) { return false; }
      Put(mach::STOP, f.kind.Held(), o);
    }
    Put(mach::PUSH, i);
    Put(mach::STOP, mach::I16, 0);
    return true;
  }
  //By which a variant holds. What it holds is copied under its name, so a change to the variant there doesn't change it
  bool Matching(uint32_t t) {
    const auto a = Args(t);
    const Kind k = TypeOf(a[0]);
    if (!k.Struct() || !shapes[k.st].variant) { return Fail("only a variant can be matched on"); }
    const Shape s = shapes[k.st];
    std::vector<std::pair<uint32_t, int>> arms;  //and which it's for, -1 for any other
    std::vector<char> has(s.fields.size(), 0);
    uint32_t other = 0;
    for (int i = 1; i < a.size(); i++) {
      if (What(a[i]) == Do::Otherwise) { if (other) { return Fail("there are two for anything else"); } other = a[i]; continue; }
      const std::string n = Raw(Args(a[i])[0]);
      const int f = s.Find(n);
      if (f < 0) { return Fail(s.name + " can't hold a " + n); }
      if (has[f]++) { return Fail("there are two for " + n); }
      arms.push_back({a[i], f});
    }
    if (other) { arms.push_back({other, -1}); }
    else { for (int i = 0; i < has.size(); i++) { if (!has[i]) { return Fail("nothing says what to do when it holds a " + s.fields[i].name); } } }
    scopes.emplace_back();
    Kind pk = k.To();
    const Var at = New("where it is " + std::to_string(hidden++), pk);
    if (!StructAt(a[0])) { return false; }
    Store(at);
    Load(at);
    LoadFrom({.prim = mach::I16});
    Label end;
    for (int i = 0; i < arms.size(); i++) {
      Label next;
      if (i + 1 < arms.size()) { Put(mach::DUP); Jump(mach::JNEV, next, arms[i].second); }  //the last needs no asking: nothing else is left
      Put(mach::POP);
      scopes.emplace_back();
      const auto b = Args(arms[i].first);
      if (b.size() == 3) {
        const Field& f = s.fields[arms[i].second];
        const Var v = New(Raw(b[1]), f.kind);
        if (f.kind.Struct()) { PointTo(v); Load(at); AddConst(f.off); Put(mach::COPY, SizeOf(f.kind)); }
        else { Load(at); AddConst(f.off); LoadFrom(f.kind); Store(v); }
      }
      if (!Action(b.back())) { return false; }
      Leave();
      if (i + 1 < arms.size()) { Jump(mach::JMP, end); }
      Here(next);
    }
    Here(end);
    Leave();
    return true;
  }
  //By a number: to where it says, then on through whatever follows, till it's left
  bool Choosing(uint32_t t) {
    const auto a = Args(t);
    const Kind k = Promote(TypeOf(a[0]));
    if (!k.Number() || k.Decimal()) { return Fail("only a whole number can be chosen by"); }
    if (!Into(k, a[0])) { return false; }
    scopes.emplace_back();
    const Var h = New("what it chose by " + std::to_string(hidden++), k);
    Store(h);
    std::vector<Label> at(a.size());
    std::set<int64_t> had;
    for (int i = 1, d = 0; i < a.size() && !passover; i++) {
      if ((What(a[i]) == Do::Declare && Args(a[i]).size() > 2) || What(a[i]) == Do::DeclareAll) { d = i; }
      if (d && (What(a[i]) == Do::FromHere || What(a[i]) == Do::FromOther)) { Doing(a[d]); return Fail("what's declared here would be passed over from a line further on: it needs { } round it"); }
    }
    Label out;
    int other = 0;
    for (int i = 1; i < a.size(); i++) {
      if (What(a[i]) == Do::FromOther) { if (other) { return Fail("there are two for anything else"); } other = i; }
      if (What(a[i]) != Do::FromHere) { continue; }
      const uint32_t x = Args(a[i])[0];
      const auto n = Known(x);
      if (!n || TypeOf(x).Decimal()) { return Fail("what's chosen has to be a whole number known beforehand"); }
      bool no = false;
      const int64_t v = mach::Convert(TypeOf(x).prim, k.prim, *n, no);
      if (!had.insert(v).second) { return Fail("there are two for " + std::to_string(v)); }
      if (Small(v)) { Jump(mach::JEQLV, at[i], h.i, v); } else { Load(h); Literal(v); Jump(mach::JEQ, at[i]); }
    }
    Jump(mach::JMP, other ? at[other] : out);
    loops.push_back({&out, loops.empty() ? nullptr : loops.back().next, true});
    for (int i = 1; i < a.size(); i++) {
      if (What(a[i]) == Do::FromOther || What(a[i]) == Do::FromHere) { Here(at[i]); }
      else if (!Action(a[i])) { return false; }
    }
    loops.pop_back();
    Here(out);
    Leave();
    return true;
  }
  bool GivingBack(uint32_t t) {
    const auto a = Args(t);
    if (!cur) { if (!a.empty()) { return Fail("the program has nothing to give a value back to"); } Put(mach::QUIT); return true; }
    if (!cur->gives) { if (!a.empty()) { return Fail(fn.name + " gives nothing back"); } Put(mach::RET); return true; }
    if (a.empty()) { return Fail(fn.name + " has to give something back"); }
    const Kind k = TypeOf(a[0]);
    if (ret >= 0) {  //a struct: put where the caller said, which is what's left
      if (!k.Same(cur->ret)) { return Fail("it needs a " + Called(cur->ret)); }
      Put(mach::LOADL, ret);
      if (What(a[0]) == Do::CallOf) { if (!Call(a[0], true, true)) { return false; } }
      else { if (!Value(a[0])) { return false; } Put(mach::COPY, SizeOf(k)); Put(mach::LOADL, ret); }
    }
    else if (!Into(cur->ret, a[0])) { return false; }
    Put(mach::RET);
    return true;
  }
  bool Action(uint32_t t) { Doing(t); return Do1(t); }
  bool Do1(uint32_t t) {
    if (!err.empty()) { return false; }
    const auto a = Args(t);
    switch (const Do d = What(t)) {
      case Do::Nothing: return true;
      case Do::Block: {
        scopes.emplace_back();
        for (uint32_t s : a) { if (!Action(s)) { return false; } }
        Leave();
        return true;
      }
      case Do::DeclareAll: for (uint32_t s : a) { if (!Action(s)) { return false; } } return true;
      case Do::Declare: return Declaring(t);
      case Do::If: {
        Label no, end;
        if (!Branch(a[0], false, no) || !Within(a[1])) { return false; }
        if (a.size() > 2) { Jump(mach::JMP, end); }
        Here(no);
        if (a.size() > 2) { if (!Within(a[2])) { return false; } Here(end); }
        return true;
      }
      case Do::While: case Do::Until: return Round(a[0], d == Do::While, a[1], 0);
      case Do::For: {
        scopes.emplace_back();
        const int at = line;
        if (!Action(a[0])) { return false; }
        Mark(at);
        if (!Round(a[1], true, a[3], a[2])) { return false; }
        Leave();
        return true;
      }
      case Do::Break: case Do::Continue:
      {
        int i = loops.size() - 1;
        while (i >= 0 && loops[i].pick) { i--; }
        if (i < 0) { return Fail(std::string(d == Do::Break ? "there's no loop to stop" : "there's no loop to go round") + " here"); }
        Jump(mach::JMP, d == Do::Break ? *loops[i].out : *loops[i].next);
        return true;
      }
      case Do::StopChoosing:
        if (loops.empty() || !loops.back().pick) { return Fail("there's no choice to leave here"); }
        Jump(mach::JMP, *loops.back().out);
        return true;
      case Do::Choose: return Choosing(t);
      case Do::DoWhile: {
        Label top, next, out;
        loops.push_back({&out, &next});
        Here(top);
        if (!Within(a[0])) { return false; }
        loops.pop_back();
        Here(next);
        if (!Branch(a[1], true, top)) { return false; }
        Here(out);
        return true;
      }
      case Do::Kept: return Global(a[0], true);
      case Do::Return: return GivingBack(t);
      case Do::Match: return Matching(t);
      case Do::Show: {
        const Kind k = TypeOf(a[0]);
        if (k.Struct()) { return Fail("a whole struct can't be printed"); }
        if (!Value(a[0])) { return false; }
        Put(k.Decimal() ? mach::OUTF : k.Char() ? mach::OUTC : k.depth == 1 && k.At().Char() ? mach::OUTS : mach::OUTV);
        return true;
      }
      case Do::Set: return SetTo(a[0], a[1]);
      case Do::Define: case Do::Struct: case Do::Variant: return Fail("functions and types are only made outside everything else");
      default:
        if (const uint32_t w = terms.Get(Head(t)).s, n = w ? tree.senses[w].node : 0; n && tree.IsAnc(n, CORE(changing_a_mind)) && n != CORE(changing_a_mind)) { return Asks(tree.Name(n), a); }
        return Dropped(t);
    }
  }
  //Something only whoever runs it can do (a lesson program's doings, Lesson.h): its texts given, then asked for
  bool Asks(const std::string& what, const std::vector<uint32_t>& with) {
    for (uint32_t x : with) {
      if (What(x) != Do::Text) { return Fail(what + " takes texts"); }
      if (!Value(x)) { return false; }
      Put(mach::GIVE);
    }
    const auto [it, fresh] = textOf.try_emplace(what, code.texts.size());
    if (fresh) { code.texts.push_back(what); }
    Put(mach::ASK, it->second);
    return true;
  }

  bool ParamKind(uint32_t t, Kind& k) {  //an array given is a pointer to its first
    if (!kinded) { return KindOf(t, k); }
    int n = 0;
    if (!KindOf(t, k, &n)) { return false; }
    if (n) { k = k.To(); }  //however many
    return true;
  }
  bool Registered(uint32_t t) {  //a function's kind, known before anything is made
    const auto a = Args(t);
    Func f;
    f.i = funcs.size();
    f.gives = What(a[1]) != Do::NoValue;
    if (f.gives && !KindOf(a[1], f.ret)) { return false; }
    for (uint32_t p : Args(a[2])) { Kind k; if (!ParamKind(Args(p).back(), k)) { return false; } if (k.nothing && !k.depth) { return Fail("what a function takes can't be nothing"); } f.params.push_back(k); }
    f.from = now;
    f.made = What(t) == Do::Define;
    if (auto it = funcs.find(Raw(a[0])); kinded && it != funcs.end() && !(it->second.made && f.made)) {  //told of before
      Func& o = it->second;
      bool same = o.gives == f.gives && o.params.size() == f.params.size() && (!f.gives || o.ret.Same(f.ret));
      for (int i = 0; same && i < f.params.size(); i++) { same = o.params[i].Same(f.params[i]); }
      o.made |= f.made;
      return same || Fail(Raw(a[0]) + " was told of as something else");
    }
    return funcs.try_emplace(Raw(a[0]), f).second || Fail("there's already a function " + Raw(a[0]));
  }
  bool Function(uint32_t t) {
    const auto a = Args(t), ps = Args(a[2]);
    cur = &funcs.at(Raw(a[0]));
    within = a[3];
    fn = {};
    last = prev = ret = -1;
    fn.name = Raw(a[0]);
    fn.gives = cur->gives;
    fn.params = ps.size() + cur->ret.Struct();
    Doing(t);
    scopes.emplace_back();
    std::vector<Var> vs;
    for (int i = 0; i < ps.size(); i++) {
      const std::string n = Raw(Args(ps[i])[0]);
      if (scopes.back().contains(n)) { return Fail(fn.name + " has two called " + n); }
      vs.push_back(New(n, cur->params[i]));
    }
    if (cur->ret.Struct()) { ret = New("where it goes back to", cur->ret.To()).i; }
    for (int i = vs.size() - 1; i >= 0; i--) {  //left on the stack by the caller, in order
      if (vs[i].kind.Struct()) { PointTo(vs[i]); Put(mach::SWAP, 1, 2); Put(mach::COPY, SizeOf(vs[i].kind)); }
      else { Store(vs[i]); }
    }
    if (ret >= 0) { Put(mach::STOL, ret); }
    if (fn.name == "main" && frommain && !cur->gives) { return Fail("main gives back an int"); }
    if (!Within(a[3])) { return false; }
    within = 0;
    if (ret >= 0) { Put(mach::LOADL, ret); } else if (fn.gives) { Put(mach::PUSH, 0); }  //off its end: 0
    Put(mach::RET);
    Leave();
    code.funcs[cur->i] = fn;
    cur = nullptr;
    ret = -1;
    return true;
  }

  bool Make() {
    if (What(prog.term) != Do::Whole) { return Fail("it isn't a whole program"); }
    CodeLang::Defs defs;
    if (!lang.Whole(prog, items, defs)) { return Fail(lang.err); }
    for (const auto& [k, v] : prog.lines) { auto& to = places[{k.first, CodeLang::Unfold(k.second, defs)}]; to.insert(to.end(), v.begin(), v.end()); }
    if (frommain) { return MakeFromMain(); }
    const auto items = Args(prog.term);
    auto each = [&](auto&& f) { for (int i = 0; i < items.size(); i++) { item = i; if (!f(items[i], What(items[i]))) { return false; } } return true; };
    fn.name = "the program";
    scopes.emplace_back();
    if (!each([&](uint32_t t, Do d) { if (d != Do::Struct && d != Do::Variant) { return true; } Doing(t); return Shaped(t); })) { return false; }
    met.clear();
    if (!each([&](uint32_t t, Do d) { if (d != Do::Define) { return true; } Doing(t); return Registered(t); })) { return false; }
    met.clear();
    code.funcs.resize(funcs.size() + 1);
    fn.at.clear();
    if (!each([&](uint32_t t, Do d) { return d == Do::Define || d == Do::Struct || d == Do::Variant || Action(t); })) { return false; }
    Put(mach::QUIT);
    code.funcs.back() = fn;
    return each([&](uint32_t t, Do d) { return d != Do::Define || Function(t); });
  }

  /******************** A PROGRAM THAT STARTS AT MAIN ***********************/
  int now = 0;  //the part being made, in order
  bool alone = true;  //false: a part of a program, the rest somewhere else
  //The library's functions it calls, given in the language itself, in front of it
  bool Library() {
    std::set<std::string> defined, want;
    std::vector<CodeLang::Item> front;
    std::function<void(uint32_t)> calls = [&](uint32_t t) {
      const Term x = terms.Get(t);
      if (x.k != TK::App) { return; }
      if (What(t) == Do::CallOf) { want.insert(Raw(x.args[1])); }
      for (uint32_t a : x.args) { calls(a); }
    };
    for (const auto& i : items) { if (What(i.term) == Do::Define) { defined.insert(Raw(Args(i.term)[0])); } calls(i.term); }
    for (bool more = true; more;) {
      more = false;
      for (const std::string& f : std::set<std::string>(want)) {
        if (defined.contains(f) || !lang.given.contains(f)) { continue; }
        CodeLang c = lang;
        c.types0.clear(); c.tags0.clear(); c.enums0.clear(); c.macros0.clear();
        const Program p = c.ReadText(lang.given.at(f));
        if (!p.term) { return Fail(f + " in " + lang.HeaderOf(f) + ": " + p.err); }
        defined.insert(f);
        for (uint32_t t : Args(p.term)) { front.push_back({t, -1}); calls(t); }
        more = true;
      }
    }
    items.insert(items.begin(), front.begin(), front.end());
    return true;
  }
  bool MakeFromMain() {
    if (!Library()) { return false; }
    auto each = [&](auto&& f) { met.clear(); for (int i = 0; i < items.size(); i++) { item = items[i].at; line = 0; now = i; if (!f(items[i].term, What(items[i].term)) || !err.empty()) { return false; } } return true; };
    auto inner = [&](uint32_t t) { while (What(t) == Do::Kept) { t = Args(t)[0]; } return t; };
    scopes.emplace_back();
    //kinds, functions and globals, in the order they're told
    if (!each([&](uint32_t t0, Do) {
      const uint32_t t = inner(t0);
      const auto a = Args(t);
      Doing(t0);
      Kind k;
      switch (What(t)) {
        case Do::Struct: case Do::Union: case Do::Numbers: case Do::Variant: return KindOf(t, k);
        case Do::Name: return true;  //struct P; again
        case Do::NameKind: {
          if (a.size() == 1) { if (!shapeOf.contains(Raw(a[0]))) { Named(Raw(a[0])); } return true; }
          int n = 0;
          if (!KindOf(a[1], k, &n)) { return false; }
          if (n < 0) { return Fail(Raw(a[0]) + " needs a length"); }
          if (What(a[1]) == Do::Struct || What(a[1]) == Do::Union) { if (What(Args(a[1])[0]) == Do::Nameless) { shapes[k.st].name = Raw(a[0]); } }
          kinds[Raw(a[0])] = {k, n};
          return true;
        }
        case Do::Define: case Do::Prototype: return Registered(t);
        case Do::Declare: case Do::DeclareAll: return Global(t, false);
        default: return Fail("only what's declared can be outside a function");
      }
    })) { return false; }
    for (const auto& [n, f] : funcs) { if (alone && !f.made && std::ranges::any_of(items, [&](const auto& i) { return Calls(i.term, n); })) { line = 0; return Fail(n + " is told of, but never what it does"); } }
    const auto m = funcs.find("main");
    const bool main = m != funcs.end() && m->second.made;
    if (alone && !main) { line = 0; return Fail("there's no main, where it would start"); }
    code.funcs.resize(funcs.size() + 1);
    if (!each([&](uint32_t t, Do) { return What(inner(t)) != Do::Define || Function(inner(t)); })) { return false; }
    //the start: what globals start as, then main
    fn = {};
    fn.name = "the program";
    last = prev = ret = -1;
    cur = nullptr;
    met.clear();
    for (const Later& l : later) { item = l.item; now = items.size(); Mark(0); if (!Start(l.v, 0, l.v.kind, l.v.count, l.init)) { return false; } }
    if (!main) { return err.empty(); }
    const Func f = m->second;
    if (f.params.size() == 2) { Literal(1); Literal(0); }  //PROBLEM: argv is nowhere
    else if (!f.params.empty()) { return Fail("main takes nothing, or how many words it's given and which"); }
    Put(mach::CALL, f.i);
    if (f.gives) { Put(mach::POP); }
    Put(mach::QUIT);
    code.funcs.back() = fn;
    return err.empty();
  }
  bool Calls(uint32_t t, const std::string& n) const {
    if (What(t) == Do::CallOf && Raw(Args(t)[0]) == n) { return true; }
    const auto a = Args(t);
    return std::ranges::any_of(a, [&](uint32_t x) { return Calls(x, n); });
  }
};
