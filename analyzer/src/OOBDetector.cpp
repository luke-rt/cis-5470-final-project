#include "Detectors.h"
#include "llvm/IR/Constants.h"
#include "llvm/IR/DataLayout.h"
#include "llvm/IR/Module.h"

namespace interval {

void OOBDetector::visit(const Instruction &I, const State &St) {
  const Value *Ptr = nullptr;
  Type *AccessType = nullptr;
  if (auto *L = dyn_cast<LoadInst>(&I)) {
    Ptr = L->getPointerOperand();
    AccessType = L->getType();
  }
  if (auto *S = dyn_cast<StoreInst>(&I)) {
    Ptr = S->getPointerOperand();
    AccessType = S->getValueOperand()->getType();
  }
  if (!Ptr)
    return;
  const Options &Opt = A.options();
  const DataLayout &DL = A.function().getParent()->getDataLayout();
  TypeSize Width = DL.getTypeStoreSize(AccessType);
  if (Width.isScalable())
    return;
  PointsTo P;
  if (Opt.Pointers) {
    P = A.evalPointer(Ptr, St);
  } else {
    // without alias analysis only recognize direct array accesses
    auto *GEP = dyn_cast<GEPOperator>(Ptr);
    if (!GEP || GEP->getNumIndices() != 2 || !isa<AllocaInst>(GEP->getPointerOperand()))
      return;
    P = A.evalGEP(GEP, St);
  }
  for (auto &E : P.Targets) {
    const MemoryObject *Object = E.first;
    if (!Object->ByteSize)
      continue;
    Bound Bytes = *Object->ByteSize;
    Interval Valid = Interval::of(0, Bytes - (Bound)Width.getFixedValue());
    if (!E.second.isBottom() && !E.second.Range.subsetOf(Valid)) {
      std::string ObjectKind = !isa<AllocaInst>(Object->Allocation) ? "heap allocation "
                               : cast<AllocaInst>(Object->Allocation)->getAllocatedType()->isArrayTy()
                                   ? "array "
                                   : "stack object ";
      Findings.push_back({"OOB", &I,
                          "byte offset " + E.second.str() + " outside " + Valid.str() + " for " + ObjectKind +
                              Object->Allocation->getName().str()});
      return;
    }
  }
  if (Opt.Subobject)
    checkSubobject(I, Ptr, St);
}

void OOBDetector::checkSubobject(const Instruction &I, const Value *Ptr, const State &St) {
  auto *GEP = dyn_cast<GEPOperator>(Ptr);
  if (!GEP)
    return;
  // skip the first index (plain ptr arithmetic)
  Type *Cur = GEP->getSourceElementType();
  for (auto Idx = GEP->idx_begin() + 1; Idx != GEP->idx_end(); ++Idx) {
    if (auto *Struct = dyn_cast<StructType>(Cur)) {
      Cur = Struct->getElementType(cast<ConstantInt>(*Idx)->getZExtValue());
      continue;
    }
    auto *Array = dyn_cast<ArrayType>(Cur);
    if (!Array)
      return;
    Cur = Array->getElementType();
    uint64_t N = Array->getNumElements();
    if (N == 0)
      continue;
    Interval Index = A.eval(*Idx, St);
    Interval Valid = Interval::of(0, (Bound)N - 1);
    if (!Index.isBottom() && !Index.subsetOf(Valid)) {
      Findings.push_back({"OOB", &I,
                          "index " + Index.str() + " outside " + Valid.str() + " for inner array of " +
                              std::to_string(N) + " elements"});
      return;
    }
  }
}

} // namespace interval
