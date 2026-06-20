#include "inst_selector.hpp"

#include <cassert>
#include <cstdint>
#include <memory>
#include <string>

#include "codegen/inst_selector.hpp"

namespace {
ASM::Reg arg_reg(int idx){
  static const ASM::Reg regs[8] = {ASM::Reg::a0, ASM::Reg::a1, ASM::Reg::a2, ASM::Reg::a3, ASM::Reg::a4, ASM::Reg::a5, ASM::Reg::a6, ASM::Reg::a7};
  return regs[idx];
}
}  // namespace

void InstSelector::select(const IR::ModulePtr module){
  // 先处理全局变量
  global_lengths.clear();
  for(const auto& global : module->globals){
    ASM::Module::Global g;
    g.name = global->name->name;
    g.length = global->length;
    global_lengths[g.name] = g.length;
    for(const auto& init : global->inits){
      if(init->value_type == IR::ValueType::Const){
        auto c = std::dynamic_pointer_cast<IR::Const>(init->value);
        g.inits.push_back(c ? c->value : 0);
      }
    }
    this->module.globals.push_back(std::move(g));
  }
  // 处理函数
  for(const auto& func : module->functions){
    select(func);
  }
}

void InstSelector::select(const IR::NodePtr node){
#define SELECT_NODE(type)                                  \
  if(auto p = std::dynamic_pointer_cast<IR::type>(node)){ \
    return select##type(p);                                \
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
  SELECT_NODE(Offset)
  SELECT_NODE(Branch)
  SELECT_NODE(Call)
  SELECT_NODE(BinExpr)

  assert(false && "Unknown IR node type");
}

void InstSelector::selectFunction(const IR::FunctionPtr fn){
  curr_fn = ASM::Function::create(fn->id->name, fn->temps);
  address_like_ids.clear();
  curr_param_index.clear();
  curr_params = fn->params;
  params_spilled = false;
  for(size_t i = 0; i < fn->params.size(); ++i){
    curr_param_index[fn->params[i].id->name] = static_cast<int>(i);
  }
  module.functions.push_back(curr_fn);
  selectBody(fn->body);
}

void InstSelector::selectBody(const IR::BodyPtr body){
  for(auto& bb : body->bbs){
    curr_bb = ASM::BasicBlock::create(bb->label->name);
    curr_fn->blocks.push_back(curr_bb);
    select(bb);
  }
}

void InstSelector::selectBasicBlock(const IR::BasicBlockPtr bb){
  push_inst(ASM::Label::create(curr_fn->name + "." + bb->label->name));
  // 将函数形参抄进栈槽
  if(!params_spilled){
    params_spilled = true;
    for(size_t i = 0; i < curr_params.size(); ++i){
      const auto& param = curr_params[i].id;
      // 为形参分配空间
      int slot = ensure_stack_slot(param);
      // 前8个形参用寄存器传
      if(i < 8){
        store_to_stack(arg_reg(static_cast<int>(i)), slot);
      }
      // 后8个形参用栈传
      else{
        int fp_offset = static_cast<int>((i - 8) * 4);
        push_inst(ASM::Load::create(ASM::Reg::t0, ASM::Reg::fp, fp_offset));
        store_to_stack(ASM::Reg::t0, slot);
      }
    }
  }
  // 窥孔优化
  for(auto it = bb->insts.begin(); it != bb->insts.end(); ++it){
    auto load = std::dynamic_pointer_cast<IR::Load>(*it);
    if(load){
      auto it_bin = std::next(it);
      if(it_bin != bb->insts.end()){
        auto bin = std::dynamic_pointer_cast<IR::BinExpr>(*it_bin);
        auto it_store = std::next(it_bin);
        if(bin && it_store != bb->insts.end()){
          auto st = std::dynamic_pointer_cast<IR::Store>(*it_store);
          if(st && bin->lhs->value_type == IR::ValueType::Id &&
             bin->rhs->value_type == IR::ValueType::Const &&
             st->value->value_type == IR::ValueType::Id){
            auto lhs_id = std::dynamic_pointer_cast<IR::Id>(bin->lhs->value);
            auto rhs_const = std::dynamic_pointer_cast<IR::Const>(bin->rhs->value);
            auto st_value_id = std::dynamic_pointer_cast<IR::Id>(st->value->value);
            if(lhs_id && rhs_const && st_value_id && lhs_id->name == load->recv->name && st_value_id->name == bin->recv->name && st->id->name == load->id->name && (bin->op == BinaryOp::Add || bin->op == BinaryOp::Sub)){
              int imm = rhs_const->value;
              if(bin->op == BinaryOp::Sub){
                imm = -imm;
              }
              if(load->id->id_type == IR::IdType::GLOBAL){
                push_inst(ASM::La::create(ASM::Reg::t3, load->id->name));
                push_inst(ASM::Load::create(ASM::Reg::t0, ASM::Reg::t3, 0));
                add_imm_to_reg(ASM::Reg::t0, ASM::Reg::t0, imm);
                push_inst(ASM::Store::create(ASM::Reg::t3, ASM::Reg::t0, 0));
                it = it_store;
                continue;
              }
              if(is_address_like(load->id)){
                load_from_stack(ASM::Reg::t0, ensure_stack_slot(load->id));
                add_imm_to_reg(ASM::Reg::t0, ASM::Reg::t0, imm);
                store_to_stack(ASM::Reg::t0, ensure_stack_slot(load->id));
                it = it_store;
                continue;
              }
            }
          }
        }
      }
    }
    auto bin = std::dynamic_pointer_cast<IR::BinExpr>(*it);
    if(bin){
      auto next_it = std::next(it);
      if(next_it != bb->insts.end()){
        auto st = std::dynamic_pointer_cast<IR::Store>(*next_it);
        if(st && st->value->value_type == IR::ValueType::Id){
          auto st_value_id = std::dynamic_pointer_cast<IR::Id>(st->value->value);
          if(st_value_id && st_value_id->name == bin->recv->name && st->id->id_type != IR::IdType::GLOBAL && !is_address_like(st->id) && bin->lhs->value_type == IR::ValueType::Id && bin->rhs->value_type == IR::ValueType::Const && (bin->op == BinaryOp::Add || bin->op == BinaryOp::Sub)){
            auto lhs_id = std::dynamic_pointer_cast<IR::Id>(bin->lhs->value);
            auto rhs_const = std::dynamic_pointer_cast<IR::Const>(bin->rhs->value);
            if(lhs_id && rhs_const && lhs_id->name == st->id->name){
              int imm = rhs_const->value;
              if(bin->op == BinaryOp::Sub){
                imm = -imm;
              }
              load_id_value_to_reg(lhs_id, ASM::Reg::t0);
              add_imm_to_reg(ASM::Reg::t0, ASM::Reg::t0, imm);
              store_reg_to_id(ASM::Reg::t0, st->id);
              it = next_it;
              continue;
            }
          }
        }
      }
    }
    // 不可优化的指令正常走select
    select(*it);
  }
}

void InstSelector::selectJmp(const IR::JmpPtr jmp){
  push_inst(ASM::Jump::create(curr_fn->name + "." + jmp->label->name));
}

void InstSelector::selectReturn(const IR::ReturnPtr ret){
  // 检查是否需要存入返回值
  if(ret->value && ret->value != IR::Value::unit_value){
    load_value_to_reg(ret->value, ASM::Reg::a0);
  }
  push_inst(ASM::Jump::create(curr_fn->name + ".__epilogue"));
}

void InstSelector::selectStore(const IR::StorePtr store){
  // 待存值放入t0
  load_value_to_reg(store->value, ASM::Reg::t0);
  if(store->id->id_type == IR::IdType::GLOBAL){
    push_inst(ASM::La::create(ASM::Reg::t1, store->id->name));
    push_inst(ASM::Store::create(ASM::Reg::t1, ASM::Reg::t0, 0));
    return;
  }
  // alloca分配的局部变量地址，直接写值
  if(is_address_like(store->id)){
    store_to_stack(ASM::Reg::t0, ensure_stack_slot(store->id));
    return;
  }
  // 目标地址存入t1
  load_id_value_to_reg(store->id, ASM::Reg::t1);
  push_inst(ASM::Store::create(ASM::Reg::t1, ASM::Reg::t0, 0));
}

// 和store处理逻辑类似
void InstSelector::selectLoad(const IR::LoadPtr load){
  if(load->id->id_type == IR::IdType::GLOBAL){
    push_inst(ASM::La::create(ASM::Reg::t0, load->id->name));
    push_inst(ASM::Load::create(ASM::Reg::t1, ASM::Reg::t0, 0));
  }
  else if(is_address_like(load->id)){
    load_from_stack(ASM::Reg::t1, ensure_stack_slot(load->id));
  }
  else{
    load_id_value_to_reg(load->id, ASM::Reg::t0);
    push_inst(ASM::Load::create(ASM::Reg::t1, ASM::Reg::t0, 0));
  }
  store_to_stack(ASM::Reg::t1, ensure_stack_slot(load->recv));
}

void InstSelector::selectAlloc(const IR::AllocPtr alloc){
  // 为局部变量分配空间，并记录其信息
  ensure_stack_slot(alloc->recv, alloc->size * 4);
  address_like_ids.insert(alloc->recv->name);
}

void InstSelector::selectOffset(const IR::OffsetPtr offset){
  // 得到base地址
  if(offset->base->id_type == IR::IdType::GLOBAL){
    push_inst(ASM::La::create(ASM::Reg::t0, offset->base->name));
  }
  else if(is_address_like(offset->base)){
    add_imm_to_reg(ASM::Reg::t0, ASM::Reg::sp, ensure_stack_slot(offset->base));
  }
  else{
    load_id_value_to_reg(offset->base, ASM::Reg::t0);
  }

  for(size_t i = 0; i < offset->dims.size(); ++i){
    // 计算当前维度的偏移系数
    int64_t coeff = 4;
    for(size_t j = i + 1; j < offset->dims.size(); ++j){
      if(offset->dims[j].has_size){
        coeff *= offset->dims[j].size;
      }
    }
    if(coeff == 0){
      continue;
    }
    const auto& idx = offset->dims[i].index;
    // 每一维的index * coeff累加到t0里，得到总offset
    if(idx->value_type == IR::ValueType::Const){
      auto c = std::dynamic_pointer_cast<IR::Const>(idx->value);
      int delta = c ? static_cast<int>(coeff * c->value) : 0;
      if(delta != 0){
        add_imm_to_reg(ASM::Reg::t0, ASM::Reg::t0, delta);
      }
      continue;
    }
    auto idx_id = std::dynamic_pointer_cast<IR::Id>(idx->value);
    load_id_value_to_reg(idx_id, ASM::Reg::t1);
    if(coeff != 1){
      push_inst(ASM::Li::create(ASM::Reg::t2, static_cast<int>(coeff)));
      push_inst(ASM::Arith::create(ASM::Reg::t1, ASM::Reg::t1, ASM::Reg::t2, ASM::Arith::Op::Mul));
    }
    push_inst(ASM::Arith::create(ASM::Reg::t0, ASM::Reg::t0, ASM::Reg::t1, ASM::Arith::Op::Add));
  }

  store_to_stack(ASM::Reg::t0, ensure_stack_slot(offset->recv));
}

void InstSelector::selectBranch(const IR::BranchPtr branch){
  const auto true_label = curr_fn->name + "." + branch->true_label->name;
  const auto false_label = curr_fn->name + "." + branch->false_label->name;
  if(branch->cond->value_type == IR::ValueType::Const){
    auto c = std::dynamic_pointer_cast<IR::Const>(branch->cond->value);
    push_inst(ASM::Jump::create((c && c->value != 0) ? true_label : false_label));
    return;
  }
  load_value_to_reg(branch->cond, ASM::Reg::t0);
  push_inst( ASM::Branch::create(ASM::Reg::t0, true_label, ASM::Branch::Op::Bnez));
  // 跳转不成功则顺序执行false_label
  push_inst(ASM::Jump::create(false_label));
}

void InstSelector::selectCall(const IR::CallPtr call){
  int extra_arg_count = static_cast<int>(call->args.size() > 8 ? call->args.size() - 8 : 0);
  for(size_t i = 0; i < call->args.size(); ++i){
    // 前8个形参放到寄存器里
    if(i < 8){
      if(call->args[i]->value_type == IR::ValueType::Id){
        auto arg_id = std::dynamic_pointer_cast<IR::Id>(call->args[i]->value);
        if(arg_id && arg_id->id_type == IR::IdType::GLOBAL && global_lengths[arg_id->name] > 1){
          push_inst(ASM::La::create(arg_reg(static_cast<int>(i)), arg_id->name));
        }
        else{
          load_value_to_reg(call->args[i], arg_reg(static_cast<int>(i)));
        }
      }
      else{
        load_value_to_reg(call->args[i], arg_reg(static_cast<int>(i)));
      }
    }
    // 超过8个先放到临时栈槽
    else{
      int slot = ensure_outgoing_slot(static_cast<int>(i - 8));
      if(call->args[i]->value_type == IR::ValueType::Id){
        auto arg_id = std::dynamic_pointer_cast<IR::Id>(call->args[i]->value);
        if(arg_id && arg_id->id_type == IR::IdType::GLOBAL && global_lengths[arg_id->name] > 1){
          push_inst(ASM::La::create(ASM::Reg::t0, arg_id->name));
        }
        else{
          load_value_to_reg(call->args[i], ASM::Reg::t0);
        }
      }
      else{
        load_value_to_reg(call->args[i], ASM::Reg::t0);
      }
      store_to_stack(ASM::Reg::t0, slot);
    }
  }

  int extra_arg_size = extra_arg_count * 4;
  if(extra_arg_size > 0){
    // 为超过8个的参数腾出栈空间
    add_imm_to_reg(ASM::Reg::sp, ASM::Reg::sp, -extra_arg_size);
    for(int i = 0; i < extra_arg_count; ++i){
      // 从临时栈取出参数，存到实际栈上
      int slot = ensure_outgoing_slot(i);
      load_from_stack(ASM::Reg::t0, slot + extra_arg_size);
      store_to_stack(ASM::Reg::t0, i * 4);
    }
  }

  // 发出调用
  push_inst(ASM::Call::create(call->func->name));
  // 恢复栈指针
  if(extra_arg_size > 0){
    add_imm_to_reg(ASM::Reg::sp, ASM::Reg::sp, extra_arg_size);
  }
  // a0里面的返回值存到栈上
  store_to_stack(ASM::Reg::a0, ensure_stack_slot(call->recv));
}


void InstSelector::selectBinExpr(const IR::BinExprPtr bin_expr){
  load_value_to_reg(bin_expr->lhs, ASM::Reg::t0);
  load_value_to_reg(bin_expr->rhs, ASM::Reg::t1);

  switch(bin_expr->op){
    case BinaryOp::Add:
      push_inst(ASM::Arith::create(ASM::Reg::t2, ASM::Reg::t0, ASM::Reg::t1, ASM::Arith::Op::Add));
      break;
    case BinaryOp::Sub:
      push_inst(ASM::Arith::create(ASM::Reg::t2, ASM::Reg::t0, ASM::Reg::t1, ASM::Arith::Op::Sub));
      break;
    case BinaryOp::Mul:
      push_inst(ASM::Arith::create(ASM::Reg::t2, ASM::Reg::t0, ASM::Reg::t1, ASM::Arith::Op::Mul));
      break;
    case BinaryOp::Div:
      push_inst(ASM::Arith::create(ASM::Reg::t2, ASM::Reg::t0, ASM::Reg::t1, ASM::Arith::Op::Div));
      break;
    case BinaryOp::Mod:
      push_inst(ASM::Arith::create(ASM::Reg::t2, ASM::Reg::t0, ASM::Reg::t1, ASM::Arith::Op::Rem));
      break;
    case BinaryOp::Lt:
      push_inst(ASM::Arith::create(ASM::Reg::t2, ASM::Reg::t0, ASM::Reg::t1, ASM::Arith::Op::Slt));
      break;
    case BinaryOp::Gt:
      push_inst(ASM::Arith::create(ASM::Reg::t2, ASM::Reg::t1, ASM::Reg::t0, ASM::Arith::Op::Slt));
      break;
    // riscv没有直接运算==, <=, &&等的指令，需要多条指令，先进行逻辑运算，再设法得到逻辑值（1或0）
    case BinaryOp::Eq:
      push_inst(ASM::Arith::create(ASM::Reg::t2, ASM::Reg::t0, ASM::Reg::t1, ASM::Arith::Op::Xor));
      push_inst(ASM::ArithImm::create(ASM::Reg::t2, ASM::Reg::t2, 1, ASM::ArithImm::Op::Sltiu));
      break;
    case BinaryOp::Ne:
      push_inst(ASM::Arith::create(ASM::Reg::t2, ASM::Reg::t0, ASM::Reg::t1, ASM::Arith::Op::Xor));
      push_inst(ASM::Arith::create(ASM::Reg::t2, ASM::Reg::zero, ASM::Reg::t2, ASM::Arith::Op::Sltu));
      break;
    // 用>取反
    case BinaryOp::Le:
      push_inst(ASM::Arith::create(ASM::Reg::t2, ASM::Reg::t1, ASM::Reg::t0, ASM::Arith::Op::Slt));
      push_inst(ASM::ArithImm::create(ASM::Reg::t2, ASM::Reg::t2, 1, ASM::ArithImm::Op::Xori));
      break;
    // 用<取反
    case BinaryOp::Ge:
      push_inst(ASM::Arith::create(ASM::Reg::t2, ASM::Reg::t0, ASM::Reg::t1, ASM::Arith::Op::Slt));
      push_inst(ASM::ArithImm::create(ASM::Reg::t2, ASM::Reg::t2, 1, ASM::ArithImm::Op::Xori));
      break;
    // 先把操作数变成0/1，再进行逻辑与/或计算
    case BinaryOp::LAnd:
      push_inst(ASM::Arith::create(ASM::Reg::t0, ASM::Reg::zero, ASM::Reg::t0, ASM::Arith::Op::Sltu));
      push_inst(ASM::Arith::create(ASM::Reg::t1, ASM::Reg::zero, ASM::Reg::t1, ASM::Arith::Op::Sltu));
      push_inst(ASM::Arith::create(ASM::Reg::t2, ASM::Reg::t0, ASM::Reg::t1, ASM::Arith::Op::And));
      break;
    case BinaryOp::LOr:
      push_inst(ASM::Arith::create(ASM::Reg::t0, ASM::Reg::zero, ASM::Reg::t0, ASM::Arith::Op::Sltu));
      push_inst(ASM::Arith::create(ASM::Reg::t1, ASM::Reg::zero, ASM::Reg::t1, ASM::Arith::Op::Sltu));
      push_inst(ASM::Arith::create(ASM::Reg::t2, ASM::Reg::t0, ASM::Reg::t1, ASM::Arith::Op::Or));
      break;
  }

  store_to_stack(ASM::Reg::t2, ensure_stack_slot(bin_expr->recv));
}

// 为IR变量分配空间，并返回其相对sp偏移
int InstSelector::ensure_stack_slot(const IR::IdPtr& id, int size){
  auto it = curr_fn->var_offset.find(id->name);
  if(it != curr_fn->var_offset.end()){
    return it->second;
  }
  return curr_fn->alloc_temp(id, size);
}

// 为多于8个的参数分配空间
int InstSelector::ensure_outgoing_slot(int idx){
  auto name = "__outarg." + std::to_string(idx);
  auto it = curr_fn->var_offset.find(name);
  if(it != curr_fn->var_offset.end()){
    return it->second;
  }
  auto id = IR::Id::create(name, IR::IdType::LOCAL);
  return curr_fn->alloc_temp(id, 4);
}

// 判断是否为地址类符号
bool InstSelector::is_address_like(const IR::IdPtr& id) const {
  return id->id_type == IR::IdType::GLOBAL || address_like_ids.find(id->name) != address_like_ids.end();
}

// int InstSelector::get_param_index(const std::string& name) const {
//   auto it = curr_param_index.find(name);
//   if(it == curr_param_index.end()){
//     return -1;
//   }
//   return it->second;
// }

// 将value载入寄存器
void InstSelector::load_value_to_reg(const IR::ValuePtr& value, const ASM::Reg& reg){
  if(value->value_type == IR::ValueType::Const){
    auto c = std::dynamic_pointer_cast<IR::Const>(value->value);
    push_inst(ASM::Li::create(reg, c ? c->value : 0));
    return;
  }
  auto id = std::dynamic_pointer_cast<IR::Id>(value->value);
  load_id_value_to_reg(id, reg);
}

// 把变量按类型载入寄存器
void InstSelector::load_id_value_to_reg(const IR::IdPtr& id, const ASM::Reg& reg){
  if(id->id_type == IR::IdType::PARAM && curr_fn->var_offset.find(id->name) == curr_fn->var_offset.end()){
    auto it = curr_param_index.find(id->name);
    int idx = it == curr_param_index.end() ? -1 : it->second;
    // 未落栈的形参用mv指令
    if(idx >= 0 && idx < 8){
      push_inst(ASM::Mv::create(reg, arg_reg(idx)));
      return;
    }
    // 普通栈变量加载
    if(idx >= 8){
      int fp_offset = (idx - 8) * 4;
      push_inst(ASM::Load::create(reg, ASM::Reg::fp, fp_offset));
      return;
    }
  }
  // 全局变量载入地址
  if(id->id_type == IR::IdType::GLOBAL){
    // In Accipit IR, global ids are address-like symbols (region base).
    // Scalar loads/stores should be represented by explicit load/store nodes.
    push_inst(ASM::La::create(reg, id->name));
    return;
  }
  // 局部变量载入sp偏移
  if(address_like_ids.find(id->name) != address_like_ids.end()){
    add_imm_to_reg(reg, ASM::Reg::sp, ensure_stack_slot(id));
    return;
  }

  load_from_stack(reg, ensure_stack_slot(id));
}

// 将寄存器值写入id对应内存
void InstSelector::store_reg_to_id(const ASM::Reg& rs, const IR::IdPtr& id){
  // 全局变量
  if(id->id_type == IR::IdType::GLOBAL){
    push_inst(ASM::La::create(ASM::Reg::t1, id->name));
    push_inst(ASM::Store::create(ASM::Reg::t1, rs, 0));
    return;
  }
  // 局部变量
  if(is_address_like(id)){
    store_to_stack(rs, ensure_stack_slot(id));
    return;
  }
  // 指针变量
  load_id_value_to_reg(id, ASM::Reg::t1);
  push_inst(ASM::Store::create(ASM::Reg::t1, rs, 0));
}

// 栈访问
void InstSelector::load_from_stack(const ASM::Reg& rd, int offset){
  if(offset >= -2048 && offset <= 2047){
    push_inst(ASM::Load::create(rd, ASM::Reg::sp, offset));
    return;
  }
  push_inst(ASM::Li::create(ASM::Reg::t3, offset));
  push_inst(ASM::Arith::create(ASM::Reg::t3, ASM::Reg::sp, ASM::Reg::t3, ASM::Arith::Op::Add));
  push_inst(ASM::Load::create(rd, ASM::Reg::t3, 0));
}

void InstSelector::store_to_stack(const ASM::Reg& rs, int offset){
  if(offset >= -2048 && offset <= 2047){
    push_inst(ASM::Store::create(ASM::Reg::sp, rs, offset));
    return;
  }
  push_inst(ASM::Li::create(ASM::Reg::t3, offset));
  push_inst( ASM::Arith::create(ASM::Reg::t3, ASM::Reg::sp, ASM::Reg::t3, ASM::Arith::Op::Add));
  push_inst(ASM::Store::create(ASM::Reg::t3, rs, 0));
}

// 将立即数加到寄存器
void InstSelector::add_imm_to_reg(const ASM::Reg& rd, const ASM::Reg& rs, int imm){
  if(imm >= -2048 && imm <= 2047){
    push_inst(ASM::ArithImm::create(rd, rs, imm, ASM::ArithImm::Op::Addi));
    return;
  }
  push_inst(ASM::Li::create(ASM::Reg::t3, imm));
  push_inst(ASM::Arith::create(rd, rs, ASM::Reg::t3, ASM::Arith::Op::Add));
}

// std::string InstSelector::scoped_label(const IR::IdPtr& label) const {
//   return curr_fn->name + "." + label->name;
// }
