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
  // 对于朴素的寄存器分配，每条指令需要的数据都从栈上加载，得到的所有结果也都存到栈上
  // 请使用 curr_fn->var_offset 来跟踪所有栈上变量对应的偏移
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
  // Accipit 中，Return 指令只会出现在exit block中
  // 而 exit block 需要做的事基本是固定的，所以当前模板直接选择在 emitter
  // 中处理 如果你遵循这一设计，那么此函数并不会被调用
#warning Not implemented: InstSelector::selectReturn
}

void InstSelector::selectStore(const IR::StorePtr store) {
  // Store 可能针对局部变量也可能针对一个指针
  // 对于局部变量，获取相对 sp 的偏移即可 -> offset(sp)
  // 对于指针，请先将指针加载到寄存器中 -> 0(ptr)
  // 考虑到 riscv-32 的 sw 指令不能存储立即数，请先把立即数存入寄存器
#warning Not implemented: InstSelector::selectStore
}

void InstSelector::selectLoad(const IR::LoadPtr load) {
  // Load 可能针对局部变量也可能针对一个指针
  // 对于局部变量，获取相对 sp 的偏移即可 -> offset(sp)
  // 对于指针，请先将指针加载到寄存器中 -> 0(ptr)
  // 在朴素的寄存器分配下，请把 load 指令的结果存到栈上
}

void InstSelector::selectAlloc(const IR::AllocPtr alloc) {
  // 只应该在entry block出现
  // 在朴素的寄存器分配下，只需要为该变量分配栈空间并记录偏移即可
  // 此后如果要用到这个局部变量，可以直接从 map 中查找偏移并生成相应指令
  // 你可以使用 alloc_temp
#warning Not implemented: InstSelector::selectAlloc
}

void InstSelector::selectCall(const IR::CallPtr call) {
  // 按照调用约定
  // 用a0-a7传递参数，多余的参数通过栈传递
  // 保存调用者保存寄存器，在朴素的寄存器分配下，你无需在调用处保存寄存器
  // 调用函数
  // 恢复调用者保存寄存器，在朴素的寄存器分配下，你无需在调用处恢复寄存器
  // 返回值在a0中，在朴素的寄存器分配下，请将其存入栈上
#warning Not implemented: InstSelector::selectCall
}

void InstSelector::selectBinExpr(const IR::BinExprPtr bin_expr) {
  // 根据运算符，选择对应的指令
  // 你要考虑不是所有运算都有直接的指令对应
  // 你还要考虑不同的指令对立即数的处理
  // 在朴素的寄存器分配下，请将结果存入栈上
#warning Not implemented: InstSelector::selectBinExpr
}