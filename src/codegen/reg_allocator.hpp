#ifndef CODEGEN_REG_ALLOCATER_HPP
#define CODEGEN_REG_ALLOCATER_HPP

class ASMEmitter;

#include "codegen/asm.hpp"

class RegAllocator {
 public:
  void allocate(ASM::Module& mod);
  void allocate(ASM::FunctionPtr fn);

 private:
};

#endif  // CODEGEN_REG_ALLOCATER_HPP