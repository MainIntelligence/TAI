#pragma once
#include <map>
#include <optional>
#include <string>
#include <unordered_map>
#include <vector>
#include "Code.h"
#include "Machine.h"

/******************** PROGRAMS TO INSTRUCTIONS ***********************/
/* A program's meaning (Code.h: a term of concepts under computing) made into instructions (Machine.h), whatever language it
   was read from; worked over from MILang's compiler (MILang/Parse/OCGenerator.h). Here names are looked for and kinds of
   value checked. An operation is done just as its concept says or not at all: wrapping-sum-of goes round past 64 bits,
   sum-of has no end, which the machine can't do. How values are kept on the stack: a number as it is, a struct as a
   pointer to it, an array as a pointer to its first element */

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
  X(Element, "element-of") X(MemberOf, "member-of") X(ValueAt, "value-at") X(Address, "address-of") X(ListOf, "list-of")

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
    bool Struct() const { return st >= 0 && !depth; }
    bool Pointer() const { return depth > 0; }
    bool Char() const { return !depth && st < 0 && (prim == mach::I8 || prim == mach::U8); }
    bool Same(const Kind& o) const { return prim == o.prim && depth == o.depth && st == o.st; }
    Kind At() const { Kind k = *this; k.depth--; return k; }
    Kind To() const { Kind k = *this; k.depth++; return k; }
    int Held() const { return depth ? mach::I64 : prim; }
  };
  struct Var { int i = 0; Kind kind; int count = 0; bool global = false; };  //count: an array's length, 0 if it's none
  struct Field { std::string name; Kind kind; int count = 0, off = 0; };
  struct Shape {  //a struct's fields, each at a multiple of its own size; a variant holds one at a time, which is said in its first 2 bytes
    std::string name;
    std::vector<Field> fields;
    int size = 0, align = 1;
    bool variant = false;
    int Find(const std::string& n) const { for (int i = 0; i < fields.size(); i++) { if (fields[i].name == n) { return i; } } return -1; }
  };
  struct Func { int i = 0; bool gives = false; Kind ret; std::vector<Kind> params; };
  struct Label { int at = -1; std::vector<int> uses; };  //a place jumped to, maybe not yet known
  struct Loop { Label* out; Label* next; };
  struct Place {                  //what can be changed: a variable, an array's element (its index on the stack, or in local xi), or what a pointer on the stack is to
    enum { VAR, INDEXED, MEMORY } k = VAR;
    Var var;
    int xi = -1, off = 0;
    Kind kind;
    bool OnStack() const { return k == MEMORY || (k == INDEXED && xi < 0); }
  };

  const Program& prog;
  char text, character;           //what's round one in the language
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
  std::vector<Loop> loops;
  mach::Function fn;
  const Func* cur = nullptr;      //the function being made, none at the start
  int ret = -1;                   //its local that says where a struct it gives back goes
  int item = 0, line = 0, hidden = 0;
  int last = -1, prev = -1;       //where the last instruction starts, and the one before: -1 if something jumps past it

  ToMachine(const Program& p, char text_, char character_) : prog(p), text(text_), character(character_) {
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
    const auto it = prog.lines.find({item, t});
    if (it != prog.lines.end()) { int& n = met[{item, t}]; if (n < it->second.size()) { line = it->second[n++]; } }
    Mark(line);
  }
  void Mark(int l) { line = l; lines.push_back(l); fn.at.push_back({fn.code.size(), lines.size() - 1}); }

  /******************** NUMBERS KNOWN BEFOREHAND ***********************/
  bool Chars(uint32_t t, std::string& out) {  //what's between the quotes. PROBLEM: escapes are C's in every language (stage 7)
    const std::string s = Raw(t);
    for (size_t i = 1; i + 1 < s.size(); i++) {
      if (s[i] != '\\') { out += s[i]; continue; }
      switch (s[++i]) {
        case 'n': out += '\n'; break;
        case 't': out += '\t'; break;
        case 'r': out += '\r'; break;
        case '0': out += '\0'; break;
        case '\\': case '\'': case '"': out += s[i]; break;
        default: return Fail(std::string("I don't know what \\") + s[i] + " means in a text");
      }
    }
    return true;
  }
  //The number t always is, if that's known without running it
  std::optional<int64_t> Known(uint32_t t) {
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
      case Do::Pointer: if (!KindOf(a[0], k)) { return false; } k.depth++; return true;
      case Do::Const: if (!KindOf(a[0], k)) { return false; } k.cnst = true; return true;
      case Do::Array: {
        if (!count) { return Fail("an array can't be there"); }
        if (!KindOf(a[0], k)) { return false; }
        *count = -1;
        if (a.size() < 2) { return true; }
        const auto n = Known(a[1]);
        if (!n || *n < 1 || *n > mach::MOST_BYTES) { return Fail("an array's length has to be a number known beforehand, above 0"); }
        *count = *n;
        return true;
      }
      case Do::Name: {
        const auto it = shapeOf.find(Raw(t));
        if (it == shapeOf.end()) { return Fail("there's no type " + Raw(t)); }
        k.st = it->second;
        return true;
      }
      case Do::S64: case Do::N64: case Do::S32: case Do::N32: case Do::S16: case Do::N16: case Do::S8: case Do::N8:
        k.prim = mach::I64 + (int(d) - int(Do::S64));
        return true;
      default: return Fail("nothing can be of type " + TermStr(t) + " here");
    }
  }
  int SizeOf(const Kind& k) const { return k.Struct() ? shapes[k.st].size : mach::SizeOf(k.Held()); }
  int AlignOf(const Kind& k) const { return k.Struct() ? shapes[k.st].align : mach::SizeOf(k.Held()); }
  bool Shaped(uint32_t t) {  //struct P { int x, y; P *next; };
    const auto a = Args(t);
    const int me = shapes.size();
    Shape s;
    s.name = Raw(a[0]);
    s.variant = What(t) == Do::Variant;
    if (!shapeOf.try_emplace(s.name, me).second) { return Fail(s.name + " is already a type"); }
    shapes.push_back(s);
    std::vector<uint32_t> ms;
    for (int i = 1; i < a.size(); i++) { if (What(a[i]) == Do::DeclareAll) { for (uint32_t m : Args(a[i])) { ms.push_back(m); } } else { ms.push_back(a[i]); } }
    if (ms.empty()) { return Fail(s.name + " needs something in it"); }
    int64_t at = 0;
    for (uint32_t m : ms) {
      const auto b = Args(m);
      Field f;
      f.name = Raw(b[0]);
      if (!KindOf(b[1], f.kind, &f.count)) { return false; }
      if (f.kind.st == me && f.kind.Struct()) { return Fail(s.name + " can't have itself in it, only a pointer to one"); }
      if (f.count < 0) { return Fail(f.name + " needs a length"); }
      if (s.Find(f.name) >= 0) { return Fail(s.name + " already has " + f.name); }
      if (s.variant && (f.count || f.kind.cnst)) { return Fail(std::string("a variant can't hold ") + (f.count ? "an array, only a struct with one" : "what can't change")); }
      const int al = AlignOf(f.kind);
      s.align = std::max(s.align, al);
      if (!s.variant) { f.off = at = (at + al - 1) / al * al; at += int64_t(SizeOf(f.kind)) * std::max(f.count, 1); }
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
    shapes[me] = s;
    return true;
  }

  Var* Find(const std::string& n) {
    for (int i = scopes.size() - 1; i >= 0; i--) { if (auto it = scopes[i].find(n); it != scopes[i].end()) { return &it->second; } }
    return nullptr;
  }
  Var New(const std::string& n, const Kind& k, int count = 0) {
    Var v{0, k, count, !cur && scopes.size() == 1};
    auto& objs = v.global ? code.globals : fn.objs;
    v.i = objs.size();
    const int64_t size = int64_t(SizeOf(k)) * std::max(count, 1);
    if (size > mach::MOST_BYTES) { Fail(n + " is too big"); }
    objs.push_back({.name = n, .type = k.Struct() ? int(mach::I64) : k.Held(), .count = k.Struct() ? 0 : count, .size = int(std::min<int64_t>(size, mach::MOST_BYTES)), .whole = k.Struct()});
    scopes.back()[n] = v;
    return v;
  }
  std::string Called(const Kind& k) const {
    std::string s = k.st >= 0 ? shapes[k.st].name : "number";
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
    if (s.variant) { return no("what a variant holds is only read by matching on it"); }
    const int i = s.Find(n);
    if (i < 0) { return no(s.name + " has no " + n); }
    cnst = b.cnst || s.fields[i].kind.cnst;
    return &s.fields[i];
  }
  bool IsArray(uint32_t t) {
    if (What(t) == Do::Name) { const Var* v = Find(Raw(t)); return v && v->count; }
    bool c;
    if (What(t) == Do::MemberOf) { const Field* f = FieldOf(t, c, true); return f && f->count; }
    return false;
  }
  //What kind of value t is, an array being a pointer to its first; no instructions made
  Kind TypeOf(uint32_t t) {
    const auto a = Args(t);
    const Do d = What(t);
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
  //A pointer to what can't change can't be put where it could be changed
  bool KeepsConst(const Kind& to, const Kind& from) { return !(to.Pointer() && from.Pointer() && from.cnst && !to.cnst) || Fail("this points to what can't change, so it needs a pointer that says so"); }

  /******************** VALUES ***********************/
  //A value that's no struct
  bool Plain(uint32_t t) { return !TypeOf(t).Struct() ? Value(t) : Fail("a whole struct can't be used as a number"); }
  bool Index(uint32_t t, uint32_t base, int size) {  //a pointer on the stack, moved by t elements of size
    const auto n = Known(t);
    bool c;
    const Field* f = What(base) == Do::MemberOf ? FieldOf(base, c, true) : nullptr;
    const int most = f ? f->count : 0;  //one of a struct's own arrays: inside its block, so its length is looked at here
    if (n && std::abs(*n) < (1 << 24) && (!most || (*n >= 0 && *n < most))) { AddConst(*n * size); return true; }
    if (!Plain(t)) { return false; }
    if (most) { Put(mach::WITHIN, most); }
    Put(mach::ELEM, size);
    return true;
  }
  bool PointAt(uint32_t t) {  //a pointer to t onto the stack
    const auto a = Args(t);
    switch (What(t)) {
      case Do::Name: { const Var* v = Find(Raw(t)); if (!v) { return Fail("there's no " + Raw(t)); } PointTo(*v); return true; }
      case Do::Element: {
        const Kind b = TypeOf(a[0]);
        if (!b.Pointer()) { return Fail("only an array or a pointer has elements"); }
        return Value(a[0]) && Index(a[1], a[0], SizeOf(b.At()));
      }
      case Do::MemberOf: {
        bool c = false;
        const Field* f = FieldOf(t, c, false);
        if (!f || !StructAt(a[0])) { return false; }
        AddConst(f->off);
        return true;
      }
      case Do::ValueAt: return TypeOf(a[0]).Pointer() ? Value(a[0]) : Fail("only a pointer has something at it");
      default: return Fail("only a variable, an element or a member has an address");
    }
  }
  bool StructAt(uint32_t t) { return What(t) == Do::CallOf ? Value(t) : PointAt(t); }  //where a struct is: one given back is where it was put
  bool Given(uint32_t t) {  //in a struct a function gave back?
    while (What(t) == Do::MemberOf) { t = Args(t)[0]; }
    return What(t) == Do::CallOf;
  }

  bool PlaceOf(uint32_t t, Place& p, bool indexed = true) {
    const auto a = Args(t);
    switch (What(t)) {
      case Do::Name: {
        const Var* v = Find(Raw(t));
        if (!v) { return Fail("there's no " + Raw(t)); }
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
    const Do d = does.contains(op) ? does.at(op) : Do::None;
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
    const Do d = does.contains(a[0]) ? does.at(a[0]) : Do::None;
    Place p;
    if (!PlaceOf(a[1], p, want == Want::No)) { return false; }
    if (!Changes(p.kind)) { return false; }
    if (p.kind.Struct()) { return Fail("only a whole struct can be put in one"); }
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

  bool Call(uint32_t t, bool want, bool placed = false) {  //placed: where to put the struct it gives back is on the stack already
    const auto a = Args(t);
    const std::string n = Raw(a[0]);
    const auto it = funcs.find(n);
    if (it == funcs.end()) { return Fail("there's no function " + n); }
    const Func& f = it->second;
    if (a.size() - 1 != f.params.size()) { return Fail(n + " takes " + std::to_string(f.params.size()) + ", not " + std::to_string(a.size() - 1)); }
    if (want && !f.gives) { return Fail(n + " gives nothing back"); }
    if (f.ret.Struct() && !placed) { PointTo(New("what " + n + " gave back " + std::to_string(hidden++), f.ret)); }
    for (int i = 0; i < f.params.size(); i++) {
      const Kind k = TypeOf(a[i + 1]);
      if (f.params[i].Struct() ? !k.Same(f.params[i]) : k.Struct()) { return Fail(n + " needs a " + Called(f.params[i]) + ", not a " + Called(k)); }
      if (!KeepsConst(f.params[i], k) || !Value(a[i + 1])) { return false; }
    }
    Put(mach::CALL, f.i);
    if (!want && f.gives) { Put(mach::POP); }
    return true;
  }

  //t's value onto the stack
  bool Value(uint32_t t) {
    if (const auto n = Known(t)) { Literal(*n); return true; }
    if (!err.empty()) { return false; }
    const auto a = Args(t);
    const Do d = What(t);
    switch (d) {
      case Do::Text: { std::string s; if (!Chars(t, s)) { return false; } PushText(s); return true; }
      case Do::Name: {
        const Var* v = Find(Raw(t));
        if (!v) { return Fail("there's no " + Raw(t)); }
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
  bool Dropped(uint32_t t) {  //done for what it does, its value not wanted
    const auto a = Args(t);
    switch (What(t)) {
      case Do::Before: case Do::After: return ChangeBy(a[0], Want::No);
      case Do::Change: return ChangeBy(t, Want::No);
      case Do::CallOf: return Call(t, false);
      case Do::InTurn: return Dropped(a[0]) && Dropped(a[1]);
      default: if (!Value(t)) { return false; } Put(mach::POP); return true;
    }
  }
  //To l if t is true (when), or if it isn't
  bool Branch(uint32_t t, bool when, Label& l) {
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
    if (const mach::Op o = Binary(d); Comparing(o)) {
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
      if (d != Do::Text) { return Fail("an array starts as a list or a text"); }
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
      const Shape& s = shapes[k.st];
      if (d == Do::ListOf) {
        if (s.variant) { return Fail("a variant is set by what it holds, not by a list"); }
        if (a.size() > s.fields.size()) { return Fail("there's more in the list than " + s.name + " has"); }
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
    if (!KeepsConst(k, TypeOf(init))) { return false; }
    here();
    const int o = TakeConst();
    if (!Plain(init)) { return false; }
    Put(mach::STOP, k.Held(), o);
    return true;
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
        if (!KeepsConst(k, TypeOf(init)) || !Plain(init)) { return false; }
        Store(New(n, k));
        return true;
      }
      if (d == Do::ListOf) { return Fail("only an array or a struct starts as a list"); }
      if (k.cnst && !k.Pointer()) { return Fail(n + " can't be changed, so it needs a value"); }
      const Var v = New(n, k);
      if (!loops.empty()) { Zero(v); }  //everything starts at 0; again, when it's done again
      return true;
    }
    if (count < 0) {  //as long as what it starts as
      std::string s;
      if (d == Do::Text) { if (!Chars(init, s)) { return false; } count = s.size() + 1; }
      else if (d == Do::ListOf && !Args(init).empty()) { count = Args(init).size(); }
      else { return Fail(n + " needs a length"); }
    }
    const Var v = New(n, k, count);
    if (!err.empty()) { return false; }
    if (!loops.empty() && (!init || d == Do::ListOf || d == Do::Text)) { Zero(v); }
    return !init || Start(v, 0, k, count, init);
  }

  /******************** DOING THINGS ***********************/
  bool Within(uint32_t t) {  //with names of its own
    scopes.emplace_back();
    const bool ok = Action(t);
    scopes.pop_back();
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
    if (steps) { const auto it = prog.lines.find({item, step}); if (it != prog.lines.end()) { int& m = met[{item, step}]; if (m < it->second.size()) { stepped = it->second[m++]; } } }  //said before the body, done after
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
    if (!KeepsConst(p.kind, k) || !Plain(v)) { return false; }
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
      scopes.pop_back();
      if (i + 1 < arms.size()) { Jump(mach::JMP, end); }
      Here(next);
    }
    Here(end);
    scopes.pop_back();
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
    else if (!KeepsConst(cur->ret, k) || !Plain(a[0])) { return false; }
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
        scopes.pop_back();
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
        scopes.pop_back();
        return true;
      }
      case Do::Break: case Do::Continue:
        if (loops.empty()) { return Fail(std::string(d == Do::Break ? "there's no loop to stop" : "there's no loop to go round") + " here"); }
        Jump(mach::JMP, d == Do::Break ? *loops.back().out : *loops.back().next);
        return true;
      case Do::Return: return GivingBack(t);
      case Do::Match: return Matching(t);
      case Do::Show: {
        const Kind k = TypeOf(a[0]);
        if (k.Struct()) { return Fail("a whole struct can't be printed"); }
        if (!Value(a[0])) { return false; }
        Put(k.Char() ? mach::OUTC : k.depth == 1 && k.At().Char() ? mach::OUTS : mach::OUTV);
        return true;
      }
      case Do::Set: return SetTo(a[0], a[1]);
      case Do::Define: case Do::Struct: case Do::Variant: return Fail("functions and types are only made outside everything else");
      default: return Dropped(t);
    }
  }

  bool Registered(uint32_t t) {  //a function's kind, known before anything is made
    const auto a = Args(t);
    Func f;
    f.i = funcs.size();
    f.gives = What(a[1]) != Do::NoValue;
    if (f.gives && !KindOf(a[1], f.ret)) { return false; }
    for (uint32_t p : Args(a[2])) { Kind k; if (!KindOf(Args(p)[1], k)) { return false; } f.params.push_back(k); }
    return funcs.try_emplace(Raw(a[0]), f).second || Fail("there's already a function " + Raw(a[0]));
  }
  bool Function(uint32_t t) {
    const auto a = Args(t), ps = Args(a[2]);
    cur = &funcs.at(Raw(a[0]));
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
    if (!Within(a[3])) { return false; }
    if (ret >= 0) { Put(mach::LOADL, ret); } else if (fn.gives) { Put(mach::PUSH, 0); }  //off its end: 0
    Put(mach::RET);
    scopes.pop_back();
    code.funcs[cur->i] = fn;
    cur = nullptr;
    ret = -1;
    return true;
  }

  bool Make() {
    if (What(prog.term) != Do::Whole) { return Fail("it isn't a whole program"); }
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
};
