#ifndef SEMANTIC_TYPE_CHECKER_HPP
#define SEMANTIC_TYPE_CHECKER_HPP

#include <memory>

#include "ast/tree.hpp"
#include "symbol_table.hpp"



class TypeChecker {
 public:
  TypeChecker();

  TypePtr check(AST::NodePtr node);

 private:
  /// @brief The symbol table
  SymbolTable symbol_table;
  TypePtr current_func_ret_type;

  TypePtr checkIntConst(AST::IntConstPtr node);
  TypePtr checkLVal(AST::LValPtr node);
  TypePtr checkUnaryExp(AST::UnaryExpPtr node);
  TypePtr checkBinaryExp(AST::BinaryExpPtr node);
  TypePtr checkFuncCall(AST::FuncCallPtr node);
  TypePtr checkBlock(AST::BlockPtr node, bool new_scope = true);
  TypePtr checkAssignStmt(AST::AssignStmtPtr node);
  TypePtr checkReturnStmt(AST::ReturnStmtPtr node);
  TypePtr checkVarDef(AST::VarDefPtr node, BasicType var_type = BasicType::Unknown);
  TypePtr checkVarDecl(AST::VarDeclPtr node);
  TypePtr checkFuncFParam(AST::FuncFParamPtr node);
  TypePtr checkFuncFParams(AST::FuncFParamsPtr node);
  TypePtr checkFuncDef(AST::FuncDefPtr node);
  TypePtr checkCompUnit(AST::CompUnitPtr node);
  TypePtr checkEmptyStmt(AST::EmptyStmtPtr node);
  TypePtr checkIfStmt(AST::IfStmtPtr node);
  TypePtr checkWhileStmt(AST::WhileStmtPtr node);
  TypePtr checkInitValList(AST::InitValListPtr node, const TypePtr& expected_type = nullptr, int lineno = 0);
  
  // 数组初始化检查
  struct SubarrayChoice {
    size_t dim_index;   // 填充的层级
    size_t block_size;  // 填充的子数组大小
  };
  SubarrayChoice pick_subarray_block(size_t filled, const std::vector<int>& dims, size_t dim_begin) const;
  void check_array_init_list(AST::NodePtr init_node, const std::vector<int>& dims, size_t dim_begin, size_t block_size, size_t& filled);
};

#endif  // SEMANTIC_TYPE_CHECKER_HPP