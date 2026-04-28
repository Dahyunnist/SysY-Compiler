#include "type.hpp"

#include "common.hpp"

bool PrimitiveType::compatible(const TypePtr& other) const {
  auto other_type = std::dynamic_pointer_cast<PrimitiveType>(other);
  return other_type && basic_type == other_type->basic_type;
}

bool FuncType::compatible(const TypePtr& other) const {
  auto other_type = std::dynamic_pointer_cast<FuncType>(other);
  if (!other_type || !return_type->compatible(other_type->return_type) ||
      param_types.size() != other_type->param_types.size()) {
    return false;
  }
  for (size_t i = 0; i < param_types.size(); i++) {
    if (!param_types[i]->compatible(other_type->param_types[i])) {
      return false;
    }
  }
  return true;
}

bool ArrayType::compatible(const TypePtr& other) const {
  auto other_type = std::dynamic_pointer_cast<ArrayType>(other);
  // 比较元素类型和维数
  if (!other_type || !element_type->compatible(other_type->element_type) || dims.size() != other_type->dims.size()){
    return false;
  }
  // 比较每一维大小
  for(size_t i = 0; i < dims.size(); i++){
    if(dims[i] != other_type->dims[i]){
      if((dims[i] == -1 || other_type->dims[i] == -1)){
        if(i == 0){
          // 形参第一维允许未定
          continue;
        }
        else{
          return false;
        }
      }
      else{
        return false;
      }
    }
  }
  return true;
}