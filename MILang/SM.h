#pragma once
#include <vector>
#include <memory>
#include <iostream>
#include <cstdlib>
#include <cstring>
#include "OCS.h"
#include "Structure/Object.h"
#include "Structure/EObject.h"
#include "EmbeddedData.h"
#include "typing.h"

/*IMPLEMENTING OPCODE EXECUTION HERE*/
/*Instead having many instructions for each primitive type,
  we just have mov and load functions for each type,
  and use 64-bit internally for operations
  MOVING FROM: LITERALS (embedded), POINTERS, LOCAL VARIABLES
*/
//The previous version (one std::vector per call, index-based) is in Clutter/SM_v1.h

/*VM LIMITS: memory is allocated once so pointers into it stay valid*/
const int STACK_WORDS = 1 << 20;      //operand stack (values kept across calls live here too)
const int STACK_SLACK = 4096;         //room one function can push before its next call
const int LOCALS_BYTES = 16 << 20;    //every active call's locals
const int MAX_CALLS = 1 << 20;
//The stack starts this far (mod 4096) from the locals: if both started at the same place in
//  a page, the CPU would think stack writes might change the locals it reads (4K aliasing)
//  and wait for them, which made some programs 35% slower
const int STACK_SKEW = 2048;

//Where an object lives in its frame, and how to read it
//  ty is what Fetch/Put use: the primitive code, or 0 (8 bytes) for pointers
struct Slot {
  int32_t off;
  ty_t ty;
};

//Read/write a value of primitive code pc (see Slot), 8 bytes is the common case
//  (always inlined: in a big program like mirun GCC would otherwise call them)
[[gnu::always_inline]] inline intptr_t Fetch(ty_t pc, bv_t* p) {
  switch (pc) {
    case 0: case 1: return int64(p);
    case 2: return int32(p);
    case 3: return uint32(p);
    case 4: return int16(p);
    case 5: return uint16(p);
    case 6: return int8(p);
    default: return uint8(p);
  }
}
[[gnu::always_inline]] inline void Put(ty_t pc, bv_t* p, intptr_t v) {
  switch (pc) {
    case 0: case 1: int64(p) = v; break;
    case 2: case 3: int32(p) = v; break;
    case 4: case 5: int16(p) = v; break;
    default: int8(p) = v; break;
  }
}
//The primitive code for a full type code (pointers are 8 bytes)
inline ty_t PrimOf(ty_t tcode) { return isPointer(tcode) ? 0 : prim_code(tcode); }

//A function as the VM runs it, decoded once when the binary loads
struct FuncDesc {
  op_t* exec;
  std::vector<Slot> slots; //one per object, plus one more whose off is the data size
  int size;                //bytes for the locals, rounded up so the next call stays aligned

  FuncDesc(EFunction ef) : exec{ef.exec}, slots() {
    for (int k = 0; k <= ef.Total(); k++) {
      slots.push_back(Slot{ef.Index(k), k < ef.Total() ? PrimOf(ef.types[k]) : ty_t(0)});
    }
    size = (ef.DataSize() + 15) & ~15;
  }
};

//One active call: where to go back to and whose locals were in use
struct CallRec {
  op_t* ret;
  bv_t* base;
  Slot* slots;
};

struct SM;

/*CORE: *************************************************************
  The running part of SM: one is made locally by SM::main(), so the
  compiler can keep its registers (ip, sp, ...) in CPU registers.
  Don't take its address or pass it to anything that isn't inlined
*********************************************************************/
struct Core {
  op_t* ip;        //next word of code
  intptr_t* sp;    //one past the stack top
  bv_t* lb;        //current call's locals
  Slot* ls;        //  and where each one is
  bv_t* lend;      //end of the locals in use
  bv_t* fb;        //frame objects (globals)
  Slot* fs;
  FuncDesc* funcs;
  std::vector<CallRec>& callstk;
  intptr_t* stklimit;
  bv_t* loclimit;
  bool failed = false; //stopped by an error
  
  inline Core(SM& sm);
  
  //Take the next word of code (an operand)
  op_t V() { return *ip++; }
  //*** Utility: get the reverse (indexed) stack value, 1 = top ***
  intptr_t& get_RSV(int k) { return *(sp - k); }
  intptr_t& Top() { return sp[-1]; }
  intptr_t PopV() { return *--sp; }
  void PushV(intptr_t v) { *sp++ = v; }
  
  //Addresses of frame objects and the current call's locals
  bv_t* FAddr(int k) { return fb + fs[k].off; }
  bv_t* LAddr(int k) { return lb + ls[k].off; }
  //Value of the function local named by the next operand
  intptr_t LocalV() { Slot& s = ls[V()]; return Fetch(s.ty, lb + s.off); }
  
  //Stops the program: point at a QUIT so the main loop ends normally
  void Fail(const char* msg) {
    static op_t quit = static_cast<op_t>(OC::QUIT);
    std::cerr << msg << std::endl;
    failed = true;
    ip = &quit;
  }
  
  /*STACK MANAGEMENT*/
  void Push() { PushV(0); }
  void PushW() { PushV(V()); }
  void PushL() { //operand is 4 words holding an 8 byte value
    int64_t v;
    std::memcpy(&v, ip, sizeof(v));
    ip += sizeof(v) / sizeof(op_t);
    PushV(v);
  }
  void PushD() { //operand: N, then N words of data, which we skip
    op_t n = V();
    PushV(reinterpret_cast<intptr_t>(ip));
    ip += n;
  }
  void Pop() { sp--; }
  void Dup() { PushV(Top()); }
  
  /*CONTROL FLOW: offsets count from the word after the operand*/
  void JumpFwd() { op_t off = V(); ip += off; }
  void JumpBack() { op_t off = V(); ip -= off; }
  //Jumping if 0 makes it work well with loop conditions (the condition is always popped)
  void JumpCondFwd() { op_t off = V();
    if (PopV() == 0) { ip += off; }
  }
  void JumpCondBack() { op_t off = V();
    if (PopV() == 0) { ip -= off; }
  }
  void JumpTrueFwd() { op_t off = V();
    if (PopV() != 0) { ip += off; }
  }
  void JumpTrueBack() { op_t off = V();
    if (PopV() != 0) { ip -= off; }
  }
  //Compare and jump: pops b, then a, and jumps if a OP b
  void JumpF(bool c) { op_t off = V(); if (c) { ip += off; } }
  void JumpB(bool c) { op_t off = V(); if (c) { ip -= off; } }
  void JEqF() { sp -= 2; JumpF(sp[0] == sp[1]); }
  void JNeF() { sp -= 2; JumpF(sp[0] != sp[1]); }
  void JLtF() { sp -= 2; JumpF(sp[0] < sp[1]); }
  void JGeF() { sp -= 2; JumpF(sp[0] >= sp[1]); }
  void JGtF() { sp -= 2; JumpF(sp[0] > sp[1]); }
  void JLeF() { sp -= 2; JumpF(sp[0] <= sp[1]); }
  void JEqB() { sp -= 2; JumpB(sp[0] == sp[1]); }
  void JNeB() { sp -= 2; JumpB(sp[0] != sp[1]); }
  void JLtB() { sp -= 2; JumpB(sp[0] < sp[1]); }
  void JGeB() { sp -= 2; JumpB(sp[0] >= sp[1]); }
  void JGtB() { sp -= 2; JumpB(sp[0] > sp[1]); }
  void JLeB() { sp -= 2; JumpB(sp[0] <= sp[1]); }
  //Compare with an immediate and jump: operands n, offset. Pops a, jumps if a OP n
  void JEqVF() { intptr_t n = V(); JumpF(PopV() == n); }
  void JNeVF() { intptr_t n = V(); JumpF(PopV() != n); }
  void JLtVF() { intptr_t n = V(); JumpF(PopV() < n); }
  void JGeVF() { intptr_t n = V(); JumpF(PopV() >= n); }
  void JGtVF() { intptr_t n = V(); JumpF(PopV() > n); }
  void JLeVF() { intptr_t n = V(); JumpF(PopV() <= n); }
  void JEqVB() { intptr_t n = V(); JumpB(PopV() == n); }
  void JNeVB() { intptr_t n = V(); JumpB(PopV() != n); }
  void JLtVB() { intptr_t n = V(); JumpB(PopV() < n); }
  void JGeVB() { intptr_t n = V(); JumpB(PopV() >= n); }
  void JGtVB() { intptr_t n = V(); JumpB(PopV() > n); }
  void JLeVB() { intptr_t n = V(); JumpB(PopV() <= n); }
  //Compare a function local with an immediate and jump: operands local, n, offset
  void JEqLVF() { intptr_t a = LocalV(); intptr_t n = V(); JumpF(a == n); }
  void JNeLVF() { intptr_t a = LocalV(); intptr_t n = V(); JumpF(a != n); }
  void JLtLVF() { intptr_t a = LocalV(); intptr_t n = V(); JumpF(a < n); }
  void JGeLVF() { intptr_t a = LocalV(); intptr_t n = V(); JumpF(a >= n); }
  void JGtLVF() { intptr_t a = LocalV(); intptr_t n = V(); JumpF(a > n); }
  void JLeLVF() { intptr_t a = LocalV(); intptr_t n = V(); JumpF(a <= n); }
  void JEqLVB() { intptr_t a = LocalV(); intptr_t n = V(); JumpB(a == n); }
  void JNeLVB() { intptr_t a = LocalV(); intptr_t n = V(); JumpB(a != n); }
  void JLtLVB() { intptr_t a = LocalV(); intptr_t n = V(); JumpB(a < n); }
  void JGeLVB() { intptr_t a = LocalV(); intptr_t n = V(); JumpB(a >= n); }
  void JGtLVB() { intptr_t a = LocalV(); intptr_t n = V(); JumpB(a > n); }
  void JLeLVB() { intptr_t a = LocalV(); intptr_t n = V(); JumpB(a <= n); }
  void Call() {
    FuncDesc& f = funcs[V()];
    if (int(callstk.size()) >= MAX_CALLS || lend + f.size > loclimit || sp > stklimit) {
      Fail("Stack overflow (too many nested calls)");
      return;
    }
    callstk.push_back(CallRec{ip, lb, ls});
    lb = lend;
    lend += f.size;
    std::memset(lb, 0, f.size); //locals start at 0 on every call
    ls = f.slots.data();
    ip = f.exec;
  }
  void Ret() {
    CallRec& c = callstk.back();
    lend = lb;
    ip = c.ret;
    lb = c.base;
    ls = c.slots;
    callstk.pop_back();
  }
  
  /*DATA MOVEMENT*/
  void Move() { int a = V(); int b = V(); get_RSV(a) = get_RSV(b); }
  void Swap() { int a = V(); int b = V(); std::swap(get_RSV(a), get_RSV(b)); }
  void LoadF() { Slot& s = fs[V()]; PushV(Fetch(s.ty, fb + s.off)); }
  void LoadL() { PushV(LocalV()); }
  void StoreF() { Slot& s = fs[V()]; Put(s.ty, fb + s.off, PopV()); }
  void StoreL() { Slot& s = ls[V()]; Put(s.ty, lb + s.off, PopV()); }
  //++/--, +=/-= in place
  [[gnu::always_inline]] void Step(Slot& s, bv_t* base, intptr_t d) { bv_t* p = base + s.off; Put(s.ty, p, Fetch(s.ty, p) + d); }
  void IncF() { Step(fs[V()], fb, 1); }
  void DecF() { Step(fs[V()], fb, -1); }
  void IncL() { Step(ls[V()], lb, 1); }
  void DecL() { Step(ls[V()], lb, -1); }
  void AddToF() { Step(fs[V()], fb, PopV()); }
  void SubToF() { Step(fs[V()], fb, -PopV()); }
  void AddToL() { Step(ls[V()], lb, PopV()); }
  void SubToL() { Step(ls[V()], lb, -PopV()); }
  void AddLToF() { Slot& s = fs[V()]; Step(s, fb, LocalV()); }
  void SubLToF() { Slot& s = fs[V()]; Step(s, fb, -LocalV()); }
  void AddLToL() { Slot& s = ls[V()]; Step(s, lb, LocalV()); }
  void SubLToL() { Slot& s = ls[V()]; Step(s, lb, -LocalV()); }
  //Element k of array object s (the element size comes from its type)
  bv_t* ElemAt(Slot& s, bv_t* base, intptr_t k) { return base + s.off + k * (1 << (3 - (s.ty >> 1))); }
  void LoadXF() { Slot& s = fs[V()]; Top() = Fetch(s.ty, ElemAt(s, fb, Top())); }
  void LoadXL() { Slot& s = ls[V()]; Top() = Fetch(s.ty, ElemAt(s, lb, Top())); }
  void StoreXF() { Slot& s = fs[V()]; intptr_t v = PopV(); Put(s.ty, ElemAt(s, fb, PopV()), v); }
  void StoreXL() { Slot& s = ls[V()]; intptr_t v = PopV(); Put(s.ty, ElemAt(s, lb, PopV()), v); }
  //  the index is in a function local (second operand)
  void LoadXFI() { Slot& s = fs[V()]; intptr_t k = LocalV(); PushV(Fetch(s.ty, ElemAt(s, fb, k))); }
  void LoadXLI() { Slot& s = ls[V()]; intptr_t k = LocalV(); PushV(Fetch(s.ty, ElemAt(s, lb, k))); }
  void StoreXFI() { Slot& s = fs[V()]; intptr_t k = LocalV(); Put(s.ty, ElemAt(s, fb, k), PopV()); }
  void StoreXLI() { Slot& s = ls[V()]; intptr_t k = LocalV(); Put(s.ty, ElemAt(s, lb, k), PopV()); }
  //Addresses of objects (pointers are real addresses on the stack)
  void AddrF() { PushV(reinterpret_cast<intptr_t>(FAddr(V()))); }
  void AddrL() { PushV(reinterpret_cast<intptr_t>(LAddr(V()))); }
  //Through a pointer, the operand is the type code of what's there and an offset
  //  to add to the address (see MEMOP_SHIFT)
  bv_t* MemAt(op_t w, intptr_t a) { return reinterpret_cast<bv_t*>(a) + (w >> MEMOP_SHIFT); }
  ty_t MemType(op_t w) { return PrimOf(w & MEMOP_TYPE); }
  void LoadP() { op_t w = V(); Top() = Fetch(MemType(w), MemAt(w, Top())); }
  void StoreP() { op_t w = V();
    intptr_t v = PopV();
    Put(MemType(w), MemAt(w, PopV()), v);
  }
  void IncP() { op_t w = V();
    bv_t* p = MemAt(w, PopV());
    Put(MemType(w), p, Fetch(MemType(w), p) + 1);
  }
  void DecP() { op_t w = V();
    bv_t* p = MemAt(w, PopV());
    Put(MemType(w), p, Fetch(MemType(w), p) - 1);
  }
  //LOADP through a pointer variable (p->x): operands are the variable and LOADP's operand
  void LoadPF() { intptr_t a = int64(FAddr(V())); op_t w = V(); PushV(Fetch(MemType(w), MemAt(w, a))); }
  void LoadPL() { intptr_t a = int64(LAddr(V())); op_t w = V(); PushV(Fetch(MemType(w), MemAt(w, a))); }
  void Copy() { op_t n = V();
    bv_t* src = reinterpret_cast<bv_t*>(PopV());
    bv_t* dst = reinterpret_cast<bv_t*>(PopV());
    std::memmove(dst, src, n);
  }
  void ZeroF() { int k = V(); std::memset(FAddr(k), 0, fs[k + 1].off - fs[k].off); }
  void ZeroL() { int k = V(); std::memset(LAddr(k), 0, ls[k + 1].off - ls[k].off); }
  
  /*BINARY OPS: pop the right operand, replace the left with the result*/
  void Leq() { intptr_t r = PopV(); Top() = Top() <= r; }
  void Geq() { intptr_t r = PopV(); Top() = Top() >= r; }
  void Lt() { intptr_t r = PopV(); Top() = Top() < r; }
  void Gt() { intptr_t r = PopV(); Top() = Top() > r; }
  void Eq() { intptr_t r = PopV(); Top() = Top() == r; }
  void Neq() { intptr_t r = PopV(); Top() = Top() != r; }
  
  void Add() { intptr_t r = PopV(); Top() += r; }
  void Sub() { intptr_t r = PopV(); Top() -= r; }
  void Mul() { intptr_t r = PopV(); Top() *= r; }
  void Div() { intptr_t r = PopV(); Top() /= r; }
  void Rem() { intptr_t r = PopV(); Top() %= r; }
  void And() { intptr_t r = PopV(); Top() &= r; }
  void Or() { intptr_t r = PopV(); Top() |= r; }
  void Xor() { intptr_t r = PopV(); Top() ^= r; }
  void Shl() { intptr_t r = PopV(); Top() <<= r; }
  void Shr() { intptr_t r = PopV(); Top() >>= r; }
  void Elem() { op_t sz = V(); intptr_t r = PopV(); Top() += r * sz; }
  void AddV() { Top() += V(); }
  void SubV() { Top() -= V(); }
  void MulV() { Top() *= V(); }
  void DivV() { Top() /= V(); }
  void RemV() { Top() %= V(); }
  
  /*UNARY OPS: change the stack top in place*/
  void Neg() { Top() = -Top(); }
  void LNot() { Top() = !Top(); }
  void BNot() { Top() = ~Top(); }
  
  /*OUTPUT (std::cout flushes when the program ends)*/
  void OutV() { std::cout << PopV() << '\n'; }
  void OutC() { std::cout << char(PopV()); }
  void OutS() { std::cout << reinterpret_cast<const char*>(PopV()); }
  
  //Runs one instruction, false once the program has stopped
  //  (always inlined into the main loop, so the registers stay in CPU registers)
  [[gnu::always_inline]] bool Execute() { 
    switch(static_cast<OC>(V())) {
      case OC::NOP: break;
      case OC::QUIT: return false;

      case OC::PUSH: Push(); break;
      case OC::PUSHV: PushW(); break;
      case OC::PUSHL: PushL(); break;
      case OC::PUSHD: PushD(); break;
      case OC::POP: Pop(); break;
      case OC::DUP: Dup(); break;

      case OC::JMPF: JumpFwd(); break;
      case OC::JMPB: JumpBack(); break;
      case OC::JCCF: JumpCondFwd(); break;
      case OC::JCCB: JumpCondBack(); break;
      case OC::JCTF: JumpTrueFwd(); break;
      case OC::JCTB: JumpTrueBack(); break;
      case OC::JEQF: JEqF(); break;
      case OC::JNEF: JNeF(); break;
      case OC::JLTF: JLtF(); break;
      case OC::JGEF: JGeF(); break;
      case OC::JGTF: JGtF(); break;
      case OC::JLEF: JLeF(); break;
      case OC::JEQB: JEqB(); break;
      case OC::JNEB: JNeB(); break;
      case OC::JLTB: JLtB(); break;
      case OC::JGEB: JGeB(); break;
      case OC::JGTB: JGtB(); break;
      case OC::JLEB: JLeB(); break;
      case OC::JEQVF: JEqVF(); break;
      case OC::JNEVF: JNeVF(); break;
      case OC::JLTVF: JLtVF(); break;
      case OC::JGEVF: JGeVF(); break;
      case OC::JGTVF: JGtVF(); break;
      case OC::JLEVF: JLeVF(); break;
      case OC::JEQVB: JEqVB(); break;
      case OC::JNEVB: JNeVB(); break;
      case OC::JLTVB: JLtVB(); break;
      case OC::JGEVB: JGeVB(); break;
      case OC::JGTVB: JGtVB(); break;
      case OC::JLEVB: JLeVB(); break;
      case OC::JEQLVF: JEqLVF(); break;
      case OC::JNELVF: JNeLVF(); break;
      case OC::JLTLVF: JLtLVF(); break;
      case OC::JGELVF: JGeLVF(); break;
      case OC::JGTLVF: JGtLVF(); break;
      case OC::JLELVF: JLeLVF(); break;
      case OC::JEQLVB: JEqLVB(); break;
      case OC::JNELVB: JNeLVB(); break;
      case OC::JLTLVB: JLtLVB(); break;
      case OC::JGELVB: JGeLVB(); break;
      case OC::JGTLVB: JGtLVB(); break;
      case OC::JLELVB: JLeLVB(); break;
      case OC::CALL: Call(); break;
      case OC::RET: Ret(); break;

      case OC::MOV: Move(); break;
      case OC::SWAP: Swap(); break;
      case OC::LOADF: LoadF(); break;
      case OC::LOADL: LoadL(); break;
      case OC::STOF: StoreF(); break;
      case OC::STOL: StoreL(); break;
      case OC::INCF: IncF(); break;
      case OC::DECF: DecF(); break;
      case OC::INCL: IncL(); break;
      case OC::DECL: DecL(); break;
      case OC::ADDTOF: AddToF(); break;
      case OC::SUBTOF: SubToF(); break;
      case OC::ADDTOL: AddToL(); break;
      case OC::SUBTOL: SubToL(); break;
      case OC::ADDLTOF: AddLToF(); break;
      case OC::SUBLTOF: SubLToF(); break;
      case OC::ADDLTOL: AddLToL(); break;
      case OC::SUBLTOL: SubLToL(); break;
      case OC::LOADXF: LoadXF(); break;
      case OC::LOADXL: LoadXL(); break;
      case OC::STOXF: StoreXF(); break;
      case OC::STOXL: StoreXL(); break;
      case OC::LOADXFI: LoadXFI(); break;
      case OC::LOADXLI: LoadXLI(); break;
      case OC::STOXFI: StoreXFI(); break;
      case OC::STOXLI: StoreXLI(); break;
      case OC::ADDRF: AddrF(); break;
      case OC::ADDRL: AddrL(); break;
      case OC::LOADP: LoadP(); break;
      case OC::STOP: StoreP(); break;
      case OC::INCP: IncP(); break;
      case OC::DECP: DecP(); break;
      case OC::LOADPF: LoadPF(); break;
      case OC::LOADPL: LoadPL(); break;
      case OC::COPY: Copy(); break;
      case OC::ZEROF: ZeroF(); break;
      case OC::ZEROL: ZeroL(); break;

      case OC::LEQ: Leq(); break;
      case OC::GEQ: Geq(); break;
      case OC::LT: Lt(); break;
      case OC::GT: Gt(); break;
      case OC::EQ: Eq(); break;
      case OC::NEQ: Neq(); break;

      case OC::ADD: Add(); break;
      case OC::SUB: Sub(); break;
      case OC::MUL: Mul(); break;
      case OC::DIV: Div(); break;
      case OC::REM: Rem(); break;
      case OC::AND: And(); break;
      case OC::OR:  Or(); break;
      case OC::XOR: Xor(); break;
      case OC::SHL: Shl(); break;
      case OC::SHR: Shr(); break;
      case OC::ELEM: Elem(); break;
      case OC::ADDV: AddV(); break;
      case OC::SUBV: SubV(); break;
      case OC::MULV: MulV(); break;
      case OC::DIVV: DivV(); break;
      case OC::REMV: RemV(); break;
      case OC::NEG: Neg(); break;
      case OC::LNOT: LNot(); break;
      case OC::BNOT: BNot(); break;

      case OC::OUTV: OutV(); break;
      case OC::OUTC: OutC(); break;
      case OC::OUTS: OutS(); break;

      default:
        std::cerr << "Unknown opcode " << int(ip[-1]) << std::endl;
        failed = true;
        return false;
    }
    return true;
  }
};

/*SM: ****************************************************************
  ctor loads the binary and decodes its functions
  void main() runs it with a Core until QUIT
*********************************************************************/
struct SM {
  EmbeddedData bin;
  Frame mf;
  std::vector<FuncDesc> funcs;   //the frame's functions, then main last
  std::vector<CallRec> callstk;  //main isn't in here: it never returns
  std::unique_ptr<bv_t[]> mem;   //the locals, then the operand stack (see STACK_SKEW)
  bv_t* locmem;
  intptr_t* stk;
  std::vector<Slot> fslots;      //frame objects (globals)
  intptr_t* sp;                  //where the stack top was left
  bool failed = false;           //the program stopped with an error
  
  //Stops the program if the binary couldn't be loaded (Frame needs real data)
  static bv_t* Loaded(bv_t* p) {
    if (p == nullptr) {
      std::cerr << "No program loaded" << std::endl;
      std::exit(1);
    }
    return p;
  }
  
  SM(const char* fname = BinaryName) : SM(EmbeddedData(fname)) {}
  //From a binary already in memory (EmbeddedData has a ctor for a byte vector)
  SM(EmbeddedData&& ed) : bin(std::move(ed)), mf(Loaded(bin.Data())),
    funcs(), callstk(), mem(new bv_t[LOCALS_BYTES + STACK_SKEW + STACK_WORDS * sizeof(intptr_t) + 64]) {
    locmem = reinterpret_cast<bv_t*>((reinterpret_cast<uintptr_t>(mem.get()) + 63) & ~uintptr_t(63));
    stk = reinterpret_cast<intptr_t*>(locmem + LOCALS_BYTES + STACK_SKEW);
    for (int k = 0; k < mf.ff.Total(); k++) {
      funcs.push_back(FuncDesc(EFunction(mf.GetFuncPointer(k))));
    }
    funcs.push_back(FuncDesc(EFunction(mf.exec)));
    for (int k = 0; k <= mf.of.Total(); k++) {
      fslots.push_back(Slot{mf.of.Index(k), k < mf.of.Total() ? PrimOf(mf.of.types[k]) : ty_t(0)});
    }
    sp = stk;
  }
  
  //Values on the operand stack (a finished program leaves 0)
  int Depth() { return sp - stk; }
  
  //The main loop: never inlined itself, and everything it calls is inlined into it
  //  (flatten), so the loop compiles the same in every driver and Core stays in registers.
  //  align-loops: where the loop lands in memory changed its speed by up to 35%
  [[gnu::noinline, gnu::flatten, gnu::optimize("align-loops=64")]] void main() {
    Core c(*this);
    while (c.Execute()) {}
    sp = c.sp;
    failed = c.failed;
    std::cout.flush();
  }
};

//Starts in main, with its locals at the bottom of the locals memory
Core::Core(SM& sm) : callstk(sm.callstk) {
  FuncDesc& m = sm.funcs.back();
  ip = m.exec;
  sp = sm.stk;
  lb = sm.locmem;
  std::memset(lb, 0, m.size);
  ls = m.slots.data();
  lend = lb + m.size;
  fb = sm.mf.of.od.data();
  fs = sm.fslots.data();
  funcs = sm.funcs.data();
  stklimit = sm.stk + STACK_WORDS - STACK_SLACK;
  loclimit = sm.locmem + LOCALS_BYTES;
}
