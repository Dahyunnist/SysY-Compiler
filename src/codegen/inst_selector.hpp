#ifndef CODEGEN_INST_SELECTOR_HPP
#define CODEGEN_INST_SELECTOR_HPP

class ASMEmitter;

#include <set>
#include <unordered_map>

#include "asm.hpp"
#include "ir/ir.hpp"

class InstSelector {
 public:
  void select(IR::ModulePtr mod);
  ASM::Module get_module(){ return module; }

 private:
  int temp_count = 0;
  // 用来存储翻译出来的所有 ASM
  ASM::Module module;
  // 当前翻译的基本块和函数
  ASM::BasicBlockPtr curr_bb;
  ASM::FunctionPtr curr_fn;

  void select(const std::shared_ptr<IR::Node> node);
  void selectFunction(const IR::FunctionPtr node);
  void selectBody(const IR::BodyPtr node);
  void selectBasicBlock(const IR::BasicBlockPtr node);
  void selectJmp(const IR::JmpPtr node);
  void selectReturn(const IR::ReturnPtr node);
  void selectStore(const IR::StorePtr node);
  void selectLoad(const IR::LoadPtr node);
  void selectAlloc(const IR::AllocPtr node);
  void selectOffset(const IR::OffsetPtr node);
  void selectBranch(const IR::BranchPtr node);
  void selectCall(const IR::CallPtr node);
  void selectBinExpr(const IR::BinExprPtr node);

  // 辅助函数
  int ensure_stack_slot(const IR::IdPtr& id, int size = 4);
  int ensure_outgoing_slot(int idx);
  bool is_address_like(const IR::IdPtr& id) const;
  // int get_param_index(const std::string& name) const;
  void load_value_to_reg(const IR::ValuePtr& value, const ASM::Reg& reg);
  void load_id_value_to_reg(const IR::IdPtr& id, const ASM::Reg& reg);
  void store_reg_to_id(const ASM::Reg& rs, const IR::IdPtr& id);
  void load_from_stack(const ASM::Reg& rd, int offset);
  void store_to_stack(const ASM::Reg& rs, int offset);
  void add_imm_to_reg(const ASM::Reg& rd, const ASM::Reg& rs, int imm);
  // std::string scoped_label(const IR::IdPtr& label) const;

  // 形如%n.addr的id要按地址处理
  std::set<std::string> address_like_ids;
  // 形参索引
  std::unordered_map<std::string, int> curr_param_index;
  // 形参列表，在处理函数的第一个基本块开头就把所有形参抄到栈槽里
  std::vector<IR::FuncParam> curr_params;
  // 记录全局变量的region长度，若大于1则按数组地址传
  std::unordered_map<std::string, int> global_lengths;
  // 确保处理多个基本块时只执行一次抄形参入栈
  bool params_spilled = false;

  /// @brief 将一个 ASM 指令加入当前基本块尾部
  /// @param inst 要插入的 ASM 指令
  inline void push_inst(ASM::InstPtr inst){ curr_bb->code.push_back(inst); }
};

#endif  // CODEGEN_INST_SELECTOR_HPP