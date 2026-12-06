#include "IntervalAnalysis.h"

namespace interval {

static bool stillCurrent(const LoadInst* Load, const BranchInst* Br) {
  if (Load->getParent() != Br->getParent())
    return false;
  for (auto It = std::next(Load->getIterator()); &*It != Br; ++It)
    if (isa<StoreInst>(&*It) || isa<CallInst>(&*It))
      return false;
  return true;
}

void FunctionAnalyzer::refineEdge(
    State& St, const BasicBlock* Pred, const BasicBlock* Succ) const {
  auto* Br = dyn_cast<BranchInst>(Pred->getTerminator());
  if (!Br || !Br->isConditional() || Br->getSuccessor(0) == Br->getSuccessor(1))
    return;
  auto* Cmp = dyn_cast<ICmpInst>(Br->getCondition());
  if (!Cmp)
    return;

  bool TrueEdge = Br->getSuccessor(0) == Succ;
  CmpInst::Predicate P = TrueEdge ? Cmp->getPredicate() : Cmp->getInversePredicate();
  if (Cmp->getOperand(0)->getType()->isPointerTy()) {
    if (Opt.Pointers)
      refinePointerEdge(St, Cmp, P, Br);
    return;
  }
  Interval A = eval(Cmp->getOperand(0), St), B = eval(Cmp->getOperand(1), St);
  if (A.isBottom() || B.isBottom())
    return;

  Interval NA = A, NB = B;
  if (CmpInst::isUnsigned(P)) {
    // same as signed if both sides are >= 0; x <u n with n >= 0 means 0 <= x < n
    if (A.Lo >= 0 && B.Lo >= 0) {
      P = CmpInst::getSignedPredicate(P);
    } else if ((P == CmpInst::ICMP_ULT || P == CmpInst::ICMP_ULE) && B.Lo >= 0) {
      NA = Interval::meet(A, Interval::of(0, P == CmpInst::ICMP_ULT ? B.Hi - 1 : B.Hi));
      P = CmpInst::BAD_ICMP_PREDICATE;
    } else if ((P == CmpInst::ICMP_UGT || P == CmpInst::ICMP_UGE) && A.Lo >= 0) {
      NB = Interval::meet(B, Interval::of(0, P == CmpInst::ICMP_UGT ? A.Hi - 1 : A.Hi));
      P = CmpInst::BAD_ICMP_PREDICATE;
    } else {
      return;
    }
  }
  switch (P) {
    case CmpInst::BAD_ICMP_PREDICATE:
      break;
    case CmpInst::ICMP_EQ:
      NA = NB = Interval::meet(A, B);
      break;
    case CmpInst::ICMP_NE:
      // only useful if the constant is an endpoint
      if (B.Lo == B.Hi && (A.Lo == B.Lo || A.Hi == B.Lo))
        NA = A.Lo == B.Lo ? Interval::of(A.Lo + 1, A.Hi) : Interval::of(A.Lo, A.Hi - 1);
      if (A.Lo == A.Hi && (B.Lo == A.Lo || B.Hi == A.Lo))
        NB = B.Lo == A.Lo ? Interval::of(B.Lo + 1, B.Hi) : Interval::of(B.Lo, B.Hi - 1);
      break;
    case CmpInst::ICMP_SLT:
      NA = Interval::meet(A, Interval::of(-INF, B.Hi - 1));
      NB = Interval::meet(B, Interval::of(A.Lo + 1, INF));
      break;
    case CmpInst::ICMP_SLE:
      NA = Interval::meet(A, Interval::of(-INF, B.Hi));
      NB = Interval::meet(B, Interval::of(A.Lo, INF));
      break;
    case CmpInst::ICMP_SGT:
      NA = Interval::meet(A, Interval::of(B.Lo + 1, INF));
      NB = Interval::meet(B, Interval::of(-INF, A.Hi - 1));
      break;
    case CmpInst::ICMP_SGE:
      NA = Interval::meet(A, Interval::of(B.Lo, INF));
      NB = Interval::meet(B, Interval::of(-INF, A.Hi));
      break;
    default:
      return;
  }

  if (NA.isBottom() || NB.isBottom()) {
    St.Reachable = false;
    return;
  }
  for (auto [V, I] : {std::pair<const Value*, Interval>{Cmp->getOperand(0), NA},
           {Cmp->getOperand(1), NB}}) {
    if (auto* SExt = dyn_cast<SExtInst>(V)) {
      St.set(SExt, I);
      V = SExt->getOperand(0);
    }
    if (!isa<Instruction>(V))
      continue;
    St.set(V, I);
    if (auto* Load = dyn_cast<LoadInst>(V)) {
      const Value* Slot = Load->getPointerOperand();
      if (Opt.Pointers) {
        PointsTo P = evalPointer(Slot, St);
        if (!P.isSingleton())
          continue;
        Slot = P.Targets.begin()->first->Allocation;
      }
      if (isScalarSlot(Slot) && cast<AllocaInst>(Slot)->getAllocatedType() == Load->getType() &&
          stillCurrent(Load, Br))
        St.set(Slot, I);
    }
  }
}

void FunctionAnalyzer::refinePointerEdge(
    State& St, const ICmpInst* Cmp, CmpInst::Predicate P, const BranchInst* Br) const {
  const Value* Ops[2] = {Cmp->getOperand(0), Cmp->getOperand(1)};
  PointsTo PA = evalPointer(Ops[0], St), PB = evalPointer(Ops[1], St);
  // only compare offsets into the same object
  auto Refine = [&](const PointsTo& X, const PointsTo& Y, CmpInst::Predicate Pred,
                    PointsTo& Out) {
    Out = X;
    if (Y.Unknown || Y.Targets.size() != 1)
      return;
    const MemoryObject* Object = Y.Targets.begin()->first;
    const Interval& Bound = Y.Targets.begin()->second.Range;
    auto It = Out.Targets.find(Object);
    if (Bound.isBottom() || It == Out.Targets.end())
      return;
    Offset& O = It->second;
    switch (Pred) {
      case CmpInst::ICMP_ULT:
      case CmpInst::ICMP_SLT:
        O = O.meet(Interval::of(-INF, Bound.Hi - 1));
        break;
      case CmpInst::ICMP_ULE:
      case CmpInst::ICMP_SLE:
        O = O.meet(Interval::of(-INF, Bound.Hi));
        break;
      case CmpInst::ICMP_UGT:
      case CmpInst::ICMP_SGT:
        O = O.meet(Interval::of(Bound.Lo + 1, INF));
        break;
      case CmpInst::ICMP_UGE:
      case CmpInst::ICMP_SGE:
        O = O.meet(Interval::of(Bound.Lo, INF));
        break;
      case CmpInst::ICMP_EQ:
        O = O.meet(Bound);
        break;
      case CmpInst::ICMP_NE:
        if (Bound.Lo == Bound.Hi && O.Range.Lo == Bound.Lo)
          O = O.meet(Interval::of(Bound.Lo + 1, INF));
        else if (Bound.Lo == Bound.Hi && O.Range.Hi == Bound.Lo)
          O = O.meet(Interval::of(-INF, Bound.Hi - 1));
        break;
      default:
        break;
    }
    if (O.isBottom())
      Out.Targets.erase(It);
  };
  PointsTo NA, NB;
  Refine(PA, PB, P, NA);
  Refine(PB, PA, CmpInst::getSwappedPredicate(P), NB);
  // no targets left means the edge is infeasible (null starts with none)
  if ((!NA.Unknown && NA.Targets.empty() && !PA.Targets.empty()) ||
      (!NB.Unknown && NB.Targets.empty() && !PB.Targets.empty())) {
    St.Reachable = false;
    return;
  }
  for (auto [V, New] : {std::pair<const Value*, PointsTo>{Ops[0], NA}, {Ops[1], NB}}) {
    if (!isa<Instruction>(V))
      continue;
    St.setPointer(V, New);
    auto* Load = dyn_cast<LoadInst>(V);
    if (!Load)
      continue;
    PointsTo Slot = evalPointer(Load->getPointerOperand(), St);
    if (!Slot.isSingleton())
      continue;
    const MemoryObject* Object = Slot.Targets.begin()->first;
    if (Object->slotType() == Load->getType() && stillCurrent(Load, Br))
      St.setPointer(Object->Allocation, New);
  }
}

}
