#ifndef CODEGEN_INST_SELECTOR_HPP
#define CODEGEN_INST_SELECTOR_HPP

class ASMEmitter;

#include "asm.hpp"
#include "ir/ir.hpp"

class InstSelector {
 public:
  void select(IR::ModulePtr mod);
  ASM::Module get_module() { return module; }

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
  void selectCall(const IR::CallPtr node);
  void selectBinExpr(const IR::BinExprPtr node);

  /// @brief 将一个 ASM 指令加入当前基本块尾部
  /// @param inst 要插入的 ASM 指令
  inline void push_inst(ASM::InstPtr inst) { curr_bb->code.push_back(inst); }

  /// @brief 构造一个临时寄存器，并将立即数 imm 存入其中
  /// @param imm 立即数
  /// @return 临时寄存器
  inline ASM::Reg push_Li_for_temp(int imm) {
    ASM::Reg temp(std::to_string(temp_count++) + ".tmp");
    curr_fn->temps.push_back(temp);
    push_inst(ASM::Li::create(temp, imm));
    return temp;
  }
};

#endif  // CODEGEN_INST_SELECTOR_HPP