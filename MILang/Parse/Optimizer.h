#pragma once
#include <vector>
#include <string>
#include <cstdint>
#include "AST.h"

/*Optimizer: (stage 3) rewrites the AST in place before code generation
  -folds operations on literals:           2 * 3 + 1      =>  7
  -moves constants across comparisons:     i + 1 < 5      =>  i < 4
  -keeps only the branch an if takes when its condition is a literal
  Nodes are only changed in place (no new nodes), so node ids stay valid
*/
struct Optimizer {
  ASTPool& ast;
  const std::vector<std::string>& tokens;

  Optimizer(ASTPool& pool, const std::vector<std::string>& toks) : ast(pool), tokens(toks) {}

  NodeData& Data(nid_t id) { return ast.pool[id].data; }
  LiteralExpr* Lit(nid_t id) { return id == NullNode ? nullptr : std::get_if<LiteralExpr>(&Data(id)); }
  bool IsCompare(const std::string& op) const {
    return op == "<" || op == "<=" || op == ">" || op == ">=" || op == "==" || op == "!=";
  }

  //Computes l op r the way the VM does (64 bit, wrapping). False if it can't be folded
  bool FoldBinary(const std::string& op, int64_t l, int64_t r, int64_t& v) {
    uint64_t ul = l, ur = r;
    if (op == "+") { v = int64_t(ul + ur); }
    else if (op == "-") { v = int64_t(ul - ur); }
    else if (op == "*") { v = int64_t(ul * ur); }
    else if (op == "/" || op == "%") {
      if (r == 0 || (l == INT64_MIN && r == -1)) { return false; } //leave it for runtime
      v = op == "/" ? l / r : l % r;
    }
    else if (op == "&") { v = l & r; }
    else if (op == "|") { v = l | r; }
    else if (op == "^") { v = l ^ r; }
    else if (op == "<<" || op == ">>") {
      if (r < 0 || r > 63) { return false; }
      v = op == "<<" ? int64_t(ul << r) : l >> r;
    }
    else if (op == "&&") { v = l && r; }
    else if (op == "||") { v = l || r; }
    else if (op == "<") { v = l < r; }
    else if (op == "<=") { v = l <= r; }
    else if (op == ">") { v = l > r; }
    else if (op == ">=") { v = l >= r; }
    else if (op == "==") { v = l == r; }
    else if (op == "!=") { v = l != r; }
    else { return false; }
    return true;
  }
  bool FoldUnary(const std::string& op, int64_t a, int64_t& v) {
    if (op == "-") { v = int64_t(0 - uint64_t(a)); }
    else if (op == "!") { v = !a; }
    else if (op == "~") { v = ~a; }
    else { return false; }
    return true;
  }

  //X + c1 cmp c2  =>  X cmp c2 - c1   (and X - c1, c1 + X, and the mirrored forms)
  void MoveConstant(BinaryOpExpr& n) {
    bool litRight = Lit(n.right) != nullptr;
    nid_t sumi = litRight ? n.left : n.right; //the side that might be X +/- c1
    LiteralExpr* c2 = Lit(litRight ? n.right : n.left);
    if (c2 == nullptr) { return; }
    BinaryOpExpr* sum = std::get_if<BinaryOpExpr>(&Data(sumi));
    if (sum == nullptr) { return; }
    const std::string& aop = tokens[sum->opi];
    LiteralExpr* c1 = nullptr; nid_t x = NullNode;
    if (aop == "+" || aop == "-") {
      if (Lit(sum->right) != nullptr) { c1 = Lit(sum->right); x = sum->left; }
      else if (aop == "+" && Lit(sum->left) != nullptr) { c1 = Lit(sum->left); x = sum->right; }
    }
    if (c1 == nullptr) { return; }
    uint64_t moved = aop == "+" ? uint64_t(c2->value) - uint64_t(c1->value)
                                : uint64_t(c2->value) + uint64_t(c1->value);
    c2->value = int64_t(moved);
    if (litRight) { n.left = x; } else { n.right = x; }
  }

  void Run(nid_t root, const std::vector<nid_t>& funcs, const std::vector<nid_t>& structs = {}) {
    for (nid_t sd : structs) { Opt(sd); }
    Opt(root);
    for (nid_t f : funcs) { Opt(f); }
  }

  void Opt(nid_t id) {
    if (id == NullNode) { return; }
    NodeData& nd = Data(id); //safe to hold: no nodes are added while optimizing
    if (auto n = std::get_if<BinaryOpExpr>(&nd)) {
      Opt(n->left); Opt(n->right);
      const std::string& op = tokens[n->opi];
      LiteralExpr* l = Lit(n->left);
      LiteralExpr* r = Lit(n->right);
      int64_t v;
      if (l && r && FoldBinary(op, l->value, r->value, v)) { nd = LiteralExpr{v}; return; }
      if (IsCompare(op)) { MoveConstant(*n); }
    }
    else if (auto n = std::get_if<PreExpr>(&nd)) {
      Opt(n->right);
      LiteralExpr* a = Lit(n->right);
      int64_t v;
      if (a && FoldUnary(tokens[n->opi], a->value, v)) { nd = LiteralExpr{v}; }
    }
    else if (auto n = std::get_if<PostExpr>(&nd)) { Opt(n->left); }
    else if (auto n = std::get_if<CallExpr>(&nd)) {
      for (nid_t k = 0; k < n->argCount; k++) { Opt(ast.argList[n->argStart + k]); }
    }
    else if (auto n = std::get_if<IndexExpr>(&nd)) { Opt(n->base); Opt(n->index); }
    else if (auto n = std::get_if<MemberExpr>(&nd)) { Opt(n->base); }
    else if (auto n = std::get_if<StructDecl>(&nd)) {
      for (nid_t k = 0; k < n->memberCount; k++) { Opt(ast.argList[n->memberStart + k]); }
    }
    else if (auto n = std::get_if<InitListExpr>(&nd)) {
      for (nid_t k = 0; k < n->count; k++) { Opt(ast.argList[n->start + k]); }
    }
    else if (auto n = std::get_if<VarDeclStmt>(&nd)) { Opt(n->length); Opt(n->initializer); }
    else if (auto n = std::get_if<AssignStmt>(&nd)) { Opt(n->target); Opt(n->value); }
    else if (auto n = std::get_if<ExprStmt>(&nd)) { Opt(n->expr); }
    else if (auto n = std::get_if<PrintStmt>(&nd)) { Opt(n->expr); }
    else if (auto n = std::get_if<ReturnStmt>(&nd)) { Opt(n->value); }
    else if (auto n = std::get_if<BlockStmt>(&nd)) {
      for (nid_t k = 0; k < n->count; k++) { Opt(ast.statementList[n->startIdx + k]); }
    }
    else if (auto n = std::get_if<WhileLoopStmt>(&nd)) { Opt(n->condition); Opt(n->body); Opt(n->step); }
    else if (auto n = std::get_if<IfStmt>(&nd)) {
      Opt(n->condition); Opt(n->thenBody); Opt(n->elseBody);
      LiteralExpr* c = Lit(n->condition);
      if (c == nullptr) { return; }
      nid_t taken = c->value != 0 ? n->thenBody : n->elseBody;
      //only swap in a block with its own scope, or nothing
      const BlockStmt* tb = taken == NullNode ? nullptr : std::get_if<BlockStmt>(&Data(taken));
      if (taken == NullNode) { nd = BlockStmt{0, 0}; }
      else if (tb != nullptr && tb->scope) { NodeData b = Data(taken); nd = b; }
    }
    else if (auto n = std::get_if<FuncDecl>(&nd)) { Opt(n->body); }
    else if (auto n = std::get_if<MatchStmt>(&nd)) {
      Opt(n->subject);
      for (nid_t k = 0; k < n->armCount; k++) { Opt(ast.argList[n->armStart + k]); }
    }
    else if (auto n = std::get_if<MatchArm>(&nd)) { Opt(n->body); }
  }
};
