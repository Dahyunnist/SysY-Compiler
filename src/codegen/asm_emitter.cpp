#include "asm_emitter.hpp"

// namespace {
// bool fit_imm12(int v){ return v >= -2048 && v <= 2047; }
// int align16(int v){ return (v + 15) / 16 * 16; }
// }  // namespace

void ASMEmitter::emit(ASM::Module& mod) {
  if(!mod.globals.empty()){
    output << "    .data\n";
    for(const auto& global : mod.globals){
      output << global.name << ":\n";
      if(global.inits.empty()){
        for(int i = 0; i < global.length; ++i){
          output << "    .word 0\n";
        }
      }
      else{
        for(int i = 0; i < global.length; ++i){
          int v = i < static_cast<int>(global.inits.size()) ? global.inits[i] : 0;
          output << "    .word " << v << "\n";
        }
      }
    }
    output << "\n";
  }
  output << "    .text\n";

  // 添加 Venus 的 read 和 write 系统调用
  if(use_venus){
    output << R"( .globl read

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
  int v = func->temp_stack_size + func->reg_stack_size;
  int stack_size = (v + 15) / 16 * 16;
  int saved_fp_off = stack_size - 8;
  int saved_ra_off = stack_size - 4;
  reg_map = func->reg_map;  // 设置当前函数的寄存器映射
  auto emit_store = [&](const std::string& rs, const std::string& base, int off){
    if(off >= -2048 && off <= 2047){
      output << "    sw " << rs << ", " << off << "(" << base << ")\n";
      return;
    }
    output << "    li t0, " << off << "\n";
    output << "    add t0, " << base << ", t0\n";
    output << "    sw " << rs << ", 0(t0)\n";
  };
  auto emit_load = [&](const std::string& rd, const std::string& base, int off){
    if(off >= -2048 && off <= 2047){
      output << "    lw " << rd << ", " << off << "(" << base << ")\n";
      return;
    }
    output << "    li t0, " << off << "\n";
    output << "    add t0, " << base << ", t0\n";
    output << "    lw " << rd << ", 0(t0)\n";
  };
  auto emit_addi_large = [&](const std::string& rd, const std::string& rs, int imm){
    if(imm >= -2048 && imm <= 2047){
      output << "    addi " << rd << ", " << rs << ", " << imm << "\n";
      return;
    }
    output << "    li t0, " << imm << "\n";
    output << "    add " << rd << ", " << rs << ", t0\n";
  };
  auto emit_subi_large = [&](const std::string& rd, const std::string& rs, int imm){
    if(-imm >= -2048 && -imm <= 2047){
      output << "    addi " << rd << ", " << rs << ", " << (-imm) << "\n";
      return;
    }
    output << "    li t0, " << imm << "\n";
    output << "    sub " << rd << ", " << rs << ", t0\n";
  };

  // 添加 prologue，处理 sp, ra, fp 等寄存器, 以及其他 callee-saved 寄存器
  // 在朴素的寄存器分配下，你只需要处理 sp, ra 和 fp
  output << "    .globl " << func->name << "\n";
  output << func->name << ":\n";
  if(stack_size > 0){
    emit_subi_large("sp", "sp", stack_size);
    emit_store("fp", "sp", saved_fp_off);
    emit_store("ra", "sp", saved_ra_off);
    emit_addi_large("fp", "sp", stack_size);
  }

  for(size_t i = 0; i < func->blocks.size(); i++){
    emit(func->blocks[i]);
  }

  // 添加 epilogue，添加出口 label，处理 sp, ra, fp 等寄存器, 以及其他
  // callee-saved 寄存器, 并返回。在朴素的寄存器分配下，你只需要处理 sp, ra,
  // fp
  output << func->name << ".__epilogue:\n";
  if(stack_size > 0){
    emit_load("fp", "sp", saved_fp_off);
    emit_load("ra", "sp", saved_ra_off);
    emit_addi_large("sp", "sp", stack_size);
  }
  if(use_venus && func->name == "main"){
    output << "    li a0, 10\n";
    output << "    ecall\n";
  } 
  else{
    output << "    ret\n";
  }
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