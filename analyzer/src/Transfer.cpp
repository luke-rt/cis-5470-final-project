#include "IntervalAnalysis.h"
#include "llvm/IR/Constants.h"
#include "llvm/IR/IntrinsicInst.h"
#include "llvm/IR/Module.h"

#include <cmath>

namespace interval {

Interval rangeOfType(const Type* T) {
  if (T->isIntegerTy())
    return Interval::ofBits(T->getIntegerBitWidth());
  return Interval::top();
}

bool isScalarSlot(const Value* V) {
  auto* A = dyn_cast<AllocaInst>(V);
  return A && !A->isArrayAllocation() && A->getAllocatedType()->isIntegerTy();
}

bool writesMemory(const CallInst* Call) {
  if (Call->onlyReadsMemory()) {
    return false;
  }
    
  Function* Callee = Call->getCalledFunction();
  StringRef Name = Callee ? Callee->getName() : "";
  return Name != "sqrt" && Name != "sqrtf" && Name != "sqrtl" && Name != "strlen" &&
         Name != "wcslen";
}

static Bound wcharSize(const Module& M) {
  auto* Flag = mdconst::extract_or_null<ConstantInt>(M.getModuleFlag("wchar_size"));
  return Flag ? (Bound)Flag->getZExtValue() : 4;
}

const Value* absArgument(const Value* V) {
  auto* Call = dyn_cast<CallInst>(V);
  Function* Callee = Call ? Call->getCalledFunction() : nullptr;
  if (!Callee || Call->arg_size() != 1 || !Call->getType()->isIntegerTy() ||
      Call->getArgOperand(0)->getType() != Call->getType()) {
        return nullptr;
      }
  StringRef Name = Callee->getName();
  if (Name == "abs" || Name == "imaxabs" || Name == "labs" || Name == "llabs")
    return Call->getArgOperand(0);
  return nullptr;
}

Interval absOf(const Interval& X, const Type* T) {
  if (X.isBottom()) {
    return X;
  }
  Interval R;
  if (X.Lo >= 0) {
    R = X;
  }
  else if (X.Hi <= 0) {
    R = Interval::of(-X.Hi, -X.Lo);
  }
  else {
    R = Interval::of(0, std::max(-X.Lo, X.Hi));
  }
  return Interval::meet(R, Interval::of(0, rangeOfType(T).Hi));
}

std::optional<std::pair<double, double>> constFloat(const Value* V) {
  auto Widen = [](double Lo, double Hi) -> std::optional<std::pair<double, double>> {
    if (!std::isfinite(Lo) || !std::isfinite(Hi)) {
      return std::nullopt;
    }
      
    return std::make_pair(Lo - std::fabs(Lo) * 1e-14 - 1e-300, Hi + std::fabs(Hi) * 1e-14 + 1e-300);
  };

  if (auto* CF = dyn_cast<ConstantFP>(V)) {
    APFloat F = CF->getValueAPF();
    bool Lost;
    F.convert(APFloat::IEEEdouble(), APFloat::rmNearestTiesToEven, &Lost);
    double D = F.convertToDouble();
    return Widen(D, D);
  }
  if (auto* Cast = dyn_cast<CastInst>(V)) {
    if (Cast->getOpcode() == Instruction::FPExt || Cast->getOpcode() == Instruction::FPTrunc) {
      return constFloat(Cast->getOperand(0));
    }
  }
    
  if (auto* Neg = dyn_cast<UnaryOperator>(V);
      Neg && Neg->getOpcode() == Instruction::FNeg) {
    if (auto Op = constFloat(Neg->getOperand(0))) {
      return std::make_pair(-Op->second, -Op->first);
    }
  }
  auto* Call = dyn_cast<CallInst>(V);
  Function* Callee = Call ? Call->getCalledFunction() : nullptr;
  if (!Callee || Call->arg_size() != 1) {
     return std::nullopt;
  }
  
  StringRef Name = Callee->getName();
  if (Name != "sqrt" && Name != "sqrtf" && Name != "sqrtl" && !Name.startswith("llvm.sqrt.")) {
    return std::nullopt;
  }

  auto Arg = constFloat(Call->getArgOperand(0));
  if (!Arg || Arg->first < 0) {
    return std::nullopt;
  }

  return Widen(std::sqrt(Arg->first), std::sqrt(Arg->second));
}

Interval FunctionAnalyzer::eval(const Value* V, const State& St) const {
  if (auto* CI = dyn_cast<ConstantInt>(V))
    return Interval::constant(
        CI->getBitWidth() == 1 ? (Bound)CI->getZExtValue() : (Bound)CI->getSExtValue());
  if (isa<Instruction>(V) || isa<Argument>(V))
    return St.get(V);
  return rangeOfType(V->getType());
}

Interval FunctionAnalyzer::evalBinary(
    const BinaryOperator* BO, const State& St, Interval* Exact) const {
  Interval A = eval(BO->getOperand(0), St), B = eval(BO->getOperand(1), St);
  Interval R = rangeOfType(BO->getType());
  Interval E;
  switch (BO->getOpcode()) {
    case Instruction::Add:
      E = Interval::add(A, B);
      break;
    case Instruction::Sub:
      E = Interval::sub(A, B);
      break;
    case Instruction::Mul:
      E = Interval::mul(A, B);
      break;
    case Instruction::SDiv:
      E = Interval::sdiv(A, B);
      break;
    default:
      E = (A.isBottom() || B.isBottom()) ? Interval::bottom() : R;
  }
  if (Exact)
    *Exact = E;
  if (BO->hasNoSignedWrap())
    return Interval::meet(E, R);
  return E.subsetOf(R) ? E : R;
}

void FunctionAnalyzer::transfer(const Instruction& I, State& St) const {
  if (auto* A = dyn_cast<AllocaInst>(&I)) {
    if (Opt.Pointers && A->getAllocatedType()->isPointerTy())
      St.setPointer(A, PointsTo::unknown());
  } else if (isa<GetElementPtrInst>(I)) {
    if (Opt.Pointers)
      St.setPointer(&I, evalGEP(cast<GEPOperator>(&I), St));
  } else if (auto* Select = dyn_cast<SelectInst>(&I)) {
    if (Opt.Pointers && I.getType()->isPointerTy()) {
      Interval Cond = eval(Select->getCondition(), St);
      PointsTo T = evalPointer(Select->getTrueValue(), St);
      PointsTo F = evalPointer(Select->getFalseValue(), St);
      St.setPointer(&I, Cond == Interval::constant(0) ? F :
                           (!Cond.isBottom() && !Cond.contains(0) ? T : PointsTo::join(T, F)));
    } else if (I.getType()->isIntegerTy()) {
      St.set(&I, rangeOfType(I.getType()));
    }
  } else if (isa<PHINode>(I) && I.getType()->isPointerTy()) {
    // pointer PHIs evaluated on pred edges in computeIn().
  } else if (auto* BO = dyn_cast<BinaryOperator>(&I)) {
    St.set(&I, evalBinary(BO, St, nullptr));
  } else if (auto* Cast = dyn_cast<CastInst>(&I)) {
    Interval Op = eval(Cast->getOperand(0), St);
    Interval R = rangeOfType(Cast->getType());
    bool Keeps = Cast->getOpcode() == Instruction::SExt ||
                 (Cast->getOpcode() == Instruction::ZExt && Op.Lo >= 0) ||
                 (Cast->getOpcode() == Instruction::Trunc && Op.subsetOf(R));
    if (I.getType()->isPointerTy()) {
      if (Opt.Pointers) {
        bool PointerCast = Cast->getOpcode() == Instruction::BitCast ||
                           Cast->getOpcode() == Instruction::AddrSpaceCast;
        St.setPointer(&I, PointerCast ? evalPointer(Cast->getOperand(0), St) : PointsTo::unknown());
      }
    } else if (I.getType()->isIntegerTy()) {
      if (Opt.Pointers && Cast->getOperand(0)->getType()->isPointerTy())
        escapeMemory(evalPointer(Cast->getOperand(0), St), St);
      auto F = Cast->getOpcode() == Instruction::FPToSI ? constFloat(Cast->getOperand(0))
                                                        : std::nullopt;
      if (F && F->first > -9e18 && F->second < 9e18) {
        Interval C = Interval::of((Bound)std::trunc(F->first), (Bound)std::trunc(F->second));
        St.set(&I, C.subsetOf(R) ? C : R);
      } else {
        St.set(&I, Keeps ? Op : R);
      }
    }
  } else if (auto* Load = dyn_cast<LoadInst>(&I)) {
    loadMemory(Load, St);
  } else if (auto* Store = dyn_cast<StoreInst>(&I)) {
    storeMemory(Store, St);
  } else if (auto* Call = dyn_cast<CallInst>(&I)) {
    if (isa<DbgInfoIntrinsic>(Call))
      return;
    if (const MemoryObject* Object = getMemoryObject(Call)) {
      // alloc calls return fresh storage but leave local slots intact
      St.setPointer(Call, PointsTo::address(Object));
      return;
    }
    if (auto* Mem = dyn_cast<MemIntrinsic>(Call); Mem && Opt.Pointers) {
      // writes only the destination; copied pointers escape with the source
      if (auto* Transfer = dyn_cast<MemTransferInst>(Mem))
        escapeMemory(evalPointer(Transfer->getSource(), St), St);
      clobberMemory(evalPointer(Mem->getDest(), St), St);
      return;
    }
    auto* Callee = Call->getCalledFunction();
    StringRef Name = Callee ? Callee->getName() : "";
    if (Name == "getchar")
      St.set(&I, Interval::of(-1, 255));
    else if (Name == "strlen")
      St.set(&I, stringLength(Call, 1, St));
    else if (Name == "wcslen")
      St.set(&I, stringLength(Call, wcharSize(*F.getParent()), St));
    else if (const Value* X = absArgument(Call))
      St.set(&I, absOf(eval(X, St), I.getType()));
    else if (I.getType()->isIntegerTy())
      St.set(&I, rangeOfType(I.getType()));
    else if (Opt.Pointers && I.getType()->isPointerTy())
      St.setPointer(&I, PointsTo::unknown());
    if (!Opt.Pointers) {
      for (auto& Arg : Call->args())
        if (isScalarSlot(Arg))
          St.set(Arg, rangeOfType(cast<AllocaInst>(Arg)->getAllocatedType()));
    } else {
      PointsTo Passed;
      for (auto& Arg : Call->args())
        if (Arg->getType()->isPointerTy())
          Passed = PointsTo::join(Passed, evalPointer(Arg, St));
      if (!writesMemory(Call)) {
        escapeMemory(Passed, St);
        return;
      }
      for (auto* Object : St.Escaped)
        Passed = PointsTo::join(Passed, PointsTo::address(Object));
      clobberMemory(Passed, St, true);
    }
  } else if (I.getType()->isIntegerTy()) {
    St.set(&I, rangeOfType(I.getType()));
  } else if (Opt.Pointers && I.getType()->isPointerTy()) {
    St.setPointer(&I, PointsTo::unknown());
  }
}

State FunctionAnalyzer::transferBlock(const BasicBlock& B, State St) const {
  for (auto& I : B) {
    if (!St.Reachable)
      break;
    transfer(I, St);
  }
  return St;
}

void FunctionAnalyzer::forEachInstruction(
    function_ref<void(const Instruction&, const State&)> Visit) const {
  for (const BasicBlock* B : Order) {
    auto It = In.find(B);
    if (It == In.end() || !It->second.Reachable)
      continue;
    State St = It->second;
    for (auto& I : *B) {
      if (!St.Reachable)
        break;
      Visit(I, St);
      transfer(I, St);
    }
  }
}

}
