#pragma once

#include <iostream>
#include <vector>
#include <variant>
#include <string>
#include "../typing.h"

//Nodes refer to tokens by index (opi, typei, namei) into the Compiler's token sequence
using nid_t = uint32_t;
constexpr nid_t NullNode = 0xFFFFFFFF;

// ==========================================
// 1. Define Concrete Leaf and Interior Nodes
// ==========================================

struct LiteralExpr {
  //The value may affect the (push) operation
  // if value < 2^(sizeof(op_t) * 8): fits in PUSHV's one word operand,
  //  otherwise needs a wider push (several op_t words)...
  int64_t value;
  bool chr = false; //from a char literal ('a'): has type char
};

//"..." : the text (escapes decoded, no closing 0) is ASTPool::strings[stri]
struct StringExpr {
  int toki;
  int stri;
};

//BASE[INDEX]: BASE is a pointer (or an array)
struct IndexExpr {
  int bracketi;     //the "[" token (for errors)
  nid_t base;
  nid_t index;
};

//BASE.MEMBER or BASE->MEMBER: the member name is the token after opi
struct MemberExpr {
  int opi;
  nid_t base;
};

//{ A, B, ... } initializes an array: the elements are count nodes in ASTPool::argList
struct InitListExpr {
  int bracei;
  nid_t start;
  nid_t count;
};

struct VarRefExpr {
  int namei; //reading a variable's value
};

//[const] TYPE *...NAME [LENGTH] = INITIALIZER
struct VarDeclStmt {
  int typei;
  int namei;
  nid_t initializer; // Index pointing to an expression node
  int ptr = 0;       //pointer depth (number of '*')
  bool cnst = false; //const: applies to the value at the end of the pointer chain
  bool array = false;
  nid_t length = NullNode; //array length (NullNode: count the initializer)
};

struct BinaryOpExpr {
  int opi;
  nid_t left;
  nid_t right;
};

struct PreExpr {
  int opi;
  nid_t right;
};

struct PostExpr {
  int opi;
  nid_t left;
};

//Assignments are statements (they don't give a value): TARGET op VALUE;
//  TARGET is a variable, BASE[INDEX] or *POINTER
struct AssignStmt {
  nid_t target;
  int opi;      //"=", or a compound op like "+="
  nid_t value;
};

//An expression whose value is discarded (like "i++;")
struct ExprStmt {
  nid_t expr;
};

struct PrintStmt {
  nid_t expr;
};

struct BlockStmt {
  nid_t startIdx; // Indexes into a secondary sequential statement array
  nid_t count;
  bool scope = true; //false: just a list (int a, b; declares both in the current block)
};

struct WhileLoopStmt {
  nid_t condition;
  nid_t body;       // Index to a BlockStmt node
  bool until = false; //until loop: runs while the condition is false
  nid_t step = NullNode; //for loops: runs after the body (and on continue)
};

//break; or continue; (the keyword token says which)
struct LoopJumpStmt {
  int keyi;
};

struct IfStmt {
  nid_t condition;
  nid_t thenBody;
  nid_t elseBody;   //NullNode if there's no else
};

//NAME(ARGS...): the arguments are argCount nodes in ASTPool::argList
struct CallExpr {
  int namei;
  nid_t argStart;
  nid_t argCount;
};

struct ReturnStmt {
  int keyi;         //the "return" token (for errors)
  nid_t value;      //NullNode for "return;"
};

//TYPE NAME(PARAMS...) BODY: the parameters are VarDeclStmt nodes in ASTPool::argList
struct FuncDecl {
  int typei;
  int namei;
  nid_t paramStart;
  nid_t paramCount;
  nid_t body;
  int ptr = 0;       //returns a pointer (depth)
  bool cnst = false;
};

//struct NAME { MEMBERS };  the members are VarDeclStmt nodes in ASTPool::argList
//  variant NAME { ALTERNATIVES };  the same, holding one of its members at a time
struct StructDecl {
  int namei;
  nid_t memberStart;
  nid_t memberCount;
  bool variant = false;
};

//case ALTERNATIVE [NAME]: BODY   or   default: BODY
struct MatchArm {
  int alti;          //the alternative's token (the "default" token for default)
  int bindi;         //NAME, which gets a copy of the value (-1: none)
  nid_t body;
};

//match (SUBJECT) { ARMS }: the arms are MatchArm nodes in ASTPool::argList
struct MatchStmt {
  int keyi;
  nid_t subject;
  nid_t armStart;
  nid_t armCount;
};

// ==========================================
// 2. The Variant Monomorphized AST Node
// ==========================================

using NodeData = std::variant<
    LiteralExpr,
    VarRefExpr,
    VarDeclStmt,
    BinaryOpExpr,
    PreExpr,
    PostExpr,
    AssignStmt,
    ExprStmt,
    PrintStmt,
    BlockStmt,
    WhileLoopStmt,
    IfStmt,
    CallExpr,
    ReturnStmt,
    FuncDecl,
    StringExpr,
    IndexExpr,
    InitListExpr,
    LoopJumpStmt,
    MemberExpr,
    StructDecl,
    MatchArm,
    MatchStmt
>;

struct ASTNode {
    NodeData data;
};

// ==========================================
// 3. Flat AST Pool (The Arena)
// ==========================================

struct ASTPool {
  std::vector<ASTNode> pool;
  // Store block statement elements sequentially in a flat list
  std::vector<nid_t> statementList;
  // Call arguments and function parameters, also stored sequentially
  std::vector<nid_t> argList;
  //String literal contents (StringExpr::stri)
  std::vector<std::string> strings;

  template<typename T>
  nid_t createNode(T&& nodeData) {
    pool.push_back(ASTNode{ std::forward<T>(nodeData) });
    return static_cast<nid_t>(pool.size() - 1);
  }
  
  const ASTNode& getNode(nid_t id) const { return pool[id]; }
  int size() { return pool.size(); }
  void drain(int sz = 0) { pool.resize(sz); }
};

// Helper to define visitor functions for each possible variant
template<class... Ts> struct Overloaded : Ts... { using Ts::operator()...; };
template<class... Ts> Overloaded(Ts...) -> Overloaded<Ts...>;
