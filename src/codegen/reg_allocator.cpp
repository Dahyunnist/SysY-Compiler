#include "reg_allocator.hpp"

#include <set>

void RegAllocator::allocate(ASM::Module &mod) {
  for (auto &fn : mod.functions) {
    allocate(fn);
  }
}

void RegAllocator::allocate(ASM::FunctionPtr fn) {
  fn->alloc_reg(8);  // allocate space for return address and previous fp
  std::set<ASM::Reg> available_regs = {
      ASM::Reg::t0,  ASM::Reg::t1, ASM::Reg::t2, ASM::Reg::t3, ASM::Reg::t4,
      ASM::Reg::t5,  ASM::Reg::t6, ASM::Reg::s2, ASM::Reg::s3, ASM::Reg::s4,
      ASM::Reg::s5,  ASM::Reg::s6, ASM::Reg::s7, ASM::Reg::s8, ASM::Reg::s9,
      ASM::Reg::s10, ASM::Reg::s11};
  // 在这里实现寄存器分配算法，将结果保存在 fn->reg_map 中
  // 朴素的寄存器分配可以在指令选择的同时完成寄存器选择，此时不需要 allocate
  // 对于朴素的寄存器分配，每条指令需要的数据都从栈上加载，得到的所有结果也都存到栈上
  // 请使用 fn->var_offset 来跟踪所有栈上变量对应的偏移

#warning Not implemented: RegAllocater::allocate
}