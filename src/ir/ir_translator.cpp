#include "ir_translator.hpp"

#include <algorithm>
#include <cassert>

#define TRANSLATE_NODE(type)                                 \
  if (auto n = std::dynamic_pointer_cast<AST::type>(node)) { \
    return translate##type(n);                               \
  }

void IRTranslator::translate(std::shared_ptr<AST::Node> node) {
  // 递归翻译 AST 的每个节点
  // 如果你添加了新的 AST 节点类型，记得在这里添加对应的翻译函数
  TRANSLATE_NODE(CompUnit)
  TRANSLATE_NODE(FuncDef)
  TRANSLATE_NODE(Block)
  TRANSLATE_NODE(VarDecl)
  TRANSLATE_NODE(VarDef)
  TRANSLATE_NODE(AssignStmt)
  TRANSLATE_NODE(ReturnStmt)
  translateExp(node);
}

IR::ValuePtr IRTranslator::translateExp(std::shared_ptr<AST::Node> node) {
  TRANSLATE_NODE(BinaryExp)
  TRANSLATE_NODE(UnaryExp)
  TRANSLATE_NODE(FuncCall)
  TRANSLATE_NODE(IntConst)
  TRANSLATE_NODE(LVal)

  ASSERT(false,
         "Unknown AST node type " + node->to_string() + " in IR translation");
}

void IRTranslator::translateCompUnit(std::shared_ptr<AST::CompUnit> node) {
  for (auto &unit : node->units) {
    translate(unit);
  }
}

void IRTranslator::translateFuncDef(std::shared_ptr<AST::FuncDef> node) {
  bb_table.clear();

  auto fn = IR::Function::create(IR::Id::create(node->name, IR::IdType::GLOBAL),
                                 node->return_btype);
  current_fn = fn;
  auto entry_bb = push_bb(entry_label);
  current_bb = entry_bb;
  auto exit_bb = IR::BasicBlock::create(exit_label);
  bb_table[exit_label] = exit_bb;

  if (node->return_btype == BasicType::Int) {
    fn->allocs.push_back(IR::Alloc::create(ret_addr, BasicType::Int, 1));
    exit_bb->insts.push_back(IR::Load::create(ret_value, ret_addr));
    exit_bb->insts.push_back(IR::Return::create(IR::Value::create(ret_value)));
  } else {
    exit_bb->insts.push_back(IR::Return::create());
  }

  translate(node->block);
  fn->body->bbs.push_back(exit_bb);
  fn->body->bbs[0]->insts.splice(fn->body->bbs[0]->insts.begin(), fn->allocs);
  module->functions.push_back(fn);
}

void IRTranslator::translateBlock(std::shared_ptr<AST::Block> node) {
  for (auto &stmt : node->stmts) {
    translate(stmt);
  }
}

void IRTranslator::translateVarDecl(std::shared_ptr<AST::VarDecl> node) {
  for (auto &def : node->defs) {
    translateVarDef(def);
  }
}

void IRTranslator::translateVarDef(std::shared_ptr<AST::VarDef> node) {
  IR::IdPtr var_addr = mk_var_addr(node->ident);
  current_fn->allocs.push_back(IR::Alloc::create(var_addr, BasicType::Int, 1));
}

void IRTranslator::translateAssignStmt(std::shared_ptr<AST::AssignStmt> node) {
  // 翻译左值和右值
  // 因为左值一定是个变量，对变量的赋值在Accipit中对应对地址的Store
  // 而右值是一个表达式，可以规约到一个Value

#warning Not implemented: IRTranslator::translateAssignStmt
}

void IRTranslator::translateReturnStmt(std::shared_ptr<AST::ReturnStmt> node) {
  // 如果有返回值
  //    需要将返回值存入 ret_addr
  // 跳转到出口并添加BasicBlock的跳转关系
#warning Not implemented: IRTranslator::translateReturnStmt
}

IR::ValuePtr IRTranslator::translateLVal(std::shared_ptr<AST::LVal> node) {
  // 请从对应的地址load需要的局部变量
  // 如果是数组， 请先用Gep计算偏移
#warning Not implemented: IRTranslator::translateLVal
}

IR::ValuePtr IRTranslator::translateBinaryExp(
    std::shared_ptr<AST::BinaryExp> node) {
  auto left_value = translateExp(node->left);
  auto right_value = translateExp(node->right);
  auto recv = new_temp();
  push_inst(IR::BinExpr::create(recv, node->op, std::move(left_value),
                                std::move(right_value)));
  return IR::Value::create(recv);
}

IR::ValuePtr IRTranslator::translateUnaryExp(
    std::shared_ptr<AST::UnaryExp> node) {
  // 如果是+ 直接忽略并翻译内部表达式
  // 如果是- 翻译内部表达式后多加一条指令计算其负值
#warning Not implemented: IRTranslator::translateUnaryExp
}

IR::ValuePtr IRTranslator::translateIntConst(
    std::shared_ptr<AST::IntConst> node) {
  IR::ConstPtr value = IR::Const::create(node->value);
  return IR::Value::create(value);
}

IR::ValuePtr IRTranslator::translateFuncCall(
    std::shared_ptr<AST::FuncCall> node) {
  // 翻译所有参数获取应当传递的Value
  // 构造被调用函数的符号
  // 用所有Value调用该函数
#warning Not implemented: IRTranslator::translateFuncCall
}