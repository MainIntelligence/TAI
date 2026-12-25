#pragma once
#include <charconv>
#include <cstring>
#include <functional>
#include <map>
#include <memory>
#include <new>
#include <set>
#include "Big.h"
#include "Machine.h"

/******************** VALUES THAT KNOW THEIR KIND ***********************/
/* The machine for languages whose names can hold anything (the tree's dynamic typing), beside Machine.h's, whose kinds are
   checked before it runs. Same LIMITS and EFFECTS: steps, memory, calls and bytes printed are counted, printing is all it can
   do. A value is a number, a text, a list ... or a function with the variables it caught; it's kept as long as something
   holds it (refs), and what only holds itself till the end. Pointers are never seen by a program.
   Knows nothing of TAI, nor which language it runs. How that one's values work is told (Ways): whether every number is a
   decimal, what's false, how a list is shown; what its functions and methods are called, and its errors (Names) */
namespace dyn {

enum K : uint8_t { UNSET, UNDEFINED, NOTHING, TRUTH, WHOLE, DECIMAL, BIG, TEXT, LIST, FIXED, MAP, SET, RANGE, VIEW, FUNC, NATIVE, BOUND, KIND, THING, ITER, CELL, MODULE, KS };
//as kind: lines name them
inline const char* const KNAMES[] = {"unset", "undefined", "nothing", "truth", "whole", "decimal", "big", "text", "list", "fixed list", "map", "set", "range", "view", "function", "built in", "bound", "kind", "thing", "iterator", "cell", "module"};

inline thread_local int64_t LIVE = 0, MOST = INT64_MAX;  //bytes held, and how many may be
inline void Took(int64_t n) { if (n > 0 && LIVE + n > MOST) { throw std::bad_alloc(); } LIVE += n; }
template <typename T> struct Counted {
  using value_type = T;
  Counted() {}
  template <typename U> Counted(const Counted<U>&) {}
  T* allocate(size_t n) { Took(n * sizeof(T)); return static_cast<T*>(::operator new(n * sizeof(T))); }
  void deallocate(T* p, size_t n) { LIVE -= n * sizeof(T); ::operator delete(p); }
  bool operator==(const Counted&) const { return true; }
};

struct Obj;
inline thread_local Obj* ALL = nullptr;            //every one there is
inline thread_local std::vector<Obj*> DEAD;        //to be let go: one at a time, so a long chain isn't calls within calls
inline thread_local bool BURYING = false;
struct Obj {
  uint32_t refs = 0;
  Obj *before = nullptr, *after = ALL;
  Obj() { Took(64); if (ALL) { ALL->before = this; } ALL = this; }
  Obj(const Obj&) = delete;
  virtual ~Obj() { LIVE -= 64; (before ? before->after : ALL) = after; if (after) { after->before = before; } }
  virtual void Clear() {}  //lets go of what it holds
};
inline void Release(Obj* o) {
  if (--o->refs) { return; }
  DEAD.push_back(o);
  if (BURYING) { return; }
  BURYING = true;
  while (!DEAD.empty()) { Obj* d = DEAD.back(); DEAD.pop_back(); delete d; }
  BURYING = false;
}

struct V {
  K k = UNSET;
  union { int64_t i; double d; Obj* o; };
  V() : i(0) {}
  V(K kind, Obj* p) : k(kind), o(p) { o->refs++; }
  V(const V& b) : k(b.k), i(b.i) { if (Held()) { o->refs++; } }
  V(V&& b) noexcept : k(b.k), i(b.i) { b.k = UNSET; }
  V& operator=(const V& b) { if (b.Held()) { b.o->refs++; } const V was(std::move(*this)); k = b.k; i = b.i; return *this; }
  V& operator=(V&& b) noexcept { if (this != &b) { const V was(std::move(*this)); k = b.k; i = b.i; b.k = UNSET; } return *this; }
  ~V() { if (Held()) { k = UNSET; Release(o); } }
  bool Held() const { return k == BIG || (k >= TEXT && k != MODULE); }
  bool Is(K x) const { return k == x; }
  bool Num() const { return k >= TRUTH && k <= BIG; }
  static V Of(bool b) { V v; v.k = TRUTH; v.i = b; return v; }
  static V Int(int64_t n) { V v; v.k = WHOLE; v.i = n; return v; }
  static V Dec(double d) { V v; v.k = DECIMAL; v.d = d; return v; }
  static V Make(K k) { V v; v.k = k; return v; }
};
using Vec = std::vector<V, Counted<V>>;

struct Text : Obj {
  std::string s;
  uint64_t h = 0;
  bool ascii = true;
  explicit Text(std::string x) : s(std::move(x)) { Took(s.size()); for (char c : s) { if ((unsigned char)c >= 0x80) { ascii = false; break; } } }
  ~Text() override { LIVE -= s.size(); }
};
struct BigNum : Obj { Big n; explicit BigNum(Big x) : n(std::move(x)) { Took(n.d.size() * 4); } ~BigNum() override { LIVE -= n.d.size() * 4; } };
struct List : Obj { Vec v; void Clear() override { Vec w; w.swap(v); } };  //FIXED too
struct View : Obj { V of; enum What : uint8_t { KEYS, VALS, ROWS } what = KEYS; void Clear() override { of = V(); } };  //a map's keys, values or pairs, as they are now
struct Cell : Obj { V v; void Clear() override { v = V(); } };
struct Range : Obj {
  int64_t a = 0, b = 0, by = 1;
  int64_t Count() const { return by > 0 ? (a < b ? (uint64_t(b) - a - 1) / by + 1 : 0) : (a > b ? (uint64_t(a) - b - 1) / (0 - uint64_t(by)) + 1 : 0); }
};

inline V NewText(std::string s) { return V(TEXT, new Text(std::move(s))); }
inline V NewList(K k = LIST) { return V(k, new List); }
inline V NewBig(const Big& b) { int64_t n; return b.Fits(n) ? V::Int(n) : V(BIG, new BigNum(b)); }
inline const std::string& S(const V& v) { return static_cast<Text*>(v.o)->s; }
inline Vec& L(const V& v) { return static_cast<List*>(v.o)->v; }
inline Big B(const V& v) { return v.k == BIG ? static_cast<BigNum*>(v.o)->n : Big(v.i); }

/******************** KEYS ***********************/
inline double Num(const V& v) { return v.k == DECIMAL ? v.d : v.k == BIG ? static_cast<BigNum*>(v.o)->n.Double() : double(v.i); }
inline int CmpNum(const V& a, const V& b) {  //2: not to be compared (nan)
  if (a.k == DECIMAL || b.k == DECIMAL) {
    const double x = Num(a), y = Num(b);
    if (std::isnan(x) || std::isnan(y)) { return 2; }
    if (a.k == b.k || std::isinf(x) || std::isinf(y) || (std::fabs(x) < 9007199254740992.0 && std::fabs(y) < 9007199254740992.0)) { return x < y ? -1 : x > y; }
    auto big = [](const V& v) { return v.k == DECIMAL ? Big::From(std::floor(v.d)) : B(v); };  //too large to be other than exact
    const int c = Big::Cmp(big(a), big(b));
    const double left = a.k == DECIMAL ? a.d - std::floor(a.d) : -(b.d - std::floor(b.d));
    return c ? c : left > 0 ? 1 : left < 0 ? -1 : 0;
  }
  if (a.k != BIG && b.k != BIG) { return a.i < b.i ? -1 : a.i > b.i; }
  return Big::Cmp(B(a), B(b));
}
inline uint64_t Mix(uint64_t h) { h ^= h >> 32; h *= 0xd6e8feb86659fd93ULL; return h ^ h >> 32; }
inline uint64_t HashOf(const V& v) {
  switch (v.k) {
    case TRUTH: case WHOLE: return Mix(v.i);
    case DECIMAL: if (v.d == std::floor(v.d) && std::fabs(v.d) < 9e18) { return Mix(int64_t(v.d)); } return Mix(std::hash<double>()(v.d));
    case BIG: { uint64_t h = 7; for (uint32_t x : static_cast<BigNum*>(v.o)->n.d) { h = Mix(h + x); } return h; }
    case TEXT: { Text* t = static_cast<Text*>(v.o); if (!t->h) { t->h = std::hash<std::string>()(t->s) | 1; } return t->h; }
    case FIXED: { uint64_t h = 11; for (const V& x : L(v)) { h = Mix(h * 31 + HashOf(x)); } return h; }
    case UNSET: case UNDEFINED: case NOTHING: case MODULE: return Mix(v.k + 100);
    default: return Mix(uint64_t(v.o));
  }
}
inline bool KeySame(const V& a, const V& b, bool strict) {  //strict: 1 isn't true
  if (a.Num() && b.Num()) { return (!strict || (a.k == TRUTH) == (b.k == TRUTH)) && (CmpNum(a, b) == 0 || (a.k == DECIMAL && b.k == DECIMAL && std::isnan(a.d) && std::isnan(b.d))); }
  if (a.k != b.k) { return false; }
  if (a.k == TEXT) { return a.o == b.o || S(a) == S(b); }
  if (a.k == FIXED) { if (L(a).size() != L(b).size()) { return false; } for (size_t i = 0; i < L(a).size(); i++) { if (!KeySame(L(a)[i], L(b)[i], strict)) { return false; } } return true; }
  return !a.Held() || a.o == b.o;
}
//Kept in the order put in; a place of its rows stays while others are taken out, so it can be gone through and changed at once
struct Table : Obj {
  struct Row { V key, val; uint64_t h = 0; };
  std::vector<Row, Counted<Row>> rows;             //key UNSET: taken out
  std::vector<int32_t, Counted<int32_t>> at;       //hash => row + 1, 0 none
  size_t count = 0;
  enum Style : uint8_t { DICT, OBJECT, MAPPED } style = DICT;  //OBJECT: its members are its rows (o.x)
  bool strict = false;
  uint32_t turn = 0;                               //how often its size changed
  void Clear() override { decltype(rows) r; r.swap(rows); at.clear(); count = 0; }
  int Find(const V& k, uint64_t h) const {
    if (at.empty()) { return -1; }
    for (size_t i = h & (at.size() - 1);; i = (i + 1) & (at.size() - 1)) {
      if (!at[i]) { return -1; }
      const Row& r = rows[at[i] - 1];
      if (r.h == h && r.key.k != UNSET && KeySame(r.key, k, strict)) { return at[i] - 1; }
    }
  }
  V* Get(const V& k) { const int i = Find(k, HashOf(k)); return i < 0 ? nullptr : &rows[i].val; }
  void Place() {
    size_t n = 8;
    while (n < rows.size() * 2 + 2) { n *= 2; }
    at.assign(n, 0);
    for (size_t r = 0; r < rows.size(); r++) {
      if (rows[r].key.k == UNSET) { continue; }
      size_t i = rows[r].h & (n - 1);
      while (at[i]) { i = (i + 1) & (n - 1); }
      at[i] = r + 1;
    }
  }
  void Put(const V& k, const V& v) {
    const uint64_t h = HashOf(k);
    if (const int i = Find(k, h); i >= 0) { rows[i].val = v; return; }
    if (rows.size() > 16 && count * 2 < rows.size()) { size_t n = 0; for (Row& r : rows) { if (r.key.k != UNSET) { if (&rows[n] != &r) { rows[n] = std::move(r); } n++; } } rows.resize(n); at.clear(); }  //PROBLEM: something going through it meanwhile loses its place
    rows.push_back({k, v, h});
    count++;
    turn++;
    if (rows.size() * 2 > at.size()) { Place(); return; }
    size_t i = h & (at.size() - 1);
    while (at[i]) { i = (i + 1) & (at.size() - 1); }
    at[i] = rows.size();
  }
  bool Take(const V& k) {
    const int i = Find(k, HashOf(k));
    if (i < 0) { return false; }
    rows[i].key = V();
    rows[i].val = V();
    count--;
    turn++;
    if (!count) { rows.clear(); at.clear(); }
    return true;
  }
};
inline Table& M(const V& v) { return *static_cast<Table*>(v.o); }
inline V NewMap(K k, bool strict, Table::Style s = Table::DICT) { Table* t = new Table; t->strict = strict; t->style = s; return V(k, t); }

/******************** PROGRAMS ***********************/
/* INSTRUCTIONS: name, what a and b are. The stack: ( before -- after ) */
#define VALUE_OPS(X) \
  X(WATCH) X(CONST) X(LOAD) X(STORE) X(LOADC) X(STOREC) X(NEWC) X(UP) X(SETUP) X(BLANK) X(CLEAR) X(WRONG)  /*a slot, a cell's, a caught one (a); BLANK: undefined; WRONG: an error (a) of a name (b)*/ \
  X(POP) X(DUP) X(DUP2) X(SWAP) X(ROT)                      /*ROT: ( x y z -- z x y )*/ \
  X(JMP) X(JF) X(JT) X(JFK) X(JTK) X(JNK) X(JSET)           /*to a; K: kept if it jumps, else dropped; JNK: jumps if it isn't nothing; JSET: a slot that's set (b)*/ \
  X(BIN) X(UN) X(NOT) X(ITEM) X(SETITEM) X(DELITEM) X(MEMBER) X(SETMEMBER) X(DELMEMBER) X(SLICE) X(SETSLICE) X(DELSLICE) \
  X(LISTOF) X(FIXEDOF) X(SETOF) X(MAPOF) X(APPEND) X(SPREAD) X(PUTIN) X(SPREADIN)  /*MAPOF a pairs, style b; APPEND ( list x -- list )*/ \
  X(CALL) X(CALLM) X(CALLX) X(CALLMX) X(CALLUP) X(CALLUPX) X(NEW) X(NEWX)  /*a values given (X: a list and a map of them); M: name b's method; UP: the one above's method; b -1: what makes one*/ \
  X(FUNCTION) X(READER) X(SELF) X(BINDTO) X(FIX) X(KINDOF) X(OWN) X(RETURN) X(YIELD) \
  X(ITERATE) X(NEXT) X(UNPACK) X(UNPACKMAP) X(REST) X(NAMESOF) /*UNPACK a, b: the one that takes the rest or -1; REST ( map -- map ) without a names*/ \
  X(TRY) X(TRIED) X(THROW) X(AGAIN) X(FITS) X(ASSERT) \
  X(WOVEN) X(FORMED) X(SHOWN) X(KINDNAME) X(ISA) X(USE) X(PRINT)

enum Op : uint8_t {
#define X(id) id,
  VALUE_OPS(X)
#undef X
  OPS
};
inline const char* const OPNAMES[] = {
#define X(id) #id,
  VALUE_OPS(X)
#undef X
};
/* What two values come to. ADD to GE: numbers without end beside decimals, and only kinds that go together. L...: decimals
   only, anything made a number or a text first; its bits are 32 */
#define VALUE_BINS(X) \
  X(ADD, "+") X(SUB, "-") X(MUL, "*") X(DIV, "/") X(FLOOR, "//") X(MOD, "%") X(POW, "** or pow()") X(MATMUL, "@") X(AND, "&") X(OR, "|") X(XOR, "^") X(SHL, "<<") X(SHR, ">>") \
  X(EQ, "==") X(NE, "!=") X(LT, "<") X(GT, ">") X(LE, "<=") X(GE, ">=") X(SAME, "is") X(NSAME, "is not") X(IN, "in") X(NIN, "not in") \
  X(LADD, "+") X(LSUB, "-") X(LMUL, "*") X(LDIV, "/") X(LMOD, "%") X(LPOW, "**") X(LAND, "&") X(LOR, "|") X(LXOR, "^") X(LSHL, "<<") X(LSHR, ">>") X(LUSHR, ">>>") \
  X(LEQ, "===") X(LNE, "!==") X(LLIKE, "==") X(LUNLIKE, "!=") X(LLT, "<") X(LGT, ">") X(LLE, "<=") X(LGE, ">=") X(LIN, "in")
enum Bin : uint8_t {
#define X(id, s) B_##id,
  VALUE_BINS(X)
#undef X
  BINS
};
inline const char* const BINNAMES[] = {
#define X(id, s) s,
  VALUE_BINS(X)
#undef X
};
enum Un : uint8_t { U_NEG, U_POS, U_FLIP, U_LNEG, U_LPOS, U_LFLIP };

struct Ins { Op op; int a = 0, b = 0; };
struct Const { K k = NOTHING; std::string s; double d = 0; };  //WHOLE: its digits
struct Proto {
  std::string name;
  std::vector<std::string> params;          //the first slots
  int needed = 0, rest = -1, named = -1, all = -1;    //how many must be given; the slots that take the others
  int ordered = 0;                          //the first so many can be given by place, the rest only by name
  std::vector<int> spare;                   //those with a default, worked out where it's made
  int slots = 0;
  bool own = false;                         //has its own object (a method's), else the one round it
  bool gives = false;                       //a generator
  bool maker = false, plain = false;        //makes a thing of its kind; plain: can be made with new
  std::vector<int> cells;                   //parameters caught by functions inside
  std::vector<std::pair<bool, int>> caught; //from round it: a slot (true) or one it caught
  std::vector<Ins> code;
  std::map<int, std::string> said;          //by call: what's called, as it's written
  std::vector<int> at;                      //what's being done at each (a number of the compiler's)
};
struct Code { std::vector<Proto> fns; std::vector<Const> consts; std::vector<std::string> names; };  //fns[0] is where it starts
//Its instructions, a line each: what they're of by name, where they jump to
inline std::string List(const Code& c) {
  std::string s;
  auto of = [&](int k) { const Const& x = c.consts[k]; return x.k == TEXT ? "\"" + x.s + "\"" : !x.s.empty() ? x.s : x.k == DECIMAL ? std::to_string(x.d) : std::to_string(k); };
  for (const Proto& f : c.fns) {
    s += (f.name.empty() ? "start" : f.name) + "(";
    for (int i = 0; i < f.params.size(); i++) { s += (i ? ", " : "") + f.params[i]; }
    s += "):\n";
    for (int i = 0; i < f.code.size(); i++) {
      const Ins& n = f.code[i];
      s += "  " + std::to_string(i) + " " + OPNAMES[n.op];
      if (n.op == BIN) { s += std::string(" ") + BINNAMES[n.a]; }
      else if (n.op == CONST && n.a >= 0 && n.a < c.consts.size()) { s += " " + of(n.a); }
      else if (n.op == JMP || n.op == JF || n.op == JT || n.op == JFK || n.op == JTK || n.op == JNK || n.op == JSET) { s += " @" + std::to_string(n.a); }
      else if (n.a || n.b) { s += " " + std::to_string(n.a); if (n.b) { s += " " + std::to_string(n.b); } }
      s += "\n";
    }
  }
  return s;
}

//What a language's own things are called and which of the machine's they are (its library file)
struct Names {
  bool decimals = false;      //every number is one
  bool units = false;         //letters are counted in 16 bits
  bool empty = false;         //what's empty is false
  bool laid = false;          //values are shown laid out, texts in lists between '
  bool lenient = false;       //what isn't there is undefined, not an error; so is what isn't given
  bool first = false;         //a map's names that are whole numbers come first
  int calls = 1000;
  std::map<std::string, std::string> functions, constants;            //its name (dotted: a module's) => the machine's
  std::map<std::string, std::map<std::string, std::string>> methods, properties;  //by kind of value
  struct Kind { std::string name, above, holds, made; };
  std::vector<Kind> kinds;                                            //holds: error, or what values are of it
  std::map<std::string, std::pair<std::string, std::string>> errors;  //what went wrong => its kind and what it says (%1 ...)
  std::map<std::string, std::string> roles;                           //add => __add__: what a thing's own method for it is called
  std::set<std::string> modules;
  std::map<std::string, int> heeds;                                   //how many of what it's given it heeds here, where that's fewer than it could: Map.get's second is nothing to it
};

struct VM;
struct Args { V self; Vec a; std::vector<std::pair<std::string, V>> named; int n = 0; };  //n: how many were given, what's left out aside
//One thing the machine can do: how many it's given (hi -1: any number), and by what names
struct Does { V (*f)(VM&, Args&) = nullptr; int lo = 0, hi = 0; const char* named = ""; };
using Native = const Does*;
struct NativeFn : Obj { std::string name; Native f = nullptr; bool loose = false; };  //loose: a kind's method by itself, its object the first given
struct Kind : Obj {
  std::string name;
  V above, make;            //make: built in
  Table* members;           //methods, and values kept on it
  std::vector<K> holds;
  bool error = false;
  int depth = 0;
  Kind() : members(new Table) { members->refs++; }
  ~Kind() override { Release(members); }
  void Clear() override { above = make = V(); members->Clear(); }
};
struct Func : Obj {
  const Proto* p = nullptr;
  std::vector<Cell*> caught;
  Vec defaults;             //for the last parameters, when they're worked out once
  V self, home;             //the object round it, the kind it's a method of
  Table* members = nullptr;
  bool getter = false, still = false, given = false;  //still: a kind's own, given no object; given: its kind
  ~Func() override { Drop(); }
  void Drop() { std::vector<Cell*> c; c.swap(caught); for (Cell* x : c) { Release(x); } if (members) { Release(members); members = nullptr; } }
  void Clear() override { Drop(); defaults.clear(); self = home = V(); }
};
struct Bound : Obj { V f, self; Vec first; bool compares = false; void Clear() override { f = self = V(); first.clear(); } };  //first: what it's always given before the rest
struct Thing : Obj {
  V kind;
  Table* members;
  Thing() : members(new Table) { members->refs++; }
  ~Thing() override { Release(members); }
  void Clear() override { kind = V(); members->Clear(); }
};
struct Try { int to = 0; size_t height = 0; };
struct Frame {
  Func* f = nullptr;
  V fn, self, made;          //made: what new made, given back unless the function gives an object
  Vec slots, stack;
  std::vector<Try> tries;
  int pc = 0;
  void Reset() { f = nullptr; fn = self = made = V(); slots.clear(); stack.clear(); tries.clear(); pc = 0; }
};
struct Iter : Obj {
  enum How { ALONG, PAIRS, NUMBERED, TOGETHER, EACH, KEEP, BACK, MADE, RUNNING, ASKED, LETTERS } how = ALONG;  //a list ...; a map's pairs; enumerate, zip, map, filter; reversed; a generator; a thing with its own next
  V of, f;
  std::vector<V> from;
  int64_t i = 0;
  uint32_t turn = 0;
  std::unique_ptr<Frame> frame;
  bool done = false, busy = false, back = false;  //back: only the values
  void Clear() override { of = f = V(); from.clear(); frame.reset(); }
};
inline Kind& KD(const V& v) { return *static_cast<Kind*>(v.o); }
inline Thing& TH(const V& v) { return *static_cast<Thing*>(v.o); }
inline Func& FN(const V& v) { return *static_cast<Func*>(v.o); }
inline Iter& IT(const V& v) { return *static_cast<Iter*>(v.o); }

/******************** WHAT KINDS THEY WERE ***********************/
/* What was seen of a value over a run, or is known of it beforehand (Program.h): asked for by translating (Translate.h). ks:
   each sort it was, w whole, d decimal, t truth, s text, l list, x fixed list, m map, j an object's members, e set, g range,
   f function, o a thing, k a kind, n nothing, u undefined, i one after another, c a letter's number, p a pointer */
struct Seen {
  std::string ks;
  double most = 0;                         //the greatest whole number, without its sign
  bool below = false, parts = false, whole = false;  //ever under 0; a decimal that isn't whole; one that is
  bool never = false;                      //shown never to be under 0 (Translate.h)
  int places = 0, digits = 0;              //of decimals, as they're written: the most
  int64_t count = -1, least = -1;          //how many are in it, at most and at least
  int bits = 0;                            //a number's size, where it has one
  bool nosign = false;
  std::string name;                        //what it's a thing of
  std::shared_ptr<Seen> of, keys;          //what's in it
  uint32_t looked = 0;
  bool Only(const char* s) const { return !ks.empty() && ks.find_first_not_of(s) == std::string::npos; }
  bool Has(char c) const { return ks.find(c) != std::string::npos; }
  void Add(char c) { if (!Has(c)) { ks += c; } }
  void Join(const Seen& o) {
    for (char c : o.ks) { Add(c); }
    most = std::max(most, o.most); below |= o.below; parts |= o.parts; whole |= o.whole; places = std::max(places, o.places); digits = std::max(digits, o.digits);
    if (o.count >= 0) { least = least < 0 ? o.least : std::min(least, o.least); count = std::max(count, o.count); }
    bits = std::max(bits, o.bits); nosign |= o.nosign;
    if (name.empty()) { name = o.name; }
    if (o.of) { if (!of) { of = std::make_shared<Seen>(); } of->Join(*o.of); }
    if (o.keys) { if (!keys) { keys = std::make_shared<Seen>(); } keys->Join(*o.keys); }
  }
};

/******************** LETTERS AND NUMBERS AS TEXT ***********************/
inline void PutLetter(std::string& s, uint32_t c) {  //half of a pair is kept as it is, and joined to the other half when that comes
  if (c >= 0xDC00 && c < 0xE000 && s.size() >= 3 && (unsigned char)s[s.size() - 3] == 0xED && ((unsigned char)s[s.size() - 2] & 0xF0) == 0xA0) {
    const uint32_t hi = 0xD000 | ((unsigned char)s[s.size() - 2] & 0x3F) << 6 | ((unsigned char)s.back() & 0x3F);
    s.resize(s.size() - 3);
    c = 0x10000 + ((hi - 0xD800) << 10) + (c - 0xDC00);
  }
  if (c < 0x80) { s += char(c); }
  else if (c < 0x800) { s += char(0xC0 | c >> 6); s += char(0x80 | (c & 63)); }
  else if (c < 0x10000) { s += char(0xE0 | c >> 12); s += char(0x80 | (c >> 6 & 63)); s += char(0x80 | (c & 63)); }
  else { s += char(0xF0 | c >> 18); s += char(0x80 | (c >> 12 & 63)); s += char(0x80 | (c >> 6 & 63)); s += char(0x80 | (c & 63)); }
}
inline uint32_t LetterAt(const std::string& s, size_t& i) {
  const unsigned char c = s[i++];
  const int n = c >= 0xF0 ? 3 : c >= 0xE0 ? 2 : c >= 0xC0 ? 1 : 0;
  uint32_t v = n == 3 ? c & 7 : n == 2 ? c & 15 : n == 1 ? c & 31 : c;
  for (int k = 0; k < n && i < s.size(); k++) { v = v << 6 | ((unsigned char)s[i++] & 63); }
  return v;
}
inline std::vector<uint32_t> Letters(const std::string& s, bool units) {
  std::vector<uint32_t> out;
  out.reserve(s.size());
  for (size_t i = 0; i < s.size();) {
    const uint32_t c = LetterAt(s, i);
    if (units && c >= 0x10000) { out.push_back(0xD800 + ((c - 0x10000) >> 10)); out.push_back(0xDC00 + ((c - 0x10000) & 0x3FF)); } else { out.push_back(c); }
  }
  return out;
}
inline std::string Joined(const std::vector<uint32_t>& v, size_t a, size_t b) { std::string s; for (size_t i = a; i < b; i++) { PutLetter(s, v[i]); } return s; }

//The shortest digits that read back as d: 1.5, 1e+21 (laid) or 1e+16, 2.0
inline std::string DecStr(double d, bool laid) {
  if (std::isnan(d)) { return laid ? "NaN" : "nan"; }
  if (std::isinf(d)) { return std::string(d < 0 ? "-" : "") + (laid ? "Infinity" : "inf"); }
  if (d == 0) { return laid ? "0" : std::signbit(d) ? "-0.0" : "0.0"; }
  char b[40];
  const auto r = std::to_chars(b, b + 40, d, std::chars_format::scientific);
  std::string s(b, r.ptr), digits, sign;
  if (s[0] == '-') { sign = "-"; s = s.substr(1); }
  const size_t e = s.find('e');
  const int x = std::atoi(s.c_str() + e + 1);
  for (size_t i = 0; i < e; i++) { if (s[i] != '.') { digits += s[i]; } }
  const int n = digits.size();
  if (laid ? x >= 21 || x < -6 : x >= 16 || x < -4) {
    std::string t = std::to_string(std::abs(x));
    if (!laid && t.size() < 2) { t = "0" + t; }
    return sign + digits.substr(0, 1) + (n > 1 ? "." + digits.substr(1) : "") + "e" + (x < 0 ? "-" : "+") + t;
  }
  if (x < 0) { return sign + "0." + std::string(-x - 1, '0') + digits; }
  if (n <= x + 1) { return sign + digits + std::string(x + 1 - n, '0') + (laid ? "" : ".0"); }
  return sign + digits.substr(0, x + 1) + "." + digits.substr(x + 1);
}
inline std::string Fixed(double d, int n) {  //n digits after the point, a tie by the number's own full worth
  std::string s(400 + n, 0);
  s.resize(std::snprintf(s.data(), s.size(), "%.*f", n, d));
  return s;
}
inline int Wide(const std::string& s) {  //columns it takes: letters, but those of two
  int n = 0;
  for (size_t i = 0; i < s.size();) { const uint32_t c = LetterAt(s, i); n += (c >= 0x1100 && c <= 0x115F) || (c >= 0x2E80 && c <= 0xA4CF) || (c >= 0xAC00 && c <= 0xD7A3) || (c >= 0xF900 && c <= 0xFAFF) || (c >= 0xFE30 && c <= 0xFE6F) || (c >= 0xFF00 && c <= 0xFF60) || (c >= 0x1F300 && c <= 0x1F64F) || (c >= 0x1F900 && c <= 0x1F9FF) ? 2 : (c >= 0x300 && c <= 0x36F) || c == 0x200B || c == 0xFE0F ? 0 : 1; }
  return n;
}

/******************** THE MACHINE ***********************/
struct VM {
  const Code& code;
  const Names& names;
  mach::Limits lim;
  mach::Ran ran;
  Vec consts, words;                      //words: names as texts
  std::vector<std::unique_ptr<Frame>> frames, spare;
  V thrown;
  std::string fault;                      //stopped for good: a limit. Nothing catches it
  std::vector<V> kinds;                   //built in, by names.kinds
  std::map<std::string, V> kindat, natives;
  std::map<std::string, std::string> rolename;
  std::vector<V> rolev;
  const std::map<std::string, Does>& does;
  std::map<uint64_t, Native> methodat, propat;  //kind and word => what does it
  int nested = 0;
  bool getters = false, setters = false;                   //any kind sets a member its own way
  Vec known;                              //names nothing in the program is, once looked for
  std::set<Obj*> showing;                 //being shown: one that holds itself
  int tab = 0, depth = 0;                 //laid out: columns in, how deep the last one shown was

  VM(const Code& c, const Names& n, const std::map<std::string, Does>& d, const mach::Limits& l) : code(c), names(n), lim(l), does(d) {}

  /******************** GOING WRONG ***********************/
  bool Bad() const { return thrown.k != UNSET || !fault.empty(); }
  V Stop(const std::string& s) { if (fault.empty()) { fault = s; Mark(); } return V(); }
  void Mark() {  //where it is
    if (frames.empty()) { return; }
    const Frame& f = *frames.back();
    ran.in = f.f->p->name;
    ran.at = f.pc > 0 && f.pc <= f.f->p->at.size() ? f.f->p->at[f.pc - 1] : -1;
  }
  V Throw(const V& e) { if (!Bad()) { thrown = e; Mark(); } return V(); }
  V Error(const std::string& kind, const std::string& said) {
    auto it = kindat.find(kind);
    if (it == kindat.end()) { return Stop(said); }
    Vec a;
    a.push_back(NewText(said));
    return Throw(MakeError(it->second, a));
  }
  //what: a line of the library's errors
  V Wrong(const std::string& what, const std::vector<std::string>& of = {}) {
    if (Bad()) { return V(); }
    auto it = names.errors.find(what);
    if (it == names.errors.end()) { std::string s = what; for (const std::string& x : of) { s += " " + x; } return Stop(s); }
    std::string s;
    const std::string& f = it->second.second;
    for (size_t i = 0; i < f.size(); i++) { if (f[i] == '%' && i + 1 < f.size() && f[i + 1] >= '1' && f[i + 1] <= '9') { const size_t n = f[++i] - '1'; if (n < of.size()) { s += of[n]; } } else { s += f[i]; } }
    return Error(it->second.first, s);
  }
  V MakeError(const V& kind, const Vec& a) {
    V t(THING, new Thing);
    TH(t).kind = kind;
    if (names.lenient) { SetField(t, "message", !a.empty() && a[0].k != UNDEFINED ? Str(a[0]) : NewText("")); return t; }
    V args = NewList(FIXED);
    L(args) = a;
    SetField(t, "args", args);
    return t;
  }
  static void SetField(const V& t, const char* n, const V& v) { TH(t).members->Put(NewText(n), v); }
  bool IsError(const V& v) const { return v.k == THING && KD(TH(v).kind).error; }
  std::string ErrorText(const V& e) {  //what a program that stops by it says
    if (e.k != THING) { return "Uncaught " + (e.k == TEXT ? "'" + S(e) + "'" : Shown(e)); }
    const std::string n = KD(TH(e).kind).name, s = Str_(e);
    return names.lenient ? s : s.empty() ? n : n + ": " + s;
  }
  bool Room(double n) { if (n > double(lim.memory) || LIVE + n > double(MOST)) { Stop("it needs more memory than the " + std::to_string(lim.memory >> 20) + " MB it's given"); return false; } ran.steps += uint64_t(n / 16); return true; }

  /******************** KINDS ***********************/
  static const char* KName(const V& v) { return v.k == VIEW ? (static_cast<View*>(v.o)->what == View::KEYS ? "keys" : static_cast<View*>(v.o)->what == View::VALS ? "values" : "pairs") : v.k == MAP ? (M(v).style == Table::OBJECT ? "object" : "map") : KNAMES[v.k == BIG ? WHOLE : v.k]; }
  V KindFor(const V& v) {
    if (v.k == THING) { return TH(v).kind; }
    auto it = kindat.find(std::string("\x01") + KName(v));
    return it == kindat.end() ? V() : it->second;
  }
  std::string KindName(const V& v) { const V k = KindFor(v); return k.k == KIND ? KD(k).name : KName(v); }
  static bool Below(V k, const V& above) { for (; k.k == KIND; k = V(KD(k).above)) { if (k.o == above.o) { return true; } } return false; }
  bool IsA(const V& v, const V& kind) { return kind.k == KIND && Below(KindFor(v), kind); }
  void Begin() {
    for (const Const& c : code.consts) {
      Big b;
      consts.push_back(c.k == TEXT ? NewText(c.s) : c.k == DECIMAL ? V::Dec(c.d) : c.k == WHOLE ? (Big::Read(c.s, 10, b), NewBig(b)) : c.k == TRUTH ? V::Of(c.d != 0) : V::Make(c.k));
    }
    for (const std::string& n : code.names) { words.push_back(NewText(n)); }
    for (const Names::Kind& n : names.kinds) {
      V k(KIND, new Kind);
      KD(k).name = n.name;
      if (auto a = kindat.find(n.above); a != kindat.end()) { KD(k).above = a->second; KD(k).error = KD(a->second).error; }
      if (n.holds == "error") { KD(k).error = true; }
      else if (!n.holds.empty()) { kindat["\x01" + n.holds] = k; }
      if (!n.made.empty()) { KD(k).make = NativeOf(n.made); }
      kindat[n.name] = k;
      kinds.push_back(k);
    }
  }
  V NativeOf(const std::string& n) {
    if (auto it = natives.find(n); it != natives.end()) { return it->second; }
    auto d = does.find(n);
    if (d == does.end()) { return V(); }
    NativeFn* f = new NativeFn;
    f->name = n;
    f->f = &d->second;
    return natives[n] = V(NATIVE, f);
  }
  //A name nothing in the program is: a function of the language's, a kind, a constant, a module; UNSET if none
  V Global(const std::string& n) {
    if (auto it = kindat.find(n); it != kindat.end()) { return it->second; }
    if (auto it = names.functions.find(n); it != names.functions.end()) { return NativeOf(it->second); }
    if (auto it = names.constants.find(n); it != names.constants.end()) {
      const std::string& c = it->second;
      if (c == "undefined") { return V::Make(UNDEFINED); }
      if (c == "nothing") { return V::Make(NOTHING); }
      if (c.starts_with("\"")) { return NewText(c.substr(1, c.size() - 2)); }
      if (!names.decimals && c.find_first_not_of("0123456789") == std::string::npos) { Big b; Big::Read(c, 10, b); return NewBig(b); }
      return V::Dec(std::strtod(c.c_str(), nullptr));
    }
    if (names.modules.contains(n)) { V m = V::Make(MODULE); m.i = std::distance(names.modules.begin(), names.modules.find(n)); return m; }
    return V();
  }
  std::string R(const char* role) const { auto it = names.roles.find(role); return it == names.roles.end() ? "" : it->second; }
  V Missing(const std::string& n, bool all) {  //a name not set yet, or none of the program's
    if (!names.lenient && all) { const V g = Global(n); return g.k != UNSET ? g : Wrong("no such name", {n}); }
    return Wrong("not set yet", {n});
  }
  std::string ModuleName(const V& m) const { return *std::next(names.modules.begin(), m.i); }

  /******************** WHAT'S SO, WHAT'S THE SAME ***********************/
  bool Truth(const V& v) {
    switch (v.k) {
      case UNSET: case UNDEFINED: case NOTHING: return false;
      case TRUTH: case WHOLE: return v.i;
      case DECIMAL: return v.d != 0 && !(names.decimals && std::isnan(v.d));
      case TEXT: return !S(v).empty();
      case LIST: case FIXED: return !names.empty || !L(v).empty();
      case MAP: case SET: return !names.empty || M(v).count;
      case RANGE: case VIEW: return Count(v);
      case THING:
        if (names.empty) {
          for (const char* r : {"truth", "count"}) { V m; if (Own(v, r, m)) { Args a; const V x = CallWith(m, a); return !Bad() && Truth(x); } }
        }
        return true;
      default: return true;
    }
  }
  int within = 0;
  bool Equal(const V& a, const V& b) {  //by what's in them
    if (a.Num() && b.Num()) { return CmpNum(a, b) == 0; }
    if (a.k == THING || b.k == THING) {
      if (V m; a.k == THING && Own(a, "equal", m)) { Args x; x.a.push_back(b); const V r = CallWith(m, x); return !Bad() && Truth(r); }
      if (V m; b.k == THING && Own(b, "equal", m)) { Args x; x.a.push_back(a); const V r = CallWith(m, x); return !Bad() && Truth(r); }
      return a.k == b.k && a.o == b.o;
    }
    if (a.k != b.k) { return false; }
    if (!a.Held()) { return a.k != MODULE || a.i == b.i; }
    if (a.o == b.o) { return true; }
    if (++within > 900) { within--; Wrong("too deep", {" in comparison"}); return false; }
    bool same = false;
    ran.steps++;
    if (a.k == TEXT) { same = S(a) == S(b); }
    else if (a.k == LIST || a.k == FIXED) { same = L(a).size() == L(b).size(); for (size_t i = 0; same && i < L(a).size() && i < L(b).size(); i++) { const V x = L(a)[i], y = L(b)[i]; same = Equal(x, y); } }
    else if (a.k == MAP || a.k == SET) {
      same = M(a).count == M(b).count;
      for (size_t i = 0; same && i < M(a).rows.size(); i++) {
        if (M(a).rows[i].key.k == UNSET) { continue; }
        V* o = M(b).Get(M(a).rows[i].key);
        same = o && (a.k == SET || Equal(V(M(a).rows[i].val), V(*o)));
      }
    }
    else if (a.k == RANGE) { const Range &x = *static_cast<Range*>(a.o), &y = *static_cast<Range*>(b.o); same = x.Count() == y.Count() && (!x.Count() || (x.a == y.a && (x.Count() == 1 || x.by == y.by))); }
    else if (a.k == BOUND) { const Bound &x = *static_cast<Bound*>(a.o), &y = *static_cast<Bound*>(b.o); same = x.f.o == y.f.o && KeySame(x.self, y.self, true); }
    within--;
    return same;
  }
  static bool Strict(const V& a, const V& b) {  //the same kind, and the same: texts and numbers by worth, the rest by being one
    if (a.Num() && b.Num()) { return (a.k == TRUTH) == (b.k == TRUTH) && CmpNum(a, b) == 0; }
    if (a.k != b.k) { return false; }
    return a.k == TEXT ? S(a) == S(b) : !a.Held() ? a.k != MODULE || a.i == b.i : a.o == b.o;
  }
  bool Like(V a, V b) {  //the same once made alike: "1" and 1
    auto none = [](const V& v) { return v.k == UNDEFINED || v.k == NOTHING; };
    auto held = [](const V& v) { return !v.Num() && v.k != TEXT; };
    if (none(a) || none(b)) { return none(a) && none(b); }
    if (a.k == b.k || (a.Num() && b.Num() && (a.k == TRUTH) == (b.k == TRUTH))) { return Strict(a, b); }
    if (held(a) && held(b)) { return Strict(a, b); }
    if (held(a)) { a = Plain(a); } else if (held(b)) { b = Plain(b); }
    if (a.k == TEXT && b.k == TEXT) { return S(a) == S(b); }
    return ToNum(a) == ToNum(b);
  }

  /******************** AS TEXT, AS A NUMBER ***********************/
  static double ReadNum(const std::string& t, bool& ok) {  //a whole text as a decimal
    size_t a = 0, b = t.size();
    while (a < b && std::isspace((unsigned char)t[a])) { a++; }
    while (b > a && std::isspace((unsigned char)t[b - 1])) { b--; }
    const std::string s = t.substr(a, b - a), u = !s.empty() && (s[0] == '+' || s[0] == '-') ? s.substr(1) : s;
    ok = !u.empty() && (std::isdigit((unsigned char)u[0]) || (u[0] == '.' && u.size() > 1 && std::isdigit((unsigned char)u[1])));
    if (!ok) { return 0; }
    double d = 0;
    const auto r = std::from_chars(u.data(), u.data() + u.size(), d);
    ok = r.ptr == u.data() + u.size();
    if (r.ec == std::errc::result_out_of_range) { d = std::strtod(u.c_str(), nullptr); }
    return s[0] == '-' ? -d : d;
  }
  double ToNum(const V& v) {  //anything as a decimal; nan when it's none
    if (v.Num()) { return Num(v); }
    if (v.k == NOTHING) { return 0; }
    if (v.k == TEXT) {
      const std::string& s = S(v);
      if (s.find_first_not_of(" \t\n\r\v\f") == std::string::npos) { return 0; }
      const size_t a = s.find_first_not_of(" \t\n\r\v\f"), z = s.find_last_not_of(" \t\n\r\v\f") + 1;
      if (z - a > 2 && s[a] == '0' && std::strchr("xXbBoO", s[a + 1])) { Big b; const int base = (s[a + 1] | 32) == 'x' ? 16 : (s[a + 1] | 32) == 'b' ? 2 : 8; return s[a + 2] != '-' && s[a + 2] != '+' && Big::Read(s.substr(a + 2, z - a - 2), base, b) ? b.Double() : NAN; }
      const std::string w = s.substr(a, z - a);
      if (w == "Infinity" || w == "+Infinity") { return INFINITY; }
      if (w == "-Infinity") { return -INFINITY; }
      bool ok;
      const double d = ReadNum(w, ok);
      return ok ? d : NAN;
    }
    if (v.k == UNSET || v.k == UNDEFINED) { return NAN; }
    const V p = Plain(v);
    return Bad() || !(p.Num() || p.k == TEXT || p.k == NOTHING) ? NAN : ToNum(p);
  }
  int32_t To32(const V& v) {
    const double d = ToNum(v);
    if (!std::isfinite(d)) { return 0; }
    if (std::fabs(d) < 2147483648.0) { return int32_t(d); }
    return int32_t(uint32_t(int64_t(std::fmod(std::trunc(d), 4294967296.0))));
  }
  V Plain(const V& v) {
    if (v.k <= TEXT) { return v; }
    if ((v.k == THING || (v.k == MAP && M(v).style == Table::OBJECT)) && !names.roles.contains("value")) { return Str(v); }
    if (v.k == THING || (v.k == MAP && M(v).style == Table::OBJECT)) { const V f = Member(v, NewText(R("value"))); if (Bad()) { return V(); } if (f.k == FUNC || (f.k == BOUND && static_cast<Bound*>(f.o)->f.k == FUNC)) { Args a; a.self = v; const V x = CallWith(f, a); if (Bad() || x.k <= TEXT) { return x; } } }
    return Str(v);
  }  //a list, a map ... made a text first
  std::string Str_(const V& v) {  //as it's printed by itself
    switch (v.k) {
      case UNSET: case UNDEFINED: return "undefined";
      case NOTHING: return names.lenient ? "null" : "None";
      case TRUTH: return names.lenient ? v.i ? "true" : "false" : v.i ? "True" : "False";
      case WHOLE: return std::to_string(v.i);
      case DECIMAL: return DecStr(v.d, names.decimals);
      case BIG: ran.steps += B(v).d.size(); return B(v).Str();
      case TEXT: return S(v);
      default: break;
    }
    if (v.k == THING) {
      for (const char* r : {"text", "code"}) {
        if (names.lenient && r[0] == 'c') { break; }
        if (V m; Own(v, r, m)) { Args a; const V x = CallWith(m, a); if (Bad()) { return ""; } if (x.k != TEXT && !names.lenient) { Wrong("not a text", {names.roles.at(r), KindName(x)}); return ""; } return Str_(x); }
      }
      if (IsError(v)) {
        if (names.lenient) { V *m = TH(v).members->Get(NewText("message")), *n = TH(v).members->Get(NewText("name")); const std::string s = m ? Str_(*m) : "", k = n ? Str_(*n) : ErrorName(v); return s.empty() ? k : k + ": " + s; }
        V* a = TH(v).members->Get(NewText("args"));
        if (!a || a->k != FIXED || L(*a).empty()) { return ""; }
        if (L(*a).size() == 1) { const V x = L(*a)[0]; return IsA(v, kindat[names.errors.at("no such key").first]) ? Shown(x) : Str_(x); }
        return Shown(*a);
      }
    }
    if (names.lenient) {
      if (v.k == LIST) {
        if (!showing.insert(v.o).second) { return ""; }
        std::string s;
        for (size_t i = 0; i < L(v).size() && !Bad(); i++) { const V x = L(v)[i]; s += (i ? "," : "") + (x.k == UNDEFINED || x.k == NOTHING ? "" : Str_(x)); if (!Room(s.size() / 8)) { break; } }
        showing.erase(v.o);
        return s;
      }
      if (v.k == MAP && M(v).style == Table::OBJECT) { if (V* f = M(v).Get(NewText(names.roles.contains("text") ? names.roles.at("text") : "")); f && (f->k == FUNC || f->k == BOUND)) { Args a; a.self = v; const V g = *f, x = CallWith(g, a); return Bad() ? "" : Str_(x); } }
      if (v.k == FUNC || v.k == NATIVE || v.k == KIND || v.k == BOUND) { return "function " + CalledName(v) + "() { ... }"; }  //PROBLEM: its text isn't known
      return v.k == MAP && M(v).style == Table::MAPPED ? "[object Map]" : v.k == SET ? "[object Set]" : v.k == ITER ? "[object Generator]" : "[object Object]";
    }
    return Shown(v);
  }
  std::string ErrorName(const V& v) { for (V k = TH(v).kind; k.k == KIND; k = V(KD(k).above)) { if (names.errors.empty() || std::ranges::any_of(names.kinds, [&](const auto& n) { return n.name == KD(k).name; })) { return KD(k).name; } } return "Error"; }
  V Str(const V& v) { return v.k == TEXT ? v : NewText(Str_(v)); }
  static std::string CalledName(const V& v) { return v.k == FUNC ? FN(v).p->name : v.k == KIND ? KD(v).name : v.k == NATIVE ? static_cast<NativeFn*>(v.o)->name : v.k == BOUND ? CalledName(static_cast<Bound*>(v.o)->f) : ""; }

  //A text as it'd be written in a program
  std::string Quote(const std::string& s) const {
    char q = '\'';
    if (s.find('\'') != std::string::npos) { q = s.find('"') == std::string::npos ? '"' : names.laid && s.find('`') == std::string::npos ? '`' : '\''; }
    std::string o(1, q);
    char b[16];
    for (size_t i = 0; i < s.size();) {
      const size_t was = i;
      const uint32_t c = LetterAt(s, i);
      if (c == uint32_t(q) || c == '\\') { o += '\\'; o += char(c); }
      else if (c == '\n') { o += "\\n"; } else if (c == '\t') { o += "\\t"; } else if (c == '\r') { o += "\\r"; }
      else if (names.laid && c == '\b') { o += "\\b"; } else if (names.laid && c == '\f') { o += "\\f"; } else if (names.laid && c == '\v') { o += "\\v"; }
      else if (c < 32 || c == 127 || (c >= 128 && c < 160)) { std::snprintf(b, 16, names.laid ? "\\x%02X" : "\\x%02x", c); o += b; }
      else if (c >= 0xD800 && c < 0xE000) { std::snprintf(b, 16, names.laid ? "\\u%04X" : "\\u%04x", c); o += b; }
      else { o += s.substr(was, i - was); }
    }
    return o + q;
  }
  bool Wordy(const std::string& s) const { if (s.empty() || std::isdigit((unsigned char)s[0])) { return false; } return std::ranges::all_of(s, [](char c) { return std::isalnum((unsigned char)c) || c == '_' || c == '$' || (unsigned char)c >= 128; }); }
  std::vector<int> RowsOf(const Table& t) const {  //in the order it's gone through
    std::vector<int> is;
    for (size_t i = 0; i < t.rows.size(); i++) { if (t.rows[i].key.k != UNSET) { is.push_back(i); } }
    if (names.first && t.style == Table::OBJECT) {
      auto num = [&](int i) -> int64_t { const std::string& s = S(t.rows[i].key); return s.empty() || s.size() > 10 || (s[0] == '0' && s.size() > 1) || !std::ranges::all_of(s, [](char c) { return c >= '0' && c <= '9'; }) ? INT64_MAX : std::stoll(s); };
      if (std::ranges::any_of(is, [&](int i) { return num(i) != INT64_MAX; })) { std::ranges::stable_sort(is, {}, num); }
    }
    return is;
  }
  /* A set's order. Of small numbers alone it isn't chance: each goes to the place its worth says, in a table that grows, and
     programs are written that lean on it. PROBLEM: with other things in it the order is chance there; here it's as put in */
  std::vector<int> SetOrder(const Table& t) const {
    std::vector<int> is = RowsOf(t);
    if (names.lenient || is.size() < 2 || std::ranges::any_of(is, [&](int i) { const V& k = t.rows[i].key; return k.k != WHOLE && k.k != TRUTH; })) { return is; }
    std::vector<int> table(8, -1);
    size_t mask = 7, fill = 0;
    auto put = [&](int r) {
      const int64_t v = t.rows[r].key.i, w = v < 0 ? -int64_t((0 - uint64_t(v)) % 2305843009213693951ULL) : v % 2305843009213693951LL;
      size_t h = w == -1 ? -2 : w, per = h, i = h & mask;
      for (;;) {
        for (size_t j = 0; j <= (i + 9 <= mask ? 9 : 0); j++) { if (table[i + j] < 0) { table[i + j] = r; return; } }
        per >>= 5;
        i = (i * 5 + 1 + per) & mask;
      }
    };
    for (int r : is) {
      put(r);
      if (++fill * 5 < mask * 3) { continue; }
      size_t n = 8;
      while (n <= (fill > 50000 ? fill * 2 : fill * 4)) { n *= 2; }
      std::vector<int> old(n, -1);
      old.swap(table);
      mask = n - 1;
      for (int x : old) { if (x >= 0) { put(x); } }
    }
    std::erase(table, -1);
    return table;
  }

  std::string Shown(const V& v) { return names.laid ? Laid(v, 0) : Coded(v); }  //inside a list, or as code
  std::string Coded(const V& v) {
    if (v.k == TEXT) { return Quote(S(v)); }
    if (v.k < LIST) { return Str_(v); }
    auto address = [&](const std::string& s) { return "<" + s + " at 0x7f0000000000>"; };  //PROBLEM: never the same twice there either
    if (v.k == THING) {
      if (V m; Own(v, "code", m)) { Args a; const V x = CallWith(m, a); if (!Bad() && x.k != TEXT) { Wrong("not a text", {names.roles.at("code"), KindName(x)}); } return Bad() ? "" : S(x); }
      if (IsError(v)) { V* a = TH(v).members->Get(NewText("args")); const std::string s = a ? Shown(*a) : "()"; return KD(TH(v).kind).name + (a && L(*a).size() == 1 ? s.substr(0, s.size() - 2) + ")" : s); }
      return address("__main__." + KD(TH(v).kind).name + " object");
    }
    if (v.k == KIND) { return "<class '" + std::string(std::ranges::any_of(kinds, [&](const V& k) { return k.o == v.o; }) ? "" : "__main__.") + KD(v).name + "'>"; }
    if (v.k == FUNC) { return address("function " + FN(v).p->name); }
    if (v.k == NATIVE) { for (const auto& [n, d] : names.functions) { if (d == CalledName(v)) { return "<built-in function " + n.substr(n.rfind('.') + 1) + ">"; } } return "<built-in function>"; }
    if (v.k == BOUND) { return address("bound method " + CalledName(v)); }
    if (v.k == MODULE) { return "<module '" + ModuleName(v) + "' (built-in)>"; }
    if (v.k == ITER) { return address(IT(v).how == Iter::RUNNING ? "generator object " + FN(IT(v).frame ? IT(v).frame->fn : V(IT(v).f)).p->name : "iterator object"); }
    if (v.k == VIEW) { return KindName(v) + "(" + Coded(Seen(v)) + ")"; }
    if (v.k == RANGE) { const Range& r = *static_cast<Range*>(v.o); return "range(" + std::to_string(r.a) + ", " + std::to_string(r.b) + (r.by != 1 ? ", " + std::to_string(r.by) : "") + ")"; }
    const bool map = v.k == MAP || v.k == SET;
    if (!showing.insert(v.o).second) { return v.k == LIST ? "[...]" : v.k == MAP ? "{...}" : "(...)"; }
    std::string s;
    if (showing.size() > 900) { Wrong("too deep", {" while getting the repr of an object"}); }
    if (map) {
      if (v.k == SET && !M(v).count) { showing.erase(v.o); return "set()"; }
      for (int i : v.k == SET ? SetOrder(M(v)) : RowsOf(M(v))) { const V k = M(v).rows[i].key, x = M(v).rows[i].val; s += (s.empty() ? "" : ", ") + Coded(k) + (v.k == MAP ? ": " + Coded(x) : ""); if (Bad() || !Room(s.size() / 8)) { break; } }
      s = "{" + s + "}";
    } else {
      for (size_t i = 0; i < L(v).size() && !Bad(); i++) { const V x = L(v)[i]; s += (i ? ", " : "") + Coded(x); if (!(i % 64) && !Room(s.size() / 8)) { break; } }
      s = v.k == LIST ? "[" + s + "]" : "(" + s + (L(v).size() == 1 ? ",)" : ")");
    }
    showing.erase(v.o);
    return s;
  }

  /* LAID OUT: short things on a line, long ones a thing a line, many short ones in columns, to 80 letters wide; what's more
     than two within others only named */
  std::string Laid(const V& v, int in) {
    if (v.k == TEXT) {
      const std::string& s = S(v);
      if (s.size() > 16 && int(s.size()) > 80 - tab - 4 && s.find('\n') + 1 < s.size()) {  //each of its lines on one
        std::string o;
        for (size_t i = 0; i < s.size();) { const size_t e = s.find('\n', i); const size_t n = e == std::string::npos ? s.size() : e + 1; o += (i ? " +\n" + std::string(tab + 2, ' ') : "") + Quote(s.substr(i, n - i)); i = n; }
        return o;
      }
      return Quote(s);
    }
    if (v.k == DECIMAL && v.d == 0 && std::signbit(v.d)) { return "-0"; }
    if (v.k < LIST) { return Str_(v); }
    if (v.k == FUNC || v.k == NATIVE || v.k == BOUND) { const std::string n = v.k == NATIVE ? BuiltName(v) : CalledName(v); return n.empty() ? "[Function (anonymous)]" : "[Function: " + n + "]"; }
    if (v.k == KIND) { return "[class " + (KD(v).name.empty() ? "(anonymous)" : KD(v).name) + (KD(v).above.k == KIND ? " extends " + KD(KD(v).above).name : "") + "]"; }
    if (v.k == MODULE) { return "Object [" + ModuleName(v) + "] {...}"; }
    if (v.k == ITER) { return "Object [Generator] {}"; }
    if (showing.contains(v.o)) { circular.insert(v.o); return "[Circular *1]"; }
    std::string base, a = "{", b = "}";
    const bool list = v.k == LIST;
    if (list) { a = "["; b = "]"; }
    if (v.k == SET) { base = "Set(" + std::to_string(M(v).count) + ")"; }
    if (v.k == MAP && M(v).style != Table::OBJECT) { base = "Map(" + std::to_string(M(v).count) + ")"; }
    if (v.k == THING) { base = KD(TH(v).kind).name; }
    if (in > 2) { return v.k == THING ? "[" + base + "]" : list ? "[Array]" : v.k == SET ? "[Set]" : M(v).style != Table::OBJECT ? "[Map]" : "[Object]"; }
    if (IsError(v)) { return in ? "[" + Str_(v) + "]" : Str_(v) + "\n    at <anonymous>"; }  //PROBLEM: node says where, by its own files
    showing.insert(v.o);
    depth = in;
    std::vector<std::string> out;
    size_t more = 0;
    if (list) {
      tab += 2;
      const size_t n = L(v).size();
      for (size_t i = 0; i < n && i < 100 && !Bad(); i++) { const V x = L(v)[i]; out.push_back(Laid(x, in + 1)); }
      tab -= 2;
      if (n > 100) { more = n - 100; out.push_back("... " + std::to_string(more) + " more item" + (more > 1 ? "s" : "")); }
    } else {
      const Table& t = v.k == THING ? *TH(v).members : M(v);
      tab += 2;
      for (int i : RowsOf(t)) {
        if (Bad()) { break; }
        const V k = t.rows[i].key, x = t.rows[i].val;
        if (v.k == SET) { if (out.size() >= 100) { more++; continue; } out.push_back(Laid(k, in + 1)); }
        else if (!base.empty() && v.k == MAP) { if (out.size() >= 100) { more++; continue; } const std::string s = Laid(k, in + 1); out.push_back(s + " => " + Laid(x, in + 1)); }
        else { out.push_back((Wordy(S(k)) ? S(k) : Quote(S(k))) + ": " + (x.k == FUNC && FN(x).getter ? "[Getter]" : Laid(x, in + 1))); }
      }
      tab -= 2;
      if (more) { out.push_back("... " + std::to_string(more) + " more item" + (more > 1 ? "s" : "")); }
    }
    showing.erase(v.o);
    if (circular.erase(v.o)) { base = "<ref *1>" + (base.empty() ? "" : " " + base); }
    const std::string s = base.empty() ? "" : base + " ";
    if (out.empty()) { return s + a + b; }
    const size_t had = out.size();
    if (list && had > 6) { out = Columns(out, more, v); }
    if (depth - in < 3 && out.size() == had) {
      size_t n = out.size() * 2 + tab + a.size() + base.size() + 10;
      bool lines = false;
      std::string all;
      for (const std::string& x : out) { n += Wide16(x); lines |= x.find('\n') != std::string::npos; all += (all.empty() ? "" : ", ") + x; }
      if (n <= 80 && !lines && base.find('\n') == std::string::npos) { return s + a + " " + all + " " + b; }
    }
    const std::string pad = "\n" + std::string(tab, ' ');
    std::string all;
    for (size_t i = 0; i < out.size(); i++) { all += (i ? "," : "") + pad + "  " + out[i]; }
    return s + a + all + pad + b;
  }
  std::set<Obj*> circular;
  static size_t Wide16(const std::string& s) { size_t n = 0; for (unsigned char c : s) { n += (c & 0xC0) != 0x80; n += c >= 0xF0; } return n; }
  std::string BuiltName(const V& v) const { for (const auto& [n, d] : names.functions) { if (d == CalledName(v)) { return n.substr(n.rfind('.') + 1); } } return ""; }
  std::vector<std::string> Columns(const std::vector<std::string>& out, size_t more, const V& v) const {
    size_t total = 0, most = 0;
    const size_t n = out.size() - (more ? 1 : 0);
    std::vector<size_t> len(n);
    for (size_t i = 0; i < n; i++) { len[i] = Wide(out[i]); total += len[i] + 2; most = std::max(most, len[i]); }
    const double wide = most + 2;
    if (!(wide * 3 + tab < 80 && (total / wide > 5 || most <= 6))) { return out; }
    const double bias = std::sqrt(wide - double(total) / out.size()), biased = std::max(wide - 3 - bias, 1.0);
    const int cols = std::min({int(std::floor(std::sqrt(2.5 * biased * n) / biased + 0.5)), int((80 - tab) / wide), 12, 15});
    if (cols <= 1) { return out; }
    std::vector<std::string> rows;
    std::vector<size_t> widest;
    for (int i = 0; i < cols; i++) { size_t w = 0; for (size_t j = i; j < n; j += cols) { w = std::max(w, len[j]); } widest.push_back(w + 2); }
    const bool nums = std::ranges::all_of(L(v), [](const V& x) { return x.k == DECIMAL || x.k == WHOLE; });
    for (size_t i = 0; i < n; i += cols) {
      const size_t e = std::min(i + cols, n);
      std::string s;
      for (size_t j = i; j < e; j++) {
        const std::string x = out[j] + (j + 1 < e ? ", " : "");
        const size_t w = widest[j - i] - (j + 1 < e ? 0 : 2), had = len[j] + (j + 1 < e ? 2 : 0), pad = w > had ? w - had : 0;
        s += nums ? std::string(pad, ' ') + x : j + 1 < e ? x + std::string(pad, ' ') : x;
      }
      rows.push_back(s);
    }
    if (more) { rows.push_back(out.back()); }
    return rows;
  }

  /******************** MEMBERS ***********************/
  //A thing's own method for what the machine does with it (add, text ...), its object with it
  bool Own(const V& v, const std::string& role, V& out) {
    auto r = names.roles.find(role);
    if (r == names.roles.end() || v.k != THING) { return false; }
    const V m = InKind(TH(v).kind, NewText(r->second));
    if (m.k == UNSET) { return false; }
    out = Bind(m, v);
    return true;
  }
  static V InKind(V k, const V& name) { for (; k.k == KIND; k = V(KD(k).above)) { if (V* m = KD(k).members->Get(name)) { return *m; } } return V(); }
  static V Bind(const V& f, const V& self) {
    if ((f.k != FUNC && f.k != NATIVE) || (f.k == FUNC && FN(f).still)) { return f; }
    if (f.k == FUNC && FN(f).given && self.k == THING) { return Bind(f, TH(self).kind); }
    Bound* b = new Bound;
    b->f = f;
    b->self = self;
    return V(BOUND, b);
  }
  Native Built(const V& v, const V& name, bool prop) {
    auto& by = prop ? propat : methodat;
    const uint64_t key = HashOf(name) * 64 + (IsError(v) ? KS + 1 : v.k == MAP && M(v).style == Table::OBJECT ? KS : v.k == BIG ? WHOLE : v.k);
    if (auto it = by.find(key); it != by.end()) { return it->second; }
    Native f = nullptr;
    const auto& all = prop ? names.properties : names.methods;
    for (const std::string& k : {std::string(IsError(v) ? "error" : KName(v)), std::string("any")}) {
      if (auto m = all.find(k); m != all.end()) { if (auto n = m->second.find(S(name)); n != m->second.end()) { if (auto d = does.find(n->second); d != does.end()) { f = &d->second; break; } } }
    }
    return by[key] = f;
  }
  V Member(const V& v, const V& name, bool strict = true) {
    if (v.k == UNDEFINED || v.k == NOTHING) { if (names.lenient) { return Wrong("no member of nothing", {Str_(v), S(name)}); } }
    if (v.k == THING || v.k == KIND || (v.k == MAP && M(v).style == Table::OBJECT) || (v.k == FUNC && FN(v).members)) {
      Table* t = v.k == THING ? TH(v).members : v.k == MAP ? &M(v) : v.k == FUNC ? FN(v).members : nullptr;
      if (V* m = t ? t->Get(name) : nullptr) { const V x = *m; if (x.k == FUNC && FN(x).getter) { Args a; a.self = v; return CallWith(x, a); } return x; }
      if (names.lenient && v.k == THING && S(name) == R("start")) { return TH(v).kind; }
      if (v.k == THING || v.k == KIND) {
        const V m = InKind(v.k == THING ? TH(v).kind : v, name);
        if (m.k == FUNC && FN(m).getter && v.k == THING) { Args a; return CallWith(Bind(m, v), a); }
        if (m.k != UNSET && !(names.lenient && v.k == THING && m.k == FUNC && FN(m).still)) { return m.k == FUNC && (v.k == THING || FN(m).given) ? Bind(m, v) : names.lenient && m.k == FUNC && !FN(m).still ? V::Make(UNDEFINED) : m; }
      }
    }
    if (v.k == KIND && !names.lenient) {  //str.upper
      for (const auto& [k, t] : kindat) {
        if (k[0] != 1 || t.o != v.o) { continue; }
        const auto m = names.methods.find(k.substr(1));
        if (m == names.methods.end() || !m->second.contains(S(name))) { continue; }
        const auto d = does.find(m->second.at(S(name)));
        if (d == does.end()) { continue; }
        NativeFn* n = new NativeFn;
        n->name = k.substr(1) + "\n" + S(name);
        n->f = &d->second;
        n->loose = true;
        return V(NATIVE, n);
      }
    }
    if (v.k == MODULE || v.k == KIND) {  //Math.sqrt, Number.MAX_VALUE
      const V x = Global((v.k == KIND ? KD(v).name : ModuleName(v)) + "." + S(name));
      if (x.k != UNSET) { return x; }
    }
    if (Native f = Built(v, name, true)) { Args a; a.self = v; return Do(f, a, S(name)); }
    if (Native f = Built(v, name, false)) { NativeFn* n = new NativeFn; n->name = S(name); n->f = f; return Bind(V(NATIVE, n), v); }
    if (names.lenient) { return V::Make(UNDEFINED); }
    if (!strict) { return V(); }
    if (v.k == KIND) { return Wrong("no member of a kind", {KD(v).name, S(name)}); }
    if (v.k == MODULE) { return Wrong("no member of a module", {ModuleName(v), S(name)}); }
    return Wrong("no member", {KindName(v), S(name)});
  }
  bool SetMember(const V& v, const V& name, const V& x) {
    if (v.k == THING) {
      if (setters) { const V m = InKind(TH(v).kind, NewText("set " + S(name))); if (m.k == FUNC) { Args a; a.a.push_back(x); CallWith(Bind(m, v), a); return !Bad(); } }
      if (getters) { const V m = InKind(TH(v).kind, name); if (m.k == FUNC && FN(m).getter) { if (!names.lenient) { Wrong("only read", {KindName(v), S(name)}); } return !Bad(); } }
      TH(v).members->Put(name, x);
      return true;
    }
    if (v.k == KIND) { KD(v).members->Put(name, x); return true; }
    if (v.k == MAP && M(v).style == Table::OBJECT) { M(v).Put(name, x); return true; }
    if (v.k == FUNC) { if (!FN(v).members) { FN(v).members = new Table; FN(v).members->refs++; } FN(v).members->Put(name, x); return true; }
    if (v.k == LIST && names.lenient && S(name) == "length") { const double n = ToNum(x); if (n >= 0 && n == std::floor(n) && Room(n * 16)) { L(v).resize(size_t(n), V::Make(UNDEFINED)); } return !Bad(); }
    if (names.lenient && v.k != UNDEFINED && v.k != NOTHING) { return true; }  //PROBLEM: put on a list or a function of the machine's, it's lost
    Wrong(names.lenient ? "no setting on nothing" : "no setting", {names.lenient ? Str_(v) : KindName(v), S(name)});
    return false;
  }

  /******************** ITEMS ***********************/
  size_t Count(const V& v) {  //of what can be counted
    if (v.k == TEXT) { return static_cast<Text*>(v.o)->ascii ? S(v).size() : (ran.steps += S(v).size() / 8, Letters(S(v), names.units).size()); }
    return v.k == LIST || v.k == FIXED ? L(v).size() : v.k == MAP || v.k == SET ? M(v).count : v.k == RANGE ? static_cast<Range*>(v.o)->Count() : v.k == VIEW ? M(static_cast<View*>(v.o)->of).count : 0;
  }
  V Seen(const V& v) {  //a view as a list
    const View& w = *static_cast<View*>(v.o);
    const Table& t = M(w.of);
    V l = NewList();
    for (const auto& r : t.rows) {
      if (r.key.k == UNSET) { continue; }
      if (w.what != View::ROWS) { L(l).push_back(w.what == View::KEYS ? r.key : r.val); continue; }
      V p = NewList(FIXED);
      L(p).push_back(r.key);
      L(p).push_back(r.val);
      L(l).push_back(p);
    }
    ran.steps += t.count / 4;
    return l;
  }
  V LetterOf(const V& v, int64_t i) {
    if (static_cast<Text*>(v.o)->ascii) { return NewText(std::string(1, S(v)[i])); }
    ran.steps += S(v).size() / 8;
    const auto w = Letters(S(v), names.units);
    return NewText(Joined(w, i, i + 1));
  }
  static V Along(const V& v, int64_t i) { if (v.k == RANGE) { const Range& r = *static_cast<Range*>(v.o); return V::Int(r.a + i * r.by); } return L(v)[i]; }
  bool Hashable(const V& k) {
    if (names.lenient || (k.k != LIST && k.k != MAP && k.k != SET && k.k != FIXED)) { return true; }
    if (k.k == FIXED) { for (const V& x : L(k)) { if (!Hashable(x)) { return false; } } return true; }
    Wrong("no key", {KindName(k)});
    return false;
  }
  V KeyOf(const V& k) {  //a map's key as it keeps it
    if (k.k == DECIMAL && k.d == 0) { return names.decimals ? V::Dec(0) : k; }
    return k;
  }
  V Item(const V& v, const V& k) {
    if (v.k == MAP && M(v).style != Table::OBJECT && !names.lenient) {
      if (!Hashable(k)) { return V(); }
      if (V* x = M(v).Get(k)) { return *x; }
      return Wrong("no such key", {Shown(k)}).k == UNSET && thrown.k == THING ? (KeyArg(k), V()) : V();
    }
    if (v.k == LIST || v.k == FIXED || v.k == TEXT || v.k == RANGE) {
      if (names.lenient) {
        if (k.k == DECIMAL || k.k == WHOLE) { const double d = Num(k); return d >= 0 && d == std::floor(d) && d < Count(v) ? v.k == TEXT ? LetterOf(v, d) : V(L(v)[d]) : V::Make(UNDEFINED); }
        if (k.k == TEXT) { bool ok; const double d = ReadNum(S(k), ok); if (ok && DecStr(d, true) == S(k)) { return Item(v, V::Dec(d)); } }
      } else {
        if (k.k != WHOLE && k.k != TRUTH && k.k != BIG) { return Wrong("no such place kind", {KindName(v), KindName(k)}); }
        const int64_t n = Count(v), i = k.k == BIG ? n : k.i < 0 ? k.i + n : k.i;
        if (i < 0 || i >= n) { return Wrong("no such place", {v.k == RANGE ? "range object" : v.k == TEXT ? "string" : KindName(v)}); }
        return v.k == TEXT ? LetterOf(v, i) : Along(v, i);
      }
    }
    if (names.lenient) { return Member(v, Str(k)); }
    if (V m; Own(v, "item", m)) { Args a; a.a.push_back(k); return CallWith(m, a); }
    return Wrong("no items", {KindName(v)});
  }
  V NoKey(const V& k) { Wrong("no such key", {Shown(k)}); if (thrown.k == THING) { KeyArg(k); } return V(); }
  void KeyArg(const V& k) { V a = NewList(FIXED); L(a).push_back(k); SetField(thrown, "args", a); }  //the key itself, not as said
  bool SetItem(const V& v, const V& k, const V& x) {
    if (v.k == MAP && M(v).style != Table::OBJECT && !names.lenient) { if (!Hashable(k)) { return false; } M(v).Put(KeyOf(k), x); return true; }
    if (v.k == LIST) {
      const int64_t n = L(v).size();
      if (names.lenient) {
        double d = k.Num() ? Num(k) : NAN;
        if (k.k == TEXT) { bool ok; const double e = ReadNum(S(k), ok); if (ok && DecStr(e, true) == S(k)) { d = e; } }
        if (d >= 0 && d == std::floor(d) && d < 4294967295.0) { if (d >= n) { if (!Room((d - n) * 16)) { return false; } L(v).resize(size_t(d) + 1, V::Make(UNDEFINED)); } L(v)[size_t(d)] = x; return true; }  //PROBLEM: what's skipped is undefined, not missing
        return SetMember(v, Str(k), x);
      }
      if (k.k != WHOLE && k.k != TRUTH) { Wrong("no such place kind", {KindName(v), KindName(k)}); return false; }
      const int64_t i = k.i < 0 ? k.i + n : k.i;
      if (i < 0 || i >= n) { Wrong("no place to set", {KindName(v)}); return false; }
      L(v)[i] = x;
      return true;
    }
    if (names.lenient) { if (v.k == TEXT) { return true; } const V s = Str(k); return !Bad() && SetMember(v, s, x); }
    if (V m; Own(v, "set item", m)) { Args a; a.a.push_back(k); a.a.push_back(x); CallWith(m, a); return !Bad(); }
    Wrong("no setting items", {KindName(v)});
    return false;
  }
  bool DelItem(const V& v, const V& k) {
    if (v.k == MAP && !names.lenient) { if (!Hashable(k)) { return false; } if (M(v).Take(k)) { return true; } Wrong("no such key", {Shown(k)}); if (thrown.k == THING) { KeyArg(k); } return false; }
    if (v.k == LIST && !names.lenient) {
      if (k.k != WHOLE && k.k != TRUTH) { Wrong("no such place kind", {KindName(v), KindName(k)}); return false; }
      const int64_t n = L(v).size(), i = k.i < 0 ? k.i + n : k.i;
      if (i < 0 || i >= n) { Wrong("no place to set", {KindName(v)}); return false; }
      const V was = L(v)[i];
      L(v).erase(L(v).begin() + i);
      ran.steps += (n - i) / 8;
      return true;
    }
    if (names.lenient) { if (v.k == MAP) { M(v).Take(Str(k)); } if (v.k == THING) { TH(v).members->Take(Str(k)); } if (v.k == LIST && k.Num() && Num(k) >= 0 && Num(k) < L(v).size()) { L(v)[size_t(Num(k))] = V::Make(UNDEFINED); } return true; }
    if (V m; Own(v, "take item", m)) { Args a; a.a.push_back(k); CallWith(m, a); return !Bad(); }
    Wrong("no taking items", {KindName(v)});
    return false;
  }
  //Where a slice starts, ends and how it steps, of n things
  bool Bounds(const V& a, const V& b, const V& by, int64_t n, int64_t& x, int64_t& y, int64_t& s) {
    for (const V* v : {&a, &b, &by}) { if (v->k != NOTHING && v->k != WHOLE && v->k != TRUTH && v->k != BIG) { Wrong("no such slice"); return false; } }
    auto num = [](const V& v) { return v.k == BIG ? (B(v).neg ? INT64_MIN / 2 : INT64_MAX / 2) : std::clamp<int64_t>(v.i, INT64_MIN / 2, INT64_MAX / 2); };
    s = by.k == NOTHING ? 1 : num(by);
    if (!s) { Wrong("no step"); return false; }
    auto at = [&](const V& v, int64_t none) { if (v.k == NOTHING) { return none; } const int64_t i = num(v); return i < 0 ? std::max<int64_t>(i + n, s < 0 ? -1 : 0) : std::min(i, s < 0 ? n - 1 : n); };
    x = at(a, s < 0 ? n - 1 : 0);
    y = at(b, s < 0 ? -1 : n);
    return true;
  }
  V Slice(const V& v, const V& a, const V& b, const V& by) {
    if (v.k != LIST && v.k != FIXED && v.k != TEXT && v.k != RANGE) {
      if (V m; Own(v, "item", m)) { return Wrong("no such slice"); }  //PROBLEM: a slice isn't given to a thing's own
      return Wrong("no items", {KindName(v)});
    }
    int64_t x, y, s;
    if (!Bounds(a, b, by, Count(v), x, y, s)) { return V(); }
    const int64_t n = s > 0 ? (x < y ? (y - x - 1) / s + 1 : 0) : (x > y ? (x - y - 1) / -s + 1 : 0);
    ran.steps += n / 8;
    if (v.k == TEXT) {
      if (static_cast<Text*>(v.o)->ascii) { if (s == 1) { return NewText(n ? S(v).substr(x, n) : ""); } std::string o; for (int64_t i = 0; i < n; i++) { o += S(v)[x + i * s]; } return NewText(o); }
      const auto w = Letters(S(v), names.units);
      std::string o;
      for (int64_t i = 0; i < n; i++) { PutLetter(o, w[x + i * s]); }
      return NewText(o);
    }
    if (v.k == RANGE) { const Range& r = *static_cast<Range*>(v.o); Range* o = new Range; o->a = r.a + x * r.by; o->by = r.by * s; o->b = r.a + y * r.by; return V(RANGE, o); }
    V o = NewList(v.k);
    L(o).reserve(n);
    for (int64_t i = 0; i < n; i++) { L(o).push_back(L(v)[x + i * s]); }
    return o;
  }
  bool SetSlice(const V& v, const V& a, const V& b, const V& by, const V* to) {  //to null: taken out
    if (v.k != LIST) { Wrong("no setting items", {KindName(v)}); return false; }
    int64_t x, y, s;
    V in = NewList();
    if (to && !Spread(*to, L(in))) { return false; }
    if (!Bounds(a, b, by, L(v).size(), x, y, s)) { return false; }
    Vec& l = L(v);
    if (s == 1) { y = std::max(x, y); Vec was(l.begin() + x, l.begin() + y); l.erase(l.begin() + x, l.begin() + y); l.insert(l.begin() + x, L(in).begin(), L(in).end()); ran.steps += l.size() / 8; return true; }
    std::vector<int64_t> is;
    for (int64_t i = x; s > 0 ? i < y : i > y; i += s) { is.push_back(i); }
    if (to) {
      if (L(in).size() != is.size()) { Wrong("slice of another size", {std::to_string(L(in).size()), std::to_string(is.size())}); return false; }
      for (size_t i = 0; i < is.size(); i++) { l[is[i]] = L(in)[i]; }
      return true;
    }
    std::ranges::sort(is, std::greater<>());
    for (int64_t i : is) { const V was = l[i]; l.erase(l.begin() + i); }
    return true;
  }

  /******************** GOING THROUGH ***********************/
  V Iterate(const V& v) {
    if (v.k == ITER) { return v; }
    Iter* it = new Iter;
    V r(ITER, it);
    it->of = v;
    switch (v.k) {
      case LIST: case FIXED: case RANGE: return r;
      case TEXT: it->how = Iter::LETTERS; return r;
      case MAP: if (M(v).style == Table::OBJECT) { break; } it->how = names.lenient ? Iter::PAIRS : Iter::ALONG; it->turn = M(v).count; return r;
      case VIEW: { const View& w = *static_cast<View*>(v.o); it->of = w.of; it->how = w.what == View::KEYS ? Iter::ALONG : Iter::PAIRS; it->back = w.what == View::VALS; it->turn = M(w.of).count; return r; }
      case SET: if (!names.lenient) { V l = NewList(); for (int i : SetOrder(M(v))) { L(l).push_back(M(v).rows[i].key); } it->f = v; it->of = l; it->turn = M(v).count; } return r;
      case THING: {
        if (V m; Own(v, "iterate", m)) {
          Args a;
          const V x = CallWith(m, a);
          if (Bad() || x.k == ITER) { return x; }
          if (x.k != THING && !names.lenient) { return Iterate(x); }
          it->how = Iter::ASKED;
          it->of = x;
          return r;
        }
        if (V m; Own(v, "item", m)) { it->how = Iter::ASKED; it->f = m; return r; }
        break;
      }
      default: break;
    }
    return Wrong("not to be gone through", {names.lenient ? Shown(v) : KindName(v)});
  }
  //The next one; false at the end, or when something goes wrong
  bool Next(const V& h, V& out) {
    Iter& it = IT(h);
    if (it.done || Bad() || !Tick()) { return false; }
    switch (it.how) {
      case Iter::ALONG:
        if (it.of.k == LIST || it.of.k == FIXED) {
          if (it.f.k == SET && it.i < L(it.of).size() && M(it.f).count != it.turn) { it.done = true; Wrong("changed meanwhile", {"Set changed size"}); return false; }
          if (it.i >= L(it.of).size()) { break; }
          out = V(L(it.of)[it.i++]);
          return true;
        }
        if (it.of.k == RANGE) { if (it.i >= static_cast<Range*>(it.of.o)->Count()) { break; } out = Along(it.of, it.i++); return true; }
        [[fallthrough]];
      case Iter::PAIRS: {
        Table& t = M(it.of);
        if (!names.lenient && t.count != it.turn) { it.done = true; Wrong("changed meanwhile", {"dictionary changed size"}); return false; }
        while (it.i < t.rows.size() && t.rows[it.i].key.k == UNSET) { it.i++; }
        if (it.i >= t.rows.size()) { break; }
        const auto& r = t.rows[it.i++];
        if (it.how == Iter::ALONG || it.back) { out = V(it.back ? r.val : r.key); return true; }
        const V p = NewList(names.lenient ? LIST : FIXED);
        L(p).push_back(r.key);
        L(p).push_back(r.val);
        out = p;
        return true;
      }
      case Iter::LETTERS: {
        const std::string& s = S(it.of);
        if (it.i >= s.size()) { break; }
        size_t i = it.i;
        LetterAt(s, i);
        out = NewText(s.substr(it.i, i - it.i));
        it.i = i;
        return true;
      }
      case Iter::NUMBERED: { V x; if (!Next(it.of, x)) { break; } const V p = NewList(FIXED); L(p).push_back(V::Int(it.i++)); L(p).push_back(x); out = p; return true; }
      case Iter::TOGETHER: {
        const V p = NewList(FIXED);
        for (const V& f : it.from) { V x; if (!Next(f, x)) { it.done = true; return false; } L(p).push_back(x); }
        if (it.from.empty()) { break; }
        out = p;
        return true;
      }
      case Iter::EACH: { Args a; for (const V& f : it.from) { V x; if (!Next(f, x)) { it.done = true; return false; } a.a.push_back(x); } const V f = it.f, y = CallWith(f, a); if (Bad()) { return false; } out = y; return true; }
      case Iter::KEEP: for (V x; Next(it.of, x);) { Args a; a.a.push_back(x); const V f = it.f; const bool ok = f.k == NOTHING ? Truth(x) : Truth(CallWith(f, a)); if (Bad()) { return false; } if (ok) { out = x; return true; } } break;
      case Iter::BACK: { const int64_t n = Count(it.of); if (it.i >= n) { break; } it.i++; out = it.of.k == TEXT ? LetterOf(it.of, n - it.i) : Along(it.of, n - it.i); return true; }
      case Iter::RUNNING: {
        if (it.busy) { Wrong("already running"); return false; }
        const V keep = h;
        it.busy = true;
        Frame* f = it.frame.get();
        if (it.i++) { f->stack.push_back(it.f.k == UNSET || it.f.k == FUNC ? V::Make(names.lenient ? UNDEFINED : NOTHING) : it.f); }
        it.f = f->fn;
        yielded = false;
        frames.push_back(std::move(it.frame));
        const V x = Run(frames.size() - 1);
        it.busy = false;
        if (yielded && !Bad()) { yielded = false; it.frame = std::move(resting); out = x; return true; }
        it.done = true;
        it.of = x;  //what it gave back
        return false;
      }
      case Iter::ASKED: {
        if (it.f.k != UNSET) {  //by place, till there's none
          Args a;
          a.a.push_back(V::Int(it.i++));
          const V f = it.f, x = CallWith(f, a);
          if (thrown.k == THING && IsA(thrown, kindat[names.errors.at("no such place").first])) { thrown = V(); break; }
          if (Bad()) { return false; }
          out = x;
          return true;
        }
        V m;
        if (it.of.k == THING ? !Own(it.of, "next", m) : (m = Member(it.of, NewText(names.roles.at("next"))), m.k == UNDEFINED)) { Wrong("not to be gone through", {KindName(it.of)}); return false; }
        Args a;
        if (it.of.k != THING) { a.self = it.of; }
        const V x = CallWith(m, a);
        if (names.lenient) { if (Bad()) { return false; } if (Truth(Member(x, NewText("done")))) { break; } out = Member(x, NewText("value")); return !Bad(); }
        if (thrown.k == THING && IsA(thrown, kindat[names.errors.at("no more").first])) { thrown = V(); break; }
        if (Bad()) { return false; }
        out = x;
        return true;
      }
      case Iter::MADE: break;
    }
    if (!Bad()) { it.done = true; }
    return false;
  }
  bool Spread(const V& v, Vec& out) {  //all of it
    if (v.k == LIST || v.k == FIXED) { ran.steps += L(v).size() / 8; const V keep = v; const size_t n = L(v).size(); for (size_t i = 0; i < n; i++) { out.push_back(L(keep)[i]); } return true; }
    const V it = Iterate(v);
    if (Bad()) { return false; }
    for (V x; Next(it, x);) { out.push_back(x); }
    return !Bad();
  }

  /******************** WHAT TWO COME TO ***********************/
  static std::pair<const char*, const char*> BinRole(int op) {
    switch (op) {
      case B_ADD: return {"add", "added"}; case B_SUB: return {"take", "taken"}; case B_MUL: return {"times", "timesed"}; case B_DIV: return {"over", "overed"};
      case B_FLOOR: return {"down", "downed"}; case B_MOD: return {"left", "lefted"}; case B_POW: return {"power", "powered"}; case B_MATMUL: return {"matrix", ""};
      case B_AND: return {"and", ""}; case B_OR: return {"or", ""}; case B_XOR: return {"xor", ""};
      case B_LT: return {"less", "more"}; case B_GT: return {"more", "less"}; case B_LE: return {"at most", "at least"}; case B_GE: return {"at least", "at most"};
      default: return {"", ""};
    }
  }
  V Two(int op, const V& a, const V& b) {
    if (op == B_LADD) {
      if (a.Num() && b.Num()) { return V::Dec(Num(a) + Num(b)); }
      const V x = Plain(a), y = Plain(b);
      if (Bad()) { return V(); }
      if (x.k != TEXT && y.k != TEXT) { return V::Dec(ToNum(x) + ToNum(y)); }
      return Join(Str(x), Str(y));
    }
    if (op > B_LADD) { return Loose(op, a, b); }
    if (op == B_EQ || op == B_NE) {
      if (op == B_NE && a.k == THING) { if (V m; Own(a, "unequal", m)) { Args x; x.a.push_back(b); return CallWith(m, x); } }
      const bool e = Equal(a, b);
      return Bad() ? V() : V::Of(e == (op == B_EQ));
    }
    if (op == B_SAME || op == B_NSAME) { return V::Of((a.k == b.k && (a.k == TEXT ? S(a) == S(b) : a.k == DECIMAL ? a.d == b.d : a.Held() ? a.o == b.o || (a.k == FIXED && L(a).empty() && L(b).empty()) : a.i == b.i || a.k == NOTHING)) == (op == B_SAME)); }
    if (op == B_IN || op == B_NIN) { const bool h = Has(b, a); return Bad() ? V() : V::Of(h == (op == B_IN)); }
    if (a.Num() && b.Num()) { return Numbers(op, a, b); }
    if (a.k == THING || b.k == THING) {
      const auto [r, back] = BinRole(op);
      if (V m; a.k == THING && Own(a, r, m)) { Args x; x.a.push_back(b); return CallWith(m, x); }
      if (V m; b.k == THING && Own(b, back, m)) { Args x; x.a.push_back(a); return CallWith(m, x); }
    }
    if (op == B_ADD) {
      if (a.k == TEXT && b.k == TEXT) { return Join(a, b); }
      if (a.k == b.k && (a.k == LIST || a.k == FIXED)) { if (!Room((L(a).size() + L(b).size()) * 16.0)) { return V(); } V o = NewList(a.k); L(o) = L(a); L(o).insert(L(o).end(), L(b).begin(), L(b).end()); return o; }
      if (a.k == TEXT || a.k == LIST || a.k == FIXED) { return Wrong("no joining", {KindName(a), KindName(b)}); }
    }
    if (op == B_MUL) {
      const bool back = b.k == TEXT || b.k == LIST || b.k == FIXED;
      const V &s = back ? b : a, &n = back ? a : b;
      if (s.k == TEXT || s.k == LIST || s.k == FIXED) {
        if (n.k != WHOLE && n.k != TRUTH && n.k != BIG) { return Wrong("no repeating", {KindName(n)}); }
        const double c = std::max(0.0, Num(n));
        if (s.k == TEXT) { if (!Room(c * S(s).size())) { return V(); } std::string o; o.reserve(size_t(c * S(s).size())); for (int64_t i = 0; i < c && !S(s).empty(); i++) { o += S(s); } return NewText(std::move(o)); }
        if (!Room(c * L(s).size() * 16)) { return V(); }
        V o = NewList(s.k);
        L(o).reserve(size_t(c * L(s).size()));
        for (int64_t i = 0; i < c && !L(s).empty(); i++) { L(o).insert(L(o).end(), L(s).begin(), L(s).end()); }
        return o;
      }
    }
    if (op == B_MOD && a.k == TEXT) { return Form(S(a), b); }
    if ((a.k == VIEW && (b.k == VIEW || b.k == SET)) || (a.k == SET && b.k == VIEW)) { auto set = [&](const V& v) { if (v.k == SET) { return v; } V s = NewMap(SET, false); for (const V& x : L(Seen(v))) { if (Hashable(x)) { M(s).Put(x, V()); } } return s; }; const V x = set(a), y = set(b); return Bad() ? V() : Two(op, x, y); }
    if (a.k == SET && b.k == SET) {
      Table &x = M(a), &y = M(b);
      if (op == B_AND || op == B_OR || op == B_SUB || op == B_XOR) {
        V o = NewMap(SET, false);
        for (int i : SetOrder(x)) { const V& k = x.rows[i].key; if (op == B_OR || (y.Get(k) != nullptr) == (op == B_AND)) { M(o).Put(k, V()); } }
        if (op == B_OR || op == B_XOR) { for (int i : SetOrder(y)) { const V& k = y.rows[i].key; if (op == B_OR || !x.Get(k)) { M(o).Put(k, V()); } } }
        ran.steps += (x.count + y.count) / 4;
        return o;
      }
      if (op >= B_LT && op <= B_GE) {
        const Table &s = op == B_LT || op == B_LE ? x : y, &l = &s == &x ? y : x;
        const bool in = std::ranges::all_of(s.rows, [&](const auto& r) { return r.key.k == UNSET || l.Find(r.key, r.h) >= 0; });
        return V::Of(in && (op == B_LE || op == B_GE || s.count < l.count));
      }
    }
    if (op == B_OR && a.k == MAP && b.k == MAP) { V o = NewMap(MAP, false); for (const V* m : {&a, &b}) { for (const auto& r : M(*m).rows) { if (r.key.k != UNSET) { M(o).Put(r.key, r.val); } } } return o; }
    if (op >= B_LT && op <= B_GE) {
      int c = 0;
      if (Order(a, b, c)) { return V::Of(op == B_LT ? c < 0 : op == B_GT ? c > 0 && c != 2 : op == B_LE ? c <= 0 : c >= 0 && c != 2); }
      return Bad() ? V() : Wrong("no order", {BINNAMES[op], KindName(a), KindName(b)});
    }
    return Wrong("don't go together", {BINNAMES[op], KindName(a), KindName(b)});
  }
  //-1, 0 or 1 (2: a nan); false if they have no order
  bool Order(const V& a, const V& b, int& c) {
    if (a.Num() && b.Num()) { c = CmpNum(a, b); return true; }
    if (a.k == TEXT && b.k == TEXT) { c = S(a).compare(S(b)); c = c < 0 ? -1 : c > 0; return true; }
    if (a.k == b.k && (a.k == LIST || a.k == FIXED)) {
      if (++within > 900) { within--; Wrong("too deep", {" in comparison"}); return false; }
      bool ok = true, found = false;
      for (size_t i = 0; i < L(a).size() && i < L(b).size() && !found; i++) {
        const V x = L(a)[i], y = L(b)[i];
        if (Equal(x, y)) { continue; }
        found = true;
        const V r = Bad() ? V() : Two(B_LT, x, y);
        ok = !Bad();
        c = ok && Truth(r) ? -1 : 1;
      }
      if (!found) { c = L(a).size() < L(b).size() ? -1 : L(a).size() > L(b).size(); }
      within--;
      return ok && !Bad();
    }
    return false;
  }
  bool Less(const V& a, const V& b) { if (a.k == WHOLE && b.k == WHOLE) { return a.i < b.i; } const V r = Two(B_LT, a, b); return !Bad() && Truth(r); }
  V Join(const V& a, const V& b) { if (!Room(double(S(a).size()) + S(b).size())) { return V(); } std::string s; s.reserve(S(a).size() + S(b).size()); s = S(a); if (!S(b).empty() && (unsigned char)S(b)[0] == 0xED && !s.empty()) { size_t i = 0; PutLetter(s, LetterAt(S(b), i)); s += S(b).substr(i); } else { s += S(b); } return NewText(std::move(s)); }
  bool Has(const V& in, const V& x) {
    if (in.k == TEXT) { if (x.k != TEXT) { Wrong("no such in a text", {KindName(x)}); return false; } return S(in).find(S(x)) != std::string::npos; }
    if (in.k == MAP || in.k == SET) { return Hashable(x) && M(in).Get(x); }
    if (in.k == VIEW) { const View& w = *static_cast<View*>(in.o); if (w.what == View::KEYS) { return Has(w.of, x); } return Has(Seen(in), x); }
    if (in.k == RANGE && (x.k == WHOLE || x.k == TRUTH)) { const Range& r = *static_cast<Range*>(in.o); return (r.by > 0 ? x.i >= r.a && x.i < r.b : x.i <= r.a && x.i > r.b) && (x.i - r.a) % r.by == 0; }
    if (V m; Own(in, "has", m)) { Args a; a.a.push_back(x); const V r = CallWith(m, a); return !Bad() && Truth(r); }
    if (in.k == LIST || in.k == FIXED) { for (size_t i = 0; i < L(in).size() && Tick(); i++) { const V y = L(in)[i]; if ((y.k == x.k && y.Held() && y.o == x.o) || Equal(y, x)) { return true; } } return false; }
    const V it = Iterate(in);
    for (V y; !Bad() && Next(it, y);) { if (Equal(y, x)) { return true; } }
    return false;
  }
  V Numbers(int op, const V& a, const V& b) {
    if (op >= B_LT && op <= B_GE) { const int c = CmpNum(a, b); return V::Of(c != 2 && (op == B_LT ? c < 0 : op == B_GT ? c > 0 : op == B_LE ? c <= 0 : c >= 0)); }
    if (a.k == DECIMAL || b.k == DECIMAL) {
      const double x = Num(a), y = Num(b);
      if ((a.k == BIG && std::isinf(x)) || (b.k == BIG && std::isinf(y))) { return Wrong("too large for a decimal"); }
      switch (op) {
        case B_ADD: return V::Dec(x + y);
        case B_SUB: return V::Dec(x - y);
        case B_MUL: return V::Dec(x * y);
        case B_DIV: return y == 0 ? Wrong("divided by zero") : V::Dec(x / y);
        case B_FLOOR: case B_MOD: {
          if (y == 0) { return Wrong(op == B_MOD ? "remainder of dividing by zero" : "divided down by zero"); }
          double m = std::fmod(x, y), q = (x - m) / y;
          if (m != 0) { if ((y < 0) != (m < 0)) { m += y; q -= 1; } } else { m = std::copysign(0.0, y); }
          if (op == B_MOD) { return V::Dec(m); }
          double f = std::floor(q);
          if (q - f > 0.5) { f += 1; }
          return V::Dec(q != 0 ? f : std::copysign(0.0, x / y));
        }
        case B_POW: {
          if (x == 0 && y < 0) { return Wrong("zero to a power below"); }
          if (x < 0 && std::isfinite(x) && std::isfinite(y) && y != std::floor(y)) { return Stop("a number below zero to a power that isn't whole isn't one it can hold"); }
          const double r = std::pow(x, y);
          return std::isinf(r) && std::isfinite(x) && std::isfinite(y) ? Wrong("too large") : V::Dec(r);
        }
        default: return Wrong("don't go together", {BINNAMES[op], KindName(a), KindName(b)});
      }
    }
    if (a.k != BIG && b.k != BIG) {
      const int64_t x = a.i, y = b.i;
      int64_t r;
      switch (op) {
        case B_ADD: if (!__builtin_add_overflow(x, y, &r)) { return V::Int(r); } break;
        case B_SUB: if (!__builtin_sub_overflow(x, y, &r)) { return V::Int(r); } break;
        case B_MUL: if (!__builtin_mul_overflow(x, y, &r)) { return V::Int(r); } break;
        case B_FLOOR: case B_MOD:
          if (!y) { return Wrong(op == B_MOD ? "remainder of dividing by zero" : "divided down by zero"); }
          if (y == -1) { if (op == B_MOD) { return V::Int(0); } if (x != INT64_MIN) { return V::Int(-x); } break; }
          { int64_t q = x / y, m = x % y; if (m && (m < 0) != (y < 0)) { q--; m += y; } return V::Int(op == B_MOD ? m : q); }
        case B_DIV: if (!y) { return Wrong("divided by zero"); } if (std::abs(double(x)) < 9e15 && std::abs(double(y)) < 9e15) { return V::Dec(double(x) / double(y)); } break;
        case B_AND: r = x & y; return a.k == TRUTH && b.k == TRUTH ? V::Of(r) : V::Int(r);
        case B_OR: r = x | y; return a.k == TRUTH && b.k == TRUTH ? V::Of(r) : V::Int(r);
        case B_XOR: r = x ^ y; return a.k == TRUTH && b.k == TRUTH ? V::Of(r) : V::Int(r);
        case B_SHR: if (y >= 0) { return V::Int(y > 63 ? (x < 0 ? -1 : 0) : x >> y); } break;
        default: break;
      }
    }
    const Big x = B(a), y = B(b);
    ran.steps += (x.d.size() + y.d.size()) / 4;
    Big q, m;
    switch (op) {
      case B_ADD: return NewBig(Big::Add(x, y));
      case B_SUB: return NewBig(Big::Sub(x, y));
      case B_MUL: if (!Room(x.d.size() * 4.0 + y.d.size() * 4)) { return V(); } ran.steps += uint64_t(x.d.size()) * y.d.size() / 8; return NewBig(Big::Mul(x, y));
      case B_FLOOR: case B_MOD:
        if (y.Zero()) { return Wrong(op == B_MOD ? "remainder of dividing by zero" : "divided down by zero"); }
        ran.steps += uint64_t(x.d.size()) * y.d.size() / 8;
        Big::DivDown(x, y, q, m);
        return NewBig(op == B_MOD ? m : q);
      case B_DIV: { if (y.Zero()) { return Wrong("divided by zero"); } const double r = Big::Ratio(x, y); return std::isinf(r) ? Wrong("too large a quotient") : V::Dec(r); }
      case B_POW: {
        if (y.neg) { return Numbers(op, V::Dec(Num(a)), V::Dec(Num(b))); }
        int64_t n = 0;
        const size_t bits = x.Bits();
        if (bits > 1 && (!y.Fits(n) || !Room(double(bits) * n / 8))) { return Stop("it needs more memory than it's given"); }
        if (bits <= 1) { return y.Zero() ? V::Int(1) : x.Zero() ? V::Int(0) : V::Int(x.neg && (y.d[0] & 1) ? -1 : 1); }
        ran.steps += uint64_t(double(bits) * n / 64 * bits * n / 64 / 8);
        if (!Tick()) { return V(); }
        return NewBig(Big::Power(x, n));
      }
      case B_AND: return NewBig(Big::Bitwise(x, y, [](uint32_t p, uint32_t q) { return p & q; }));
      case B_OR: return NewBig(Big::Bitwise(x, y, [](uint32_t p, uint32_t q) { return p | q; }));
      case B_XOR: return NewBig(Big::Bitwise(x, y, [](uint32_t p, uint32_t q) { return p ^ q; }));
      case B_SHL: case B_SHR: {
        int64_t n = 0;
        if (y.neg) { return Wrong("moved by less than none"); }
        if (!y.Fits(n)) { return op == B_SHR ? V::Int(x.neg ? -1 : 0) : Stop("it needs more memory than it's given"); }
        if (op == B_SHR) { return NewBig(Big::Down(x, n)); }
        if (!x.Zero() && !Room(n / 8.0)) { return V(); }
        return NewBig(Big::Up(x, x.Zero() ? 0 : n));
      }
      default: return Wrong("don't go together", {BINNAMES[op], KindName(a), KindName(b)});
    }
  }
  V Loose(int op, const V& a, const V& b) {
    switch (op) {
      case B_LEQ: return V::Of(Strict(a, b));
      case B_LNE: return V::Of(!Strict(a, b));
      case B_LLIKE: return V::Of(Like(a, b));
      case B_LUNLIKE: return V::Of(!Like(a, b));
      case B_LIN: {
        if (b.k == LIST) { const double d = ToNum(a); return V::Of(d >= 0 && d == std::floor(d) && d < L(b).size()); }
        if (b.k == THING) { return V::Of(TH(b).members->Get(Str(a)) || InKind(TH(b).kind, Str(a)).k != UNSET); }
        if (b.k == MAP) { return V::Of(M(b).style == Table::OBJECT && M(b).Get(Str(a))); }
        return Wrong("no names in it", {Str_(a), Str_(b)});
      }
      case B_LLT: case B_LGT: case B_LLE: case B_LGE: {
        const V x = Plain(a), y = Plain(b);
        if (Bad()) { return V(); }
        if (x.k == TEXT && y.k == TEXT) { int c = S(x).compare(S(y)); if (names.units && !(static_cast<Text*>(x.o)->ascii && static_cast<Text*>(y.o)->ascii)) { const auto p = Letters(S(x), true), q = Letters(S(y), true); c = p < q ? -1 : p > q; } return V::Of(op == B_LLT ? c < 0 : op == B_LGT ? c > 0 : op == B_LLE ? c <= 0 : c >= 0); }
        const double p = ToNum(x), q = ToNum(y);
        return V::Of(op == B_LLT ? p < q : op == B_LGT ? p > q : op == B_LLE ? p <= q : p >= q);
      }
      case B_LAND: return V::Dec(To32(a) & To32(b));
      case B_LOR: return V::Dec(To32(a) | To32(b));
      case B_LXOR: return V::Dec(To32(a) ^ To32(b));
      case B_LSHL: return V::Dec(int32_t(uint32_t(To32(a)) << (To32(b) & 31)));
      case B_LSHR: return V::Dec(To32(a) >> (To32(b) & 31));
      case B_LUSHR: return V::Dec(uint32_t(To32(a)) >> (To32(b) & 31));
      default: break;
    }
    const double x = ToNum(a), y = ToNum(b);
    if (Bad()) { return V(); }
    switch (op) {
      case B_LSUB: return V::Dec(x - y);
      case B_LMUL: return V::Dec(x * y);
      case B_LDIV: return V::Dec(x / y);
      case B_LMOD: return V::Dec(std::fmod(x, y));
      case B_LPOW: return V::Dec(std::isnan(y) || (std::fabs(x) == 1 && std::isinf(y)) ? NAN : std::pow(x, y));
      default: return V();
    }
  }
  V One(int op, const V& a) {
    switch (op) {
      case U_LNEG: return V::Dec(-ToNum(a));
      case U_LPOS: return V::Dec(ToNum(a));
      case U_LFLIP: return V::Dec(~To32(a));
      default: break;
    }
    if (a.k == THING) { if (V m; Own(a, op == U_NEG ? "negative" : op == U_POS ? "positive" : "flipped", m)) { Args x; return CallWith(m, x); } }
    if (!a.Num() || (op == U_FLIP && a.k == DECIMAL)) { return Wrong("not for one", {op == U_NEG ? "-" : op == U_POS ? "+" : "~", KindName(a)}); }
    if (a.k == DECIMAL) { return op == U_NEG ? V::Dec(-a.d) : a; }
    if (op == U_POS) { return a.k == TRUTH ? V::Int(a.i) : a; }
    if (a.k != BIG && a.i != INT64_MIN) { return V::Int(op == U_NEG ? -a.i : ~a.i); }
    return NewBig(op == U_NEG ? Big::Neg(B(a)) : Big::Sub(Big::Neg(B(a)), Big(1)));
  }

  /******************** FORMS ***********************/
  static std::string Commas(std::string s, char c, int every = 3) {  //1234567.5 => 1,234,567.5
    size_t b = 0;
    while (b < s.size() && !std::isalnum((unsigned char)s[b])) { b++; }
    size_t e = b;
    while (e < s.size() && std::isalnum((unsigned char)s[e]) && !(every == 3 && s[e] == 'e')) { e++; }
    for (size_t i = e; i > b + every;) { i -= every; s.insert(i, 1, c); }
    return s;
  }
  //v by a form: [[fill]align][sign][#][0][width][,][.digits][what]
  V Formed(const V& v, const std::string& f) {
    if (v.k == THING) { if (V m; Own(v, "formed", m)) { Args a; a.a.push_back(NewText(f)); return CallWith(m, a); } }
    if (f.empty()) { return Str(v); }
    const auto w = Letters(f, false);
    size_t i = 0;
    uint32_t fill = ' ';
    char align = 0, sign = '-', sep = 0, type = 0;
    bool alt = false;
    auto isalign = [](uint32_t c) { return c == '<' || c == '>' || c == '^' || c == '='; };
    if (w.size() > 1 && isalign(w[1])) { fill = w[0]; align = w[1]; i = 2; } else if (isalign(w[0])) { align = w[0]; i = 1; }
    if (i < w.size() && (w[i] == '+' || w[i] == '-' || w[i] == ' ')) { sign = w[i++]; }
    if (i < w.size() && w[i] == '#') { alt = true; i++; }
    if (i < w.size() && w[i] == '0') { if (!align) { fill = '0'; align = '='; } i++; }
    long wide = 0, prec = -1;
    while (i < w.size() && w[i] >= '0' && w[i] <= '9' && wide < 100000000) { wide = wide * 10 + w[i++] - '0'; }
    if (i < w.size() && (w[i] == ',' || w[i] == '_')) { sep = w[i++]; }
    if (i < w.size() && w[i] == '.') { prec = 0; i++; if (i >= w.size() || w[i] < '0' || w[i] > '9') { return Wrong("no digits in the form"); } while (i < w.size() && w[i] >= '0' && w[i] <= '9' && prec < 100000) { prec = prec * 10 + w[i++] - '0'; } }
    if (i < w.size()) { type = char(w[i++]); }
    if (i < w.size()) { return Wrong("no such form", {f, KindName(v)}); }
    if (!Room(wide + std::max(0L, prec) + 400)) { return V(); }
    std::string s, before;
    const bool text = !v.Num() || (v.k == TRUTH && !type);
    if (text) {
      if (type && type != 's') { return Wrong("no form for it", {std::string(1, type), KindName(v)}); }
      if (v.k != TEXT && v.k != TRUTH) { return Wrong("no form of its own", {KindName(v)}); }
      if (v.k == TEXT && align == '=') { if (fill == '0') { align = '<'; } else { return Wrong("no = for a text"); } }
      s = Str_(v);
      if (prec >= 0) { const auto l = Letters(s, false); s = Joined(l, 0, std::min<size_t>(l.size(), prec)); }
    } else {
      bool neg = false;
      if (v.k == DECIMAL || (type && std::strchr("eEfFgG%", type))) {
        if (type && !std::strchr("eEfFgG%", type)) { return Wrong("no form for it", {std::string(1, type), KindName(v)}); }
        double d = Num(v);
        if (std::isinf(d) && v.k == BIG) { return Wrong("too large for a decimal"); }
        neg = std::signbit(d);
        d = std::fabs(d);
        if (std::isnan(d)) { neg = false; }
        if (type == '%') { d *= 100; }
        std::string x(420 + std::max(prec, 6L), 0);
        const char t = type == '%' ? 'f' : !type ? 'g' : type;
        const char form[] = {'%', alt ? '#' : '.', alt ? '.' : '*', alt ? '*' : t, alt ? t : 0, 0};
        if (!type && prec < 0) { s = DecStr(d, false); }
        else {
          x.resize(std::snprintf(x.data(), x.size(), form, int(prec < 0 ? 6 : !prec && (t == 'g' || t == 'G') ? 1 : prec), d));
          s = x;
          if (!type && s.find_first_of(".en") == std::string::npos) { s += ".0"; }
        }
        if (type == '%') { s += "%"; }
      } else {
        if (prec >= 0) { return Wrong("no digits for a whole number"); }
        const Big b = B(v);
        neg = b.neg;
        if (type == 'c') { std::string o; PutLetter(o, b.d.empty() ? 0 : b.d[0]); s = o; neg = false; if (!align) { align = '<'; } }
        else {
          const int base = type == 'x' || type == 'X' ? 16 : type == 'b' ? 2 : type == 'o' ? 8 : 10;
          if (type && !std::strchr("dnxXbo", type)) { return Wrong("no form for it", {std::string(1, type), KindName(v)}); }
          s = b.Abs().Str(base);
          if (alt && base != 10) { before = std::string("0") + type; }
          if (type == 'X') { for (char& c : s) { c = std::toupper((unsigned char)c); } }
          if (sep && base != 10) { s = Commas(s, sep, 4); sep = 0; }
        }
      }
      if (sep) { s = Commas(s, sep); }
      before = (neg ? "-" : sign == '+' ? "+" : sign == ' ' ? " " : "") + before;
      if (sep && align == '=' && fill == '0') { while (long(before.size() + s.size()) < wide) { s = "0" + s; std::erase(s, sep); s = Commas(s, sep); } }
    }
    const long n = Letters(before + s, false).size(), pad = std::max(0L, wide - n);
    if (!align) { align = text ? '<' : '>'; }
    std::string a, b;
    const long left = align == '>' || align == '=' ? pad : align == '^' ? pad / 2 : 0;
    for (long k = 0; k < left; k++) { PutLetter(a, fill); }
    for (long k = left; k < pad; k++) { PutLetter(b, fill); }
    return NewText(align == '=' ? before + a + s : a + before + s + b);
  }
  //"%5.2f of %s" % (x, y)
  V Form(const std::string& f, const V& of) {
    std::string o;
    size_t n = 0;
    const bool many = of.k == FIXED, map = of.k == MAP;
    auto next = [&](V& v) { if (many ? n >= L(of).size() : n > 0) { Wrong("too few for the form"); return false; } v = many ? V(L(of)[n]) : of; n++; return true; };
    for (size_t i = 0; i < f.size(); i++) {
      if (f[i] != '%') { o += f[i]; continue; }
      if (++i >= f.size()) { return Wrong("half a form"); }
      if (f[i] == '%') { o += '%'; continue; }
      V v;
      bool got = false;
      if (f[i] == '(' && map) { const size_t e = f.find(')', i); if (e == std::string::npos) { return Wrong("half a form"); } v = Item(of, NewText(f.substr(i + 1, e - i - 1))); if (Bad()) { return V(); } got = true; i = e + 1; }
      bool minus = false, zero = false, plus = false, space = false, alt = false;
      for (; i < f.size() && std::strchr("-0+ #", f[i]); i++) { minus |= f[i] == '-'; zero |= f[i] == '0'; plus |= f[i] == '+'; space |= f[i] == ' '; alt |= f[i] == '#'; }
      std::string wide, prec;
      if (i < f.size() && f[i] == '*') { V w; if (!next(w)) { return V(); } wide = Str_(w); if (wide.starts_with("-")) { minus = true; wide = wide.substr(1); } i++; }
      while (i < f.size() && std::isdigit((unsigned char)f[i])) { wide += f[i++]; }
      if (i < f.size() && f[i] == '.') { i++; prec = "."; while (i < f.size() && std::isdigit((unsigned char)f[i])) { prec += f[i++]; } if (prec == ".") { prec = ".0"; } }
      if (i >= f.size()) { return Wrong("half a form"); }
      char t = f[i];
      if (!got && !next(v)) { return V(); }
      if (t == 's' || t == 'r') { v = t == 's' ? Str(v) : NewText(Shown(v)); if (Bad()) { return V(); } t = 's'; zero = false; }
      else if (t == 'c') { if (v.k == TEXT) { t = 's'; } }
      else {
        if (!v.Num()) { return Wrong("a number for the form", {std::string(1, t), KindName(v)}); }
        if (std::strchr("diu", t)) { if (v.k == DECIMAL) { if (!std::isfinite(v.d)) { return Wrong("no whole of it", {DecStr(v.d, false)}); } v = NewBig(Big::From(std::trunc(v.d))); } t = 'd'; if (v.k == TRUTH) { v = V::Int(v.i); } }
        else if (!std::strchr("xXoeEfFgG", t)) { return Wrong("no such letter in a form", {std::string(1, t)}); }
      }
      if (t == 'd') { prec = ""; }
      const V s = Formed(v, std::string(minus ? "<" : zero ? "" : ">") + (plus && t != 's' ? "+" : space && t != 's' ? " " : "") + (alt && t != 's' ? "#" : "") + (zero && !minus ? "0" : "") + wide + prec + t);
      if (Bad()) { return V(); }
      o += S(s);
    }
    if (many ? n < L(of).size() : n == 0 && !map && of.k != LIST) { return Wrong("too many for the form"); }
    return NewText(o);
  }

  /******************** CALLING ***********************/
  std::string FnName(const Func& f) const { return (f.home.k == KIND && !names.lenient ? KD(f.home).name + "." : "") + f.p->name; }
  //A frame for f, what it's given in its places. False when it can't take them
  bool Enter(const V& fn, const V& self, Vec&& a, const std::vector<std::pair<std::string, V>>& named, const V& made = V()) {
    Func& f = FN(fn);
    const Proto& p = *f.p;
    if (int(frames.size()) - nestedbase >= std::min(names.calls, lim.calls)) { Wrong("too deep", {""}); return false; }
    std::unique_ptr<Frame> fr;
    if (!spare.empty()) { fr = std::move(spare.back()); spare.pop_back(); } else { fr = std::make_unique<Frame>(); }
    fr->f = &f;
    fr->fn = fn;
    fr->self = p.own ? self : f.self;
    fr->made = made;
    fr->slots.resize(p.slots);
    const int n = p.params.size();
    std::vector<std::string> twice;
    bool byname = false;
    if (p.all >= 0) { V l = NewList(); L(l) = a; fr->slots[p.all] = l; }
    for (int i = 0; i < std::min<int>(p.ordered, a.size()); i++) { fr->slots[i] = std::move(a[i]); }
    if (p.rest >= 0) { V r = NewList(names.lenient ? LIST : FIXED); for (size_t i = p.ordered; i < a.size(); i++) { L(r).push_back(std::move(a[i])); } fr->slots[p.rest] = r; }
    else if (int(a.size()) > p.ordered && !names.lenient) { Many(f, a.size()); return false; }
    V rest;
    if (p.named >= 0) { rest = NewMap(MAP, false); fr->slots[p.named] = rest; }
    for (const auto& [k, v] : named) {
      const int i = std::ranges::find(p.params, k) - p.params.begin();
      if (i < n) { if (fr->slots[i].k != UNSET) { Wrong("given twice", {FnName(f), k}); return false; } fr->slots[i] = v; }
      else if (p.named >= 0) { M(rest).Put(NewText(k), v); }
      else { Wrong("no such parameter", {FnName(f), k}); return false; }
    }
    for (int i = 0; i < n; i++) {
      if (fr->slots[i].k != UNSET) { continue; }
      if (names.lenient) { fr->slots[i] = V::Make(UNDEFINED); }
      else if (const int d = std::ranges::find(p.spare, i) - p.spare.begin(); d < int(f.defaults.size())) { fr->slots[i] = f.defaults[d]; }
      else if (i >= p.ordered && twice.empty()) { byname = true; twice.push_back(p.params[i]); }
      else { twice.push_back(p.params[i]); }
    }
    if (!twice.empty() ) {
      std::string s;
      for (size_t i = 0; i < twice.size(); i++) { s += (!i ? "" : i + 1 < twice.size() ? ", " : twice.size() > 2 ? ", and " : " and ") + ("'" + twice[i] + "'"); }
      Wrong(byname ? "not all named" : "not all given", {FnName(f), std::to_string(twice.size()), twice.size() > 1 ? "s" : "", s});
      return false;
    }
    for (int c : p.cells) { Cell* x = new Cell; x->v = std::move(fr->slots[c]); fr->slots[c] = V(CELL, x); }
    if (p.gives) {
      Iter* it = new Iter;
      it->how = Iter::RUNNING;
      it->frame = std::move(fr);
      gave = V(ITER, it);
      return true;
    }
    frames.push_back(std::move(fr));
    return true;
  }
  void Many(const Func& f, size_t n) {
    const int most = f.p->ordered, least = most - std::ranges::count_if(f.p->spare, [&](int i) { return i < f.p->ordered; });
    Wrong("too many given", {FnName(f), least == most ? std::to_string(most) : "from " + std::to_string(least) + " to " + std::to_string(most), most == 1 ? "" : "s", std::to_string(n), n == 1 ? "was" : "were"});
  }
  std::vector<dyn::Seen> watched;  //by what WATCH says
  void Look(const V& v, dyn::Seen& s, int deep) {
    const uint32_t n = s.looked++;
    auto some = [&](size_t i) { return i < 400 || n < 4; };
    auto many = [&](size_t c) { s.count = std::max(s.count, int64_t(c)); s.least = s.least < 0 ? int64_t(c) : std::min(s.least, int64_t(c)); };
    auto in = [&](std::shared_ptr<dyn::Seen>& to, const V& x) { if (!to) { to = std::make_shared<dyn::Seen>(); } Look(x, *to, deep + 1); };
    const bool closer = deep < 5 && (n < 64 || n % 64 == 0);
    ran.steps++;
    switch (v.k) {
      case UNSET: case UNDEFINED: s.Add('u'); break;
      case NOTHING: s.Add('n'); break;
      case TRUTH: s.Add('t'); break;
      case WHOLE: s.Add('w'); s.most = std::max(s.most, std::fabs(double(v.i))); s.below |= v.i < 0; break;
      case BIG: s.Add('w'); s.most = std::max(s.most, std::fabs(B(v).Double())); s.below |= B(v).neg; break;
      case DECIMAL: {
        const bool whole = std::isfinite(v.d) && v.d == std::floor(v.d) && std::fabs(v.d) < 9007199254740992.0 && !(v.d == 0 && std::signbit(v.d));
        s.Add(names.decimals && whole ? 'w' : 'd');
        s.most = std::max(s.most, std::fabs(v.d)); s.below |= v.d < 0; s.parts |= !whole; s.whole |= whole;
        if (n < 4096 && !whole && std::isfinite(v.d)) {
          const std::string t = DecStr(v.d, true);
          const size_t p = t.find('.');
          s.places = std::max(s.places, t.find('e') != std::string::npos ? 99 : p == std::string::npos ? 0 : int(t.size() - p - 1));
          s.digits = std::max(s.digits, int(std::ranges::count_if(t.substr(0, t.find('e')), [](char c) { return c >= '0' && c <= '9'; }) - (t[t[0] == '-'] == '0')));
        }
        break;
      }
      case TEXT: s.Add('s'); many(S(v).size()); break;
      case LIST: case FIXED: s.Add(v.k == LIST ? 'l' : 'x'); many(L(v).size()); if (closer) { for (size_t i = 0; i < L(v).size() && some(i); i++) { in(s.of, L(v)[i]); } } break;
      case MAP: case SET:
        s.Add(v.k == SET ? 'e' : M(v).style == Table::OBJECT ? 'j' : 'm');
        many(M(v).count);
        if (closer) { for (size_t i = 0; i < M(v).rows.size() && some(i); i++) { if (M(v).rows[i].key.k == UNSET) { continue; } in(v.k == SET ? s.of : s.keys, M(v).rows[i].key); if (v.k == MAP) { in(s.of, M(v).rows[i].val); } } }
        break;
      case RANGE: s.Add('g'); many(static_cast<Range*>(v.o)->Count()); break;
      case THING: s.Add(IsError(v) ? 'r' : 'o'); s.name = KD(TH(v).kind).name; break;
      case KIND: s.Add('k'); break;
      case FUNC: case NATIVE: case BOUND: s.Add('f'); break;
      default: s.Add('i'); break;
    }
  }
  V gave;           //what a call that needs no frame came to
  int nestedbase = 0;
  //Starts a call: a frame of its own, or done at once (gave). what: how it was named, for what's said when it's no function
  bool Start(const V& f, const V& self, Vec&& a, const std::vector<std::pair<std::string, V>>& named, const std::string& what, bool make = false) {
    gave = V();
    if (f.k == FUNC) {
      if (make) {
        if (!FN(f).p->plain) { Wrong("no maker", {what}); return false; }
        V t(THING, new Thing);  //PROBLEM: what's put on a function's prototype isn't had
        if (!FN(f).home.Held()) { Kind* k = new Kind; k->name = FN(f).p->name; FN(f).home = V(KIND, k); }
        TH(t).kind = FN(f).home;
        return Enter(f, t, std::move(a), named, t);
      }
      return Enter(f, self, std::move(a), named);
    }
    if (f.k == BOUND) { const Bound& b = *static_cast<Bound*>(f.o); if (b.f.k == FUNC && !names.lenient) { a.insert(a.begin(), b.self); } a.insert(a.begin(), b.first.begin(), b.first.end()); return Start(V(b.f), V(b.self), std::move(a), named, what); }
    if (f.k == NATIVE) { Args x; x.self = self; x.a = std::move(a); x.named = named; const NativeFn& n = *static_cast<NativeFn*>(f.o); if (n.loose) { if (x.a.empty()) { Wrong("too few given", {n.name}); return false; } x.self = x.a[0]; x.a.erase(x.a.begin()); if (KindFor(x.self).k != KIND || KName(x.self) != n.name.substr(0, n.name.find('\n'))) { Wrong("not for one", {n.name.substr(n.name.find('\n') + 1), KindName(x.self)}); return false; } } gave = Do(n.f, x, n.name); return !Bad(); }
    if (f.k == KIND) {
      if (names.lenient && !make && KD(f).make.k == UNSET && !KD(f).error) { Wrong("made without new", {KD(f).name}); return false; }
      return Make(f, f, V(), std::move(a), named);
    }
    if (V m; Own(f, "call", m)) { return Start(m, V(), std::move(a), named, what); }
    Wrong("not a function", {names.lenient ? what : KindName(f)});
    return false;
  }
  //A thing of kind k, by the maker of the kind at or above from. t: already made, by what's below
  bool Make(const V& k, V from, V t, Vec&& a, const std::vector<std::pair<std::string, V>>& named) {
    const V word = NewText(R("start"));
    for (V x = from; x.k == KIND; x = V(KD(x).above)) {
      if (V* m = KD(x).members->Get(word)) {
        if (t.k == UNSET) { t = V(THING, new Thing); TH(t).kind = k; if (IsError(t) && !names.lenient) { V g = NewList(FIXED); L(g) = a; SetField(t, "args", g); } }
        const V f = *m;
        if (!names.lenient) { a.insert(a.begin(), t); }
        return Enter(f, t, std::move(a), named, t);
      }
      if (KD(x).error) { const V e = MakeError(k, a); if (t.k == UNSET) { t = e; } else { for (const auto& r : TH(e).members->rows) { TH(t).members->Put(r.key, r.val); } } gave = t; return !Bad(); }
      if (KD(x).make.k == NATIVE) { if (x.o != k.o) { Stop("a kind of the program's own under " + KD(x).name + " isn't something I can do yet"); return false; } Args g; g.a = std::move(a); g.named = named; gave = Do(static_cast<NativeFn*>(KD(x).make.o)->f, g, KD(x).name); return !Bad(); }  //PROBLEM: a kind of the program's under list or int is only that
      if (KD(x).above.k != KIND || (!names.lenient && KD(x).above.o == Base().o)) { break; }
    }
    if (t.k == UNSET) { t = V(THING, new Thing); TH(t).kind = k; }
    if (!a.empty() && !names.lenient) { Wrong("nothing to give it", {KD(k).name}); return false; }
    gave = t;
    return true;
  }
  V Base() const { auto it = kindat.find("object"); return it == kindat.end() ? V() : it->second; }  //what every kind is under, where there's one
  V CallWith(const V& f, Args& a) {
    if (Bad()) { return V(); }
    if (nested > 1500) { return Wrong("too deep", {""}); }
    const V keep = f;
    const size_t n = frames.size();
    nested++;
    V r;
    if (Start(keep, a.self, std::move(a.a), a.named, "it")) { r = frames.size() > n ? Run(n) : gave; }
    nested--;
    return Bad() ? V() : r;
  }
  V Do(Native n, Args& a, const std::string& name) {
    if (!names.heeds.empty() && !a.a.empty()) { for (const auto& [d, most] : names.heeds) { if (int(a.a.size()) > most) { if (const auto it = does.find(d); it != does.end() && &it->second == n) { a.a.resize(most); } } } }
    a.n = a.a.size();
    if (names.lenient) { while (int(a.a.size()) < n->hi) { a.a.push_back(V::Make(UNDEFINED)); } }
    else {
      const int c = a.a.size();
      if (c < n->lo) { return Wrong("too few given", {name}); }
      if (n->hi >= 0 && c > n->hi) { return Wrong("more given", {name, std::to_string(n->hi), std::to_string(c)}); }
      for (const auto& [k, v] : a.named) { if (n->named[0] != '*' && (" " + std::string(n->named) + " ").find(" " + k + " ") == std::string::npos) { return Wrong("no such parameter", {name, k}); } }
    }
    V r = n->f(*this, a);
    return Bad() ? V() : r;
  }
  V Call(const V& f, std::initializer_list<V> with) { Args a; for (const V& v : with) { a.a.push_back(v); } return CallWith(f, a); }

  bool Tick() {
    if (++ran.steps > lim.steps) { Stop("still going after " + std::to_string(lim.steps) + " steps"); return false; }
    return fault.empty();
  }
  void Print(const std::string& s) { if (ran.out.size() + s.size() > lim.printed) { ran.out += s.substr(0, lim.printed - ran.out.size()); Stop("it printed more than " + std::to_string(lim.printed) + " bytes"); return; } ran.out += s; }

  /******************** RUNNING ***********************/
  std::string Called() const { const Frame& f = *frames.back(); auto it = f.f->p->said.find(f.pc - 1); return it == f.f->p->said.end() ? "(intermediate value)" : it->second; }
  bool yielded = false;
  std::unique_ptr<Frame> resting;
  void Leave() { std::unique_ptr<Frame> f = std::move(frames.back()); frames.pop_back(); f->Reset(); if (spare.size() < 64) { spare.push_back(std::move(f)); } }
  //Runs the frame at place base till it gives back
  V Run(size_t base);
  mach::Ran Go() {
    const int64_t was = MOST, had = LIVE;
    MOST = LIVE + std::max<int64_t>(lim.memory, 1 << 20);
    try {
      Begin();
      Func* f = new Func;
      f->p = &code.fns[0];
      const V main(FUNC, f);
      f->self = names.lenient ? NewMap(MAP, true, Table::OBJECT) : V::Make(NOTHING);
      if (Enter(main, f->self, {}, {})) { Run(0); }
    } catch (const std::bad_alloc&) { fault = "it needs more memory than the " + std::to_string(lim.memory >> 20) + " MB it's given"; thrown = V(); }
    if (thrown.k != UNSET) { const V e = thrown; const mach::Ran at = ran; thrown = V(); MOST = INT64_MAX; showing.clear(); ran.err = ErrorText(e); ran.in = at.in; ran.at = at.at; }
    if (!fault.empty()) { ran.err = fault; }
    ran.ok = ran.err.empty();
    MOST = INT64_MAX;
    frames.clear();
    spare.clear();
    resting.reset();
    thrown = gave = V();
    consts.clear(); words.clear(); known.clear(); propat.clear(); methodat.clear(); kinds.clear(); kindat.clear(); natives.clear();
    std::vector<Obj*> all;  //what only holds itself
    for (Obj* o = ALL; o; o = o->after) { o->refs++; all.push_back(o); }
    for (Obj* o : all) { o->Clear(); }
    for (Obj* o : all) { Release(o); }
    (void)had;
    MOST = was;
    return ran;
  }
};

inline V VM::Run(size_t base) {
  for (;;) {
    if (Bad()) {  //to who catches it
      while (frames.size() > base) {
        Frame& f = *frames.back();
        if (fault.empty() && !f.tries.empty()) {
          const Try t = f.tries.back();
          f.tries.pop_back();
          f.stack.resize(t.height);
          f.stack.push_back(thrown);
          thrown = V();
          f.pc = t.to;
          break;
        }
        Leave();
      }
      if (Bad()) { return V(); }
    }
    Frame& f = *frames.back();
    Vec& st = f.stack;
    if (++ran.steps > lim.steps) { Tick(); continue; }
    const Ins& in = f.f->p->code[f.pc++];
    auto Held = [](V& s) { if (s.k != CELL) { Cell* c = new Cell; c->v = std::move(s); s = V(CELL, c); } return static_cast<Cell*>(s.o); };  //what a caught name is kept in, made if the way here went round where it starts
    auto pop = [&]() { V v = std::move(st.back()); st.pop_back(); return v; };
    //What a call came to, or its frame is next. dn: what to take off the stack first
    auto called = [&](bool ok) { if (ok && &*frames.back() == &f) { st.push_back(std::move(gave)); gave = V(); } };
    switch (in.op) {
      case WATCH: if (in.a < int(watched.size())) { Look(st.back(), watched[in.a], 0); } break;
      case CONST: st.push_back(consts[in.a]); break;
      case LOAD: { const V& v = f.slots[in.a]; if (v.k == UNSET) { const V g = Missing(code.names[in.b], f.f->p == &code.fns[0]); if (Bad()) { break; } st.push_back(g); break; } st.push_back(v); break; }
      case STORE: f.slots[in.a] = pop(); break;
      case NEWC: { Cell* c = new Cell; if (in.b && f.slots[in.a].k == CELL) { c->v = static_cast<Cell*>(f.slots[in.a].o)->v; } f.slots[in.a] = V(CELL, c); break; }
      case LOADC: { const V& v = Held(f.slots[in.a])->v; if (v.k == UNSET) { const V g = Missing(code.names[in.b], f.f->p == &code.fns[0]); if (Bad()) { break; } st.push_back(g); break; } st.push_back(v); break; }
      case STOREC: Held(f.slots[in.a])->v = pop(); break;
      case UP: { const V& v = f.f->caught[in.a]->v; if (v.k == UNSET) { const V g = Missing(code.names[in.b], true); if (Bad()) { break; } st.push_back(g); break; } st.push_back(v); break; }
      case SETUP: f.f->caught[in.a]->v = pop(); break;
      case BLANK: st.push_back(V::Make(names.lenient ? UNDEFINED : NOTHING)); break;
      case CLEAR: if (in.b && f.slots[in.a].k == CELL) { Held(f.slots[in.a])->v = V(); } else { f.slots[in.a] = V(); } break;  //b: taken away, also for what caught it
      case WRONG: Wrong(code.names[in.a], {code.names[in.b]}); break;
      case POP: st.pop_back(); break;
      case DUP: st.push_back(V(st.back())); break;
      case DUP2: { const V a = st[st.size() - 2], b = st.back(); st.push_back(a); st.push_back(b); break; }
      case SWAP: std::swap(st[st.size() - 1], st[st.size() - 2]); break;
      case ROT: std::rotate(st.end() - 3, st.end() - 1, st.end()); break;
      case JMP: f.pc = in.a; break;
      case JF: { const V v = pop(); if (!Truth(v) && !Bad()) { f.pc = in.a; } break; }
      case JT: { const V v = pop(); if (Truth(v) && !Bad()) { f.pc = in.a; } break; }
      case JFK: { const V v = st.back(); if (!Truth(v)) { f.pc = in.a; } else { st.pop_back(); } break; }
      case JTK: { const V v = st.back(); if (Truth(v)) { f.pc = in.a; } else { st.pop_back(); } break; }
      case JNK: if (st.back().k != NOTHING && st.back().k != UNDEFINED) { f.pc = in.a; } else { st.pop_back(); } break;
      case JSET: { const V& v = f.slots[in.b].k == CELL ? static_cast<Cell*>(f.slots[in.b].o)->v : f.slots[in.b]; if (v.k != UNDEFINED && v.k != UNSET) { f.pc = in.a; } break; }
      case READER: FN(st.back()).getter = true; break;
      case SELF: st.push_back(f.self); break;
      case BINDTO: { const V g = pop(), v = pop(); st.push_back(g.k == FUNC || g.k == NATIVE ? Bind(g, v) : g); break; }  //( v f -- f )
      case FIX: { V l = NewList(FIXED); L(l) = L(st.back()); st.back() = l; break; }
      case BIN: {
        V &a = st[st.size() - 2], &b = st.back();
        if (a.k == DECIMAL && b.k == DECIMAL && in.a >= B_LADD) {
          const double x = a.d, y = b.d;
          bool done = true;
          V r;
          switch (in.a) {
            case B_LADD: r = V::Dec(x + y); break; case B_LSUB: r = V::Dec(x - y); break; case B_LMUL: r = V::Dec(x * y); break; case B_LDIV: r = V::Dec(x / y); break;
            case B_LLT: r = V::Of(x < y); break; case B_LGT: r = V::Of(x > y); break; case B_LLE: r = V::Of(x <= y); break; case B_LGE: r = V::Of(x >= y); break;
            case B_LEQ: r = V::Of(x == y); break; case B_LNE: r = V::Of(x != y); break;
            default: done = false;
          }
          if (done) { st.pop_back(); st.back() = r; break; }
        }
        if (a.k == WHOLE && b.k == WHOLE) {
          int64_t r = 0;
          bool done = true;
          V v;
          switch (in.a) {
            case B_ADD: done = !__builtin_add_overflow(a.i, b.i, &r); v = V::Int(r); break; case B_SUB: done = !__builtin_sub_overflow(a.i, b.i, &r); v = V::Int(r); break; case B_MUL: done = !__builtin_mul_overflow(a.i, b.i, &r); v = V::Int(r); break;
            case B_LT: v = V::Of(a.i < b.i); break; case B_GT: v = V::Of(a.i > b.i); break; case B_LE: v = V::Of(a.i <= b.i); break; case B_GE: v = V::Of(a.i >= b.i); break;
            case B_EQ: v = V::Of(a.i == b.i); break; case B_NE: v = V::Of(a.i != b.i); break;
            default: done = false;
          }
          if (done) { st.pop_back(); st.back() = v; break; }
        }
        const V y = pop(), x = pop();
        if (in.b) {  //into the first itself, if it's a list or set
          if (x.k == LIST && in.a == B_ADD) { Vec to; if (Spread(y, to)) { L(x).insert(L(x).end(), to.begin(), to.end()); st.push_back(x); } break; }
          if (x.k == SET && y.k == SET) { const V r = Two(in.a, x, y); if (Bad()) { break; } if (r.k == SET) { M(x).Clear(); for (const auto& w : M(r).rows) { M(x).Put(w.key, V()); } st.push_back(x); break; } }
          if (x.k == MAP && y.k == MAP && in.a == B_OR) { for (const auto& w : M(y).rows) { if (w.key.k != UNSET) { M(x).Put(w.key, w.val); } } st.push_back(x); break; }
          if (V m; x.k == THING && Own(x, (std::string(BinRole(in.a).first) + " to itself"), m)) { Args a; a.a.push_back(y); V r = CallWith(m, a); if (!Bad()) { st.push_back(std::move(r)); } break; }
        }
        V r = Two(in.a, x, y);
        if (!Bad()) { st.push_back(std::move(r)); }
        break;
      }
      case UN: { const V x = pop(); V r = One(in.a, x); if (!Bad()) { st.push_back(std::move(r)); } break; }
      case NOT: { const V x = pop(); const bool t = Truth(x); if (!Bad()) { st.push_back(V::Of(!t)); } break; }
      case ITEM: { const V k = pop(), v = pop(); if (v.k <= NOTHING && names.lenient) { Wrong("no member of nothing", {Str_(v), Str_(k)}); break; } V r = Item(v, k); if (!Bad()) { st.push_back(std::move(r)); } break; }
      case SETITEM: { const V x = pop(), k = pop(), v = pop(); if (v.k <= NOTHING && names.lenient) { Wrong("no setting on nothing", {Str_(v), Str_(k)}); break; } SetItem(v, k, x); break; }  //( v k x -- )
      case DELITEM: { const V k = pop(), v = pop(); DelItem(v, k); break; }
      case MEMBER: { const V v = pop(); V r = Member(v, words[in.a]); if (!Bad()) { st.push_back(std::move(r)); } break; }
      case SETMEMBER: { const V x = pop(), v = pop(); SetMember(v, words[in.a], x); break; }
      case DELMEMBER: { const V v = pop(); Table* t = v.k == THING ? TH(v).members : v.k == MAP ? &M(v) : nullptr; if ((!t || !t->Take(words[in.a])) && !names.lenient) { Wrong("no member", {KindName(v), code.names[in.a]}); } break; }
      case SLICE: { const V by = pop(), b = pop(), a = pop(), v = pop(); V r = Slice(v, a, b, by); if (!Bad()) { st.push_back(std::move(r)); } break; }
      case SETSLICE: { const V x = pop(), by = pop(), b = pop(), a = pop(), v = pop(); SetSlice(v, a, b, by, &x); break; }
      case DELSLICE: { const V by = pop(), b = pop(), a = pop(), v = pop(); SetSlice(v, a, b, by, nullptr); break; }
      case LISTOF: case FIXEDOF: { V l = NewList(in.op == LISTOF ? LIST : FIXED); L(l).assign(std::make_move_iterator(st.end() - in.a), std::make_move_iterator(st.end())); st.resize(st.size() - in.a); st.push_back(std::move(l)); break; }
      case SETOF: { V s = NewMap(SET, names.lenient); for (int i = in.a; i > 0 && !Bad(); i--) { if (Hashable(st[st.size() - i])) { M(s).Put(st[st.size() - i], V()); } } if (Bad()) { break; } st.resize(st.size() - in.a); st.push_back(s); break; }
      case MAPOF: {
        V m = NewMap(MAP, names.lenient, Table::Style(in.b));
        for (int i = in.a * 2; i > 0 && !Bad(); i -= 2) { const V k = in.b == Table::OBJECT ? Str(st[st.size() - i]) : KeyOf(st[st.size() - i]); if (Hashable(k)) { const V x = st[st.size() - i + 1]; M(m).Put(k, x); } }
        if (Bad()) { break; }
        st.resize(st.size() - in.a * 2);
        st.push_back(m);
        break;
      }
      case APPEND: { V x = pop(); if (st.back().k == SET) { if (Hashable(x)) { M(st.back()).Put(x, V()); } } else { L(st.back()).push_back(std::move(x)); } break; }
      case SPREAD: { const V x = pop(); const V l = st.back(); if (names.lenient && (x.k == UNDEFINED || x.k == NOTHING)) { Wrong("not to be gone through", {Shown(x)}); break; } Vec to; if (Spread(x, to)) { for (V& y : to) { if (l.k == SET) { if (Hashable(y)) { M(l).Put(y, V()); } } else { L(l).push_back(std::move(y)); } } } break; }
      case PUTIN: { const V x = pop(), k = pop(); const V m = st.back(); const V key = M(m).style == Table::OBJECT ? Str(k) : KeyOf(k); if (!Bad() && Hashable(key)) { M(m).Put(key, x); } break; }
      case SPREADIN: {
        const V x = pop(), m = st.back();
        if (x.k == MAP || x.k == THING) { Table& t = x.k == MAP ? M(x) : *TH(x).members; for (int i : RowsOf(t)) { const V k = t.rows[i].key, y = t.rows[i].val; M(m).Put(k, y); } }
        else if (x.k == LIST && names.lenient) { for (size_t i = 0; i < L(x).size(); i++) { M(m).Put(NewText(std::to_string(i)), L(x)[i]); } }
        else if (!names.lenient) { Wrong("not a map", {KindName(x)}); }
        break;
      }
      case CALL: { Vec a(std::make_move_iterator(st.end() - in.a), std::make_move_iterator(st.end())); st.resize(st.size() - in.a); const V g = pop(); called(Start(g, V::Make(UNDEFINED), std::move(a), {}, Called())); break; }
      case CALLM: case CALLMX: {
        Args x;
        if (in.op == CALLM) { x.a.assign(std::make_move_iterator(st.end() - in.a), std::make_move_iterator(st.end())); st.resize(st.size() - in.a); }
        else { const V n = pop(), a = pop(); x.a = L(a); for (const auto& r : M(n).rows) { if (r.key.k != UNSET) { x.named.push_back({S(r.key), r.val}); } } }
        const V v = pop(), &name = words[in.b];
        if (v.k == TEXT || v.k == LIST || v.k == FIXED || v.k == SET || (v.k == MAP && M(v).style != Table::OBJECT) || v.Num()) {
          if (Native n = Built(v, name, false)) { x.self = v; V r = Do(n, x, S(name)); if (!Bad()) { st.push_back(std::move(r)); } break; }
        }
        if (v.k == THING) {  //without making it a bound one first
          V* own = TH(v).members->Get(name);
          const V m = own ? *own : InKind(TH(v).kind, name);
          if (m.k == FUNC && !FN(m).getter && !FN(m).given && !(names.lenient && FN(m).still)) { if (!names.lenient && !own && !FN(m).still) { x.a.insert(x.a.begin(), v); } called(Start(m, v, std::move(x.a), x.named, Called())); break; }
        }
        const V m = Member(v, name);
        if (Bad()) { break; }
        called(Start(m, v, std::move(x.a), x.named, Called()));
        break;
      }
      case CALLX: case NEWX: { const V n = pop(), a = pop(), g = pop(); std::vector<std::pair<std::string, V>> nm; for (const auto& r : M(n).rows) { if (r.key.k != UNSET) { nm.push_back({Str_(r.key), r.val}); } } Vec l = L(a); called(Start(g, V::Make(UNDEFINED), std::move(l), nm, Called(), in.op == NEWX)); break; }
      case NEW: { Vec a(std::make_move_iterator(st.end() - in.a), std::make_move_iterator(st.end())); st.resize(st.size() - in.a); const V g = pop(); if (g.k != KIND && g.k != FUNC) { Wrong("no maker", {Called()}); break; } called(Start(g, V(), std::move(a), {}, Called(), true)); break; }
      case CALLUP: case CALLUPX: {
        Vec a;
        std::vector<std::pair<std::string, V>> nm;
        if (in.op == CALLUP) { a.assign(std::make_move_iterator(st.end() - in.a), std::make_move_iterator(st.end())); st.resize(st.size() - in.a); }
        else { const V n = pop(), l = pop(); a = L(l); for (const auto& r : M(n).rows) { if (r.key.k != UNSET) { nm.push_back({S(r.key), r.val}); } } }
        const V self = names.lenient ? f.self : pop(), home = f.f->home;
        if (home.k != KIND) { Wrong("nothing above it"); break; }
        const V up = KD(home).above;
        const bool start = in.b < 0 || code.names[in.b] == R("start");
        if (start) { const V k = self.k == THING ? TH(self).kind : home; if (up.k != KIND) { gave = V::Make(names.lenient ? UNDEFINED : NOTHING); called(true); break; } const size_t n = frames.size(); if (Make(k, up, self, std::move(a), nm)) { if (frames.size() == n) { st.push_back(V::Make(names.lenient ? UNDEFINED : NOTHING)); } } break; }
        const V m = InKind(up, words[in.b]);
        if (m.k == UNSET) {
          if (names.lenient) { Wrong("not a function", {"(intermediate value)." + code.names[in.b]}); } else { Wrong("no member", {"super", code.names[in.b]}); }
          break;
        }
        if (!names.lenient) { a.insert(a.begin(), self); }
        called(Start(m, self, std::move(a), nm, code.names[in.b]));
        break;
      }
      case FUNCTION: {
        Func* g = new Func;
        V v(FUNC, g);
        g->p = &code.fns[in.a];
        for (int i = 0; i < in.b; i++) { g->defaults.push_back(st[st.size() - in.b + i]); }
        st.resize(st.size() - in.b);
        for (const auto& [mine, i] : g->p->caught) { Cell* c = mine ? Held(f.slots[i]) : f.f->caught[i]; c->refs++; g->caught.push_back(c); }
        if (!g->p->own) { g->self = f.self; }
        g->home = f.f->home;
        st.push_back(v);
        break;
      }
      case KINDOF: {  //( above -- kind ) named a
        const V up = pop();
        if (up.k != KIND && up.k != UNDEFINED && up.k != NOTHING) { Wrong("no kind to be under", {Shown(up)}); break; }
        Kind* k = new Kind;
        const V v(KIND, k);
        k->name = code.names[in.a];
        if (up.k != KIND && !names.lenient) { k->above = Base(); }
        if (up.k == KIND) { k->above = up; k->error = KD(up).error; }
        st.push_back(v);
        break;
      }
      case OWN: {  //( kind x -- kind ) its member a. b 1: a kind's own (static), 2: read as a value, 3: set as one
        const V x = pop(), k = st.back();
        if (x.k == FUNC && (FN(x).p->own || (!names.lenient && FN(x).home.k != KIND))) { FN(x).home = k; FN(x).still = in.b == 1; FN(x).getter = in.b == 2; FN(x).given = in.b == 4; setters |= in.b == 3; getters |= in.b == 2; }
        KD(k).members->Put(in.b == 3 ? NewText("set " + code.names[in.a]) : words[in.a], x);
        break;
      }
      case RETURN: {
        V v = pop();
        if (f.made.k != UNSET) { if (!names.lenient && v.k != NOTHING) { Wrong("a maker gives back", {KindName(v)}); break; } if (v.k != THING && v.k != MAP && v.k != LIST) { v = f.made; } }
        const bool up = f.made.k != UNSET;
        Leave();
        if (frames.size() <= base) { return v; }
        (void)up;
        frames.back()->stack.push_back(std::move(v));
        break;
      }
      case YIELD: { const V v = pop(); yielded = true; resting = std::move(frames.back()); frames.pop_back(); return v; }
      case ITERATE: { const V v = pop(); const V it = Iterate(v); if (!Bad()) { st.push_back(it); } break; }
      case NEXT: { const V it = st.back(); V x; if (Next(it, x)) { st.push_back(std::move(x)); } else if (!Bad()) { st.pop_back(); if (in.b) { st.push_back(it.k == ITER && IT(it).how == Iter::RUNNING && IT(it).of.k != UNSET ? IT(it).of : V::Make(names.lenient ? UNDEFINED : NOTHING)); } f.pc = in.a; } break; }  //b: what it gave back at its end
      case UNPACK: {
        const V v = pop();
        V l = NewList();
        if (!names.lenient && v.k != LIST && v.k != FIXED && v.k != TEXT && v.k != MAP && v.k != SET && v.k != RANGE && v.k != VIEW && v.k != ITER && v.k != THING) { Wrong("not to be unpacked", {KindName(v)}); break; }
        if (names.lenient) { if (v.k <= NOTHING) { Wrong("not to be gone through", {Shown(v)}); break; } if (v.k == LIST) { l = v; } else { const V it = Iterate(v); for (V x; !Bad() && (in.b >= 0 || L(l).size() < in.a) && Next(it, x);) { L(l).push_back(x); } } }
        else if (v.k == LIST || v.k == FIXED) { l = v; }
        else { const V it = Iterate(v); for (V x; !Bad() && (in.b >= 0 || L(l).size() <= in.a) && Next(it, x);) { L(l).push_back(x); } }
        if (Bad()) { break; }
        const size_t n = L(l).size();
        if (!names.lenient && in.b < 0 && n != in.a) { if (n < in.a) { Wrong("too few to unpack", {std::to_string(in.a), std::to_string(n)}); } else { Wrong("too many to unpack", {std::to_string(in.a), v.k == LIST || v.k == FIXED || v.k == MAP ? ", got " + std::to_string(v.k == MAP ? M(v).count : n) : ""}); } break; }
        if (!names.lenient && in.b >= 0 && n + 1 < in.a) { Wrong("too few to unpack at least", {std::to_string(in.a - 1), std::to_string(n)}); break; }
        const Vec all = L(l);
        for (int i = in.a - 1; i >= 0; i--) {  //the first on top
          if (i == in.b) { V r = NewList(); const size_t after = in.a - 1 - i; for (size_t j = i; j + after < n; j++) { L(r).push_back(all[j]); } st.push_back(r); }
          else { const size_t j = in.b >= 0 && i > in.b ? n - (in.a - i) : i; st.push_back(j < n ? all[j] : V::Make(UNDEFINED)); }
        }
        break;
      }
      case UNPACKMAP: { const V v = st.back(); if (v.k <= NOTHING) { Wrong("no part of nothing", {Str_(v), code.names[in.a]}); break; } V r = Member(v, words[in.a]); if (!Bad()) { st.push_back(std::move(r)); } break; }  //( map -- map x )
      case REST: { const V v = st[st.size() - 1 - in.a]; V m = NewMap(MAP, true, Table::OBJECT); if (v.k == MAP || v.k == THING) { const Table& t = v.k == MAP ? M(v) : *TH(v).members; for (int i : RowsOf(t)) { bool gone = false; for (int j = 0; j < in.a; j++) { gone |= Strict(st[st.size() - 1 - j], t.rows[i].key); } if (!gone) { M(m).Put(t.rows[i].key, t.rows[i].val); } } } st.resize(st.size() - in.a); st.push_back(m); break; }
      case NAMESOF: {  //for (k in o)
        const V v = pop();
        V l = NewList();
        if (v.k == LIST || v.k == TEXT) { for (size_t i = 0; i < Count(v); i++) { L(l).push_back(NewText(std::to_string(i))); } }
        else if (v.k == THING || (v.k == MAP && M(v).style == Table::OBJECT)) { const Table& t = v.k == MAP ? M(v) : *TH(v).members; for (int i : RowsOf(t)) { L(l).push_back(t.rows[i].key); } }
        st.push_back(Iterate(l));
        break;
      }
      case TRY: f.tries.push_back({in.a, st.size()}); break;
      case TRIED: f.tries.pop_back(); break;
      case THROW: {
        V e = pop();
        if (!names.lenient) {
          if (e.k == KIND && KD(e).error) { const size_t n = frames.size(); if (Make(e, e, V(), {}, {})) { e = frames.size() > n ? Run(n) : V(gave); } if (Bad()) { break; } }
          if (!IsError(e)) { Wrong("not an error"); break; }
        }
        Throw(e);
        break;
      }
      case AGAIN: { V e = pop(); const mach::Ran at = ran; Throw(e); (void)at; break; }
      case FITS: {  //( e kind -- e so )
        const V k = pop(), e = st.back();
        bool so = false;
        if (k.k == FIXED) { for (const V& x : L(k)) { so |= IsA(e, x); } }
        else if (k.k != KIND || !KD(k).error) { Wrong("not a kind of error"); break; }
        else { so = IsA(e, k); }
        st.push_back(V::Of(so));
        break;
      }
      case ASSERT: { Vec a; if (in.a) { a.push_back(pop()); } Throw(MakeError(kindat[names.errors.at("not so").first], a)); break; }
      case WOVEN: { std::string s; for (int i = in.a; i > 0 && !Bad(); i--) { const V v = st[st.size() - i]; s += Str_(v); } if (Bad() || !Room(s.size())) { break; } st.resize(st.size() - in.a); st.push_back(NewText(s)); break; }
      case FORMED: { const V by = pop(), v = pop(); V r = Formed(v, Str_(by)); if (!Bad()) { st.push_back(std::move(r)); } break; }
      case SHOWN: { const V v = pop(); const std::string s = Shown(v); if (!Bad()) { st.push_back(NewText(s)); } break; }
      case KINDNAME: { const V v = pop(); st.push_back(NewText(v.k == UNDEFINED || v.k == UNSET ? "undefined" : v.k == TRUTH ? "boolean" : v.Num() ? "number" : v.k == TEXT ? "string" : v.k == FUNC || v.k == NATIVE || v.k == BOUND || v.k == KIND ? "function" : "object")); break; }
      case ISA: { const V k = pop(), v = pop(); if (k.k != KIND && k.k != FUNC) { Wrong("not a kind"); break; } st.push_back(V::Of(k.k == KIND ? IsA(v, k) : v.k == THING && FN(k).home.k == KIND && Below(TH(v).kind, FN(k).home))); break; }
      case USE: { if (known.size() <= size_t(in.a)) { known.resize(code.names.size()); } if (known[in.a].k == UNSET) { known[in.a] = Global(code.names[in.a]); } if (known[in.a].k == UNSET) { Wrong(in.b ? "no such module" : "no such name", {code.names[in.a]}); break; } st.push_back(known[in.a]); break; }
      case PRINT: { std::string s; for (int i = in.a; i > 0 && !Bad(); i--) { const V v = st[st.size() - i]; s += (i < in.a ? " " : "") + (names.laid && v.k != TEXT ? Laid(v, 0) : Str_(v)); } if (Bad()) { break; } st.resize(st.size() - in.a); Print(s + "\n"); break; }
      case OPS: Stop("no such instruction"); break;
    }
  }
}
}
