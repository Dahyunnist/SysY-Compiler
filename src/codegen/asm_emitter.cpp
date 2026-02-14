#include "asm_emitter.hpp"

void ASMEmitter::emit(ASM::Module& mod) {
  // 添加 Venus 的 read 和 write 系统调用
  if (use_venus) {
    output << R"(
    .text
    .globl read
read:
    li a0, 6
    ecall
    ret

    .globl write
write:
    mv a1, a0
    li a0, 1
    ecall
    ret

)";
  }

  for (const auto& func : mod.functions) {
    emit(func);
  }
}

void ASMEmitter::emit(const ASM::FunctionPtr func) {
  int stack_size = func->temp_stack_size + func->reg_stack_size;
  reg_map = func->reg_map;  // 设置当前函数的寄存器映射

  // 添加 prologue，处理 sp, ra, fp 等寄存器, 以及其他 callee-saved 寄存器
  // 在朴素的寄存器分配下，你只需要处理 sp, ra 和 fp
#warning Not implemented: ASMEmitter::emit prologue

  // 为了方便 emit epilogue，这里忽略 exit block，也就是最后一个 block
  for (size_t i = 0; i < func->blocks.size() - 1; i++) {
    emit(func->blocks[i]);
  }

  // 添加 epilogue，添加出口 label，处理 sp, ra, fp 等寄存器, 以及其他
  // callee-saved 寄存器, 并返回。在朴素的寄存器分配下，你只需要处理 sp, ra,
  // fp

#warning Not implemented: ASMEmitter::emit epilogue
}

void ASMEmitter::emit(const ASM::BasicBlockPtr block) {
  for (const auto& inst : block->code) {
    emit(inst);
  }
}

void ASMEmitter::emit(const ASM::InstPtr inst) {
  // 把虚拟寄存器替换成物理寄存器
  // 如果在指令选择阶段已经完成了寄存器分配，这里就不需要再替换了
  inst->replace_all(reg_map);
  if (type_of<ASM::Label>(inst)) {
    output << inst->to_string() << std::endl;
  } else {
    output << "    " << inst->to_string() << std::endl;
  }
}