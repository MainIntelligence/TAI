#pragma once
#include <vector>
#include <variant>
#include <string>
#include <cctype>
#include <unordered_map>
#include <unordered_set>

#include "../typing.h"
#include "../OCS.h"
#include "Tokenizer.h"
#include "SYConverter.h"
#include "File.h"
#include "TokenIdent.h" //Has map w/ all functional symbols
#include "AST.h"
#include "OCGenerator.h"
#include "Optimizer.h"
#include "../Structure/DObject.h"

/* 1. Tokenize Input text
  2. Go through Tokens, run them through SYConverter
     get them in RPN
*/

//FrameData & StackInfo give information about variables
struct FrameData {
  int ibegin;
  int tot = 0;

  int LastIndex() { return ibegin + tot; }
  FrameData MakeSub() {
    return FrameData{LastIndex(), 0};
  }
  //when we declare a new variable/create a temporary
  void Add() { tot++; }
  //When exiting a frame
  void Pop() { tot--; }
};
struct StackInfo {
  std::vector<FrameData> stk;
  
  StackInfo() { stk.push_back(FrameData{0, 0}); }

  int LastIndex() { return stk.back().LastIndex(); }
  void MakeSub() {
    stk.push_back(stk.back().MakeSub());
  }
  //when we declare a new variable/create a temporary
  void Add() { stk.back().Add(); }
  //When exiting a frame
  void Pop() { stk.back().Pop(); }
};


struct SymCheck {
  const std::string & sym;
  SymCheck(const std::string& sym) : sym(sym) {}
  bool IsWord() const { 
    return std::isalpha(static_cast<unsigned char>(sym[0])) || sym[0] == '_';
  }
  bool IsNumber() const {
    return std::isdigit(static_cast<unsigned char>(sym[0]));
  }
  bool IsString() const { return sym[0] == '"'; }
  bool IsChar() const { return sym[0] == '\''; }
};

/*STAGES: 
  1. Tokenize (done)
  2. Make AST (done: statements by recursive descent, expressions by SYConverter)
  3. Do Optimization (Optimizer: constant folding, constants across comparisons)
  4. Make Bytecode from AST (done: CodeGenerator)
  Compile() runs 2-4 and embeds the result in bdata, WriteTo() saves it
 */
struct Compiler {
  //For tokenizing:
  std::vector<std::string> tokens; //Token sequence
  std::vector<int> lines; //line each token is on (for errors)

  //For creating AST:
  int ti = 0; //index in the token sequence
  ASTPool ast;
  nid_t root = NullNode; //BlockStmt holding main's statements
  std::vector<nid_t> funcs; //FuncDecl nodes, in definition order
  std::vector<nid_t> structs; //StructDecl nodes, in definition order
  std::unordered_set<std::string> typenames; //struct names (they work like type keywords)
  bool failed = false;
  bool optimize = true; //run the Optimizer (stage 3)

  
  //Need to track stack (know how many are on it, when we pop/push)
  int inblock = 0;

  //For making bytecode:
  std::unordered_map<std::string, int> varmap;
  StackInfo stkinf;
  DFunction fd;
  std::vector<bv_t> bdata; //compiled binary


  //Tokenizes data from input file
  Compiler(const char* fname) {
    File file(fname);
    std::string text = file.GetString();
    if (text.empty()) { failed = true; return; }
    Tokenizer tkzer(text.data());
    tkzer.Tokenize(0, text.size());
    int line = 1, pos = 0;
    for (int i=0; i<tkzer.totalTokens(); i++) {
      tokens.push_back(tkzer.getToken(i));
      for (; pos < tkzer.tokeni[i].begin; pos++) { if (text[pos] == '\n') { line++; } }
      lines.push_back(line);
    }
  }
  
  //Write compiled binary to a file
  void WriteTo(const char * fname) {
    File file(fname);
    file.Write(reinterpret_cast<const char*>(bdata.data()),
      sizeof(bv_t)*bdata.size());
  }
  
  //Get i-th token
  std::string& getToken(const int i) { return tokens[i]; }

  /******************** PARSING (tokens => AST) **************************/
  int Size() const { return tokens.size(); }
  bool AtEnd() const { return ti >= Size(); }
  bool At(const std::string& t) const { return !AtEnd() && tokens[ti] == t; }
  //Is the token k past the current one t?
  bool AtNext(int k, const std::string& t) const { return ti + k < Size() && tokens[ti + k] == t; }

  //Report an error at token toki
  void ErrorAt(int toki, const std::string& msg) {
    failed = true;
    if (toki >= 0 && toki < Size()) {
      std::cerr << "Error (line " << lines[toki] << ", at '" << tokens[toki] << "'): ";
    } else { 
      std::cerr << "Error (end of file): ";
    }
    std::cerr << msg << std::endl;
  }
  void Error(const std::string& msg) { ErrorAt(ti, msg); }

  //Skip past token t, or report that it's missing
  bool Expect(const std::string& t) {
    if (At(t)) { ti++; return true; }
    Error("Expected '" + t + "'");
    return false;
  }
  //Is t a name we can use for a variable or function (not a type or keyword)?
  bool IsName(const std::string& t) const {
    return SymCheck(t).IsWord() && LookupSym(t).IsUnknown() && typenames.count(t) == 0;
  }
  //Tokens in the type name at k: 1 (int, Point), 2 (struct Point, variant Value), 0 if it's not a type
  int TypeLen(int k) const {
    if (k >= Size()) { return 0; }
    if (LookupSym(tokens[k]).IsType() || typenames.count(tokens[k]) != 0) { return 1; }
    if ((tokens[k] == "struct" || tokens[k] == "variant") && k + 1 < Size() && typenames.count(tokens[k + 1]) != 0
        && !(k + 2 < Size() && tokens[k + 2] == "{")) { return 2; }
    return 0;
  }
  bool IsTypeAt(int k) const { return TypeLen(k) != 0; }
  //Skip the type name at ti, gives the index of its last token (the name itself)
  int SkipType() { ti += TypeLen(ti); return ti - 1; }
  //struct NAME {  or  variant NAME {  starts a struct (variant) definition
  bool IsStructStart() const { return (At("struct") || At("variant")) && ti + 2 < Size() && tokens[ti + 2] == "{"; }
  //[const] TYPE  starts a declaration
  bool AtDeclStart() const { return At("const") || IsTypeAt(ti); }
  //[const] TYPE *... NAME (  starts a function definition
  bool IsFunctionStart() const {
    int k = ti;
    if (At("const")) { k++; }
    if (!IsTypeAt(k)) { return false; }
    k += TypeLen(k);
    while (k < Size() && tokens[k] == "*") { k++; }
    return k + 1 < Size() && IsName(tokens[k]) && tokens[k + 1] == "(";
  }
  //Skip the '*'s of a declaration, gives how many there were
  int ParseStars() {
    int n = 0;
    while (At("*")) { n++; ti++; }
    return n;
  }

  //Put stmts (skipping empty ones) next to each other in the statement list, make a block
  //  scope false: a plain list (its declarations go in the enclosing block)
  nid_t MakeBlock(const std::vector<nid_t>& stmts, bool scope = true) {
    nid_t start = ast.statementList.size();
    for (nid_t s : stmts) { if (s != NullNode) { ast.statementList.push_back(s); } }
    return ast.createNode(BlockStmt{start, nid_t(ast.statementList.size() - start), scope});
  }

  //The program: function definitions, and statements (which make up main)
  void ParseProgram() {
    std::vector<nid_t> stmts;
    while (!failed && !AtEnd()) {
      if (IsFunctionStart()) {
        nid_t f = ParseFunction();
        if (f != NullNode) { funcs.push_back(f); }
        continue;
      }
      if (IsStructStart()) {
        nid_t sd = ParseStruct();
        if (sd != NullNode) { structs.push_back(sd); }
        continue;
      }
      stmts.push_back(ParseStatement());
    }
    root = MakeBlock(stmts);
  }

  //[const] TYPE *...NAME([const] TYPE *...NAME[[]], ...) { STATEMENTS }
  //  a parameter NAME[] is a pointer
  nid_t ParseFunction() {
    bool cnst = At("const");
    if (cnst) { ti++; }
    int typei = SkipType();
    int ptr = ParseStars();
    int namei = ti++; //IsFunctionStart checked it
    Expect("(");
    std::vector<nid_t> params;
    while (!failed && !At(")")) {
      VarDeclStmt pd{-1, -1, NullNode};
      if (At("const")) { pd.cnst = true; ti++; }
      if (!IsTypeAt(ti)) { Error("Expected a parameter type"); return NullNode; }
      pd.typei = SkipType();
      pd.ptr = ParseStars();
      if (AtEnd() || !IsName(tokens[ti])) { Error("Expected a parameter name"); return NullNode; }
      pd.namei = ti++;
      if (At("[")) { ti++; if (!Expect("]")) { return NullNode; } pd.ptr++; }
      params.push_back(ast.createNode(pd));
      if (!At(",")) { break; }
      ti++;
    }
    if (failed || !Expect(")")) { return NullNode; }
    if (!At("{")) { Error("Expected '{' to start the function body"); return NullNode; }
    nid_t body = ParseBlock();
    if (failed) { return NullNode; }
    nid_t start = ast.argList.size();
    ast.argList.insert(ast.argList.end(), params.begin(), params.end());
    return ast.createNode(FuncDecl{typei, namei, start, nid_t(params.size()), body, ptr, cnst});
  }

  //Gives NullNode for an empty statement or an error (check failed)
  nid_t ParseStatement() {
    if (AtEnd()) { Error("Expected a statement"); return NullNode; }
    if (At("{")) { return ParseBlock(); }
    if (At(";")) { ti++; return NullNode; } //empty statement
    if (IsFunctionStart()) { Error("Functions can only be defined at the top level"); return NullNode; }
    if (IsStructStart()) { Error("Structs and variants can only be defined at the top level"); return NullNode; }
    if (At("struct") && !AtDeclStart()) { ErrorAt(ti + 1, "Unknown struct"); return NullNode; }
    if (At("variant") && !AtDeclStart()) { ErrorAt(ti + 1, "Unknown variant"); return NullNode; }
    TokenIdent tid = LookupSym(tokens[ti]);
    if (AtDeclStart()) { return ParseDecl(); }
    if (At("while") || At("until")) { return ParseWhile(); }
    if (At("if")) { return ParseIf(); }
    if (At("for")) { return ParseFor(); }
    if (At("print")) { return ParsePrint(); }
    if (At("match")) { return ParseMatch(); }
    if (At("case") || At("default")) { Error("'" + tokens[ti] + "' outside a match"); return NullNode; }
    if (At("return")) { return ParseReturn(); }
    if (At("break") || At("continue")) { //break; continue;
      int keyi = ti++;
      if (!Expect(";")) { return NullNode; }
      return ast.createNode(LoopJumpStmt{keyi});
    }
    if (At("else")) { Error("'else' without 'if'"); return NullNode; }
    if (tid.IsKeyword()) { Error("Unsupported keyword"); return NullNode; }
    if (IsName(tokens[ti]) && ti + 1 < Size() && IsName(tokens[ti + 1])) { Error("Unknown type"); return NullNode; } //NAME NAME
    nid_t s = ParseSimple(";");
    if (failed || !Expect(";")) { return NullNode; }
    return s;
  }

  //An assignment (TARGET op= EXPRESSION) or an expression whose value is dropped
  //  (like "i++"), up to (not including) end
  //  the assignment op binds loosest, so it's at the top of the parsed expression
  nid_t ParseSimple(const std::string& end) {
    nid_t e = ParseExpression(end);
    if (failed) { return NullNode; }
    const BinaryOpExpr* b = std::get_if<BinaryOpExpr>(&ast.getNode(e).data);
    if (b != nullptr && IsAssignOp(tokens[b->opi])) {
      return ast.createNode(AssignStmt{b->left, b->opi, b->right});
    }
    return ast.createNode(ExprStmt{e});
  }

  //{ STATEMENTS }
  nid_t ParseBlock() {
    Expect("{");
    std::vector<nid_t> stmts;
    while (!failed && !AtEnd() && !At("}")) { stmts.push_back(ParseStatement()); }
    if (failed || !Expect("}")) { return NullNode; }
    return MakeBlock(stmts);
  }

  //[const] TYPE DECLARATOR, DECLARATOR, ...;   each DECLARATOR is one of
  //  *...NAME   *...NAME = EXPRESSION   *...NAME[LENGTH]   *...NAME[LENGTH] = {A, B, ...}
  //  (LENGTH can be left out when there's an initializer, "..." can initialize a char array)
  //  several declarators make a BlockStmt without its own scope
  nid_t ParseDecl() {
    std::vector<nid_t> decls;
    if (!ParseDeclList(decls, false)) { return NullNode; }
    if (decls.size() == 1) { return decls[0]; }
    return MakeBlock(decls, false);
  }
  //Adds each declarator's VarDeclStmt to decls (member: in a struct, no initializers)
  bool ParseDeclList(std::vector<nid_t>& decls, bool member) {
    bool cnst = At("const");
    if (cnst) { ti++; }
    if (!IsTypeAt(ti)) {
      if (At("struct") || At("variant")) { ErrorAt(ti + 1, "Unknown " + tokens[ti]); } else { Error("Expected a type"); }
      return false;
    }
    int typei = SkipType();
    while (!failed) {
      VarDeclStmt d{typei, -1, NullNode};
      d.cnst = cnst;
      d.ptr = ParseStars();
      if (AtEnd() || !IsName(tokens[ti])) { Error(member ? "Expected a member name" : "Expected a variable name"); return false; }
      d.namei = ti++;
      if (At("[")) { ti++;
        d.array = true;
        if (!At("]")) { d.length = ParseExpression("]"); }
        if (failed || !Expect("]")) { return false; }
      }
      if (At("=")) {
        if (member) { Error("Struct members can't have initializers"); return false; }
        ti++;
        d.initializer = At("{") ? ParseInitList() : ParseExpression(";", true);
      }
      if (failed) { return false; }
      decls.push_back(ast.createNode(d));
      if (!At(",")) { break; }
      ti++;
    }
    return !failed && Expect(";");
  }

  //struct NAME { MEMBER DECLARATIONS };   (NAME is a type from here on, so members
  //  can point to their own struct: struct Node { int v; Node *next; };)
  //  variant NAME { ALTERNATIVES };  is written the same way
  nid_t ParseStruct() {
    bool variant = At("variant"); ti++;
    std::string kind = variant ? "variant" : "struct";
    int namei = ti;
    if (!SymCheck(tokens[ti]).IsWord() || !LookupSym(tokens[ti]).IsUnknown()) { Error("Expected a " + kind + " name"); return NullNode; }
    if (typenames.count(tokens[ti]) != 0) { Error("A struct or variant with that name is already defined"); return NullNode; }
    typenames.insert(tokens[ti]);
    ti++;
    Expect("{");
    std::vector<nid_t> members;
    while (!failed && !AtEnd() && !At("}")) { ParseDeclList(members, true); }
    if (failed || !Expect("}") || !Expect(";")) { return NullNode; }
    if (members.empty()) { ErrorAt(namei, "A " + kind + " needs at least one member"); return NullNode; }
    nid_t start = ast.argList.size();
    ast.argList.insert(ast.argList.end(), members.begin(), members.end());
    return ast.createNode(StructDecl{namei, start, nid_t(members.size()), variant});
  }

  //match (EXPRESSION) { case ALTERNATIVE [NAME]: STATEMENT ... [default: STATEMENT] }
  nid_t ParseMatch() {
    int keyi = ti++;
    if (!Expect("(")) { return NullNode; }
    nid_t subject = ParseExpression(")");
    if (failed || !Expect(")") || !Expect("{")) { return NullNode; }
    std::vector<nid_t> arms;
    while (!failed && !AtEnd() && !At("}")) {
      MatchArm arm{ti, -1, NullNode};
      if (At("default")) { ti++; }
      else if (At("case")) { ti++;
        if (AtEnd() || !SymCheck(tokens[ti]).IsWord()) { Error("Expected an alternative's name"); return NullNode; }
        arm.alti = ti++;
        if (!AtEnd() && !At(":")) {
          if (!IsName(tokens[ti])) { Error("Expected a name for the value, or ':'"); return NullNode; }
          arm.bindi = ti++;
        }
      } else { Error("Expected 'case' or 'default'"); return NullNode; }
      if (!Expect(":")) { return NullNode; }
      arm.body = ParseStatement();
      if (failed) { return NullNode; }
      arms.push_back(ast.createNode(arm));
    }
    if (failed || !Expect("}")) { return NullNode; }
    nid_t start = ast.argList.size();
    ast.argList.insert(ast.argList.end(), arms.begin(), arms.end());
    return ast.createNode(MatchStmt{keyi, subject, start, nid_t(arms.size())});
  }

  //{ EXPRESSION, ... }  (a trailing ',' is allowed)
  nid_t ParseInitList() {
    int bracei = ti++;
    std::vector<nid_t> elems;
    while (!failed && !At("}")) {
      elems.push_back(At("{") ? ParseInitList() : ParseExpression("}", true)); //nested: arrays/structs in it
      if (failed || !At(",")) { break; }
      ti++;
    }
    if (failed || !Expect("}")) { return NullNode; }
    nid_t start = ast.argList.size();
    ast.argList.insert(ast.argList.end(), elems.begin(), elems.end());
    return ast.createNode(InitListExpr{bracei, start, nid_t(elems.size())});
  }

  //while (EXPRESSION) STATEMENT  or  until (EXPRESSION) STATEMENT
  nid_t ParseWhile() { 
    bool until = At("until"); ti++;
    if (!Expect("(")) { return NullNode; }
    nid_t cond = ParseExpression(")");
    if (failed || !Expect(")")) { return NullNode; }
    nid_t body = ParseStatement();
    if (failed) { return NullNode; }
    return ast.createNode(WhileLoopStmt{cond, body, until});
  }

  //if (EXPRESSION) STATEMENT  [else STATEMENT]
  nid_t ParseIf() { ti++;
    if (!Expect("(")) { return NullNode; }
    nid_t cond = ParseExpression(")");
    if (failed || !Expect(")")) { return NullNode; }
    nid_t thens = ParseStatement();
    nid_t elses = NullNode;
    if (!failed && At("else")) { ti++; elses = ParseStatement(); }
    if (failed) { return NullNode; }
    return ast.createNode(IfStmt{cond, thens, elses});
  }

  //for (INIT; CONDITION; STEP) BODY  becomes  { INIT; while (CONDITION) BODY } with STEP
  //  as the loop's step (it runs after BODY, and on continue)
  //  any of INIT, CONDITION, STEP can be left out (no CONDITION loops forever)
  nid_t ParseFor() { ti++;
    if (!Expect("(")) { return NullNode; }
    nid_t init = NullNode;
    if (At(";")) { ti++; }
    else if (AtDeclStart()) { init = ParseDecl(); }
    else { init = ParseSimple(";"); if (!failed) { Expect(";"); } }
    if (failed) { return NullNode; }

    nid_t cond = NullNode;
    if (At(";")) { cond = ast.createNode(LiteralExpr{1}); }
    else { cond = ParseExpression(";"); }
    if (failed || !Expect(";")) { return NullNode; }

    nid_t step = NullNode;
    if (!At(")")) { step = ParseSimple(")"); }
    if (failed || !Expect(")")) { return NullNode; }

    nid_t body = ParseStatement();
    if (failed) { return NullNode; }
    nid_t loop = ast.createNode(WhileLoopStmt{cond, body, false, step});
    return MakeBlock({init, loop});
  }

  //print(EXPRESSION);
  nid_t ParsePrint() { ti++;
    if (!Expect("(")) { return NullNode; }
    nid_t e = ParseExpression(")");
    if (failed || !Expect(")") || !Expect(";")) { return NullNode; }
    return ast.createNode(PrintStmt{e});
  }

  //return;  or  return EXPRESSION;
  nid_t ParseReturn() {
    int keyi = ti++;
    nid_t value = NullNode;
    if (!At(";")) { value = ParseExpression(";"); }
    if (failed || !Expect(";")) { return NullNode; }
    return ast.createNode(ReturnStmt{keyi, value});
  }

  //NAME(EXPRESSION, ...)  leaves ti at the closing ')'
  nid_t ParseCall() {
    int namei = ti;
    ti += 2;
    std::vector<nid_t> args;
    while (!failed && !At(")")) {
      args.push_back(ParseExpression(")", true));
      if (failed || !At(",")) { break; }
      ti++;
    }
    if (failed) { return NullNode; }
    if (!At(")")) { Error("Expected ')'"); return NullNode; }
    nid_t start = ast.argList.size();
    ast.argList.insert(ast.argList.end(), args.begin(), args.end());
    return ast.createNode(CallExpr{namei, start, nid_t(args.size())});
  }

  //Reads tokens up to (not including) end at paren depth 0, through SYConverter
  //  (also stops at a depth 0 ',' when reading call arguments)
  //  Decides unary vs binary: an op right after an operand is binary (or postfix)
  nid_t ParseExpression(const std::string& end, bool argument = false) {
    SYConverter syc;
    const int i0 = ti;
    int depth = 0;
    bool afterOperand = false; //did the last token end an operand?
    for (; !AtEnd(); ti++) {
      const std::string& t = tokens[ti];
      if (depth == 0 && (t == end || (argument && t == ","))) { break; }
      if (t == ";" || t == "{" || t == "}") { break; }
      if (depth == 0 && (t == ")" || t == "]")) { break; } //one this expression didn't open
      
      SymCheck sc(t);
      TokenIdent tid = LookupSym(t);
      if (tid.IsType() || tid.IsKeyword()) { Error("Unexpected keyword in expression"); return NullNode; }

      if (sc.IsWord() && AtNext(1, "(")) { //function call, parsed into a node now
        if (afterOperand) { Error("Missing operator"); return NullNode; }
        int namei = ti;
        nid_t call = ParseCall();
        if (failed) { return NullNode; }
        syc.PushValue(OpSym(tokens[namei], namei, false, call));
        afterOperand = true;
      } else if (t == "[") { //BASE[INDEX]: the index is parsed now, "[" is postfix
        if (!afterOperand) { Error("Expected something to index before '['"); return NullNode; }
        int bi = ti++;
        nid_t index = ParseExpression("]");
        if (failed) { return NullNode; }
        if (!At("]")) { Error("Expected ']'"); return NullNode; }
        syc.PushOp(OpSym("[", bi, false, index));
      } else if (t == "." || t == "->") { //BASE.MEMBER, BASE->MEMBER: postfix, the name follows
        if (!afterOperand) { Error("Expected a struct before '" + t + "'"); return NullNode; }
        if (ti + 1 >= Size() || !SymCheck(tokens[ti + 1]).IsWord()) { ErrorAt(ti + 1, "Expected a member name"); return NullNode; }
        syc.PushOp(OpSym(t, ti));
        ti++; //past the member name
      } else if (sc.IsWord() || sc.IsNumber() || sc.IsString() || sc.IsChar()) {
        if (afterOperand) { Error("Missing operator"); return NullNode; }
        syc.PushValue(OpSym(t, ti));
        afterOperand = true;
      } else if (t == "(") {
        if (afterOperand) { Error("Missing operator"); return NullNode; }
        depth++;
        syc.PushOp(OpSym(t, ti));
      } else if (t == ")") {
        depth--;
        syc.PushOp(OpSym(t, ti));
        afterOperand = true;
      } else {
        OpInfo info = GetInfo(t);
        if (!info.meta().IsDefined()) { Error("Unknown operator"); return NullNode; }
        if (afterOperand) {
          if (info.meta().narg == 2) { //binary
            syc.PushOp(OpSym(t, ti));
            afterOperand = false;
          } else if (info.HasAlt() && info.alt().narg == 1 && info.alt().blvl == 14) {
            syc.PushOp(OpSym(t, ti, true)); //postfix, still ends an operand
          } else { Error("Unexpected operator"); return NullNode; }
        } else {
          if (info.meta().narg == 1) { syc.PushOp(OpSym(t, ti)); } //prefix
          else if (info.HasAlt() && info.alt().narg == 1) { syc.PushOp(OpSym(t, ti, true)); }
          else { Error("Missing left operand"); return NullNode; }
        }
      }
    }
    if (ti == i0) { Error("Expected an expression"); return NullNode; }
    syc.Finish();
    return BuildAST(syc.GetOutput());
  }

  //Number token to its value (up to 2^64 - 1, stored as 64 bits). False if too big
  bool ParseNumber(const std::string& s, int64_t& v) {
    uint64_t n = 0;
    for (char c : s) {
      uint64_t d = c - '0';
      if (n > (UINT64_MAX - d) / 10) { return false; }
      n = n * 10 + d;
    }
    v = int64_t(n);
    return true;
  }

  //Decode a quoted literal token ("..." or '...') into out. Reports errors at toki
  bool DecodeQuoted(int toki, std::string& out) {
    const std::string& t = tokens[toki];
    if (t.size() < 2 || t.back() != t[0]) { ErrorAt(toki, "Missing closing quote"); return false; }
    for (size_t k = 1; k + 1 < t.size(); k++) {
      if (t[k] != '\\') { out.push_back(t[k]); continue; }
      k++;
      if (k + 1 >= t.size()) { ErrorAt(toki, "Missing closing quote"); return false; }
      switch (t[k]) {
        case 'n': out.push_back('\n'); break;
        case 't': out.push_back('\t'); break;
        case 'r': out.push_back('\r'); break;
        case '0': out.push_back('\0'); break;
        case '\\': case '\'': case '"': out.push_back(t[k]); break;
        default: ErrorAt(toki, std::string("Unknown escape '\\") + t[k] + "'"); return false;
      }
    }
    return true;
  }

  //Turns RPN into AST: values push nodes, ops pop their operands
  nid_t BuildAST(const std::vector<OpSym>& rpn) {
    std::vector<nid_t> nodes;
    for (const OpSym& os : rpn) {
      if (os.sym == "[" && os.node != NullNode) { //BASE[INDEX], the index is os.node
        if (nodes.empty()) { ErrorAt(os.ti, "Missing operand"); return NullNode; }
        nid_t base = nodes.back(); nodes.pop_back();
        nodes.push_back(ast.createNode(IndexExpr{os.ti, base, os.node}));
        continue;
      }
      if (os.sym == "." || os.sym == "->") {
        if (nodes.empty()) { ErrorAt(os.ti, "Missing operand"); return NullNode; }
        nid_t base = nodes.back(); nodes.pop_back();
        nodes.push_back(ast.createNode(MemberExpr{os.ti, base}));
        continue;
      }
      if (os.node != NullNode) { nodes.push_back(os.node); continue; } //already parsed
      if (os.IsValue()) {
        SymCheck sc(os.sym);
        if (sc.IsString() || sc.IsChar()) {
          std::string text;
          if (!DecodeQuoted(os.ti, text)) { return NullNode; }
          if (sc.IsString()) {
            ast.strings.push_back(text);
            nodes.push_back(ast.createNode(StringExpr{os.ti, int(ast.strings.size() - 1)}));
          } else {
            if (text.size() != 1) { ErrorAt(os.ti, "A char literal holds one character"); return NullNode; }
            nodes.push_back(ast.createNode(LiteralExpr{(signed char)text[0], true}));
          }
        } else if (sc.IsNumber()) {
          int64_t v;
          if (!ParseNumber(os.sym, v)) { ErrorAt(os.ti, "Number too large (max 2^64 - 1)"); return NullNode; }
          nodes.push_back(ast.createNode(LiteralExpr{v}));
        } else {
          nodes.push_back(ast.createNode(VarRefExpr{os.ti}));
        }
        continue;
      }
      if (os.IsOpenParenthesis()) { ErrorAt(os.ti, "Unmatched parenthesis"); return NullNode; }
      OpMeta m = os.GetMeta();
      if ((int)nodes.size() < m.narg) { ErrorAt(os.ti, "Missing operand"); return NullNode; }
      if (m.narg == 1) {
        nid_t a = nodes.back(); nodes.pop_back();
        if (os.IsPostfix()) { nodes.push_back(ast.createNode(PostExpr{os.ti, a})); }
        else { nodes.push_back(ast.createNode(PreExpr{os.ti, a})); }
      } else {
        nid_t r = nodes.back(); nodes.pop_back();
        nid_t l = nodes.back(); nodes.pop_back();
        nodes.push_back(ast.createNode(BinaryOpExpr{os.ti, l, r}));
      }
    }
    if (nodes.size() != 1) { Error("Malformed expression"); return NullNode; }
    return nodes.back();
  }

  /******************** COMPILING (AST => binary) **************************/
  //Parse, optimize, generate code, and embed it in bdata. Returns false on errors
  bool Compile() {
    if (failed) { return false; }
    ParseProgram();
    if (failed) { return false; }
    if (optimize) { Optimizer(ast, tokens).Run(root, funcs, structs); }
    CodeGenerator cg(ast, tokens, &lines);
    cg.GenerateProgram(root, funcs, structs);
    if (cg.failed) { failed = true; return false; }

    DFrame fr;
    for (DFunction& f : cg.funcs) { //the frame's function list (CALL indexes it)
      std::vector<bv_t> fb;
      f.Embed(fb);
      fr.ff.insert(fb.data(), fb.size());
    }
    fr.of = cg.globals;
    fr.mainf = cg.mainf;
    //embedded indices are ind_t (2 bytes)
    bool tooBig = fr.ff.dat.size() > UINT16_MAX || fr.of.overflow || fr.mainf.overflow;
    for (DFunction& f : cg.funcs) { tooBig = tooBig || f.overflow; }
    if (tooBig) {
      std::cerr << "Error: program too large (functions or objects over 65535 bytes)" << std::endl;
      failed = true;
      return false;
    }
    bdata.clear();
    fr.Embed(bdata);
    return true;
  }

  //Replace tokens [i0, ti) with the RPN output (shorter when parentheses are dropped)
  void ReplaceTokens(const int i0, SYConverter& syc) {
    std::vector<std::string> rpn;
    for (OpSym& os : syc.GetOutput()) { rpn.push_back(os.String()); }
    tokens.erase(tokens.begin() + i0, tokens.begin() + ti);
    tokens.insert(tokens.begin() + i0, rpn.begin(), rpn.end());
    ti = i0 + rpn.size();
  }

  //ENDS WITH ';'
  void MakeRPNStatement() {
    SYConverter syc;
    const int i0 = ti;
    while (ti < (int)tokens.size() && tokens[ti] != ";") {
      SymCheck sc(tokens[ti]);
      if (sc.IsWord() || sc.IsNumber()) {
        syc.PushValue(tokens[ti]);
      } else {
        syc.PushOp(tokens[ti]);
      }
      ti++;
    }
    syc.Finish();
    ReplaceTokens(i0, syc);
  }
  //ENDS WITH ')', MUST ACCOUNT FOR SUBEXPRESSIONS
  void MakeRPNExpression() {
    SYConverter syc;
    const int i0 = ti;
    int layer = 0;
    while (ti < (int)tokens.size() && (layer != 0 || tokens[ti] != ")")) {
      SymCheck sc(tokens[ti]);
      if (sc.IsWord() || sc.IsNumber()) {
        syc.PushValue(tokens[ti]);
      } else {
        if (tokens[ti] == "(") { layer++; }
        else if (tokens[ti] == ")") { layer--; }
        syc.PushOp(tokens[ti]);
      }
      ti++;
    }
    syc.Finish();
    ReplaceTokens(i0, syc);
  }

  void MakeRPN() {
   while (ti < (int)tokens.size()) {
    auto rv = toktymap.find(tokens[ti]);
    if (rv != toktymap.end()) {
      if (rv->second == PTYPE) {
        ti++;
        MakeRPNStatement();
      } else if (rv->second == KEYWORD){
        if (rv->first == "while") {
          ti += 2;
          MakeRPNExpression();
        } else if (rv->first == "for") {
          ti += 2;
          MakeRPNStatement(); ti++;
          MakeRPNStatement(); ti++;
          MakeRPNExpression();
          //should be at {
        }
      }
    }
    ti++;
   }
  }
};
