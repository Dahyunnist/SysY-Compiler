#include "inst_selector.hpp"

#include <cassert>
#include <memory>
#include <string>

#include "codegen/inst_selector.hpp"

void InstSelector::select(const IR::ModulePtr module) {
  for (const auto &func : module->functions) {
    select(func);
  }
}

void InstSelector::select(const IR::NodePtr node) {
#define SELECT_NODE(type)                                   \
  if (auto p = std::dynamic_pointer_cast<IR::type>(node)) { \
    return select##type(p);                                 \
  }

  // 对于每种不同类型的 IR 节点，调用相应的 select 函数
  // 如果你添加了新的 IR 节点类型，记得在这里添加对应的 select 函数
  SELECT_NODE(Function)
  SELECT_NODE(Body)
  SELECT_NODE(BasicBlock)
  SELECT_NODE(Jmp)
  SELECT_NODE(Return)
  SELECT_NODE(Store)
  SELECT_NODE(Load)
  SELECT_NODE(Alloc)
  SELECT_NODE(Call)
  SELECT_NODE(BinExpr)

  assert(false && "Unknown IR node type");
}

void InstSelector::selectFunction(const IR::FunctionPtr fn) {
  curr_fn = ASM::Function::create(fn->id->name, fn->temps);
  module.functions.push_back(curr_fn);
  selectBody(fn->body);
}

void InstSelector::selectBody(const IR::BodyPtr body) {
  for (auto &bb : body->bbs) {
    curr_bb = ASM::BasicBlock::create(bb->label->name);
    curr_fn->blocks.push_back(curr_bb);
    select(bb);
  }
}

void InstSelector::selectBasicBlock(const IR::BasicBlockPtr bb) {
  push_inst(ASM::Label::create(curr_fn->name + "." + bb->label->name));
  for (auto &inst : bb->insts) {
    select(inst);
  }
}

void InstSelector::selectJmp(const IR::JmpPtr jmp) {
  // 构建目标签名并跳转
#warning Not implemented: InstSelector::selectJmp
}

void InstSelector::selectReturn(const IR::ReturnPtr ret) {
  // Accipit的IR中，Return 指令只会出现在exit block中
  // 而exit block的内容和处理又是固定的，所以怎么翻译Return并不重要
  // 只需要在这里添加一条ret指令即可
  // 详情请看 asm_emmitter
#warning Not implemented: InstSelector::selectReturn
}

void InstSelector::selectStore(const IR::StorePtr store) {
  // Store只会针对局部变量， 而所有局部变量又都已经被翻译为*.addr
  // 在朴素的寄存器分配下，这里只要计算偏移并使用sp作为基址即可
  // 不过由于 RISCV-32 得store
  // 不能存储立即数，所以对立即数要先存入一个临时寄存器
#warning Not implemented: InstSelector::selectStore
}

void InstSelector::selectLoad(const IR::LoadPtr load) {
  // 同样只有局部变量会被Load
  // 在朴素的寄存器分配下，计算偏移并使用sp作为基址即可
}

void InstSelector::selectAlloc(const IR::AllocPtr alloc) {
  // 只应该在entry block出现
  // 在朴素的寄存器分配下，只需要为该变量分配栈空间并记录偏移即可
  // 你可以使用 alloc_temp
#warning Not implemented: InstSelector::selectAlloc
}

void InstSelector::selectCall(const IR::CallPtr call) {
  // 按照调用约定
  // 用a0-a7传递参数，多余的参数通过栈传递
  // 保存调用者保存寄存器
  // 调用函数
  // 恢复调用者保存寄存器
  // 返回值保存在a0中
#warning Not implemented: InstSelector::selectCall
}

void InstSelector::selectBinExpr(const IR::BinExprPtr bin_expr) {
  // 根据运算符，选择对应的指令
  // 你要考虑不是所有运算都有直接的指令对应
  // 你还要考虑不同的指令对立即数的处理
#warning Not implemented: InstSelector::selectBinExpr
}