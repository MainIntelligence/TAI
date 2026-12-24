#pragma once
#include <string>
#include <vector>
#include <unordered_map>
#include <iostream>
#include "AST.h" //nid_t
/*
enum class TType { Num,  COMMA, ASSIGN, LOR, LAND, BOR, BAND,
     EQOP, REL, BSHIFT, ADD, MULT, REM, PMEM, PRE, POST, CALL, SUBSCRIPT,
     MEM, SCOPE, End 
};*/

//MetaInfo for a particular operation
struct OpMeta {
  int8_t blvl = -1;
  int8_t narg = -1;


  bool IsDefault() const { return blvl == -1; }
  bool IsValue() const { return blvl == -1; }
  bool IsOp() const { return blvl != -1; }
  bool IsDefined() const { return blvl != -1; }

  bool Before(const OpMeta& oi) const { return blvl > oi.blvl; }
  bool After(const OpMeta& oi) const { return blvl < oi.blvl; }
  bool FirstCome(const OpMeta& oi) const { return blvl == oi.blvl; }
  //Assignment (1) and prefix unary (13) group right to left, the rest left to right
  bool RightToLeft() const { return blvl == 1 || blvl == 13; }
};

//MetaInfo stored in search
struct OpInfo {
  OpMeta ometa = {};
  OpMeta oalt = {};

  bool HasAlt() const { return oalt.IsDefined(); }
  OpMeta meta() const { return ometa; }
  OpMeta alt() const { return oalt; }
};

//Should have token start AND end index
//"." and "->" are postfix too: the member name is the token after them
//"[" is postfix: the index is parsed into a node first and rides along in OpSym.node
//Binary token type map

std::unordered_map<std::string, OpInfo> metamap {
 {",",   {0,2}}, {"=",  {1,2}}, {"+=", {1,2}},
 {"-=",  {1,2}}, {"*=", {1,2}}, {"/=", {1,2}},
 {"%=",  {1,2}}, {"|=", {1,2}}, {"&=", {1,2}}, 
 {"^=",  {1,2}}, {">>=", {1,2}}, {"<<=", {1,2}},
 {"||",  {2,2}}, {"&&", {3,2}}, {"|",  {4,2}}, {"^",  {5,2}},
 {"&",   {{6,2},{13,1}}}, {"==", {7,2}}, {"!=", {7,2}},
 {"<",   {8,2}}, {">",  {8,2}}, {"<=", {8,2}},
 {">=",  {8,2}}, {">>", {9,2}}, {"<<", {9,2}},
 {"+",   {10,2}}, {"-",  {{10,2},{13,1}}}, {"*", {{11,2},{13,1}}},
 {"/",   {11,2}}, {"%",  {11,2}}, {".*", {12,2}},
 {"->*", {12,2}}, {"++", {{13,1},{14,1}}}, {"--", {{13,1},{14,1}}},
 {"!",   {13,1}}, {"~",  {13,1}}, {"(",  {14,2}},
 {"[",   {14,1}}, {".",  {14,1}}, {"->", {14,1}}, {"::", {15,2}}
};

//NOTE: MANY OPERATORS NEED AN OVERRIDE FOR THEIR UNARY VERSION
/*Either track context or use presence of alternative
as a cue to inspect the context*/

OpInfo GetInfo(const std::string& sym) {
  auto rv = metamap.find(sym);
  if (rv != metamap.end()) { return rv->second; }
  return {{-1, -1}, {-1, -1}};
}
//Assignment ops ("=", "+=", ...) bind at level 1
bool IsAssignOp(const std::string& sym) { return GetInfo(sym).meta().blvl == 1; }


//const int PAREN_BINDLVL = 100;

/* While( !CHECK(SYM) ) { SYM} */
struct OpSym {
  std::string sym;
  int ti = -1;      //index of the token this came from (-1 if unknown)
  bool alt = false; //use the alternate meaning (unary -,*,&  or postfix ++,--)
  nid_t node = NullNode; //already parsed into a node: a function call, or the index of "["
  
  OpSym(const char * s) : sym{s} {}
  OpSym(const std::string& s) : sym{s} {}
  OpSym(const std::string& s, int i, bool a = false, nid_t n = NullNode) 
    : sym{s}, ti{i}, alt{a}, node{n} {}

  OpMeta GetMeta() const { 
    OpInfo info = GetInfo(sym);
    return alt ? info.alt() : info.meta();
  }
  bool IsPrefix() const { OpMeta m = GetMeta(); return m.narg == 1 && m.blvl == 13; }
  bool IsPostfix() const { OpMeta m = GetMeta(); return m.narg == 1 && m.blvl == 14; }

  bool IsValue() const { return GetMeta().IsValue(); }
  bool IsOp() const { return GetMeta().IsOp(); }

  bool IsOpenParenthesis() const { return sym == "("; }
  bool IsClosedParenthesis() const { return sym == ")"; }

  bool Before(const OpSym& oi) const { return GetMeta().Before(oi.GetMeta()); }
  bool After(const OpSym& oi) const { return GetMeta().After(oi.GetMeta()); }
  bool FirstCome(const OpSym& oi) const { return GetMeta().FirstCome(oi.GetMeta()); }
  bool RightToLeft() const { return GetMeta().RightToLeft(); }
  
  const std::string & String() { return sym; }
};

struct SYConverter { //should probably convert op syms to meta info first
  std::vector<OpSym> ophold;
  std::vector<OpSym> out;

  void PopOut() {
    out.push_back(ophold.back());
    ophold.pop_back();
  }
  //PushValue: use when you encounter an argument symbol
  void PushValue(const std::string& sym) { out.push_back(sym); }
  void PushValue(const OpSym& val) { out.push_back(val); }
  //PushOp: Use when encountering an operation symbol
  void PushOp(const OpSym& oi) {
    if (oi.IsOpenParenthesis()) {
      ophold.push_back(oi); 
      return;
    } else if (oi.IsClosedParenthesis()) {
      //drain until open parenthesis
      while (ophold.size() > 0 && !ophold.back().IsOpenParenthesis()) {
        PopOut();
      }
      if (ophold.size() > 0) { ophold.pop_back(); }
      else { std::cerr << "Unmatched ')'" << std::endl; }
      return;
    }
    //Postfix binds tightest and applies to the operand just output
    if (oi.IsPostfix()) { out.push_back(oi); return; }
    //Prefix has nothing on its left to bind, so it never moves ops out
    if (oi.IsPrefix()) { ophold.push_back(oi); return; }
    //Move out ops that bind tighter, or bind the same and group L to R
    while (ophold.size() > 0 && !ophold.back().IsOpenParenthesis() &&
           (ophold.back().Before(oi) ||
            (ophold.back().FirstCome(oi) && !oi.RightToLeft()))) {
      PopOut();
    }
    ophold.push_back(oi);
  }
//  Dont drain OpHold past open parentheses
  //  at close parenthesis, drain until open parenthesis
  // F(x,y,z) => F ( , ,  + x y z => x y z , , F

  void Finish() {
    while (ophold.size() > 0) {
      out.push_back(ophold.back());
      ophold.pop_back();
    }
  }
  void Clear() { ophold.clear(); out.clear(); }

  const std::vector<OpSym>& GetOutput() const { return out; }
  std::vector<OpSym>& GetOutput() { return out; }
};