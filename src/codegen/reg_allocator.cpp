#include "reg_allocator.hpp"

#include <set>

void RegAllocator::allocate(ASM::Module& mod){
  for(auto& fn : mod.functions){
    allocate(fn);
  }
}

void RegAllocator::allocate(ASM::FunctionPtr fn){
  fn->alloc_reg(8);  // allocate space for return address and previous fp
}