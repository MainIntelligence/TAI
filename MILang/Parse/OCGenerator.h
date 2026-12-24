#pragma once
#include <vector>
#include <initializer_list>
#include <string>
#include <cstring>
#include <unordered_map>
#include <iostream>
#include "../typing.h"
#include "../OCS.h"
#include "../Primitive.h"
#include "../Structure/DObject.h"
#include "AST.h"
#include "SYConverter.h" //IsAssignOp
// Sample Opcodes for your target Virtual Machine
//enum class Opcode { PUSH_CONST, STORE_LOCAL, ADD, JUMP_FALSE, JUMP };

/*
struct Instruction {
    OC op;
    int operand = 0;
};*/

const ty_t INT_TYPE = 0;  //tymap["int"]
const ty_t CHAR_TYPE = 6; //tymap["char"]
//A char (printed as a character), not a pointer
bool isCharType(ty_t ty) { return !isPointer(ty) && !isStruct(ty) && size_code(ty) == 3; }

struct ScopeInfo {
   //ind_t layer = 0; //Which layer (frame or function right now)
   //CG tracks layer for now (once we enter func, current object list completes)
   ind_t i = 0;  //index of the object (operand of LOAD/STO/INC/DEC/ADDR)
   ty_t ty = 0;  //its type code (the element type for arrays)
   bool frame = false; //frame object (top level variable), otherwise a function local
   int count = 0;      //array length (0: not an array)
   bool cnst = false;  //const (for pointers: what they point to is const)
};

//The type of an expression's value (arrays have become pointers to their first element)
//  a struct's "value" on the stack is its address
struct ExprType {
  ty_t ty = INT_TYPE;
  bool cnst = false; //const value (for pointers: what they point to is const)
};

//STRUCTS: members are laid out in order, each aligned to its own size (structs to
//  their largest member), the size is rounded up so arrays of them stay aligned
struct MemberInfo {
  std::string name;
  ty_t ty = 0;      //the element type for arrays
  int count = 0;    //array length (0: not an array)
  bool cnst = false;
  int offset = 0;   //bytes from the start of the struct
};
struct StructInfo {
  std::string name;
  std::vector<MemberInfo> members;
  std::unordered_map<std::string, int> byname; //member name to its index in members
  int size = 0;
  int align = 1;
  bool variant = false; //holds one member at a time: its index (int16) is at offset 0,
                        //  the value at every member's offset (the same for all of them)
};
//Type of a variant's tag (int16)
const ty_t VARIANT_TAG = 4;

struct FuncInfo {
  int index = 0;      //operand of CALL (index in the frame's function list)
  int nparams = 0;
  bool value = true;  //returns a value (false for void)
  ExprType ret;       //the type it returns
  std::vector<ExprType> params;
};

//Something that can be assigned: a variable, or memory whose address is on the stack
struct LValue {
  bool mem = false;  //address on the stack (LOADP/STOP), otherwise the variable si
  bool x = false;    //an element of the array variable si, its index on the stack (LOADX/STOX)
  int xi = -1;       //  or in function local xi instead (LOADXFI/STOXFI), nothing on the stack
  int off = 0;       //bytes to add to the address (folded into the LOADP/STOP operand)
  ScopeInfo si;
  ty_t ty = 0;
  bool cnst = false;
  //Can't be changed (a const pointer can be pointed elsewhere, what it points to can't change)
  bool Locked() const { return cnst && !isPointer(ty); }
  //Its address or index is on the stack
  bool OnStack() const { return mem && xi < 0; }
};

//Jumps waiting for the end of the loop they're in
struct LoopInfo {
  std::vector<int> breaks;    //patched to after the loop
  std::vector<int> continues; //patched to the loop's step
};

//Where a conditional branch goes: a word already emitted (jumping back), or forward
//  jumps that get patched once the target is reached
struct BranchTarget {
  int back = -1;        //word to jump back to (-1: forward)
  std::vector<int> fwd; //operands of the forward jumps
};

//Comparisons to their compare-and-jump opcode, from JEQF (or JEQB) on
//  pairs are opposites: k ^ 1 inverts a comparison
std::unordered_map<std::string, int> cmpjumpmap {
 {"==", 0}, {"!=", 1}, {"<", 2}, {">=", 3}, {">", 4}, {"<=", 5}
};

//Binary operator symbols to the opcode that performs them (&& and || are jumps)
std::unordered_map<std::string, OC> binopmap {
 {"<=", OC::LEQ}, {">=", OC::GEQ}, {"<", OC::LT}, {">", OC::GT},
 {"!=", OC::NEQ}, {"==", OC::EQ},
 {"+", OC::ADD}, {"-", OC::SUB}, {"*", OC::MUL}, {"/", OC::DIV}, {"%", OC::REM},
 {"&", OC::AND}, {"|", OC::OR}, {"^", OC::XOR},
 {"<<", OC::SHL}, {">>", OC::SHR}
};
//Comparisons to the opcode of their opposite (for until loops)
std::unordered_map<std::string, OC> invertmap {
 {"<", OC::GEQ}, {"<=", OC::GT}, {">", OC::LEQ}, {">=", OC::LT},
 {"==", OC::NEQ}, {"!=", OC::EQ}
};
//Prefix unary operator symbols to their opcode (++, --, * and & are handled separately)
std::unordered_map<std::string, OC> unopmap {
 {"-", OC::NEG}, {"!", OC::LNOT}, {"~", OC::BNOT}
};

/*CodeGenerator: ********************************************************
  GenerateProgram(root, funcs, structs) lays out the structs, then writes main
  into mainf, each function into funcs (in CALL index order) and top level
  variables into globals.
  Check failed afterwards for errors.
*************************************************************************/
struct CodeGenerator {
  CodeGenerator(const ASTPool& pool, const std::vector<std::string>& toks,
                const std::vector<int>* lns = nullptr)
    : ast(pool), tokens(toks), lines(lns) {}

  const ASTPool& ast; //codes syntax tree
  const std::vector<std::string>& tokens; //AST nodes index into these
  const std::vector<int>* lines; //line of each token (for errors), optional
  bool failed = false;

  //variable names to their objects, one map per block (innermost last)
  //  scopes[0] holds the top level variables (frame objects)
  std::vector<std::unordered_map<std::string, ScopeInfo>> scopes;
  std::unordered_map<std::string, FuncInfo> funcmap; //function names
  const FuncInfo* curf = nullptr; //function being generated (nullptr in main)
  int retslot = -1;  //its local holding where a returned struct goes
  int ntemps = 0;    //hidden objects made for struct results (named $0, $1, ...)
  std::vector<LoopInfo> loops;    //loops we're in (innermost last)
  std::vector<StructInfo> structs; //index is in the struct's type code
  std::unordered_map<std::string, int> structmap; //struct names to their index

  DFunction fn;      //function being generated: its objects (DOFrame) and code
  int lastAt = -1;   //where the last instruction starts (-1: a jump lands after it)
  int prevAt = -1;   //  and the one before it
  DFunction mainf;   //finished main
  std::vector<DFunction> funcs; //finished functions
  DOFrame globals;   //frame objects (top level variables)

  //Report an error at token toki (-1 for none)
  void Error(int toki, const std::string& msg) {
    failed = true;
    std::cerr << "Error";
    if (toki >= 0) {
      std::cerr << " (";
      if (lines != nullptr) { std::cerr << "line " << (*lines)[toki] << ", "; }
      std::cerr << "at '" << tokens[toki] << "')";
    }
    std::cerr << ": " << msg << std::endl;
  }

  //Appends dv as whole op_t words, returns the index of the last word written
  template <typename T>
  int emit(const T& dv) {
    static_assert(sizeof(T) % sizeof(op_t) == 0, "code is made of whole op_t words");
    const op_t * pd = reinterpret_cast<const op_t*>(&dv);
    fn.code.insert(fn.code.end(), pd, pd + sizeof(T) / sizeof(op_t));
    return fn.code.size() - 1;
  }
  //An opcode: starts an instruction (remembered for TakeAddConst)
  int emit(const OC& op) {
    prevAt = lastAt;
    lastAt = fn.code.size();
    fn.code.push_back(op_t(op));
    return fn.code.size() - 1;
  }
  template <typename... T>
  int emitop(const OC& op, const T& ... dvs) {
    emit(op); (emit(dvs), ...);
    return fn.code.size() - 1;
  }
  //Overwrite already emitted code at index i (used to patch jump offsets)
  template <typename T>
  void changeCode(int i, const T& v) {
    static_assert(sizeof(T) % sizeof(op_t) == 0, "code is made of whole op_t words");
    const op_t * pd = reinterpret_cast<const op_t*>(&v);
    std::copy(pd, pd + sizeof(T) / sizeof(op_t), fn.code.begin() + i);
  }
  //Patch the jump operand at index i with offset off (must fit in one op_t word)
  void patchJump(int i, int off) {
    if (off < 0 || off > UINT16_MAX) {
      Error(-1, "Jump offset " + std::to_string(off) + " doesn't fit in 2 bytes");
      return;
    }
    changeCode(i, op_t(off));
  }
  /*JUMPS: offsets count in words from the word after the jump's operand*/
  //Emit a forward jump with its offset left to patchHere, returns the operand index
  int emitJump(OC op) { return emitop(op, op_t(0)); }
  //Make the forward jump with operand at i land at the next emitted word
  void patchHere(int i) { lastAt = prevAt = -1; patchJump(i, fn.code.size() - (i + 1)); }
  //The next word's index, as a target to jump back to
  int Here() { lastAt = prevAt = -1; return fn.code.size(); }
  //Emit a backward jump to the word at target
  void emitJumpBack(OC op, int target) {
    int i = emitop(op, op_t(0));
    patchJump(i, i + 1 - target);
  }
  //Jump to t: fop forward, or its backward version bop (imms: operands before the offset)
  void EmitJumpTo(OC fop, OC bop, BranchTarget& t, std::initializer_list<op_t> imms = {}) {
    emit(t.back >= 0 ? bop : fop);
    for (op_t w : imms) { emit(w); }
    int i = emit(op_t(0));
    if (t.back >= 0) { patchJump(i, i + 1 - t.back); }
    else { t.fwd.push_back(i); }
  }
  void PatchHere(BranchTarget& t) { for (int j : t.fwd) { patchHere(j); } }

  //Gives the sequence of instructions (generated by generate)
  const std::vector<op_t>& getBytecode() const { return fn.code; }

  /*TYPES*/
  //TYPE token and pointer depth to a type code (false and an error if it isn't usable)
  bool ResolveType(int typei, int ptr, ty_t& ty) {
    ty_t base;
    auto rv = tymap.find(tokens[typei]);
    if (rv != tymap.end()) { base = rv->second; }
    else {
      auto sv = structmap.find(tokens[typei]);
      if (sv == structmap.end()) { Error(typei, "Unknown type"); return false; }
      base = make_struct(sv->second);
    }
    if (ptr > 7) { Error(typei, "Too many '*' (max 7)"); return false; }
    ty = base + ptr * POINTER_ONE;
    return true;
  }
  //Bytes in one value of type ty (one element for arrays)
  int TypeSize(ty_t ty) const { return isStruct(ty) ? structs[StructIndex(ty)].size : prim_size(ty); }
  int TypeAlign(ty_t ty) const { return isStruct(ty) ? structs[StructIndex(ty)].align : prim_size(ty); }
  std::string TypeName(ty_t ty) const {
    if (!isStruct(ty)) { return "a value"; }
    const StructInfo& st = structs[StructIndex(ty)];
    return (st.variant ? "variant " : "struct ") + st.name;
  }
  //A pointer to const can't be put where it would let the const change
  void CheckConstDrop(ty_t dst, bool dstCnst, const ExprType& src, int toki) {
    if (isPointer(dst) && isPointer(src.ty) && src.cnst && !dstCnst) {
      Error(toki, "Points to a const: needs a const pointer (const TYPE *)");
    }
  }

  //A token of expression id to report errors at (-1 if there's none)
  int TokOf(nid_t id) const {
    if (id == NullNode) { return -1; }
    const NodeData& nd = ast.getNode(id).data;
    if (auto n = std::get_if<StringExpr>(&nd)) { return n->toki; }
    if (auto n = std::get_if<VarRefExpr>(&nd)) { return n->namei; }
    if (auto n = std::get_if<IndexExpr>(&nd)) { return n->bracketi; }
    if (auto n = std::get_if<MemberExpr>(&nd)) { return n->opi; }
    if (auto n = std::get_if<PreExpr>(&nd)) { return n->opi; }
    if (auto n = std::get_if<PostExpr>(&nd)) { return n->opi; }
    if (auto n = std::get_if<BinaryOpExpr>(&nd)) { return n->opi; }
    if (auto n = std::get_if<CallExpr>(&nd)) { return n->namei; }
    if (auto n = std::get_if<InitListExpr>(&nd)) { return n->bracei; }
    return -1;
  }

  //The type of the value of expression id (doesn't generate any code)
  ExprType TypeOf(nid_t id) {
    if (id == NullNode) { return {}; }
    const NodeData& nd = ast.getNode(id).data;
    if (auto n = std::get_if<LiteralExpr>(&nd)) { return {n->chr ? CHAR_TYPE : INT_TYPE, false}; }
    if (std::holds_alternative<StringExpr>(nd)) { return {make_pointer(CHAR_TYPE), true}; }
    if (auto n = std::get_if<VarRefExpr>(&nd)) {
      ScopeInfo si;
      if (!Lookup(tokens[n->namei], si)) { return {}; }
      if (si.count != 0) { return {make_pointer(si.ty), si.cnst}; } //array: its first element
      return {si.ty, si.cnst};
    }
    if (auto n = std::get_if<IndexExpr>(&nd)) { return Deref(TypeOf(n->base)); }
    if (auto n = std::get_if<MemberExpr>(&nd)) {
      bool cnst;
      const MemberInfo* m = FindMember(*n, cnst, false);
      if (m == nullptr) { return {}; }
      if (m->count != 0) { return {make_pointer(m->ty), cnst}; }
      return {m->ty, cnst};
    }
    if (auto n = std::get_if<PreExpr>(&nd)) {
      const std::string& op = tokens[n->opi];
      if (op == "*") { return Deref(TypeOf(n->right)); }
      if (op == "&") { return AddressType(n->right); }
      if (IsStep(op)) { return TypeOf(n->right); }
      return {};
    }
    if (auto n = std::get_if<PostExpr>(&nd)) { return TypeOf(n->left); }
    if (auto n = std::get_if<BinaryOpExpr>(&nd)) {
      const std::string& op = tokens[n->opi];
      if (op != "+" && op != "-") { return {}; }
      ExprType l = TypeOf(n->left), r = TypeOf(n->right);
      if (isPointer(l.ty) && isPointer(r.ty)) { return {}; } //p - q: a count
      if (isPointer(l.ty)) { return l; }
      if (isPointer(r.ty)) { return r; }
      return {};
    }
    if (auto n = std::get_if<CallExpr>(&nd)) {
      auto rv = funcmap.find(tokens[n->namei]);
      if (rv != funcmap.end()) { return rv->second.ret; }
    }
    return {};
  }
  ExprType Deref(const ExprType& t) {
    if (!isPointer(t.ty)) { return {}; }
    return {deref_type(t.ty), t.cnst};
  }
  //Is id a whole array (a variable or a member)? Its value is its first element's address
  bool IsArrayExpr(nid_t id) {
    const NodeData& nd = ast.getNode(id).data;
    if (auto n = std::get_if<VarRefExpr>(&nd)) {
      ScopeInfo si;
      return Lookup(tokens[n->namei], si) && si.count != 0;
    }
    if (auto n = std::get_if<MemberExpr>(&nd)) {
      bool cnst;
      const MemberInfo* m = FindMember(*n, cnst, false);
      return m != nullptr && m->count != 0;
    }
    return false;
  }
  //The type of &X
  ExprType AddressType(nid_t id) {
    ExprType t = TypeOf(id);
    if (IsArrayExpr(id)) { return t; } //&array: its first element
    if (PointerDepth(t.ty) == 7) { return {}; }
    return {make_pointer(t.ty), t.cnst};
  }

  /*STRUCTS*/
  //Lay out each struct (in definition order, so members can use earlier structs)
  void DefineStructs(const std::vector<nid_t>& sids) {
    for (nid_t sid : sids) {
      const StructDecl& sd = std::get<StructDecl>(ast.getNode(sid).data);
      if ((int)structs.size() >= MAX_STRUCTS) { Error(sd.namei, "Too many structs (max 256)"); return; }
      int idx = structs.size();
      structs.emplace_back();
      structs.back().name = tokens[sd.namei];
      structs.back().variant = sd.variant;
      structmap[tokens[sd.namei]] = idx;
      int off = 0, align = 1;
      for (nid_t k = 0; k < sd.memberCount; k++) {
        const VarDeclStmt& md = std::get<VarDeclStmt>(ast.getNode(ast.argList[sd.memberStart + k]).data);
        ty_t ty;
        if (!ResolveType(md.typei, md.ptr, ty)) { continue; }
        if (isStruct(ty) && StructIndex(ty) == idx) {
          Error(md.namei, "A struct can't contain itself (use a pointer)");
          continue;
        }
        int count = 0;
        if (md.array) {
          const LiteralExpr* lit = md.length == NullNode ? nullptr : std::get_if<LiteralExpr>(&ast.getNode(md.length).data);
          if (lit == nullptr || lit->value < 1 || lit->value > UINT16_MAX) {
            Error(md.namei, "Array length must be a constant number above 0");
            continue;
          }
          count = int(lit->value);
        }
        StructInfo& st = structs[idx];
        if (st.byname.count(tokens[md.namei]) != 0) { Error(md.namei, "Member already declared"); continue; }
        if (sd.variant) { //every alternative starts after the tag, placed below
          if (count != 0) { Error(md.namei, "A variant can't hold an array (put it in a struct)"); continue; }
          if (md.cnst) { Error(md.namei, "A variant's alternatives can't be const"); continue; }
          st.byname[tokens[md.namei]] = st.members.size();
          st.members.push_back(MemberInfo{tokens[md.namei], ty, 0, false, 0});
          if (TypeSize(ty) > off) { off = TypeSize(ty); }
          if (TypeAlign(ty) > align) { align = TypeAlign(ty); }
          continue;
        }
        int al = TypeAlign(ty);
        off = (off + al - 1) / al * al;
        st.byname[tokens[md.namei]] = st.members.size();
        st.members.push_back(MemberInfo{tokens[md.namei], ty, count, md.cnst, off});
        off += TypeSize(ty) * (count != 0 ? count : 1);
        if (al > align) { align = al; }
      }
      if (sd.variant) { //[tag][value]: off is the largest alternative
        if (align < 2) { align = 2; }
        int voff = (2 + align - 1) / align * align;
        for (MemberInfo& m : structs[idx].members) { m.offset = voff; }
        off += voff;
      }
      structs[idx].align = align;
      structs[idx].size = (off + align - 1) / align * align;
      if (structs[idx].size > UINT16_MAX) { Error(sd.namei, "Struct too large (max 65535 bytes)"); }
    }
  }
  //The member BASE.NAME / BASE->NAME refers to, cnst: it can't be changed
  //  report: give an error if there isn't one
  const MemberInfo* FindMember(const MemberExpr& n, bool& cnst, bool report) {
    ExprType bt = TypeOf(n.base);
    ty_t sty = bt.ty;
    if (tokens[n.opi] == "->") {
      if (PointerDepth(sty) != 1 || !isStruct(deref_type(sty))) {
        if (report) { Error(n.opi, "'->' needs a pointer to a struct"); }
        return nullptr;
      }
      sty = deref_type(sty);
    } else if (!isStruct(sty)) {
      if (report) {
        bool ptr = PointerDepth(sty) == 1 && isStruct(deref_type(sty));
        Error(n.opi, ptr ? "Use '->' on a pointer to a struct" : "'.' needs a struct");
      }
      return nullptr;
    }
    const StructInfo& st = structs[StructIndex(sty)];
    if (st.variant && report) {
      Error(n.opi + 1, "A variant's value can only be read with match (" + st.name + " " + tokens[n.opi + 1] + " can only be set, with '= value')");
      return nullptr;
    }
    auto rv = st.byname.find(tokens[n.opi + 1]);
    if (rv == st.byname.end()) {
      if (report) { Error(n.opi + 1, "No member named that in struct " + st.name); }
      return nullptr;
    }
    const MemberInfo& m = st.members[rv->second];
    cnst = bt.cnst || m.cnst;
    return &m;
  }
  //Push the address of BASE.NAME / BASE->NAME
  const MemberInfo* GenMemberAddress(const MemberExpr& n, bool& cnst) {
    const MemberInfo* m = FindMember(n, cnst, true);
    if (m == nullptr) { return nullptr; }
    if (tokens[n.opi] == "->" || IsCall(n.base)) { generate(n.base); } //the pointer, or where f() put its struct
    else { GenAddressOf(n.base, n.opi); }
    EmitAddConst(m->offset);
    return m;
  }

  //The variant BASE.NAME / BASE->NAME is an alternative of (nullptr if it isn't one)
  const StructInfo* VariantOf(const MemberExpr& n) {
    ty_t sty = TypeOf(n.base).ty;
    if (tokens[n.opi] == "->") {
      if (PointerDepth(sty) != 1) { return nullptr; }
      sty = deref_type(sty);
    }
    if (!isStruct(sty) || isPointer(sty) || !structs[StructIndex(sty)].variant) { return nullptr; }
    return &structs[StructIndex(sty)];
  }
  //V.ALT = VALUE: the value, then which alternative it is (after the value is worked
  //  out, so nothing can see the new tag with the old value)
  void GenVariantSet(const MemberExpr& n, const StructInfo& st, int opi, nid_t value) {
    const std::string& alt = tokens[n.opi + 1];
    if (tokens[opi] != "=") { Error(opi, "Only '=' can set a variant (use match to read it)"); return; }
    auto rv = st.byname.find(alt);
    if (rv == st.byname.end()) { Error(n.opi + 1, "No alternative named that in variant " + st.name); return; }
    const MemberInfo& m = st.members[rv->second];
    if (TypeOf(n.base).cnst) { Error(opi, "Can't change a const"); return; }
    if (tokens[n.opi] == "." && FromCall(n.base)) { Error(opi, "Can't set a variant a function returned"); return; }
    ExprType vt = TypeOf(value);
    if (isStruct(m.ty) && vt.ty != m.ty) { Error(opi, "Needs a " + TypeName(m.ty)); return; }
    if (tokens[n.opi] == "->") { generate(n.base); } //[a]
    else { GenAddressOf(n.base, n.opi); }
    EmitDup();                                       //[a a]
    EmitAddConst(m.offset);                          //[a a+off]
    if (isStruct(m.ty)) {
      generate(value);
      emitop(OC::COPY, op_t(TypeSize(m.ty)));
    } else {
      int mo = TakeAddConst();
      CheckConstDrop(m.ty, false, vt, opi);
      GenValue(value, opi);
      emitop(OC::STOP, MemOp(m.ty, mo));
    }                                                //[a]
    EmitLiteral(rv->second);
    emitop(OC::STOP, MemOp(VARIANT_TAG));
  }
  //match (V) { case ALT NAME: ... }: NAME is a copy of the value, so changing V in the
  //  arm can't make it be read as the wrong type. Every alternative needs an arm (or default)
  void GenMatch(const MatchStmt& node) {
    ExprType t = TypeOf(node.subject);
    if (!isStruct(t.ty) || isPointer(t.ty) || !structs[StructIndex(t.ty)].variant) {
      Error(node.keyi, "match needs a variant");
      return;
    }
    const StructInfo& st = structs[StructIndex(t.ty)];
    //check the arms, the default one goes last
    std::vector<const MatchArm*> arms;
    std::vector<int> alts; //alternative of each arm (-1: default)
    std::vector<bool> covered(st.members.size(), false);
    const MatchArm* def = nullptr;
    for (nid_t k = 0; k < node.armCount; k++) {
      const MatchArm& arm = std::get<MatchArm>(ast.getNode(ast.argList[node.armStart + k]).data);
      if (tokens[arm.alti] == "default") {
        if (def != nullptr) { Error(arm.alti, "match already has a default"); return; }
        def = &arm;
        continue;
      }
      auto rv = st.byname.find(tokens[arm.alti]);
      if (rv == st.byname.end()) { Error(arm.alti, "No alternative named that in variant " + st.name); return; }
      if (covered[rv->second]) { Error(arm.alti, "That alternative already has a case"); return; }
      covered[rv->second] = true;
      arms.push_back(&arm); alts.push_back(rv->second);
    }
    if (def != nullptr) { arms.push_back(def); alts.push_back(-1); }
    else {
      for (size_t a = 0; a < covered.size(); a++) {
        if (!covered[a]) {
          Error(node.keyi, "match doesn't handle " + st.members[a].name + " (add a case for it, or a default)");
          return;
        }
      }
    }
    if (arms.empty()) { return; } //match (v) { default: } with nothing in it
    EnterScope();
    //its address: a variable's is known, anything else is kept in a hidden local
    ScopeInfo var, ptr;
    const VarRefExpr* vr = std::get_if<VarRefExpr>(&ast.getNode(node.subject).data);
    bool isvar = vr && Lookup(tokens[vr->namei], var) && var.count == 0;
    if (!isvar) {
      ptr = allocate("$m" + std::to_string(ntemps++), t.ty + POINTER_ONE);
      generate(node.subject);
      EmitStore(ptr);
    }
    auto addr = [&]() { if (isvar) { EmitAddr(var); } else { EmitLoad(ptr); } };
    addr();
    EmitLoadP(VARIANT_TAG); //[tag]
    std::vector<int> ends;
    for (size_t k = 0; k < arms.size(); k++) {
      BranchTarget next;
      if (k + 1 < arms.size()) { //the last arm needs no test: nothing else is left
        EmitDup();
        EmitJumpTo(OC::JNEVF, OC::JNEVB, next, {op_t(alts[k])});
      }
      emit(OC::POP);
      EnterScope();
      if (arms[k]->bindi >= 0) {
        if (alts[k] < 0) { Error(arms[k]->bindi, "default has no value to name"); }
        else {
          const MemberInfo& m = st.members[alts[k]];
          if (scopes.back().count(tokens[arms[k]->bindi]) != 0) { Error(arms[k]->bindi, "Already declared"); }
          ScopeInfo b = allocate(tokens[arms[k]->bindi], m.ty);
          if (isStruct(m.ty)) {
            EmitAddr(b); addr(); EmitAddConst(m.offset);
            emitop(OC::COPY, op_t(TypeSize(m.ty)));
          } else {
            addr(); EmitAddConst(m.offset); EmitLoadP(m.ty);
            EmitStore(b);
          }
        }
      }
      generate(arms[k]->body);
      ExitScope();
      if (k + 1 < arms.size()) { ends.push_back(emitJump(OC::JMPF)); }
      PatchHere(next);
    }
    for (int e : ends) { patchHere(e); }
    ExitScope();
  }
  bool IsCall(nid_t e) { return std::holds_alternative<CallExpr>(ast.getNode(e).data); }
  //A member of a struct a function returned (f().x, f().a.b): can't be assigned
  bool FromCall(nid_t e) {
    while (true) {
      const MemberExpr* m = std::get_if<MemberExpr>(&ast.getNode(e).data);
      if (m == nullptr || tokens[m->opi] != ".") { return IsCall(e); }
      e = m->base;
    }
  }

  /*SCOPES & VARIABLES*/
  void EnterScope() { scopes.emplace_back(); }
  void ExitScope() { scopes.pop_back(); }
  //Declarations at the top of main become frame objects
  bool AtGlobalScope() const { return curf == nullptr && scopes.size() == 1; }

  //Find a variable, innermost scope first (false if not declared)
  bool Lookup(const std::string& name, ScopeInfo& si) const {
    for (auto s = scopes.rbegin(); s != scopes.rend(); s++) {
      auto rv = s->find(name);
      if (rv != s->end()) { si = rv->second; return true; }
    }
    return false;
  }
  //Adds an object of type ty named in the current scope (a frame object at top level)
  //  count: array length (0 for a single value)
  ScopeInfo allocate(const std::string& name, ty_t ty, int count = 0, bool cnst = false) {
    ScopeInfo si{0, ty, AtGlobalScope(), count, cnst};
    DOFrame& objs = si.frame ? globals : fn;
    si.i = objs.tcodes.size();
    if (count != 0) { objs.push_type(make_array(ty), count, TypeSize(ty)); }
    else { objs.push_type(ty, 1, TypeSize(ty)); }
    scopes.back()[name] = si;
    return si;
  }
  //The variable named by token namei (false and an error if undeclared)
  bool VarOf(int namei, ScopeInfo& si) {
    if (Lookup(tokens[namei], si)) { return true; }
    Error(namei, "Undeclared variable");
    return false;
  }
  //Objects start at 0 (frame objects when loaded, locals at each call), so a
  //  declaration only has to clear its object if it can run again: in a loop
  bool FreshMemory() const { return loops.empty(); }
  void EmitLoad(const ScopeInfo& si) { emitop(si.frame ? OC::LOADF : OC::LOADL, op_t(si.i)); }
  void EmitStore(const ScopeInfo& si) { emitop(si.frame ? OC::STOF : OC::STOL, op_t(si.i)); }
  void EmitAddr(const ScopeInfo& si) { emitop(si.frame ? OC::ADDRF : OC::ADDRL, op_t(si.i)); }
  void EmitZero(const ScopeInfo& si) { emitop(si.frame ? OC::ZEROF : OC::ZEROL, op_t(si.i)); }
  //Address of the byte off bytes into object si
  void EmitAddrAt(const ScopeInfo& si, int off) { EmitAddr(si); EmitAddConst(off); }
  void EmitStep(const std::string& op, const ScopeInfo& si) {
    OC oc = op == "++" ? (si.frame ? OC::INCF : OC::INCL) : (si.frame ? OC::DECF : OC::DECL);
    emitop(oc, op_t(si.i));
  }
  void EmitDup() { emit(OC::DUP); }
  //Push a literal: PUSH is 0, one word operand if it fits, else 4 words
  void EmitLiteral(int64_t v) {
    if (v == 0) { emit(OC::PUSH); }
    else if (v > 0 && v <= UINT16_MAX) { emitop(OC::PUSHV, op_t(v)); }
    else { emitop(OC::PUSHL, v); }
  }
  //Add v to the stack top (nothing for 0, ADDV/SUBV if it fits in a word)
  void EmitAddConst(int64_t v) {
    if (v == 0) { return; }
    if (v > 0 && v <= UINT16_MAX) { emitop(OC::ADDV, op_t(v)); }
    else if (v < 0 && v >= -int64_t(UINT16_MAX)) { emitop(OC::SUBV, op_t(-v)); }
    else { EmitLiteral(v); emit(OC::ADD); }
  }
  //True if the last instruction is op with one operand (and nothing jumps past it)
  bool LastIs(OC op) {
    return lastAt >= 0 && int(fn.code.size()) == lastAt + 2 && fn.code[lastAt] == op_t(op);
  }
  //Removes the last instruction (checked with LastIs), returns its operand
  op_t DropLast() {
    op_t v = fn.code[lastAt + 1];
    fn.code.resize(lastAt);
    lastAt = prevAt;
    prevAt = -1;
    return v;
  }
  //If the last instruction is ADDV n (and nothing jumps past it) remove it and return n,
  //  so the LOADP/STOP/INCP/DECP that uses the address can add it instead
  int TakeAddConst() {
    if (!LastIs(OC::ADDV) || fn.code[lastAt + 1] > MAX_MEMOP_OFF) { return 0; }
    return DropLast();
  }
  //Operand of LOADP/STOP/INCP/DECP: the value's type and an offset (see MEMOP_SHIFT)
  op_t MemOp(ty_t ty, int off = 0) { return op_t(value_code(ty) | off << MEMOP_SHIFT); }
  //Value at the address on the stack (plus an ADDV just before it)
  //  a pointer variable just loaded becomes LOADPF/LOADPL (p->x)
  void EmitLoadP(ty_t ty) {
    int off = TakeAddConst();
    if (LastIs(OC::LOADL)) { emitop(OC::LOADPL, DropLast(), MemOp(ty, off)); }
    else if (LastIs(OC::LOADF)) { emitop(OC::LOADPF, DropLast(), MemOp(ty, off)); }
    else { emitop(OC::LOADP, MemOp(ty, off)); }
  }
  //True if base is an array variable of plain values (not structs), which LOADX/STOX
  //  index directly: si gets the variable
  bool ArrayVar(nid_t base, ScopeInfo& si) {
    const VarRefExpr* vr = std::get_if<VarRefExpr>(&ast.getNode(base).data);
    return vr && Lookup(tokens[vr->namei], si) && si.count != 0 && !isStruct(si.ty);
  }

  //Push the address of s (with a 0 after it), stored in the code itself
  void EmitString(const std::string& s, int toki) {
    std::vector<bv_t> bytes(s.begin(), s.end());
    bytes.push_back(0);
    if (bytes.size() % sizeof(op_t) != 0) { bytes.push_back(0); }
    size_t nwords = bytes.size() / sizeof(op_t);
    if (nwords > UINT16_MAX) { Error(toki, "String too long"); return; }
    emitop(OC::PUSHD, op_t(nwords));
    for (size_t k = 0; k < nwords; k++) {
      op_t w;
      std::memcpy(&w, &bytes[k * sizeof(op_t)], sizeof(op_t));
      emit(w);
    }
  }
  //generate e, which has to be a plain value (not a struct)
  void GenValue(nid_t e, int toki = -1) {
    if (isStruct(TypeOf(e).ty)) {
      Error(toki >= 0 ? toki : TokOf(e), "A struct can't be used as a value here");
      return;
    }
    generate(e);
  }

  /*POINTERS & ASSIGNMENT*/
  //Push the address of BASE[INDEX], ety gets the element type
  bool GenIndexAddress(const IndexExpr& n, ty_t& ety) {
    ExprType b = TypeOf(n.base);
    if (!isPointer(b.ty)) { Error(n.bracketi, "Can only index an array or a pointer"); return false; }
    ety = deref_type(b.ty);
    int esz = TypeSize(ety);
    generate(n.base);
    const LiteralExpr* lit = std::get_if<LiteralExpr>(&ast.getNode(n.index).data);
    if (lit && lit->value >= -int64_t(UINT16_MAX) && lit->value <= UINT16_MAX) {
      EmitAddConst(lit->value * esz); //constant index: a constant offset
    } else {
      GenValue(n.index, n.bracketi);
      if (esz == 1) { emit(OC::ADD); } else { emitop(OC::ELEM, op_t(esz)); }
    }
    return true;
  }
  //Push the address of X (&X)
  void GenAddressOf(nid_t id, int opi) {
    const NodeData& nd = ast.getNode(id).data;
    if (PointerDepth(TypeOf(id).ty) == 7) { Error(opi, "Too many levels of pointers (max 7)"); return; }
    if (auto n = std::get_if<VarRefExpr>(&nd)) {
      ScopeInfo si;
      if (VarOf(n->namei, si)) { EmitAddr(si); }
    } else if (auto n = std::get_if<IndexExpr>(&nd)) {
      ty_t ety;
      GenIndexAddress(*n, ety);
    } else if (auto n = std::get_if<MemberExpr>(&nd)) {
      bool cnst;
      GenMemberAddress(*n, cnst);
    } else if (auto n = std::get_if<PreExpr>(&nd); n && tokens[n->opi] == "*") {
      if (!isPointer(TypeOf(n->right).ty)) { Error(n->opi, "Can only use * on a pointer"); return; }
      generate(n->right); //&*p is p
    } else { Error(opi, "Can only take the address of a variable, an element or a member"); }
  }
  //A variable, or the address of BASE[INDEX], *POINTER, a member or a struct pushed
  //  False and an error if id can't be assigned
  //  allowX: an array variable's element can be an index (LOADX/STOX), not an address
  bool GenLValue(nid_t id, int opi, LValue& lv, bool allowX = true) {
    if (!GenLValueAddr(id, opi, lv, allowX)) { return false; }
    if (lv.mem && !lv.x && !isStruct(lv.ty)) { lv.off = TakeAddConst(); }
    return true;
  }
  bool GenLValueAddr(nid_t id, int opi, LValue& lv, bool allowX) {
    const NodeData& nd = ast.getNode(id).data;
    if (auto n = std::get_if<VarRefExpr>(&nd)) {
      if (!VarOf(n->namei, lv.si)) { return false; }
      if (lv.si.count != 0) { Error(n->namei, "Can't assign to a whole array"); return false; }
      lv.ty = lv.si.ty; lv.cnst = lv.si.cnst;
      lv.mem = isStruct(lv.ty); //structs are copied by address
      if (lv.mem) { EmitAddr(lv.si); }
      return true;
    }
    if (auto n = std::get_if<IndexExpr>(&nd)) {
      lv.mem = true; lv.cnst = TypeOf(n->base).cnst;
      if (allowX && ArrayVar(n->base, lv.si)) {
        lv.x = true; lv.ty = lv.si.ty;
        GenValue(n->index, n->bracketi);
        if (LastIs(OC::LOADL)) { lv.xi = DropLast(); } //a[i]: LOADXFI/STOXFI read i
        return true;
      }
      return GenIndexAddress(*n, lv.ty);
    }
    if (auto n = std::get_if<MemberExpr>(&nd)) {
      if (tokens[n->opi] == "." && FromCall(n->base)) {
        Error(opi, "Can't assign to a member of a struct a function returned");
        return false;
      }
      const MemberInfo* m = GenMemberAddress(*n, lv.cnst);
      if (m == nullptr) { return false; }
      if (m->count != 0) { Error(n->opi + 1, "Can't assign to a whole array"); return false; }
      lv.mem = true; lv.ty = m->ty;
      return true;
    }
    if (auto n = std::get_if<PreExpr>(&nd); n && tokens[n->opi] == "*") {
      ExprType t = TypeOf(n->right);
      if (!isPointer(t.ty)) { Error(n->opi, "Can only use * on a pointer"); return false; }
      generate(n->right);
      lv.mem = true; lv.ty = deref_type(t.ty); lv.cnst = t.cnst;
      return true;
    }
    Error(opi, "Can only assign to a variable, an element, a member or *pointer");
    return false;
  }
  //Value of lv onto the stack (uses up its address)
  void LvLoad(const LValue& lv) {
    if (lv.x && lv.xi >= 0) { emitop(lv.si.frame ? OC::LOADXFI : OC::LOADXLI, op_t(lv.si.i), op_t(lv.xi)); }
    else if (lv.x) { emitop(lv.si.frame ? OC::LOADXF : OC::LOADXL, op_t(lv.si.i)); }
    else if (lv.mem) { emitop(OC::LOADP, MemOp(lv.ty, lv.off)); }
    else { EmitLoad(lv.si); }
  }
  //Stack top into lv (uses up the value and its address)
  void LvStore(const LValue& lv) {
    if (lv.x && lv.xi >= 0) { emitop(lv.si.frame ? OC::STOXFI : OC::STOXLI, op_t(lv.si.i), op_t(lv.xi)); }
    else if (lv.x) { emitop(lv.si.frame ? OC::STOXF : OC::STOXL, op_t(lv.si.i)); }
    else if (lv.mem) { emitop(OC::STOP, MemOp(lv.ty, lv.off)); }
    else { EmitStore(lv.si); }
  }

  //Emit binary op with both operands on the stack (l under r)
  //  pointer + n moves n elements (ELEM), p - q counts the elements between them
  void EmitArith(const std::string& op, const ExprType& l, const ExprType& r, int opi) {
    if (isStruct(l.ty) || isStruct(r.ty)) { Error(opi, "Can't use '" + op + "' on a struct"); return; }
    bool lp = isPointer(l.ty), rp = isPointer(r.ty);
    if ((op == "+" || op == "-") && (lp || rp)) {
      if (lp && rp) {
        if (op == "+") { Error(opi, "Can't add two pointers"); return; }
        emit(OC::SUB);
        EmitLiteral(TypeSize(deref_type(l.ty)));
        emit(OC::DIV);
      } else if (rp) { //n + p
        if (op == "-") { Error(opi, "Can't subtract a pointer from a number"); return; }
        emitop(OC::SWAP, op_t(1), op_t(2));
        emitop(OC::ELEM, op_t(TypeSize(deref_type(r.ty))));
      } else { //p + n, p - n
        if (op == "-") { emit(OC::NEG); }
        emitop(OC::ELEM, op_t(TypeSize(deref_type(l.ty))));
      }
      return;
    }
    if (lp || rp) {
      auto cmp = invertmap.find(op); //comparing pointers is fine
      if (cmp == invertmap.end() && op != "&&" && op != "||") {
        Error(opi, "Can't use '" + op + "' on a pointer");
        return;
      }
    }
    auto rv = binopmap.find(op);
    if (rv == binopmap.end()) { Error(opi, "Unsupported binary operator"); return; }
    emit(rv->second);
  }
  //With the left operand (of type l) on the stack: generate the right one and op
  //  "+ literal" and "- literal" become ADDV/SUBV (scaled for pointers)
  //  "* / % literal" become MULV/DIVV/REMV
  void EmitBinary(const std::string& op, const ExprType& l, nid_t right, int opi) {
    const LiteralExpr* lit = std::get_if<LiteralExpr>(&ast.getNode(right).data);
    if (lit && (op == "*" || op == "/" || op == "%") && !isPointer(l.ty) && !isStruct(l.ty)
        && lit->value > 0 && lit->value <= UINT16_MAX) {
      emitop(op == "*" ? OC::MULV : op == "/" ? OC::DIVV : OC::REMV, op_t(lit->value));
      return;
    }
    if (lit && (op == "+" || op == "-") && !isStruct(l.ty)
        && lit->value >= -int64_t(UINT16_MAX) && lit->value <= UINT16_MAX) {
      int64_t v = op == "+" ? lit->value : -lit->value;
      if (isPointer(l.ty)) { v *= TypeSize(deref_type(l.ty)); }
      if (v >= -int64_t(UINT16_MAX) && v <= UINT16_MAX) { EmitAddConst(v); return; }
    }
    generate(right);
    EmitArith(op, l, TypeOf(right), opi);
  }

  bool IsStep(const std::string& op) const { return op == "++" || op == "--"; }

  //++X, --X, X++, X-- (post: the value from before the change)
  //  want: leave the value on the stack, otherwise just make the change
  void GenerateStep(int opi, nid_t operand, bool post, bool want) {
    const std::string& op = tokens[opi];
    //plain variables have INC/DEC
    if (auto vr = std::get_if<VarRefExpr>(&ast.getNode(operand).data)) {
      ScopeInfo si;
      if (!VarOf(vr->namei, si)) { return; }
      if (si.count == 0 && !isPointer(si.ty) && !isStruct(si.ty)) {
        if (si.cnst) { Error(opi, "Can't change a const"); return; }
        if (want && post) { EmitLoad(si); }
        EmitStep(op, si);
        if (want && !post) { EmitLoad(si); }
        return;
      }
    }
    LValue lv;
    if (!GenLValue(operand, opi, lv, false)) { return; }
    if (lv.Locked()) { Error(opi, "Can't change a const"); return; }
    if (isStruct(lv.ty)) { Error(opi, "Can't use '" + op + "' on a struct"); return; }
    //values in memory have INCP/DECP
    if (lv.mem && !isPointer(lv.ty)) {
      OC sop = op == "++" ? OC::INCP : OC::DECP;
      op_t mo = MemOp(lv.ty, lv.off);
      if (!want) { emitop(sop, mo); return; }
      EmitDup(); //[addr addr]
      if (post) { //[v addr] then change it
        emitop(OC::LOADP, mo);
        emitop(OC::SWAP, op_t(1), op_t(2));
        emitop(sop, mo);
      } else { emitop(sop, mo); emitop(OC::LOADP, mo); }
      return;
    }
    //pointers move by the size of what they point to
    int64_t d = TypeSize(deref_type(lv.ty));
    if (op == "--") { d = -d; }
    if (lv.mem) { EmitDup(); }       //[addr addr]
    LvLoad(lv);                      //[addr v]
    if (want && post) { EmitDup(); } //[addr v v]
    EmitAddConst(d);                 //[addr v v']
    if (want && !post) { EmitDup(); }   //[addr v' v']
    if (want && lv.mem) { emitop(OC::SWAP, op_t(2), op_t(3)); } //[v addr v']
    LvStore(lv);
  }

  /*FUNCTIONS*/
  //Arguments in order, then CALL. wantValue: the result is used
  //  a struct argument is pushed as its address, the function copies it
  //  a function returning a struct first gets the address to put it at (a hidden object,
  //  or already on the stack: dest), and leaves that address as its value
  void GenerateCall(const CallExpr& node, bool wantValue, bool dest = false) {
    auto rv = funcmap.find(tokens[node.namei]);
    if (rv == funcmap.end()) { Error(node.namei, "Undeclared function"); return; }
    const FuncInfo& fi = rv->second;
    if ((int)node.argCount != fi.nparams) {
      Error(node.namei, "Function takes " + std::to_string(fi.nparams) + " argument(s), got "
        + std::to_string(node.argCount));
      return;
    }
    if (wantValue && !fi.value) { Error(node.namei, "void function has no value"); return; }
    if (isStruct(fi.ret.ty) && !dest) { EmitAddr(allocate("$" + std::to_string(ntemps++), fi.ret.ty)); }
    for (nid_t k = 0; k < node.argCount; k++) {
      nid_t arg = ast.argList[node.argStart + k];
      if (k >= fi.params.size()) { break; }
      const ExprType& pt = fi.params[k];
      if (isStruct(pt.ty)) {
        if (TypeOf(arg).ty != pt.ty) { Error(node.namei, "Argument " + std::to_string(k + 1) + " needs a " + TypeName(pt.ty)); return; }
        generate(arg);
      } else {
        CheckConstDrop(pt.ty, pt.cnst, TypeOf(arg), node.namei);
        GenValue(arg, node.namei);
      }
    }
    emitop(OC::CALL, op_t(fi.index));
    if (!wantValue && fi.value) { emit(OC::POP); } //result isn't used
  }

  //Gives every function its CALL index and types before any code is generated
  void RegisterFunctions(const std::vector<nid_t>& fids) {
    funcs.resize(fids.size());
    for (size_t k = 0; k < fids.size(); k++) {
      const FuncDecl& fd = std::get<FuncDecl>(ast.getNode(fids[k]).data);
      const std::string& name = tokens[fd.namei];
      if (funcmap.count(name) != 0) { Error(fd.namei, "Function already defined"); continue; }
      FuncInfo fi;
      fi.index = int(k); fi.nparams = int(fd.paramCount); fi.value = tokens[fd.typei] != "void";
      if (!fi.value && (fd.ptr != 0 || fd.cnst)) { Error(fd.typei, "void can't be a pointer or const"); }
      if (fi.value) { ResolveType(fd.typei, fd.ptr, fi.ret.ty); fi.ret.cnst = fd.cnst; }
      for (nid_t p = 0; p < fd.paramCount; p++) {
        const VarDeclStmt& pd = std::get<VarDeclStmt>(ast.getNode(ast.argList[fd.paramStart + p]).data);
        ExprType pt{INT_TYPE, pd.cnst};
        ResolveType(pd.typei, pd.ptr, pt.ty);
        fi.params.push_back(pt);
      }
      funcmap[name] = fi;
    }
  }

  //Parameters become the first locals: the caller pushed the arguments in order
  //  (a struct's address: it's copied into the parameter)
  void GenerateFunction(nid_t fid) {
    const FuncDecl& fd = std::get<FuncDecl>(ast.getNode(fid).data);
    curf = &funcmap[tokens[fd.namei]];
    fn = DFunction();
    EnterScope();
    for (nid_t k = 0; k < fd.paramCount; k++) {
      const VarDeclStmt& p = std::get<VarDeclStmt>(ast.getNode(ast.argList[fd.paramStart + k]).data);
      if (scopes.back().count(tokens[p.namei]) != 0) { Error(p.namei, "Parameter already declared"); }
      const ExprType& pt = curf->params[k];
      allocate(tokens[p.namei], pt.ty, 0, pt.cnst);
    }
    //a returned struct goes to the address the caller pushed before the arguments
    retslot = isStruct(curf->ret.ty) ? allocate("$ret", curf->ret.ty + POINTER_ONE).i : -1;
    for (int k = int(fd.paramCount) - 1; k >= 0; k--) {
      if (isStruct(curf->params[k].ty)) { //[src] => [dst src] => copy
        emitop(OC::ADDRL, op_t(k));
        emitop(OC::SWAP, op_t(1), op_t(2));
        emitop(OC::COPY, op_t(TypeSize(curf->params[k].ty)));
      } else { emitop(OC::STOL, op_t(k)); }
    }
    if (retslot >= 0) { emitop(OC::STOL, op_t(retslot)); }
    generate(fd.body);
    //falling off the end returns (0 if it should return a value, a struct is left as it is)
    if (retslot >= 0) { emitop(OC::LOADL, op_t(retslot)); }
    else if (curf->value) { EmitLiteral(0); }
    emit(OC::RET);
    ExitScope();
    funcs[curf->index] = fn;
    curf = nullptr; retslot = -1;
  }

  //Main is the root block's statements (its top scope holds the frame objects)
  void GenerateProgram(nid_t root, const std::vector<nid_t>& fids, const std::vector<nid_t>& sids = {}) {
    DefineStructs(sids);
    RegisterFunctions(fids);
    if (failed) { return; }
    fn = DFunction();
    EnterScope(); //global scope, stays for the functions
    const BlockStmt& rb = std::get<BlockStmt>(ast.getNode(root).data);
    for (nid_t k = 0; k < rb.count; k++) { generate(ast.statementList[rb.startIdx + k]); }
    emit(OC::QUIT);
    mainf = fn;
    for (nid_t fid : fids) { GenerateFunction(fid); }
  }

  //Jump to t if cond is true (when) or false (!when), without pushing a 0/1 for it
  //  comparisons become compare-and-jumps, && || ! become jumps around each other
  void GenBranch(nid_t cond, bool when, BranchTarget& t) {
    const NodeData& nd = ast.getNode(cond).data;
    if (auto lit = std::get_if<LiteralExpr>(&nd)) { //always or never
      if ((lit->value != 0) == when) { EmitJumpTo(OC::JMPF, OC::JMPB, t); }
      return;
    }
    if (auto pe = std::get_if<PreExpr>(&nd); pe && tokens[pe->opi] == "!") {
      GenBranch(pe->right, !when, t);
      return;
    }
    if (auto b = std::get_if<BinaryOpExpr>(&nd)) {
      const std::string& op = tokens[b->opi];
      if ((op == "&&" && when) || (op == "||" && !when)) { //both have to decide it
        BranchTarget skip;
        GenBranch(b->left, !when, skip);
        GenBranch(b->right, when, t);
        PatchHere(skip);
        return;
      }
      if (op == "&&" || op == "||") { //either one decides it
        GenBranch(b->left, when, t);
        GenBranch(b->right, when, t);
        return;
      }
      auto rv = cmpjumpmap.find(op);
      const LiteralExpr* lit = std::get_if<LiteralExpr>(&ast.getNode(b->right).data);
      if (rv != cmpjumpmap.end() && lit && lit->value >= 0 && lit->value <= UINT16_MAX
          && !isStruct(TypeOf(b->left).ty)) { //compare with an immediate
        generate(b->left);
        int k = when ? rv->second : rv->second ^ 1;
        if (LastIs(OC::LOADL)) { //a local: nothing goes through the stack
          op_t v = DropLast();
          EmitJumpTo(OC(int(OC::JEQLVF) + k), OC(int(OC::JEQLVB) + k), t, {v, op_t(lit->value)});
        } else { EmitJumpTo(OC(int(OC::JEQVF) + k), OC(int(OC::JEQVB) + k), t, {op_t(lit->value)}); }
        return;
      }
      if (rv != cmpjumpmap.end()) {
        generate(b->left); generate(b->right);
        size_t n = fn.code.size();
        EmitArith(op, TypeOf(b->left), TypeOf(b->right), b->opi); //checks the types
        if (fn.code.size() == n) { return; } //an error
        fn.code.pop_back(); //the comparison becomes part of the jump
        int k = when ? rv->second : rv->second ^ 1;
        EmitJumpTo(OC(int(OC::JEQF) + k), OC(int(OC::JEQB) + k), t);
        return;
      }
    }
    GenValue(cond);
    if (when) { EmitJumpTo(OC::JCTF, OC::JCTB, t); }
    else { EmitJumpTo(OC::JCCF, OC::JCCB, t); }
  }

  //Store init into the object si, off bytes in, which is of type ty (count: array length)
  //  arrays take {...} (or "..." for chars), structs {...} (member order) or a struct
  void InitAt(const ScopeInfo& si, int off, ty_t ty, int count, nid_t init, bool cnst, int toki) {
    const NodeData& nd = ast.getNode(init).data;
    const InitListExpr* il = std::get_if<InitListExpr>(&nd);
    const StringExpr* se = std::get_if<StringExpr>(&nd);
    if (count != 0) {
      int esz = TypeSize(ty);
      if (il) {
        if ((int)il->count > count) { Error(il->bracei, "More values than the array holds"); return; }
        for (nid_t k = 0; k < il->count; k++) { InitAt(si, off + k * esz, ty, 0, ast.argList[il->start + k], cnst, toki); }
      } else if (se) {
        if (!isCharType(ty)) { Error(se->toki, "Only a char array can hold a string"); return; }
        const std::string& str = ast.strings[se->stri];
        if ((int)str.size() > count) { Error(se->toki, "String longer than the array"); return; }
        int n = std::min(int(str.size()) + 1, count); //exactly fits: no room for the 0
        for (int k = 0; k < n; k++) {
          EmitAddrAt(si, off + k);
          int mo = TakeAddConst();
          EmitLiteral(k < (int)str.size() ? (signed char)str[k] : 0);
          emitop(OC::STOP, MemOp(ty, mo));
        }
      } else { Error(TokOf(init) >= 0 ? TokOf(init) : toki, "An array is initialized with {...} or a string"); }
      return;
    }
    if (isStruct(ty)) {
      const StructInfo& st = structs[StructIndex(ty)];
      if (il && st.variant) {
        Error(il->bracei, "A variant can't take {...}: it starts as " + st.members[0].name + " = 0, set it with v." + st.members[0].name + " = value");
        return;
      }
      if (il) {
        if (il->count > st.members.size()) { Error(il->bracei, "More values than struct " + st.name + " has members"); return; }
        for (nid_t k = 0; k < il->count; k++) {
          const MemberInfo& m = st.members[k];
          InitAt(si, off + m.offset, m.ty, m.count, ast.argList[il->start + k], cnst || m.cnst, toki);
        }
        return;
      }
      if (TypeOf(init).ty != ty) { Error(TokOf(init) >= 0 ? TokOf(init) : toki, "Needs a " + TypeName(ty)); return; }
      EmitAddrAt(si, off);
      if (auto c = std::get_if<CallExpr>(&ast.getNode(init).data)) {
        GenerateCall(*c, false, true); //returned straight into the object
        return;
      }
      generate(init);
      emitop(OC::COPY, op_t(st.size));
      return;
    }
    if (il) { Error(il->bracei, "{...} can only initialize an array or a struct"); return; }
    CheckConstDrop(ty, cnst, TypeOf(init), toki);
    EmitAddrAt(si, off);
    int mo = TakeAddConst();
    GenValue(init, toki);
    emitop(OC::STOP, MemOp(ty, mo));
  }

  //[const] TYPE NAME = VALUE, arrays: [const] TYPE NAME[LENGTH] = {...} / "...",
  //  structs: STRUCT NAME = {...} / another struct
  void GenerateDecl(const VarDeclStmt& node) {
    ty_t ty;
    if (!ResolveType(node.typei, node.ptr, ty)) { return; }
    const std::string& name = tokens[node.namei];
    if (scopes.back().count(name) != 0) { Error(node.namei, "Variable already declared in this block"); return; }
    nid_t init = node.initializer;
    const InitListExpr* il = init == NullNode ? nullptr : std::get_if<InitListExpr>(&ast.getNode(init).data);
    const StringExpr* se = init == NullNode ? nullptr : std::get_if<StringExpr>(&ast.getNode(init).data);

    if (!node.array && !isStruct(ty)) {
      if (il != nullptr) { Error(il->bracei, "{...} can only initialize an array or a struct"); return; }
      if (node.cnst && !isPointer(ty) && init == NullNode) { Error(node.namei, "A const needs a value"); return; }
      if (init == NullNode) { //starts at 0
        ScopeInfo si = allocate(name, ty, 0, node.cnst);
        if (!FreshMemory()) { EmitZero(si); }
        return;
      }
      //initializer first, so "int x = x;" reads an outer x
      CheckConstDrop(ty, node.cnst, TypeOf(init), node.namei);
      GenValue(init, node.namei);
      EmitStore(allocate(name, ty, 0, node.cnst));
      return;
    }

    int count = 0;
    if (node.array) { //length from LENGTH, or the initializer
      count = il ? int(il->count) : se ? int(ast.strings[se->stri].size()) + 1 : 0;
      if (node.length != NullNode) {
        const LiteralExpr* lit = std::get_if<LiteralExpr>(&ast.getNode(node.length).data);
        if (lit == nullptr || lit->value < 1 || lit->value > UINT16_MAX) {
          Error(node.namei, "Array length must be a constant number above 0");
          return;
        }
        count = int(lit->value);
      } else if (count == 0) { Error(node.namei, "Array needs a length"); return; }
    }
    if (int64_t(TypeSize(ty)) * (count != 0 ? count : 1) > UINT16_MAX) {
      Error(node.namei, "Too large (max 65535 bytes)");
      return;
    }
    ScopeInfo si = allocate(name, ty, count, node.cnst);
    //anything not given a value is 0 (a struct copy sets everything)
    bool partial = init == NullNode || il != nullptr || se != nullptr;
    if (partial && !FreshMemory()) { EmitZero(si); }
    if (init != NullNode) { InitAt(si, 0, ty, count, init, node.cnst, node.namei); }
  }

  void generate(nid_t rootId) {
    if (rootId == NullNode) return;

    // Compile-time static dispatch
    std::visit(Overloaded {
      [&](const LiteralExpr& node) { EmitLiteral(node.value); },
      [&](const StringExpr& node) { EmitString(ast.strings[node.stri], node.toki); },
      [&](const VarRefExpr& node) {
         ScopeInfo si;
         if (!VarOf(node.namei, si)) { return; }
         //arrays are the address of their first element, structs their address
         if (si.count != 0 || isStruct(si.ty)) { EmitAddr(si); }
         else { EmitLoad(si); }
      },
      [&](const IndexExpr& node) {
         ScopeInfo si;
         if (ArrayVar(node.base, si)) { //element of an array variable: index it directly
           GenValue(node.index, node.bracketi);
           if (LastIs(OC::LOADL)) { //a[i]
             op_t k = DropLast();
             emitop(si.frame ? OC::LOADXFI : OC::LOADXLI, op_t(si.i), k);
           } else { emitop(si.frame ? OC::LOADXF : OC::LOADXL, op_t(si.i)); }
           return;
         }
         ty_t ety;
         if (GenIndexAddress(node, ety) && !isStruct(ety)) { EmitLoadP(ety); }
      },
      [&](const MemberExpr& node) {
         bool cnst;
         const MemberInfo* m = GenMemberAddress(node, cnst);
         if (m && m->count == 0 && !isStruct(m->ty)) { EmitLoadP(m->ty); }
      },
      [&](const InitListExpr& node) { Error(node.bracei, "{...} can only initialize an array or a struct"); },
      [&](const BinaryOpExpr& node) {
         const std::string& op = tokens[node.opi];
         if (IsAssignOp(op)) { Error(node.opi, "Assignment is a statement, it has no value"); return; }
         if (op == "&&") { //short circuit: b only runs if a is true
           GenValue(node.left, node.opi);
           int f1 = emitJump(OC::JCCF);
           GenValue(node.right, node.opi);
           int f2 = emitJump(OC::JCCF);
           emitop(OC::PUSHV, op_t(1));
           int e = emitJump(OC::JMPF);
           patchHere(f1); patchHere(f2);
           EmitLiteral(0);
           patchHere(e);
           return;
         }
         if (op == "||") { //short circuit: b only runs if a is false
           GenValue(node.left, node.opi);
           int t1 = emitJump(OC::JCTF);
           GenValue(node.right, node.opi);
           int t2 = emitJump(OC::JCTF);
           EmitLiteral(0);
           int e = emitJump(OC::JMPF);
           patchHere(t1); patchHere(t2);
           emitop(OC::PUSHV, op_t(1));
           patchHere(e);
           return;
         }
         //"literal + x" and "literal * x" are done as "x + literal", "x * literal"
         if ((op == "+" || op == "*") && std::holds_alternative<LiteralExpr>(ast.getNode(node.left).data)
             && !std::holds_alternative<LiteralExpr>(ast.getNode(node.right).data)
             && !isPointer(TypeOf(node.right).ty) && !isStruct(TypeOf(node.right).ty)) {
           generate(node.right);
           EmitBinary(op, TypeOf(node.right), node.left, node.opi);
           return;
         }
         generate(node.left);
         EmitBinary(op, TypeOf(node.left), node.right, node.opi);
      },
      [&](const PreExpr& node) {
         const std::string& op = tokens[node.opi];
         if (IsStep(op)) { GenerateStep(node.opi, node.right, false, true); return; }
         if (op == "*") {
           ExprType t = TypeOf(node.right);
           if (!isPointer(t.ty)) { Error(node.opi, "Can only use * on a pointer"); return; }
           generate(node.right);
           ty_t dt = deref_type(t.ty);
           if (!isStruct(dt)) { EmitLoadP(dt); } //a struct stays an address
           return;
         }
         if (op == "&") { GenAddressOf(node.right, node.opi); return; }
         auto rv = unopmap.find(op);
         if (rv == unopmap.end()) { Error(node.opi, "Unsupported unary operator"); return; }
         GenValue(node.right, node.opi);
         emit(rv->second);
      },
      [&](const PostExpr& node) {
         if (!IsStep(tokens[node.opi])) { Error(node.opi, "Unsupported postfix operator"); return; }
         GenerateStep(node.opi, node.left, true, true);
      },
      [&](const CallExpr& node) { GenerateCall(node, true); },
      [&](const AssignStmt& node) {
         if (auto m = std::get_if<MemberExpr>(&ast.getNode(node.target).data)) {
           if (const StructInfo* st = VariantOf(*m)) { GenVariantSet(*m, *st, node.opi, node.value); return; }
         }
         LValue lv; //a memory target's address goes first, under the value
         if (!GenLValue(node.target, node.opi, lv)) { return; }
         if (lv.Locked()) { Error(node.opi, "Can't change a const"); return; }
         const std::string& op = tokens[node.opi];
         ExprType vt = TypeOf(node.value);
         if (isStruct(lv.ty)) { //copy the whole struct
           if (op != "=") { Error(node.opi, "Only '=' works on a whole struct"); return; }
           if (vt.ty != lv.ty) { Error(node.opi, "Needs a " + TypeName(lv.ty)); return; }
           if (auto c = std::get_if<CallExpr>(&ast.getNode(node.value).data)) {
             GenerateCall(*c, false, true); //returned straight into the target
             return;
           }
           generate(node.value);
           emitop(OC::COPY, op_t(TypeSize(lv.ty)));
           return;
         }
         if (!lv.mem && (op == "+=" || op == "-=") && !isPointer(lv.ty) && !isPointer(vt.ty)
             && !isStruct(vt.ty)) { //a variable changed in place
           const LiteralExpr* lit = std::get_if<LiteralExpr>(&ast.getNode(node.value).data);
           if (lit && lit->value == 1) { EmitStep(op == "+=" ? "++" : "--", lv.si); return; }
           generate(node.value);
           bool add = op == "+=";
           if (LastIs(OC::LOADL)) { //x += i
             op_t k = DropLast();
             OC aop = add ? (lv.si.frame ? OC::ADDLTOF : OC::ADDLTOL)
                          : (lv.si.frame ? OC::SUBLTOF : OC::SUBLTOL);
             emitop(aop, op_t(lv.si.i), k);
             return;
           }
           OC aop = add ? (lv.si.frame ? OC::ADDTOF : OC::ADDTOL)
                        : (lv.si.frame ? OC::SUBTOF : OC::SUBTOL);
           emitop(aop, op_t(lv.si.i));
           return;
         }
         if (op == "=") {
           CheckConstDrop(lv.ty, lv.cnst, vt, node.opi);
           GenValue(node.value, node.opi);
         } else { //compound: "x op= v" is "x = x op v"
           if (lv.OnStack()) { EmitDup(); }
           LvLoad(lv);
           EmitBinary(op.substr(0, op.size() - 1), {lv.ty, lv.cnst}, node.value, node.opi);
         }
         LvStore(lv);
      },
      [&](const ExprStmt& node) {
         const NodeData& ed = ast.getNode(node.expr).data;
         if (auto c = std::get_if<CallExpr>(&ed)) { GenerateCall(*c, false); return; }
         //++/-- only need to make the change
         if (auto pe = std::get_if<PreExpr>(&ed); pe && IsStep(tokens[pe->opi])) {
           GenerateStep(pe->opi, pe->right, false, false);
           return;
         }
         if (auto pe = std::get_if<PostExpr>(&ed); pe && IsStep(tokens[pe->opi])) {
           GenerateStep(pe->opi, pe->left, true, false);
           return;
         }
         generate(node.expr);
         emit(OC::POP); //value isn't used
      },
      [&](const PrintStmt& node) { //chars print as characters, char pointers as strings
         ExprType t = TypeOf(node.expr);
         if (isStruct(t.ty)) { Error(TokOf(node.expr), "Can't print a whole struct"); return; }
         generate(node.expr);
         if (isCharType(t.ty)) { emit(OC::OUTC); }
         else if (PointerDepth(t.ty) == 1 && isCharType(deref_type(t.ty))) { emit(OC::OUTS); }
         else { emit(OC::OUTV); }
      },
      [&](const ReturnStmt& node) {
         if (curf == nullptr) { //in main: ends the program
           if (node.value != NullNode) { Error(node.keyi, "The program can't return a value"); return; }
           emit(OC::QUIT);
         } else if (curf->value) {
           if (node.value == NullNode) { Error(node.keyi, "Missing return value"); return; }
           if (retslot >= 0) { //copy to the caller's address, which is left as the value
             if (TypeOf(node.value).ty != curf->ret.ty) { Error(node.keyi, "Needs a " + TypeName(curf->ret.ty)); return; }
             emitop(OC::LOADL, op_t(retslot));
             if (auto c = std::get_if<CallExpr>(&ast.getNode(node.value).data)) {
               GenerateCall(*c, true, true); //return f(): f puts it there
             } else {
               generate(node.value);
               emitop(OC::COPY, op_t(TypeSize(curf->ret.ty)));
               emitop(OC::LOADL, op_t(retslot));
             }
             emit(OC::RET);
             return;
           }
           CheckConstDrop(curf->ret.ty, curf->ret.cnst, TypeOf(node.value), node.keyi);
           GenValue(node.value, node.keyi);
           emit(OC::RET);
         } else {
           if (node.value != NullNode) { Error(node.keyi, "void function can't return a value"); return; }
           emit(OC::RET);
         }
      },
      [&](const VarDeclStmt& node) { GenerateDecl(node); },
      [&](const BlockStmt& node) {
         if (node.scope) { EnterScope(); }
         for (uint32_t i = 0; i < node.count; ++i) {
           nid_t stmtId = ast.statementList[node.startIdx + i];
           generate(stmtId);
         }
         if (node.scope) { ExitScope(); }
       },
       [&](const WhileLoopStmt& node) { //the condition goes at the bottom: one jump per pass
          const LiteralExpr* lit = std::get_if<LiteralExpr>(&ast.getNode(node.condition).data);
          bool always = lit && (lit->value != 0) != node.until;
          int entry = always ? -1 : emitJump(OC::JMPF);
          BranchTarget top;
          top.back = Here();
          loops.emplace_back();
          generate(node.body);
          for (int c : loops.back().continues) { patchHere(c); }
          generate(node.step);
          if (entry >= 0) { patchHere(entry); }
          GenBranch(node.condition, !node.until, top);
          for (int b : loops.back().breaks) { patchHere(b); }
          loops.pop_back();
       },
       [&](const LoopJumpStmt& node) {
          bool brk = tokens[node.keyi] == "break";
          if (loops.empty()) { Error(node.keyi, std::string("'") + (brk ? "break" : "continue") + "' outside a loop"); return; }
          int j = emitJump(OC::JMPF);
          if (brk) { loops.back().breaks.push_back(j); } else { loops.back().continues.push_back(j); }
       },
       [&](const IfStmt& node) {
          BranchTarget els;
          GenBranch(node.condition, false, els);
          generate(node.thenBody);
          if (node.elseBody == NullNode) { PatchHere(els); return; }
          int endi = emitJump(OC::JMPF);
          PatchHere(els);
          generate(node.elseBody);
          patchHere(endi);
       },
       [&](const FuncDecl& node) {
          Error(node.namei, "Functions can only be defined at the top level");
       },
       [&](const StructDecl& node) {
          Error(node.namei, "Structs can only be defined at the top level");
       },
       [&](const MatchStmt& node) { GenMatch(node); },
       [&](const MatchArm& node) {} //generated by GenMatch
    }, ast.getNode(rootId).data);
  }
};
