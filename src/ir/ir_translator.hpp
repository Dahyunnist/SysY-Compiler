#ifndef IR_IR_TRANSLATOR_HPP
#define IR_IR_TRANSLATOR_HPP

#include <climits>
#include <memory>
#include <vector>
#include <unordered_map>
#include <string>
#include <functional>
#include "ast/tree.hpp"
#include "ir/ir.hpp"

class IRTranslator {
 public:
  IRTranslator() = default;

  void translate(AST::NodePtr node);
  IR::ValuePtr translateExp(AST::NodePtr node);
  IR::ModulePtr get_module() { return module; }

 private:
  int label_count = 0;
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
  void translateIfStmt(AST::IfStmtPtr node);
  void translateWhileStmt(AST::WhileStmtPtr node);
  void translateEmptyStmt(AST::EmptyStmtPtr node);
  void translateGlobalVarDef(AST::VarDefPtr node);
  // IR::ValuePtr translateLVal(AST::LValPtr node);
  IR::ValuePtr translateLVal(AST::LValPtr node, bool want_addr = false);
  IR::ValuePtr translateBinaryExp(AST::BinaryExpPtr node);
  IR::ValuePtr translateUnaryExp(AST::UnaryExpPtr node);
  IR::ValuePtr translateFuncCall(AST::FuncCallPtr node);
  IR::ValuePtr translateIntConst(AST::IntConstPtr node);

  void translateCond(AST::NodePtr cond, IR::IdPtr true_label, IR::IdPtr false_label);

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
    for (char& c : ident) {
      if (c == '@') c = '_';
    }
    auto id = IR::Id::create(ident + ".addr", IR::IdType::LOCAL);
    return id;
  }

  /// @brief 新建一个基本块的标签
  /// @param 
  /// @return 新建的基本块标签地址
  inline IR::IdPtr new_label(){
    return IR::Id::create("L" + std::to_string(label_count++), IR::IdType::LOCAL);
  }

  /// @brief 当前块末尾 Jmp + 连边
  /// @param 当前块target
  /// @return 
  inline void finish_bb_with_jmp(IR::IdPtr target) {
    if (bb_table.find(target) == bb_table.end()) {
      push_bb(target);
    }
    push_inst(IR::Jmp::create(target));
    add_bb_edge(current_bb, bb_table[target]);
  }

  // 判断基本块是否能正常结束
  inline bool bb_has_terminator(const IR::BasicBlockPtr& bb) {
    // 空块返回false
    if (bb->insts.empty()) return false;
    auto last = bb->insts.back();
    // 最后一条指令应该是分支，跳转或返回
    return std::dynamic_pointer_cast<IR::Branch>(last) || std::dynamic_pointer_cast<IR::Jmp>(last) || std::dynamic_pointer_cast<IR::Return>(last);
  }


  /// @brief 全局 name，局部 %unique.addr
  /// @param 符号sym
  /// @return 
  inline IR::IdPtr lookup_addr(const SymbolPtr& sym){
    if(sym->is_global){
      return IR::Id::create(sym->unique_name, IR::IdType::GLOBAL);
    }
    else{
      return mk_var_addr(sym->unique_name);
    }
  }

  /// @brief 全局 name，局部 %unique.addr
  /// @param 符号sym
  /// @return 
  inline int array_elem_count(const std::vector<int>& dims){
    long long n = 1;
    for(int dim : dims){
      if(dim > 0){
        n *= dim;
      }
    }
    if(n <= 0 || n > INT_MAX){
      return -1;
    }
    return static_cast<int>(n);
  }

  void ensure_bb_has_terminator(); // 函数体译完：无 terminator 则 jmp exit
  
  struct SubarrayChoice { 
    size_t dim_index; 
    size_t block_size; 
  };

  IR::ValuePtr global_scalar_value(AST::NodePtr val);
  SubarrayChoice pick_subarray_block(size_t filled, const std::vector<int>& dims, size_t dim_begin) const;
  void store_init_scalar(IR::IdPtr base, const std::vector<int>& dims, size_t flat_index, IR::ValuePtr val);
  void store_init_scalar_at(IR::IdPtr base, const std::vector<int>& dims, IR::ValuePtr flat_index, IR::ValuePtr val);
  void emit_zero_fill_range(IR::IdPtr base, const std::vector<int>& dims, size_t begin, size_t count);
  void traverse_array_init_list(AST::NodePtr init, const std::vector<int>& dims, size_t dim_begin, size_t block_size, size_t& filled, const std::function<void(size_t index, AST::NodePtr scalar)>& write_scalar, const std::function<void(size_t begin, size_t count)>& write_zeros);
  void fill_array_init_list(IR::IdPtr base, const std::vector<int>& dims, AST::NodePtr init, size_t dim_begin, size_t block_size, size_t& filled);
  void fill_global_init_list(AST::NodePtr init, const std::vector<int>& dims, size_t dim_begin, size_t block_size, size_t& filled, std::vector<IR::ValuePtr>& out);

};

#endif  // IR_IR_TRANSLATOR_HPP