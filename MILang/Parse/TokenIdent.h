#pragma once
#include <unordered_map>
#include <string>
#include <cstdint>

using TID_T = uint8_t;
const TID_T PTYPE = 1;
const TID_T BINOP = PTYPE << 1;
const TID_T UNOP = BINOP << 1;
const TID_T STRUC = UNOP << 1;
const TID_T KEYWORD = STRUC << 1;

//Pass one of the above as 'ask', and a tester number from the map
//  to test which kind of operator it is.
bool TokenIs(TID_T tester, TID_T ask) { return (tester & ask) != 0; }
bool TokenIsOnly(TID_T tester, TID_T ask) { return (tester ^ ask) == 0; }

std::unordered_map<std::string, TID_T> toktymap {
 {"int", PTYPE}, {"uint", PTYPE}, {"char", PTYPE}, 
 {"uchar", PTYPE}, {"int16", PTYPE}, {"uint16", PTYPE},
 {"int64", PTYPE}, {"uint64", PTYPE},
 {"int32", PTYPE}, {"uint32", PTYPE}, {"void", PTYPE},

 {",", BINOP}, {"=", BINOP}, {"+=", BINOP},
 {"-=", BINOP}, {"*=", BINOP}, {"/=", BINOP},
 {"%=", BINOP}, {"|=", BINOP}, {"&=", BINOP},
 {"^=", BINOP}, {"<<=", BINOP}, {">>=", BINOP},
 {"||", BINOP}, {"&&", BINOP}, {"^", BINOP}, 
 {"|", BINOP}, {"&", BINOP|UNOP}, {"==", BINOP},
 {"!=", BINOP}, {"<", BINOP}, {">", BINOP}, 
 {"<=", BINOP}, {">=", BINOP}, {">>", BINOP}, 
 {"<<", BINOP}, {"+", BINOP}, {"-", BINOP | UNOP}, 
 {"*", BINOP | UNOP}, {"/", BINOP}, {"%", BINOP}, 
 {".*", BINOP}, {"->*", BINOP}, {".", BINOP}, {"->", BINOP}, 
 {"::", BINOP},

 {"++", UNOP}, {"--", UNOP}, {"!", UNOP}, 
 {"~", UNOP},

 {"(", STRUC}, {"[", STRUC}, {"{", STRUC},
 {")", STRUC}, {"]", STRUC}, {"}", STRUC},
 {";", STRUC}, {":", STRUC},

 {"while", KEYWORD}, {"for", KEYWORD}, {"print", KEYWORD},
 {"if", KEYWORD}, {"else", KEYWORD}, {"until", KEYWORD}, {"return", KEYWORD},
 {"break", KEYWORD}, {"continue", KEYWORD}, {"const", KEYWORD},
 {"struct", KEYWORD}, {"variant", KEYWORD}, {"match", KEYWORD}, {"case", KEYWORD},
 {"default", KEYWORD}
};

struct TokenIdent {
  TID_T tyv = 0;

  TokenIdent(const std::string& sym) { 
    auto rv = toktymap.find(sym);
    if (rv == toktymap.end()) { return; }
    tyv = rv->second;
  }
  bool IsUnknown() { return tyv == 0; }
  bool IsType() { return TokenIs(tyv, PTYPE); }
  bool IsBinop() { return TokenIs(tyv, BINOP); }
  bool IsUnop() { return TokenIs(tyv, UNOP); }
  bool IsStructure() { return TokenIs(tyv, STRUC); }
  bool IsKeyword() { return TokenIs(tyv, KEYWORD); }
  TID_T IsOtherThan(TID_T besides) { return tyv ^ besides; }
};

TokenIdent LookupSym(const std::string& sym) { return TokenIdent(sym); }
bool NotAnOp(const std::string& sym) { return (LookupSym(sym)).IsUnknown(); }
