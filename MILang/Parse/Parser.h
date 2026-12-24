#pragma once
#include <unordered_map>
#include <string>

#include "../typing.h"
#include "../OCS.h"
#include "AST.h"
#include "BasicParser.h"
#include "Tokenizer.h"
#include "File.h"

/*
struct Node {
  std::string token;
  Node * next;
  Node * prev;

  Node * Prev() { return prev; }
  Node * Next() { return next; }
  bool IsNumber() { return std::isdigit(token[0]); }
};
*/
struct MarkerInfo {
  int poolsz; //how many nodes in the ASTPool
  int i; //The index at which we made the marker (at a '{' or '(')
};

//need to map names to locations, so future references know where to locate

struct Parser : public BasicParser<Parser> {
  std::string text;
  ASTPool ast;
  std::vector<nid_t> blks;
  std::vector<int> exprind; //add at (, remove at )
  std::vector<int> blkind;  //add at {, remove at }
  std::vector<MarkerInfo> marks;

  int i = 0;
  //std::unordered_map<std::string>

  //FOR BasicParser
  int& I() { return i; }
  const int& I() const { return i; }
  const std::string& Text() const { return text; }


  Parser(const char* fname) {
    File file(fname);
    text = file.GetString();
  }
  
  void MakeMarker() { marks.push_back(MarkerInfo{ast.size(), i}); }
  //Collapse whatever structure we into AST nodes
  //Works from the last marker to the current index
  
  void evaluate() {
    MarkerInfo mi = marks.back();
    Tokenizer tokzr(&text[0]);
    //The problem here is that nested subexpressions are evaluated more than once
    tokzr.Tokenize(mi.i, i);
    std::string token;
    for (int j = 0; j < tokzr.totalTokens(); j++) {
      token = tokzr.getToken(j);

    }
  }

  /*Note: treat ';' as a cue to evaluate, 
   "//" as a cue to ignore until newline
   "/*" as a cue to ignore until */

  //PARSES THROUGH UNTIL MAJOR MARKERS ARE FOUND (BLOCKS, STATEMENTS, SUBEXPRESSIONS)
  //  DELEGATES PARSING OF THINGS IN BETWEEN TO OTHER PARSING METHODS
  void parse_sequence() {
    SkipDispensables();
    
    MakeMarker(); //Should be at either (, or {, a definition, statement, etc.
    
    if (Is(';') || Is(')')) {
      evaluate();
      marks.pop_back();
    } //END OF STATEMENT (EVALUATE IT/FORM AST NODES) OR //SUBEXPRESSION 
    else if (Is('}')) {
      int last = marks.back().i;
      blks.push_back(ast.createNode(BlockStmt{nid_t(last), nid_t(i - last)}));
      evaluate();
      marks.pop_back();
      //WE COULD ALSO FLUSH SOME NODES FROM THE AST POOL (AFTER OC GEN)
    }
    i++;
    //OBJECT DECLARATIONS (MUST TRACK SCOPE/ DOFrame TO ADD TYPES)
  }

  void parse() {
    while (i < (int)text.size()) { parse_sequence(); }
  }

};

