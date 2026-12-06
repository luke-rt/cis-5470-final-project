#include "IntervalAnalysis.h"
#include "llvm/IR/Constants.h"
#include "llvm/IR/DataLayout.h"
#include "llvm/IR/Module.h"

namespace interval {

namespace {

std::optional<Bound> constantHeapSize(const CallInst *Call) {
  auto *Callee = Call->getCalledFunction();
  if (!Callee || !Call->getType()->isPointerTy())
    return std::nullopt;
  bool Malloc = Callee->getName() == "malloc" && Call->arg_size() == 1;
  bool Calloc = Callee->getName() == "calloc" && Call->arg_size() == 2;
  if (!Malloc && !Calloc)
    return std::nullopt;
  auto *Count = dyn_cast<ConstantInt>(Call->getArgOperand(0));
  if (!Count || Count->getBitWidth() > 64)
    return std::nullopt;
  // alloc arguments are usize_t values, even when their high bit is set
  Bound Bytes = (Bound)Count->getZExtValue();
  if (Calloc) {
    auto *Size = dyn_cast<ConstantInt>(Call->getArgOperand(1));
    if (!Size || Size->getBitWidth() != Count->getBitWidth())
      return std::nullopt;
    Bound ElementSize = (Bound)Size->getZExtValue();
    Bound MaxSize = ((Bound)1 << Count->getBitWidth()) - 1;
    // calloc rejects an overflowing product
    if (ElementSize != 0 && Bytes > MaxSize / ElementSize)
      return std::nullopt;
    Bytes *= ElementSize;
  }
  return Bytes;
}

} // namespace

Type *MemoryObject::slotType() const {
  auto *A = dyn_cast<AllocaInst>(Allocation);
  if (!A || A->isArrayAllocation())
    return nullptr;
  Type *T = A->getAllocatedType();
  return T->isIntegerTy() || T->isPointerTy() ? T : nullptr;
}

void FunctionAnalyzer::initializeMemoryObjects() {
  const DataLayout &DL = F.getParent()->getDataLayout();
  for (auto &B : F) {
    for (auto &I : B) {
      if (auto *A = dyn_cast<AllocaInst>(&I)) {
        MemoryObject Object{A, std::nullopt};
        if (!A->isArrayAllocation() && A->getAllocatedType()->isSized()) {
          TypeSize Size = DL.getTypeAllocSize(A->getAllocatedType());
          if (!Size.isScalable())
            Object.ByteSize = (Bound)Size.getFixedValue();
        }
        Objects.emplace(A, Object);
      } else if (Opt.ConstHeap && Opt.Pointers) {
        if (auto *Call = dyn_cast<CallInst>(&I)) {
          if (auto Bytes = constantHeapSize(Call))
            Objects.emplace(Call, MemoryObject{Call, Bytes});
        }
      }
    }
  }
}

const MemoryObject *FunctionAnalyzer::getMemoryObject(const Value *Allocation) const {
  auto It = Objects.find(Allocation);
  return It == Objects.end() ? nullptr : &It->second;
}

} // namespace interval
