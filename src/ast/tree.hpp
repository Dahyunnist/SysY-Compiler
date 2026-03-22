<<<<<<< HEAD
#ifndef AST_TREE_HPP
#define AST_TREE_HPP

#include <iostream>
#include <memory>
#include <string>
#include <vector>

#include "common.hpp"

extern int yylineno;

namespace AST {

class Node;
using NodePtr = std::shared_ptr<Node>;
class Node {
 public:
  int lineno;

  virtual std::vector<NodePtr> get_children() { return std::vector<NodePtr>(); }
  void print_tree(std::string prefix = "", std::string info_prefix = "");
  virtual std::string to_string() = 0;

  Node() : lineno(yylineno) {}
  virtual ~Node() = default;
};

class IntConst;
using IntConstPtr = std::shared_ptr<IntConst>;
class IntConst : public Node {
 public:
  int value;
  IntConst(int value) : value(value) {}
  std::string to_string() override {
    return "IntConst <value: " + std::to_string(value) + ">";
  }
};

class LVal;
using LValPtr = std::shared_ptr<LVal>;
class LVal : public Node {
 public:
  std::string ident;
// #warning Have not support array yet
  std::vector<NodePtr> indices;
  LVal(std::string ident) : ident(ident) {}
  void add_index(NodePtr index) { indices.push_back(index); }
  std::string to_string() override { return "LVal <ident: " + ident + ">"; }
  std::vector<NodePtr> get_children() override { return indices; }
};

class UnaryExp;
using UnaryExpPtr = std::shared_ptr<UnaryExp>;
class UnaryExp : public Node {
 public:
  UnaryOp op;
  NodePtr exp;
  UnaryExp(UnaryOp op, NodePtr exp) : op(op), exp(exp) {}
  std::string to_string() override {
    return "UnaryExp <op: " + std::string(op_to_string(op)) + ">";
  }
  std::vector<NodePtr> get_children() override { return {exp}; }
};

class BinaryExp;
using BinaryExpPtr = std::shared_ptr<BinaryExp>;
class BinaryExp : public Node {
 public:
  BinaryOp op;
  NodePtr left, right;

  BinaryExp(BinaryOp op, NodePtr left, NodePtr right)
      : op(op), left(left), right(right) {}
  std::string to_string() override {
    return "BinaryExp <op: " + std::string(op_to_string(op)) + ">";
  }
  std::vector<NodePtr> get_children() override { return {left, right}; }
};

class FuncCall;
using FuncCallPtr = std::shared_ptr<FuncCall>;
class FuncCall : public Node {
 public:
  std::string name;
  std::vector<NodePtr> args;
  FuncCall(std::string name) : name(std::move(name)) {}
  FuncCall(NodePtr exp) { add_arg(exp); }
  void add_arg(NodePtr exp) { args.push_back(exp); }
  std::string to_string() override { return "FuncCall <name: " + name + ">"; }
  std::vector<NodePtr> get_children() override { return args; }
};

class Block;
using BlockPtr = std::shared_ptr<Block>;
class Block : public Node {
 public:
  std::vector<NodePtr> stmts;
  Block() {}
  Block(NodePtr stmt) { add_stmt(stmt); }
  void add_stmt(NodePtr stmt) { stmts.push_back(stmt); }
  std::string to_string() override { return "Block"; }
  std::vector<NodePtr> get_children() override { return stmts; }
};

class AssignStmt;
using AssignStmtPtr = std::shared_ptr<AssignStmt>;
class AssignStmt : public Node {
 public:
  LValPtr lval;
  NodePtr exp;
  AssignStmt(LValPtr lval, NodePtr exp) : lval(lval), exp(exp) {}
  std::string to_string() override { return "AssignStmt"; }
  std::vector<NodePtr> get_children() override { return {lval, exp}; }
};

class ReturnStmt;
using ReturnStmtPtr = std::shared_ptr<ReturnStmt>;
class ReturnStmt : public Node {
 public:
  NodePtr exp;
  ReturnStmt() : exp(nullptr) {}
  ReturnStmt(NodePtr exp) : exp(exp) {}
  std::string to_string() override { return "ReturnStmt"; }
  std::vector<NodePtr> get_children() override {
    return exp ? std::vector<NodePtr>{exp} : std::vector<NodePtr>();
  }
};

class VarDef;
using VarDefPtr = std::shared_ptr<VarDef>;
class VarDef : public Node {
 public:
  std::string ident;
  NodePtr init;
  std::vector<int>* array_dims; 
  VarDef(std::string ident, std::vector<int>* array_dims, NodePtr init) : ident(ident), array_dims(array_dims), init(init) {}
  VarDef(std::string ident, std::vector<int>* array_dims) : ident(ident), array_dims(array_dims){}
  VarDef(std::string ident, NodePtr init) : ident(ident), init(init) {}
  VarDef(std::string ident) : ident(ident){}
  std::string to_string() override { return "VarDef <ident: " + ident + ">" + ", array_dims = " + (array_dims ? std::to_string(array_dims->size()) : "0"); }
  std::vector<NodePtr> get_children() override { 
    std::vector<NodePtr> children;
    if(init){
      children.push_back(init);
    } 
    return children;
  }
};

class VarDecl;
using VarDeclPtr = std::shared_ptr<VarDecl>;
class VarDecl : public Node {
 public:
  BasicType btype;
  std::vector<VarDefPtr> defs;
  VarDecl(VarDefPtr def) : btype(BasicType::Unknown) { add_def(def); }
  void add_def(VarDefPtr def) { defs.push_back(def); }
  std::string to_string() override {
    return "VarDecl <btype: " + std::string(type_to_string(btype)) + ">";
  }
  std::vector<NodePtr> get_children() override {
    return std::vector<NodePtr>(defs.begin(), defs.end());
  }
};

class FuncFParam;
using FuncFParamPtr = std::shared_ptr<FuncFParam>;
class FuncFParam : public Node{
public:
  BasicType btype;
  std::string ident;
  bool is_array;
  std::vector<int>* array_dims; // 对应parser.y里面的VarArrayDims
  FuncFParam(BasicType type, std::string ident, bool is_array = false, std::vector<int>* array_dims = nullptr) : btype(type), ident(ident), is_array(is_array), array_dims(array_dims) {}
  std::string to_string() override { return std::string("FuncFParam") + ", ident = " + ident + ", is_array = " + (is_array ? "true, array_dims = " : "false") + (array_dims ? std::to_string(array_dims->size() + 1) : ""); }
};

class FuncFParams;
using FuncFParamsPtr = std::shared_ptr<FuncFParams>;
class FuncFParams : public Node{
public:
  std::vector<FuncFParamPtr> params;
  FuncFParams(FuncFParamPtr param) { add_param(param); }
  void add_param(FuncFParamPtr param){ params.push_back(param); }
  std::string to_string() override { return "FuncFParams"; }
  std::vector<NodePtr> get_children() override {
    std::vector<NodePtr> children;
    children.reserve(params.size());
    for (const auto& p : params){
      children.push_back(p);
    } 
    return children; 
  }
};

class FuncDef;
using FuncDefPtr = std::shared_ptr<FuncDef>;
class FuncDef : public Node {
 public:
  BasicType return_btype;
  std::string name;  
// #warning Have not support params yet
  BlockPtr block;
  FuncFParamsPtr func_params;
  FuncDef(BasicType return_btype, std::string name, BlockPtr block, FuncFParamsPtr func_params = nullptr)
      : return_btype(return_btype), name(std::move(name)), block(block), func_params(func_params) {}
  std::string to_string() override {
    return "FuncDef <return_btype: " +
           std::string(type_to_string(return_btype)) + ", name: " + name + ">";
  }
  std::vector<NodePtr> get_children() override {
    std::vector<NodePtr> children;
    if(func_params){
      children.push_back(func_params);
    } 
    if(block){
      children.push_back(block);
    }
    return children; 
  }
};

class CompUnit;
using CompUnitPtr = std::shared_ptr<CompUnit>;
class CompUnit : public Node {
 public:
  std::vector<NodePtr> units;  // FuncDef or VarDecl
  CompUnit(NodePtr unit) { add_unit(unit); }
  void add_unit(NodePtr unit) { units.push_back(unit); }
  std::string to_string() override { return "CompUnit"; }
  std::vector<NodePtr> get_children() override { return units; }
};

// #warning More AST nodes are needed


class EmptyStmt;
using EmptyStmtPtr = std::shared_ptr<EmptyStmt>;
class EmptyStmt : public Node{
public:
  EmptyStmt() { }
  std::string to_string() override { return "EmptyStmt"; }
};

class IfStmt;
using IfStmtPtr = std::shared_ptr<IfStmt>;
class IfStmt : public Node{
public:
  NodePtr cond, stmt, else_stmt;
  IfStmt(NodePtr cond, NodePtr stmt, NodePtr else_stmt = nullptr) : cond(cond), stmt(stmt), else_stmt(else_stmt) {}
  std::string to_string() override { return "IfStmt"; }
  std::vector<NodePtr> get_children() override { 
    std::vector<NodePtr> children;
    if(cond){
      children.push_back(cond);
    } 
    if(stmt){
      children.push_back(stmt);
    } 
    if(else_stmt){
      children.push_back(else_stmt);
    }
    return children;
  }
};

class WhileStmt;
using WhileStmtPtr = std::shared_ptr<WhileStmt>;
class WhileStmt : public Node{
public:
  NodePtr cond, stmt;
  WhileStmt(NodePtr cond, NodePtr stmt) : cond(cond), stmt(stmt) {}
  std::string to_string() override { return "WhileStmt"; }
  std::vector<NodePtr> get_children() override { return {cond, stmt}; }
};

class InitValList;
using InitValListPtr = std::shared_ptr<InitValList>;
class InitValList : public Node{
public:
  std::vector<NodePtr> vals;
  InitValList(NodePtr val) { add_val(val); }
  void add_val(NodePtr val){ vals.push_back(val); }
  std::string to_string() override { return "InitValList"; }
  std::vector<NodePtr> get_children() override { return vals; }
};

}  // namespace AST

=======
#ifndef AST_TREE_HPP
#define AST_TREE_HPP

#include <iostream>
#include <memory>
#include <string>
#include <vector>

#include "common.hpp"
#include "semantic/symbol_table.hpp"

extern int yylineno;

namespace AST {

class Node;
using NodePtr = std::shared_ptr<Node>;
class Node {
 public:
  int lineno;

  virtual std::vector<NodePtr> get_children() { return std::vector<NodePtr>(); }
  void print_tree(std::string prefix = "", std::string info_prefix = "");
  virtual std::string to_string() = 0;

  Node() : lineno(yylineno) {}
  virtual ~Node() = default;
};

class IntConst;
using IntConstPtr = std::shared_ptr<IntConst>;
class IntConst : public Node {
 public:
  int value;
  IntConst(int value) : value(value) {}
  std::string to_string() override {
    return "IntConst <value: " + std::to_string(value) + ">";
  }
};

class LVal;
using LValPtr = std::shared_ptr<LVal>;
class LVal : public Node {
 public:
  std::string ident;
#warning Have not support array yet
  SymbolPtr symbol;
  LVal(std::string ident) : ident(ident) {}
  std::string to_string() override { return "LVal <ident: " + ident + ">"; }
};

class UnaryExp;
using UnaryExpPtr = std::shared_ptr<UnaryExp>;
class UnaryExp : public Node {
 public:
  UnaryOp op;
  NodePtr exp;
  UnaryExp(UnaryOp op, NodePtr exp) : op(op), exp(exp) {}
  std::string to_string() override {
    return "UnaryExp <op: " + std::string(op_to_string(op)) + ">";
  }
  std::vector<NodePtr> get_children() override { return {exp}; }
};

class BinaryExp;
using BinaryExpPtr = std::shared_ptr<BinaryExp>;
class BinaryExp : public Node {
 public:
  BinaryOp op;
  NodePtr left, right;

  BinaryExp(BinaryOp op, NodePtr left, NodePtr right)
      : op(op), left(left), right(right) {}
  std::string to_string() override {
    return "BinaryExp <op: " + std::string(op_to_string(op)) + ">";
  }
  std::vector<NodePtr> get_children() override { return {left, right}; }
};

class FuncCall;
using FuncCallPtr = std::shared_ptr<FuncCall>;
class FuncCall : public Node {
 public:
  std::string name;
  std::vector<NodePtr> args;
  SymbolPtr symbol;
  FuncCall(std::string name) : name(std::move(name)) {}
  FuncCall(NodePtr exp) { add_arg(exp); }
  void add_arg(NodePtr exp) { args.push_back(exp); }
  std::string to_string() override { return "FuncCall <name: " + name + ">"; }
  std::vector<NodePtr> get_children() override { return args; }
};

class Block;
using BlockPtr = std::shared_ptr<Block>;
class Block : public Node {
 public:
  std::vector<NodePtr> stmts;
  Block() {}
  Block(NodePtr stmt) { add_stmt(stmt); }
  void add_stmt(NodePtr stmt) { stmts.push_back(stmt); }
  std::string to_string() override { return "Block"; }
  std::vector<NodePtr> get_children() override { return stmts; }
};

class AssignStmt;
using AssignStmtPtr = std::shared_ptr<AssignStmt>;
class AssignStmt : public Node {
 public:
  LValPtr lval;
  NodePtr exp;
  AssignStmt(LValPtr lval, NodePtr exp) : lval(lval), exp(exp) {}
  std::string to_string() override { return "AssignStmt"; }
  std::vector<NodePtr> get_children() override { return {lval, exp}; }
};

class ReturnStmt;
using ReturnStmtPtr = std::shared_ptr<ReturnStmt>;
class ReturnStmt : public Node {
 public:
  NodePtr exp;
  ReturnStmt() : exp(nullptr) {}
  ReturnStmt(NodePtr exp) : exp(exp) {}
  std::string to_string() override { return "ReturnStmt"; }
  std::vector<NodePtr> get_children() override {
    return exp ? std::vector<NodePtr>{exp} : std::vector<NodePtr>();
  }
};

class VarDef;
using VarDefPtr = std::shared_ptr<VarDef>;
class VarDef : public Node {
 public:
  std::string ident;
  SymbolPtr symbol;
  VarDef(std::string ident) : ident(std::move(ident)) {}
  std::string to_string() override { return "VarDef <ident: " + ident + ">"; }
};

class VarDecl;
using VarDeclPtr = std::shared_ptr<VarDecl>;
class VarDecl : public Node {
 public:
  BasicType btype;
  std::vector<VarDefPtr> defs;
  VarDecl(VarDefPtr def) : btype(BasicType::Unknown) { add_def(def); }
  void add_def(VarDefPtr def) { defs.push_back(def); }
  std::string to_string() override {
    return "VarDecl <btype: " + std::string(type_to_string(btype)) + ">";
  }
  std::vector<NodePtr> get_children() override {
    return std::vector<NodePtr>(defs.begin(), defs.end());
  }
};

class FuncDef;
using FuncDefPtr = std::shared_ptr<FuncDef>;
class FuncDef : public Node {
 public:
  BasicType return_btype;
  std::string name;
#warning Have not support params yet
  BlockPtr block;
  SymbolPtr symbol;
  FuncDef(BasicType return_btype, std::string name, BlockPtr block)
      : return_btype(return_btype), name(std::move(name)), block(block) {}
  std::string to_string() override {
    return "FuncDef <return_btype: " +
           std::string(type_to_string(return_btype)) + ", name: " + name + ">";
  }
  std::vector<NodePtr> get_children() override { return {block}; }
};

class CompUnit;
using CompUnitPtr = std::shared_ptr<CompUnit>;
class CompUnit : public Node {
 public:
  std::vector<NodePtr> units;  // FuncDef or VarDecl
  CompUnit(NodePtr unit) { add_unit(unit); }
  void add_unit(NodePtr unit) { units.push_back(unit); }
  std::string to_string() override { return "CompUnit"; }
  std::vector<NodePtr> get_children() override { return units; }
};

#warning More AST nodes are needed

}  // namespace AST

>>>>>>> upstream/template/lab2
#endif  // AST_TREE_HPP