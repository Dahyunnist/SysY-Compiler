#ifndef IR_IR_TRANSLATOR_HPP
#define IR_IR_TRANSLATOR_HPP

#include <memory>
#include <vector>

#include "ast/tree.hpp"
#include "ir/ir.hpp"

class IRTranslator {
 public:
  IRTranslator() = default;

  void translate(AST::NodePtr node);
  IR::ValuePtr translateExp(AST::NodePtr node);
  IR::ModulePtr get_module() { return module; }

 private:
  int temp_count = 0;
  // 用来存储翻译出来的所有 IR
  IR::ModulePtr module = IR::Module::create();
  // 当前翻译的基本块和函数
  IR::BasicBlockPtr current_bb;
  IR::FunctionPtr current_fn;
  // 用来从标签找到对应的基本块，以便我们在不同的基本块之间加边
  std::unordered_map<IR::IdPtr, IR::BasicBlockPtr> bb_table;

  // 一些常量
  const IR::IdPtr ret_addr = IR::Id::create("ret.addr", IR::IdType::LOCAL);
  const IR::IdPtr ret_value = IR::Id::create("ret.val", IR::IdType::LOCAL);
  const IR::IdPtr entry_label = IR::Id::create("entry", IR::IdType::LOCAL);
  const IR::IdPtr exit_label = IR::Id::create("exit", IR::IdType::LOCAL);
  const IR::ValuePtr zero_value = IR::Value::create(0);

  // 具体的翻译函数
  void translateCompUnit(AST::CompUnitPtr node);
  void translateFuncDef(AST::FuncDefPtr node);
  void translateBlock(AST::BlockPtr node);
  void translateVarDecl(AST::VarDeclPtr node);
  void translateVarDef(AST::VarDefPtr node);
  void translateAssignStmt(AST::AssignStmtPtr node);
  void translateReturnStmt(AST::ReturnStmtPtr node);
  IR::ValuePtr translateLVal(AST::LValPtr node);
  IR::ValuePtr translateBinaryExp(AST::BinaryExpPtr node);
  IR::ValuePtr translateUnaryExp(AST::UnaryExpPtr node);
  IR::ValuePtr translateFuncCall(AST::FuncCallPtr node);
  IR::ValuePtr translateIntConst(AST::IntConstPtr node);

  /// @brief 将一个 IR 节点加入当前基本块尾部
  /// @param node 要插入的 IR 节点
  inline void push_inst(IR::NodePtr node) { current_bb->insts.push_back(node); }

  /// @brief 在两个基本块之间加一条双向边
  /// @param from 从 from 基本块
  /// @param to 跳转到 to 基本块
  inline void add_bb_edge(IR::BasicBlockPtr from, IR::BasicBlockPtr to) {
    from->successors.push_back(to);
    to->predecessors.push_back(from);
  }

  /// @brief 在当前函数中新建一个基本块
  /// @param label 基本块的标签
  /// @return 新建的基本块
  inline IR::BasicBlockPtr push_bb(IR::IdPtr label) {
    auto bb = IR::BasicBlock::create(label);
    current_fn->body->bbs.push_back(bb);
    bb_table[label] = bb;
    return bb;
  }

  /// @brief 新建一个临时变量
  /// @return 新建的临时变量
  inline IR::IdPtr new_temp() {
    auto temp = IR::Id::create(std::to_string(temp_count++), IR::IdType::LOCAL);
    current_fn->temps.push_back(temp);
    return temp;
  }

  /// @brief 新建一个局部变量的地址
  /// @param ident 变量名
  /// @return 新建的局部变量地址
  inline IR::IdPtr mk_var_addr(std::string ident) {
    auto id = IR::Id::create(ident + ".addr", IR::IdType::LOCAL);
    return id;
  }
};

#endif  // IR_IR_TRANSLATOR_HPP