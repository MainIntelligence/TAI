#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <functional>
#include <memory>
#include <string>
#include <vector>

/******************** THE MACHINE ***********************/
/* Runs programs compiled from their meaning (Program.h), worked over from MILang's (MILang/SM.h). A program can't crash
   what runs it, go on forever, or touch anything outside its own memory:
     CHECKED FIRST  every operand and jump, and how deep the stack gets on every path (Check): what isn't sound isn't run
     POINTERS       not addresses: a block (one variable), how often its place was used before, and a position in it. Each
                    use is checked: outside the block, or a block that's gone, and it stops
     LIMITS         steps, memory, calls within calls, bytes printed: counted, not timed, so it always stops at the same place
     EFFECTS        none but printing, which is given back as text, and what it asks of whoever runs it (GIVE a text, ASK for
                    something to be done with those given): they decide, and may be nobody (Asking)
     ASKED FOR      memory asked for while running (ALLOC) is a block too, counted, until it's given back
     UNDEFINED      arithmetic by type (ADDT ...) stops where a number with a sign doesn't fit, as C leaves that undefined
   Numbers are 64 bits and go round past the end. Knows nothing of TAI: it's only given instructions */
namespace mach {

using Word = int32_t;  //code is a row of these: an instruction, then its operands

enum Type : uint8_t { I64, U64, I32, U32, I16, U16, I8, U8, F64, F32, TYPES };  //a pointer is an I64
inline int SizeOf(int t) { static constexpr int S[] = {8, 8, 4, 4, 2, 2, 1, 1, 8, 4}; return S[t]; }

/* INSTRUCTIONS: name, operands, how many values it takes from the stack and leaves there
     operands   n a number, N one of 64 bits (two words), + one above 0, j where to go in this function's code,
                g a global l a local of one value, G L any, A B a global, local array of values, P Q a global, local pointer,
                t a type, i one of whole numbers, f a function, s a text, F a text that says how to print one value (%5.2f),
                m, M which of MATHS, MATHS2, k a place on the stack (1 is the top)
   Compare and jump, in an order where k ^ 1 is the opposite; V: with a number; LV: a local with a number */
#define MACHINE_OPS(X) \
  X(NOP, "", 0, 0) X(QUIT, "", 0, 0) X(RET, "", 0, 0) X(CALL, "f", 0, 0) \
  X(PUSH, "n", 0, 1) X(PUSHL, "N", 0, 1) X(PUSHS, "s", 0, 1) X(POP, "", 1, 0) X(DUP, "", 1, 2) X(SWAP, "kk", 0, 0) \
  X(JMP, "j", 0, 0) X(JF, "j", 1, 0) X(JT, "j", 1, 0) \
  X(JEQ, "j", 2, 0) X(JNE, "j", 2, 0) X(JLT, "j", 2, 0) X(JGE, "j", 2, 0) X(JGT, "j", 2, 0) X(JLE, "j", 2, 0) \
  X(JEQV, "nj", 1, 0) X(JNEV, "nj", 1, 0) X(JLTV, "nj", 1, 0) X(JGEV, "nj", 1, 0) X(JGTV, "nj", 1, 0) X(JLEV, "nj", 1, 0) \
  X(JEQLV, "lnj", 0, 0) X(JNELV, "lnj", 0, 0) X(JLTLV, "lnj", 0, 0) X(JGELV, "lnj", 0, 0) X(JGTLV, "lnj", 0, 0) X(JLELV, "lnj", 0, 0) \
  X(LOADG, "g", 0, 1) X(LOADL, "l", 0, 1) X(STOG, "g", 1, 0) X(STOL, "l", 1, 0)      /*one variable*/ \
  X(ADDKG, "gn", 0, 0) X(ADDKL, "ln", 0, 0) X(ADDTOG, "g", 1, 0) X(ADDTOL, "l", 1, 0) X(SUBTOG, "g", 1, 0) X(SUBTOL, "l", 1, 0) \
  X(ADDLTOG, "gl", 0, 0) X(ADDLTOL, "ll", 0, 0) X(SUBLTOG, "gl", 0, 0) X(SUBLTOL, "ll", 0, 0)  /*x += i*/ \
  X(ADDRG, "G", 0, 1) X(ADDRL, "L", 0, 1) X(ZEROG, "G", 0, 0) X(ZEROL, "L", 0, 0) \
  X(LOADXG, "A", 1, 1) X(LOADXL, "B", 1, 1) X(STOXG, "A", 2, 0) X(STOXL, "B", 2, 0)  /*a[i], the index on the stack*/ \
  X(LOADXGI, "Al", 0, 1) X(LOADXLI, "Bl", 0, 1) X(STOXGI, "Al", 1, 0) X(STOXLI, "Bl", 1, 0)  /*...or in a local*/ \
  X(LOADP, "tn", 1, 1) X(STOP, "tn", 2, 0) X(ADDKP, "tnn", 1, 0)                     /*through a pointer: type, bytes past it*/ \
  X(LOADPG, "Ptn", 0, 1) X(LOADPL, "Qtn", 0, 1) X(COPY, "+", 2, 0) X(WITHIN, "+", 1, 1) /*an index into a member*/ \
  X(EQ, "", 2, 1) X(NE, "", 2, 1) X(LT, "", 2, 1) X(GE, "", 2, 1) X(GT, "", 2, 1) X(LE, "", 2, 1) \
  X(ADD, "", 2, 1) X(SUB, "", 2, 1) X(MUL, "", 2, 1) X(DIV, "", 2, 1) X(REM, "", 2, 1) \
  X(AND, "", 2, 1) X(OR, "", 2, 1) X(XOR, "", 2, 1) X(SHL, "", 2, 1) X(SHR, "", 2, 1) \
  X(ELEM, "+", 2, 1) X(ADDV, "n", 1, 1) X(MULV, "n", 1, 1) X(DIVV, "+", 1, 1) X(REMV, "+", 1, 1) \
  X(NEG, "", 1, 1) X(NOT, "", 1, 1) X(FLIP, "", 1, 1) \
  X(FADD, "", 2, 1) X(FSUB, "", 2, 1) X(FMUL, "", 2, 1) X(FDIV, "", 2, 1) X(FNEG, "", 1, 1) \
  X(FEQ, "", 2, 1) X(FLT, "", 2, 1) X(FLE, "", 2, 1) X(TOF, "", 1, 1) X(TOI, "", 1, 1)  /*decimals, 64 bits of one*/ \
  X(ADDT, "i", 2, 1) X(SUBT, "i", 2, 1) X(MULT, "i", 2, 1) X(DIVT, "i", 2, 1) X(REMT, "i", 2, 1) \
  X(SHLT, "i", 2, 1) X(SHRT, "i", 2, 1) X(NEGT, "i", 1, 1)                          /*checked, as wide as the type*/ \
  X(LTU, "", 2, 1) X(GEU, "", 2, 1) X(GTU, "", 2, 1) X(LEU, "", 2, 1) X(CONV, "tt", 1, 1)  /*without a sign; from, to*/ \
  X(ALLOC, "", 1, 1) X(FREE, "", 1, 0) X(RESIZE, "", 2, 1) X(MATH, "m", 1, 1) X(MATH2, "M", 2, 1) \
  X(OUTV, "", 1, 0) X(OUTC, "", 1, 0) X(OUTS, "", 1, 0) X(OUTF, "", 1, 0) X(OUTBY, "F", 1, 0) \
  X(GIVE, "", 1, 0) X(ASK, "s", 0, 0)

enum Op : Word {
#define X(id, args, in, out) id,
  MACHINE_OPS(X)
#undef X
  OPS
};
struct OpInfo { const char *name, *args; int in, out; };
inline constexpr OpInfo INFO[] = {
#define X(id, args, in, out) {#id, args, in, out},
  MACHINE_OPS(X)
#undef X
};

enum Maths { SQRT, CBRT, FLOOR, CEIL, ROUND, TRUNC, SIN, COS, TAN, ASIN, ACOS, ATAN, EXP, LOG, LOG2, LOG10, MATHS };
enum Maths2 { POW, FMOD, ATAN2, HYPOT, MATHS2 };

//%-05.2f: flags, how wide, how exact, and what: one value's, nothing else in it
inline bool IsForm(const std::string& f) {
  size_t i = 1;
  auto digits = [&]() { const size_t b = i; while (i < f.size() && f[i] >= '0' && f[i] <= '9') { i++; } return i - b <= 3; };
  if (f.empty() || f[0] != '%') { return false; }
  while (i < f.size() && i < 6 && std::strchr("-+ #0", f[i])) { i++; }
  if (!digits()) { return false; }
  if (i < f.size() && f[i] == '.') { i++; if (!digits()) { return false; } }
  return i + 1 == f.size() && std::strchr("duxXocsfFeEgG", f[i]);
}

//A variable, in its call's memory (or the globals')
struct Object {
  std::string name;
  int type = I64;
  int count = 0;            //0: one value, else an array of so many
  int size = 8;             //bytes; type and count don't matter where size is all that's told (structs)
  bool whole = false;       //a struct, or an array of them: only by pointer
  bool pointed = false;     //its address is taken: the 8 bytes before it keep its pointer
  int off = 0;              //Lay sets it
};
struct Function {
  std::string name;
  int params = 0;           //on the stack when it starts
  bool gives = false;       //leaves a value there
  std::vector<Object> objs;
  std::vector<Word> code;
  std::vector<std::pair<int, int>> at;  //from this word on: what's being done (a number of the compiler's)
  int size = 0, deep = 0;   //Check: bytes of its objects, values on the stack at most
};
struct Code {
  std::vector<Function> funcs;  //the last is where it starts
  std::vector<Object> globals;
  std::vector<std::string> texts;
  int gsize = 0;
};

struct Limits {
  uint64_t steps = 1000000000;   //instructions (moving many bytes counts as more)
  int64_t memory = 16 << 20;     //bytes of variables
  int calls = 1 << 20;           //calls within calls
  size_t printed = 1 << 20;      //bytes
};
//Does what a program asks for (what, with the texts it gave), or says why not: "" if done. A program gets nothing back
using Asking = std::function<std::string(const std::string& what, const std::vector<std::string>& with)>;
//How it went. at: what it was doing when it stopped (Function.at), -1 not known
struct Ran {
  bool ok = false;
  std::string out, err, in;      //in: the function it stopped in
  uint64_t steps = 0;
  int at = -1;
};

/******************** CHECKED FIRST ***********************/
constexpr int MOST_BYTES = 1 << 26;    //of one call's variables, so a position in a block always fits its pointer
constexpr int MOST_BLOCKS = 1 << 20;   //pointed to at once

//Gives every object its place. False if there's too much
inline bool Lay(std::vector<Object>& objs, int& size) {
  int64_t at = 0;
  for (Object& o : objs) {
    if (o.size < 1 || o.size > MOST_BYTES || o.type < 0 || o.type >= TYPES || o.count < 0) { return false; }
    if (!o.whole && int64_t(SizeOf(o.type)) * std::max(o.count, 1) > o.size) { return false; }
    if (at > MOST_BYTES) { return false; }
    if (o.pointed) { at = (at + 7) / 8 * 8 + 8; }
    at = (at + 7) / 8 * 8;
    o.off = at;
    at += o.size;
  }
  size = (at + 15) / 16 * 16;
  return at <= MOST_BYTES;
}

//Is it sound? "" if it is. Every path's stack is followed: the same depth however a place is reached, and never less than none
inline std::string Check(Code& c) {
  if (c.funcs.empty()) { return "nothing to run"; }
  if (c.globals.size() + c.texts.size() >= MOST_BLOCKS / 2) { return "too many globals"; }
  for (Object& o : c.globals) { o.pointed = false; }  //theirs are made at the start
  if (!Lay(c.globals, c.gsize)) { return "its globals need too much memory"; }
  for (const Function& f : c.funcs) { if (f.params < 0) { return f.name + ": takes less than nothing"; } }
  for (Function& f : c.funcs) {
    auto bad = [&](int i, const std::string& s) { return f.name + ", word " + std::to_string(i) + ": " + s; };
    if (!Lay(f.objs, f.size)) { return f.name + " needs too much memory"; }
    if (&f == &c.funcs.back() && f.params) { return f.name + ": the start is given nothing"; }
    const int n = f.code.size();
    std::vector<char> starts(n, 0);
    std::vector<int> jumps;
    auto one = [](const std::vector<Object>& v, Word k) { return k >= 0 && k < v.size() && !v[k].whole && !v[k].count; };
    auto any = [](const std::vector<Object>& v, Word k) { return k >= 0 && k < v.size(); };
    auto array = [](const std::vector<Object>& v, Word k) { return k >= 0 && k < v.size() && !v[k].whole && v[k].count; };
    auto pointer = [&](const std::vector<Object>& v, Word k) { return one(v, k) && v[k].type == I64; };
    for (int i = 0; i < n;) {
      const int from = i;
      const Word op = f.code[i++];
      if (op < 0 || op >= OPS) { return bad(from, "no such instruction"); }
      starts[from] = 1;
      for (const char* a = INFO[op].args; *a; a++) {
        if (i + (*a == 'N') >= n) { return bad(from, "its operands are missing"); }
        const Word v = f.code[i++];
        bool ok = true;
        switch (*a) {
          case 'N': i++; break;
          case '+': ok = v > 0; break;
          case 'j': jumps.push_back(v); ok = v >= 0 && v < n; break;
          case 'g': ok = one(c.globals, v); break;
          case 'l': ok = one(f.objs, v); break;
          case 'G': ok = any(c.globals, v); break;
          case 'L': ok = any(f.objs, v) && (op != ADDRL || f.objs[v].pointed); break;
          case 'A': ok = array(c.globals, v); break;
          case 'B': ok = array(f.objs, v); break;
          case 'P': ok = pointer(c.globals, v); break;
          case 'Q': ok = pointer(f.objs, v); break;
          case 't': ok = v >= 0 && v < TYPES; break;
          case 'i': ok = v >= 0 && v < F64; break;
          case 'm': ok = v >= 0 && v < MATHS; break;
          case 'M': ok = v >= 0 && v < MATHS2; break;
          case 'F': ok = v >= 0 && v < c.texts.size() && IsForm(c.texts[v]); break;
          case 'f': ok = v >= 0 && v < int(c.funcs.size()) - 1; break;  //never the start
          case 's': ok = v >= 0 && v < c.texts.size(); break;
          case 'k': ok = v > 0; break;
          default: break;
        }
        if (!ok) { return bad(from, std::string("an operand ") + INFO[op].name + " can't have"); }
      }
    }
    for (int j : jumps) { if (!starts[j]) { return bad(j, "a jump into the middle of an instruction"); } }
    std::vector<int> depth(n, -1), todo;
    std::string err;
    auto go = [&](int to, int d) {
      if (to >= n) { err = bad(n, "it goes on past its end"); return; }
      if (depth[to] < 0) { depth[to] = d; todo.push_back(to); }
      else if (depth[to] != d) { err = bad(to, "reached with different stacks"); }
    };
    f.deep = f.params;
    go(0, f.params);
    while (!todo.empty() && err.empty()) {
      const int i = todo.back();
      todo.pop_back();
      const Word op = f.code[i];
      int next = i + 1, jump = -1, need = INFO[op].in, out = INFO[op].out;
      for (const char* a = INFO[op].args; *a; a++, next++) {
        if (*a == 'j') { jump = f.code[next]; }
        if (*a == 'N') { next++; }
        if (*a == 'k') { need = out = std::max(need, f.code[next]); }
      }
      if (op == CALL) { const Function& g = c.funcs[f.code[i + 1]]; need = g.params; out = g.gives; }
      if (op == RET) { if (&f == &c.funcs.back() || depth[i] != f.gives) { return bad(i, "returns with the wrong stack"); } continue; }
      if (op == QUIT) { continue; }
      if (depth[i] < need) { return bad(i, std::string(INFO[op].name) + " takes more than there is"); }
      const int d = depth[i] - need + out;
      f.deep = std::max(f.deep, d);
      if (jump >= 0) { go(jump, d); }
      if (op != JMP) { go(next, d); }
    }
    if (!err.empty()) { return err; }
  }
  return "";
}

//The instructions, one a line
inline std::string List(const Code& c) {
  std::string s;
  for (const Function& f : c.funcs) {
    s += f.name + ":\n";
    for (int i = 0; i < f.code.size();) {
      const OpInfo& o = INFO[f.code[i]];
      s += "  " + std::to_string(i++) + " " + o.name;
      for (const char* a = o.args; *a; a++) {
        const Word v = f.code[i++];
        if (*a == 'N') { int64_t w; std::memcpy(&w, &f.code[i - 1], 8); i++; s += " " + std::to_string(w); }
        else if (std::strchr("gGAP", *a)) { s += " " + c.globals[v].name; }
        else if (std::strchr("lLBQ", *a)) { s += " " + f.objs[v].name; }
        else if (*a == 'f') { s += " " + c.funcs[v].name; }
        else if (*a == 'j') { s += " @" + std::to_string(v); }
        else if (*a == 'F') { s += " " + c.texts[v]; }
        else if (*a == 't' || *a == 'i') { static const char* const T[] = {"i64", "u64", "i32", "u32", "i16", "u16", "i8", "u8", "f64", "f32"}; s += std::string(" ") + T[v]; }
        else { s += " " + std::to_string(v); }
      }
      s += "\n";
    }
  }
  return s;
}

/******************** RUNNING ***********************/
//A pointer: 28 bits of position (BIAS is the block's start, so a little before it is still told), 20 of block, 15 of use
constexpr int POS_BITS = 28, BLOCK_BITS = 20;
constexpr int64_t BIAS = 1 << (POS_BITS - 1);
constexpr uint32_t USES = (1 << 15) - 1;
struct Block {
  uint8_t* base = nullptr;
  int size = 0;
  uint32_t use = 0;
  bool fixed = false;           //a text: can't be changed
  const Object* obj = nullptr;  //what it is, for errors
};
inline int64_t PointerTo(uint32_t block, uint32_t use) { return int64_t(use) << (POS_BITS + BLOCK_BITS) | int64_t(block) << POS_BITS | BIAS; }

enum Fault : uint8_t { NONE, INDEX, POINTER, FIXED, ZERO, FAR, STEPS, MEMORY, CALLS, BLOCKS, PRINTED, NODIGITS, OVER, SHIFT, NOTASKED, TWICE, NOBODY, REFUSED };

[[gnu::always_inline]] inline int64_t Fetch(int t, const uint8_t* p) {
  switch (t) {
    case I64: case U64: case F64: { int64_t v; std::memcpy(&v, p, 8); return v; }
    case I32: { int32_t v; std::memcpy(&v, p, 4); return v; }
    case U32: { uint32_t v; std::memcpy(&v, p, 4); return v; }
    case I16: { int16_t v; std::memcpy(&v, p, 2); return v; }
    case U16: { uint16_t v; std::memcpy(&v, p, 2); return v; }
    case I8: return int8_t(*p);
    case U8: return *p;
    default: { float v; std::memcpy(&v, p, 4); const double d = v; int64_t r; std::memcpy(&r, &d, 8); return r; }
  }
}
[[gnu::always_inline]] inline void Put(int t, uint8_t* p, int64_t v) {
  switch (t) {
    case I64: case U64: case F64: std::memcpy(p, &v, 8); break;
    case I32: case U32: std::memcpy(p, &v, 4); break;
    case I16: case U16: std::memcpy(p, &v, 2); break;
    case I8: case U8: *p = uint8_t(v); break;
    default: { double d; std::memcpy(&d, &v, 8); const float f = float(d); std::memcpy(p, &f, 4); }
  }
}
//Going round past 64 bits
inline int64_t Add(int64_t a, int64_t b) { return int64_t(uint64_t(a) + uint64_t(b)); }
inline int64_t Sub(int64_t a, int64_t b) { return int64_t(uint64_t(a) - uint64_t(b)); }
inline int64_t Mul(int64_t a, int64_t b) { return int64_t(uint64_t(a) * uint64_t(b)); }
inline double Dec(int64_t v) { double d; std::memcpy(&d, &v, 8); return d; }
inline int64_t Bits(double d) { int64_t v; std::memcpy(&v, &d, 8); return v; }

//v, one of a type, as another. bad: it can't be
inline int64_t Convert(int from, int to, int64_t v, bool& bad) {
  if (from == to) { return v; }
  if (from >= F64) {
    const double d = Dec(v);
    if (to == F64) { return v; }
    if (to == F32) { return Bits(double(float(d))); }
    const double t = std::trunc(d);
    static constexpr double LO[] = {-0x1p63, 0, -0x1p31, 0, -0x1p15, 0, -0x1p7, 0}, HI[] = {0x1p63, 0x1p64, 0x1p31, 0x1p32, 0x1p15, 0x1p16, 0x1p7, 0x1p8};
    if (!(t >= LO[to] && t < HI[to])) { bad = true; return 0; }
    return to == U64 ? int64_t(uint64_t(t)) : int64_t(t);
  }
  if (to >= F64) { return from == U64 ? to == F64 ? Bits(double(uint64_t(v))) : Bits(double(float(uint64_t(v)))) : to == F64 ? Bits(double(v)) : Bits(double(float(v))); }
  uint8_t b[8];
  Put(to, b, v);
  return Fetch(to, b);
}
//a and b, both of type t, put together as wide as t is. Without a sign it goes round; with one, bad if it doesn't fit
template<Op O> [[gnu::always_inline]] inline int64_t Typed(int t, int64_t a, int64_t b, Fault& bad) {
  if constexpr (O == SHLT || O == SHRT) {
    const int wide = SizeOf(t) * 8;
    if (uint64_t(b) >= uint64_t(wide)) [[unlikely]] { bad = SHIFT; return 0; }
    if (O == SHRT) { return t == U64 ? int64_t(uint64_t(a) >> b) : a >> b; }
    const int64_t v = int64_t(uint64_t(a) << b);
    return t == I32 ? int64_t(int32_t(v)) : t == U32 ? int64_t(uint32_t(v)) : v;
  }
  if constexpr (O == DIVT || O == REMT) {
    if (!b) [[unlikely]] { bad = ZERO; return 0; }
    if (t == U64) { return int64_t(O == DIVT ? uint64_t(a) / uint64_t(b) : uint64_t(a) % uint64_t(b)); }
    if (b == -1) { if (a == (t == I32 ? INT32_MIN : INT64_MIN)) { bad = OVER; return 0; } return O == DIVT ? -a : 0; }
    return O == DIVT ? a / b : a % b;
  }
  int64_t v;
  const bool past = O == ADDT ? __builtin_add_overflow(a, b, &v) : O == SUBT ? __builtin_sub_overflow(a, b, &v) : __builtin_mul_overflow(a, b, &v);
  if (t == I32) { if (past || v != int32_t(v)) [[unlikely]] { bad = OVER; } return v; }
  if (t == I64) { if (past) [[unlikely]] { bad = OVER; } return v; }
  return t == U32 ? int64_t(uint32_t(v)) : v;
}
inline double Maths1(int f, double x) {
  switch (f) {
    case SQRT: return std::sqrt(x); case CBRT: return std::cbrt(x); case FLOOR: return std::floor(x); case CEIL: return std::ceil(x);
    case ROUND: return std::round(x); case TRUNC: return std::trunc(x); case SIN: return std::sin(x); case COS: return std::cos(x);
    case TAN: return std::tan(x); case ASIN: return std::asin(x); case ACOS: return std::acos(x); case ATAN: return std::atan(x);
    case EXP: return std::exp(x); case LOG: return std::log(x); case LOG2: return std::log2(x); default: return std::log10(x);
  }
}
inline double MathsOf2(int f, double x, double y) { return f == POW ? std::pow(x, y) : f == FMOD ? std::fmod(x, y) : f == ATAN2 ? std::atan2(x, y) : std::hypot(x, y); }

struct Slot { int off, type, count, size; };
struct Frame {  //a call to go back to
  const Word* ip;
  uint8_t* base;
  int fn;
  uint32_t blocks;
};

/* One run. The loop's own state (ip, sp...) is local to Go, so it stays in the processor's registers; what went wrong is
   kept as a few numbers and put in words afterwards (Why) */
struct Machine {
  const Code& c;
  Limits lim;
  Ran ran;
  std::unique_ptr<uint8_t, decltype(&std::free)> mem{nullptr, &std::free};
  std::unique_ptr<int64_t, decltype(&std::free)> stk{nullptr, &std::free};
  static constexpr int64_t STACK = 1 << 20;
  std::vector<std::vector<Slot>> slots;   //by function
  std::vector<Slot> gslots;
  std::vector<int64_t> gptr, sptr;        //the pointers to globals and texts
  std::vector<Block> blocks;              //1 on: 0 is nowhere
  std::vector<Object> named;              //the texts, for errors
  Asking ask;                             //who does what it asks for
  std::vector<std::string> given;         //for the next thing asked
  static constexpr size_t MOST_GIVEN = 64;
  std::string refused;                    //what was asked with nobody to ask, or why it wasn't done
  std::vector<Frame> calls;
  std::vector<Block> heap;                //memory asked for: numbered down from the last block there can be
  std::vector<int> spare;                 //those given back, to use again
  std::vector<std::unique_ptr<uint8_t, decltype(&std::free)>> own;  //what's in them
  int64_t asked = 0;                      //bytes
  Object some{.name = "the memory it asked for"};

  Machine(const Code& code, const Limits& l) : c(code), lim(l) {}

  static std::vector<Slot> SlotsOf(const std::vector<Object>& v) {
    std::vector<Slot> s;
    for (const Object& o : v) { s.push_back({o.off, o.type, o.count, o.size}); }
    return s;
  }
  int64_t Fixed(uint8_t* base, int size, bool fixed, const Object* o) { blocks.push_back({base, size, 0, fixed, o}); return PointerTo(blocks.size() - 1, 0); }

  //n bytes of its own, all 0: a pointer to them, 0 if it can't have them
  int64_t Ask(int64_t n, uint32_t nb) {
    if (n < 0 || n > MOST_BYTES || asked + n + 16 > lim.memory) { return 0; }
    if (spare.empty()) {
      if (nb + heap.size() + 1 >= MOST_BLOCKS) { return 0; }
      spare.push_back(heap.size());
      heap.emplace_back();
      own.emplace_back(nullptr, &std::free);
    }
    const int k = spare.back();
    uint8_t* p = (uint8_t*)std::calloc(n + 1, 1);
    if (!p) { return 0; }
    spare.pop_back();
    own[k].reset(p);
    asked += n + 16;  //so that many of nothing are something
    heap[k] = {p, int(n), heap[k].use % USES + 1, false, &some};
    return PointerTo(MOST_BLOCKS - 1 - k, heap[k].use);
  }
  //Which of the memory asked for p is the start of: -1 none, -2 what's been given back
  int Asked(int64_t p) const {
    const int64_t k = MOST_BLOCKS - 1 - (int64_t(uint64_t(p) >> POS_BITS) & (MOST_BLOCKS - 1));
    if (k >= heap.size() || (p & (BIAS * 2 - 1)) != BIAS) { return -1; }
    return heap[k].base && uint64_t(p) >> (POS_BITS + BLOCK_BITS) == heap[k].use ? k : -2;
  }
  void Give(int k) { asked -= heap[k].size + 16; own[k].reset(); heap[k].base = nullptr; heap[k].size = -1; spare.push_back(k); }
  const Block* BlockOf(uint32_t b, uint32_t nb) const { return b < nb ? &blocks[b] : b > MOST_BLOCKS - 1 - heap.size() ? &heap[MOST_BLOCKS - 1 - b] : &blocks[0]; }

  Ran Run() {
    if (c.gsize + c.funcs.back().size > lim.memory) { ran.err = "its variables need more than the " + std::to_string(lim.memory) + " bytes it may have"; return ran; }
    mem.reset((uint8_t*)std::calloc(lim.memory + 16, 1));
    stk.reset((int64_t*)std::malloc((STACK + 1) * 8));
    if (!mem || !stk) { ran.err = "there isn't enough memory to run it"; return ran; }
    for (const Function& f : c.funcs) { slots.push_back(SlotsOf(f.objs)); }
    gslots = SlotsOf(c.globals);
    blocks.reserve(1024);
    blocks.emplace_back();
    for (const Object& o : c.globals) { gptr.push_back(Fixed(mem.get() + o.off, o.size, false, &o)); }
    named.reserve(c.texts.size());
    for (const std::string& t : c.texts) { named.push_back({.name = "a text"}); sptr.push_back(Fixed((uint8_t*)t.c_str(), t.size() + 1, true, &named.back())); }  //never written: fixed
    Go();
    return ran;
  }

  [[gnu::noinline, gnu::flatten]] void Go() {
    const Function* const funcs = c.funcs.data();
    int fn = c.funcs.size() - 1;
    const Word* ip = funcs[fn].code.data();
    int64_t* sp = stk.get();                //one past the top
    int64_t* const stop = stk.get() + STACK;
    uint8_t* const gb = mem.get();
    uint8_t* lb = gb + c.gsize;             //this call's variables
    uint8_t* lend = lb + funcs[fn].size;
    uint8_t* const mend = gb + lim.memory;
    const Slot* const gs = gslots.data();
    const Slot* ls = slots[fn].data();
    Block* bk = blocks.data();
    uint32_t nb = blocks.size();            //blocks there are now (those after it have been, and are gone)
    const Block* hk = heap.data();          //memory asked for: from hb on, backwards
    uint32_t hb = MOST_BLOCKS;
    uint64_t left = lim.steps;
    Fault fault = NONE;
    int64_t fa = 0, fb = 0;                 //what it was about
    const Object* fo = nullptr;
    std::string& out = ran.out;

    //Stopping: the loop looks at fault only where it's made
    #define STOP_AT(f, a, b, o) { fault = f; fa = a; fb = b; fo = o; goto done; }
    //The place a pointer means, for size bytes
    #define PLACE(var, ptr, more, n, write) \
      uint8_t* var; { \
        const int64_t p_ = ptr; \
        const uint32_t b_ = uint32_t(p_ >> POS_BITS) & (MOST_BLOCKS - 1); \
        const int64_t o_ = (p_ & (BIAS * 2 - 1)) - BIAS + (more); \
        const Block* k_ = b_ < nb ? bk + b_ : b_ >= hb ? hk + (MOST_BLOCKS - 1 - b_) : bk; \
        if (o_ < 0 || o_ + (n) > k_->size || uint64_t(p_) >> (POS_BITS + BLOCK_BITS) != k_->use) [[unlikely]] { STOP_AT(POINTER, p_, more, nullptr) } \
        if ((write) && k_->fixed) [[unlikely]] { STOP_AT(FIXED, 0, 0, nullptr) } \
        var = k_->base + o_; }
    #define SPEND(bytes) { const uint64_t s_ = uint64_t(bytes) >> 3; if (left < s_) [[unlikely]] { left = 0; STOP_AT(STEPS, 0, 0, nullptr) } left -= s_; }
    #define ELEMENT(var, s, base, index, objs) \
      const int64_t i_ = index; \
      if (uint64_t(i_) >= uint64_t((s).count)) [[unlikely]] { STOP_AT(INDEX, i_, (s).count, &objs[&(s) - (&objs == &c.globals ? gs : ls)]) } \
      uint8_t* var = base + (s).off + i_ * SizeOf((s).type);
    #define JUMP(cond) { const Word to_ = *ip++; if (cond) { ip = funcs[fn].code.data() + to_; } }
    #define BIN(expr) { const int64_t b = *--sp, a = sp[-1]; sp[-1] = (expr); } break;
    #define COMPARES(NAME, op) \
      case J##NAME: { sp -= 2; JUMP(sp[0] op sp[1]) } break; \
      case J##NAME##V: { const Word n = *ip++; --sp; JUMP(*sp op n) } break; \
      case J##NAME##LV: { const Slot& s = ls[*ip++]; const Word n = *ip++; JUMP(Fetch(s.type, lb + s.off) op n) } break; \
      case NAME: BIN(a op b)
    #define CHANGE(s, base, how, d) { uint8_t* p = base + (s).off; Put((s).type, p, how(Fetch((s).type, p), d)); }
    #define LOCAL(s) Fetch((s).type, lb + (s).off)

    for (;;) {
      if (left-- == 0) [[unlikely]] { left = 0; STOP_AT(STEPS, 0, 0, nullptr) }
      switch (*ip++) {
        case NOP: break;
        case QUIT: goto done;
        case RET: {
          const Frame& f = calls.back();
          lend = lb;
          ip = f.ip; lb = f.base; fn = f.fn; nb = f.blocks;
          ls = slots[fn].data();
          calls.pop_back();
        } break;
        case CALL: {
          const int to = *ip++;
          const Function& f = funcs[to];
          if (calls.size() >= lim.calls || sp + f.deep > stop) [[unlikely]] { STOP_AT(CALLS, calls.size(), 0, nullptr) }
          if (f.size > mend - lend) [[unlikely]] { STOP_AT(MEMORY, 0, 0, nullptr) }
          SPEND(f.size)
          calls.push_back({ip, lb, fn, nb});
          fn = to;
          lb = lend;
          lend += f.size;
          std::memset(lb, 0, f.size);  //variables start at 0 on every call
          ls = slots[fn].data();
          ip = f.code.data();
        } break;

        case PUSH: *sp++ = *ip++; break;
        case PUSHL: { std::memcpy(sp++, ip, 8); ip += 2; } break;
        case PUSHS: *sp++ = sptr[*ip++]; break;
        case POP: sp--; break;
        case DUP: *sp = sp[-1]; sp++; break;
        case SWAP: { const int a = *ip++, b = *ip++; std::swap(sp[-a], sp[-b]); } break;

        case JMP: ip = funcs[fn].code.data() + *ip; break;
        case JF: { --sp; JUMP(*sp == 0) } break;
        case JT: { --sp; JUMP(*sp != 0) } break;
        COMPARES(EQ, ==) COMPARES(NE, !=) COMPARES(LT, <) COMPARES(GE, >=) COMPARES(GT, >) COMPARES(LE, <=)

        case LOADG: { const Slot& s = gs[*ip++]; *sp++ = Fetch(s.type, gb + s.off); } break;
        case LOADL: { const Slot& s = ls[*ip++]; *sp++ = LOCAL(s); } break;
        case STOG: { const Slot& s = gs[*ip++]; Put(s.type, gb + s.off, *--sp); } break;
        case STOL: { const Slot& s = ls[*ip++]; Put(s.type, lb + s.off, *--sp); } break;
        case ADDKG: { const Slot& s = gs[*ip++]; CHANGE(s, gb, Add, *ip++) } break;
        case ADDKL: { const Slot& s = ls[*ip++]; CHANGE(s, lb, Add, *ip++) } break;
        case ADDTOG: { const Slot& s = gs[*ip++]; --sp; CHANGE(s, gb, Add, *sp) } break;
        case ADDTOL: { const Slot& s = ls[*ip++]; --sp; CHANGE(s, lb, Add, *sp) } break;
        case SUBTOG: { const Slot& s = gs[*ip++]; --sp; CHANGE(s, gb, Sub, *sp) } break;
        case SUBTOL: { const Slot& s = ls[*ip++]; --sp; CHANGE(s, lb, Sub, *sp) } break;
        case ADDLTOG: { const Slot& s = gs[*ip++]; const Slot& i = ls[*ip++]; CHANGE(s, gb, Add, LOCAL(i)) } break;
        case ADDLTOL: { const Slot& s = ls[*ip++]; const Slot& i = ls[*ip++]; CHANGE(s, lb, Add, LOCAL(i)) } break;
        case SUBLTOG: { const Slot& s = gs[*ip++]; const Slot& i = ls[*ip++]; CHANGE(s, gb, Sub, LOCAL(i)) } break;
        case SUBLTOL: { const Slot& s = ls[*ip++]; const Slot& i = ls[*ip++]; CHANGE(s, lb, Sub, LOCAL(i)) } break;

        case ADDRG: *sp++ = gptr[*ip++]; break;
        case ADDRL: {  //made when first asked for, and kept in the 8 bytes before it for the rest of the call
          const int k = *ip++;
          const Slot& s = ls[k];
          int64_t p;
          std::memcpy(&p, lb + s.off - 8, 8);
          if (!p) {
            if (nb >= hb - 1) [[unlikely]] { STOP_AT(BLOCKS, 0, 0, nullptr) }
            if (nb == blocks.size()) { blocks.emplace_back(); bk = blocks.data(); }
            Block& b = bk[nb];
            b = {lb + s.off, s.size, b.use % USES + 1, false, &funcs[fn].objs[k]};
            p = PointerTo(nb++, b.use);
            std::memcpy(lb + s.off - 8, &p, 8);
          }
          *sp++ = p;
        } break;
        case ZEROG: { const Slot& s = gs[*ip++]; SPEND(s.size) std::memset(gb + s.off, 0, s.size); } break;
        case ZEROL: { const Slot& s = ls[*ip++]; SPEND(s.size) std::memset(lb + s.off, 0, s.size); } break;

        case LOADXG: { const Slot& s = gs[*ip++]; ELEMENT(p, s, gb, sp[-1], c.globals) sp[-1] = Fetch(s.type, p); } break;
        case LOADXL: { const Slot& s = ls[*ip++]; ELEMENT(p, s, lb, sp[-1], funcs[fn].objs) sp[-1] = Fetch(s.type, p); } break;
        case STOXG: { const Slot& s = gs[*ip++]; sp -= 2; ELEMENT(p, s, gb, sp[0], c.globals) Put(s.type, p, sp[1]); } break;
        case STOXL: { const Slot& s = ls[*ip++]; sp -= 2; ELEMENT(p, s, lb, sp[0], funcs[fn].objs) Put(s.type, p, sp[1]); } break;
        case LOADXGI: { const Slot& s = gs[*ip++]; const Slot& i = ls[*ip++]; ELEMENT(p, s, gb, LOCAL(i), c.globals) *sp++ = Fetch(s.type, p); } break;
        case LOADXLI: { const Slot& s = ls[*ip++]; const Slot& i = ls[*ip++]; ELEMENT(p, s, lb, LOCAL(i), funcs[fn].objs) *sp++ = Fetch(s.type, p); } break;
        case STOXGI: { const Slot& s = gs[*ip++]; const Slot& i = ls[*ip++]; --sp; ELEMENT(p, s, gb, LOCAL(i), c.globals) Put(s.type, p, *sp); } break;
        case STOXLI: { const Slot& s = ls[*ip++]; const Slot& i = ls[*ip++]; --sp; ELEMENT(p, s, lb, LOCAL(i), funcs[fn].objs) Put(s.type, p, *sp); } break;

        case LOADP: { const int t = *ip++, o = *ip++; PLACE(p, sp[-1], o, SizeOf(t), false) sp[-1] = Fetch(t, p); } break;
        case STOP: { const int t = *ip++, o = *ip++; sp -= 2; PLACE(p, sp[0], o, SizeOf(t), true) Put(t, p, sp[1]); } break;
        case ADDKP: { const int t = *ip++, o = *ip++, n = *ip++; --sp; PLACE(p, *sp, o, SizeOf(t), true) Put(t, p, Add(Fetch(t, p), n)); } break;
        case LOADPG: { const Slot& s = gs[*ip++]; const int t = *ip++, o = *ip++; PLACE(p, Fetch(I64, gb + s.off), o, SizeOf(t), false) *sp++ = Fetch(t, p); } break;
        case LOADPL: { const Slot& s = ls[*ip++]; const int t = *ip++, o = *ip++; PLACE(p, Fetch(I64, lb + s.off), o, SizeOf(t), false) *sp++ = Fetch(t, p); } break;
        case COPY: { const int n = *ip++; SPEND(n) sp -= 2; PLACE(to, sp[0], 0, n, true) PLACE(from, sp[1], 0, n, false) std::memmove(to, from, n); } break;
        case WITHIN: { const int n = *ip++; if (uint64_t(sp[-1]) >= uint64_t(n)) [[unlikely]] { STOP_AT(INDEX, sp[-1], n, nullptr) } } break;

        case ADD: BIN(Add(a, b))
        case SUB: BIN(Sub(a, b))
        case MUL: BIN(Mul(a, b))
        case DIV: { const int64_t b = *--sp, a = sp[-1]; if (!b) [[unlikely]] { STOP_AT(ZERO, 0, 0, nullptr) } sp[-1] = b == -1 ? Sub(0, a) : a / b; } break;  //the least / -1 goes round
        case REM: { const int64_t b = *--sp, a = sp[-1]; if (!b) [[unlikely]] { STOP_AT(ZERO, 0, 0, nullptr) } sp[-1] = b == -1 ? 0 : a % b; } break;
        case AND: BIN(a & b)
        case OR: BIN(a | b)
        case XOR: BIN(a ^ b)
        case SHL: BIN(int64_t(uint64_t(a) << (b & 63)))  //by 0 to 63, going round, as the processor does
        case SHR: BIN(a >> (b & 63))
        case ELEM: {
          const int n = *ip++;
          const int64_t k = *--sp;
          if (k > BIAS / n || k < -(BIAS / n)) [[unlikely]] { STOP_AT(FAR, k, 0, nullptr) }  //it would come out in another block
          sp[-1] = Add(sp[-1], k * n);
        } break;
        case ADDV: { const Word n = *ip++; sp[-1] = Add(sp[-1], n); } break;
        case MULV: { const Word n = *ip++; sp[-1] = Mul(sp[-1], n); } break;
        case DIVV: { const Word n = *ip++; sp[-1] /= n; } break;
        case REMV: { const Word n = *ip++; sp[-1] %= n; } break;
        case NEG: sp[-1] = Sub(0, sp[-1]); break;
        case NOT: sp[-1] = !sp[-1]; break;
        case FLIP: sp[-1] = ~sp[-1]; break;

        case FADD: BIN(Bits(Dec(a) + Dec(b)))
        case FSUB: BIN(Bits(Dec(a) - Dec(b)))
        case FMUL: BIN(Bits(Dec(a) * Dec(b)))
        case FDIV: BIN(Bits(Dec(a) / Dec(b)))
        case FNEG: sp[-1] = Bits(-Dec(sp[-1])); break;
        case FEQ: BIN(Dec(a) == Dec(b))
        case FLT: BIN(Dec(a) < Dec(b))
        case FLE: BIN(Dec(a) <= Dec(b))
        case TOF: sp[-1] = Bits(double(sp[-1])); break;
        case TOI: { const double d = Dec(sp[-1]); if (!(d >= -0x1p63 && d < 0x1p63)) [[unlikely]] { STOP_AT(NODIGITS, 0, 0, nullptr) } sp[-1] = int64_t(d); } break;

        #define TYPED(O) case O: { const int t = *ip++; const int64_t b = *--sp; Fault f = NONE; sp[-1] = Typed<O>(t, sp[-1], b, f); if (f != NONE) [[unlikely]] { STOP_AT(f, t, b, nullptr) } } break;
        TYPED(ADDT) TYPED(SUBT) TYPED(MULT) TYPED(DIVT) TYPED(REMT) TYPED(SHLT) TYPED(SHRT)
        #undef TYPED
        case NEGT: { const int t = *ip++; Fault f = NONE; sp[-1] = Typed<SUBT>(t, 0, sp[-1], f); if (f != NONE) [[unlikely]] { STOP_AT(f, t, 0, nullptr) } } break;
        case LTU: BIN(uint64_t(a) < uint64_t(b))
        case GEU: BIN(uint64_t(a) >= uint64_t(b))
        case GTU: BIN(uint64_t(a) > uint64_t(b))
        case LEU: BIN(uint64_t(a) <= uint64_t(b))
        case CONV: { const int f = *ip++, t = *ip++; bool bad = false; sp[-1] = Convert(f, t, sp[-1], bad); if (bad) [[unlikely]] { STOP_AT(NODIGITS, 0, 0, nullptr) } } break;
        case MATH: { const int f = *ip++; sp[-1] = Bits(Maths1(f, Dec(sp[-1]))); } break;
        case MATH2: { const int f = *ip++; --sp; sp[-1] = Bits(MathsOf2(f, Dec(sp[-1]), Dec(*sp))); } break;
        case ALLOC: {
          SPEND(uint64_t(sp[-1]) < MOST_BYTES ? sp[-1] : 0)
          const int64_t p = Ask(sp[-1], nb);
          if (!p) [[unlikely]] { STOP_AT(MEMORY, 0, 0, nullptr) }
          sp[-1] = p;
          hk = heap.data();
          hb = MOST_BLOCKS - heap.size();
        } break;
        case FREE: {
          const int64_t p = *--sp;
          if (!p) { break; }
          const int k = Asked(p);
          if (k < 0) [[unlikely]] { STOP_AT(k == -2 ? TWICE : NOTASKED, 0, 0, nullptr) }
          Give(k);
        } break;
        case RESIZE: {
          const int64_t n = *--sp, p = sp[-1];
          const int k = p ? Asked(p) : 0;
          if (k < 0) [[unlikely]] { STOP_AT(k == -2 ? TWICE : NOTASKED, 0, 0, nullptr) }
          SPEND(uint64_t(n) < MOST_BYTES ? n : 0)
          const int64_t q = Ask(n, nb);
          if (!q) [[unlikely]] { STOP_AT(MEMORY, 0, 0, nullptr) }
          if (p) { std::memcpy(heap[Asked(q)].base, heap[k].base, std::min<int64_t>(n, heap[k].size)); Give(k); }
          sp[-1] = q;
          hk = heap.data();
          hb = MOST_BLOCKS - heap.size();
        } break;
        case OUTBY: {  //one value, as a form says
          const std::string& f = c.texts[*ip++];
          const char what = f.back();
          char b[1500];  //the longest decimal, 999 wide
          if (what == 's') {
            const int64_t p = *--sp;
            PLACE(from, p, 0, 1, false)
            const Block* k = BlockOf(uint32_t(p >> POS_BITS) & (MOST_BLOCKS - 1), nb);
            const size_t dot = f.find('.');
            const int64_t room = k->base + k->size - from, most = dot == std::string::npos ? room : std::min<int64_t>(room, std::atoi(f.c_str() + dot + 1));
            const int64_t n = strnlen((const char*)from, most);
            SPEND(n)
            if (n == room) [[unlikely]] { STOP_AT(POINTER, p, n, nullptr) }
            const bool left = f.find('-') != std::string::npos;
            size_t i = 1;
            while (std::strchr("-+ #0", f[i])) { i++; }
            const int64_t wide = std::atoi(f.c_str() + i) - n;
            if (wide > 0 && !left) { out.append(wide, ' '); }
            out.append((const char*)from, std::min<int64_t>(n, lim.printed + 1));
            if (wide > 0 && left) { out.append(wide, ' '); }
          }
          else {
            const std::string h = f.substr(0, f.size() - 1) + (std::strchr("duxXo", what) ? "ll" : "") + what;
            const int n = what == 'c' ? std::snprintf(b, sizeof(b), h.c_str(), int(*--sp)) : std::strchr("duxXo", what) ? std::snprintf(b, sizeof(b), h.c_str(), (long long)*--sp) : std::snprintf(b, sizeof(b), h.c_str(), Dec(*--sp));
            out.append(b, std::clamp<int>(n, 0, sizeof(b) - 1));
          }
          if (out.size() > lim.printed) [[unlikely]] { STOP_AT(PRINTED, 0, 0, nullptr) }
        } break;
        case OUTV: { out += std::to_string(*--sp); out += '\n'; if (out.size() > lim.printed) [[unlikely]] { STOP_AT(PRINTED, 0, 0, nullptr) } } break;
        case OUTC: { out += char(*--sp); if (out.size() > lim.printed) [[unlikely]] { STOP_AT(PRINTED, 0, 0, nullptr) } } break;
        case OUTF: { char b[40]; std::snprintf(b, sizeof(b), "%.17g\n", Dec(*--sp)); out += b; if (out.size() > lim.printed) [[unlikely]] { STOP_AT(PRINTED, 0, 0, nullptr) } } break;
        case OUTS: {  //up to its 0, which has to be in the block
          --sp;
          PLACE(p, *sp, 0, 1, false)
          const Block& b = *BlockOf(uint32_t(*sp >> POS_BITS) & (MOST_BLOCKS - 1), nb);
          const int64_t room = b.base + b.size - p;
          const int64_t n = strnlen((const char*)p, room);
          SPEND(n)
          out.append((const char*)p, std::min<int64_t>(n, lim.printed + 1));
          if (out.size() > lim.printed) [[unlikely]] { STOP_AT(PRINTED, 0, 0, nullptr) }
          if (n == room) [[unlikely]] { STOP_AT(POINTER, *sp, n, nullptr) }
        } break;
        case GIVE: {  //as OUTS
          --sp;
          PLACE(p, *sp, 0, 1, false)
          const Block& b = *BlockOf(uint32_t(*sp >> POS_BITS) & (MOST_BLOCKS - 1), nb);
          const int64_t room = b.base + b.size - p;
          const int64_t n = strnlen((const char*)p, room);
          SPEND(n)
          if (n == room) [[unlikely]] { STOP_AT(POINTER, *sp, n, nullptr) }
          if (given.size() >= MOST_GIVEN) [[unlikely]] { STOP_AT(BLOCKS, 0, 0, nullptr) }
          given.emplace_back((const char*)p, n);
        } break;
        case ASK: {
          const std::string& what = c.texts[*ip++];
          refused = what;
          if (!ask) { STOP_AT(NOBODY, 0, 0, nullptr) }
          refused = ask(what, given);
          given.clear();
          if (!refused.empty()) { STOP_AT(REFUSED, 0, 0, nullptr) }
        } break;
        default: __builtin_unreachable();  //Check let none through
      }
    }
    done:
    #undef STOP_AT
    #undef PLACE
    #undef SPEND
    #undef ELEMENT
    #undef JUMP
    #undef BIN
    #undef COMPARES
    #undef CHANGE
    #undef LOCAL
    ran.steps = lim.steps - left;
    ran.ok = fault == NONE;
    if (ran.ok) { return; }
    out.resize(std::min(out.size(), lim.printed));
    ran.in = funcs[fn].name;
    const int at = ip - funcs[fn].code.data() - (fault != STEPS);  //inside the instruction it stopped at; out of steps: the next
    for (const auto& [from, what] : funcs[fn].at) { if (from <= at) { ran.at = what; } }
    ran.err = Why(fault, fa, fb, fo, nb);
  }

  std::string Why(Fault f, int64_t a, int64_t b, const Object* o, uint32_t nb) const {
    auto n = [](int64_t v) { return std::to_string(v); };
    switch (f) {
      case INDEX: return "place " + n(a) + " is outside " + (o ? o->name : "an array") + ", which has " + n(b) + " (0 to " + n(b - 1) + ")";
      case POINTER: {
        const uint32_t k = uint32_t(a >> POS_BITS) & (MOST_BLOCKS - 1);
        const int64_t off = (a & (BIAS * 2 - 1)) - BIAS + b;
        if (k == 0) { return "it used a pointer to nowhere"; }
        const Block* at = BlockOf(k, nb);
        if (at == &blocks[0] || uint64_t(a) >> (POS_BITS + BLOCK_BITS) != at->use || !at->base) { return "it used a pointer to something that's gone"; }
        return "it used a pointer outside " + at->obj->name + ": " + (off < 0 ? n(-off) + " bytes before its start" : "at byte " + n(off) + " of its " + n(at->size));
      }
      case FIXED: return "it tried to change a text that can't change";
      case ZERO: return "it divided by zero";
      case FAR: return "it moved a pointer by " + n(a) + ", farther than anything is";
      case STEPS: return "it was still going after " + std::to_string(lim.steps) + " steps";
      case MEMORY: return "it used up the " + n(lim.memory) + " bytes it may have";
      case CALLS: return "its calls went " + n(a) + " deep";
      case BLOCKS: return "it pointed to too many things at once";
      case PRINTED: return "it printed more than the " + n(lim.printed) + " bytes it may";
      case NODIGITS: return "a decimal is too big to be a whole number";
      case OVER: return "a number came to more than its " + n(SizeOf(a) * 8) + " bits hold, and what's then isn't defined";
      case SHIFT: return "it moved the bits of a " + n(SizeOf(a) * 8) + "-bit number by " + n(b) + ", and what's then isn't defined";
      case NOBODY: return "it asks for something to be done (" + refused + "), and nothing here does that";
      case REFUSED: return refused;
      case NOTASKED: return "it gave back memory it never asked for";
      case TWICE: return "it gave back the same memory twice";
      default: return "";
    }
  }
};

inline Ran Run(Code& c, const Limits& lim = {}, const Asking& ask = {}) {
  Ran r;
  r.err = Check(c);
  if (!r.err.empty()) { r.err = "its instructions aren't sound: " + r.err; return r; }
  Machine m(c, lim);
  m.ask = ask;
  return m.Run();
}

}
