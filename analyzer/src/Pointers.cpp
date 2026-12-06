#include "IntervalAnalysis.h"
#include "llvm/IR/Constants.h"
#include "llvm/IR/DataLayout.h"
#include "llvm/IR/GetElementPtrTypeIterator.h"
#include "llvm/IR/Module.h"

namespace interval {

namespace {

Bound gcdB(Bound A, Bound B) {
  A = A < 0 ? -A : A;
  B = B < 0 ? -B : B;
  while (B != 0) {
    Bound T = A % B;
    A = B;
    B = T;
  }
  return A;
}

Bound modB(Bound X, Bound M) {
  Bound R = X % M;
  return R < 0 ? R + M : R;
}

bool finite(Bound B) {
  return -INF < B && B < INF;
}

Offset makeOffset(const Interval& Range, Bound Stride, Bound Rem) {
  Offset O;
  if (Range.isBottom())
    return O;
  if (Stride == 0) {
    O.Range = Interval::meet(Range, Interval::constant(Rem));
    O.Rem = O.Range.isBottom() ? 0 : Rem;
    return O;
  }
  Rem = modB(Rem, Stride);
  Bound L = Range.Lo, H = Range.Hi;
  if (finite(L))
    L += modB(Rem - L, Stride);
  if (finite(H))
    H -= modB(H - Rem, Stride);
  O.Range = Interval::of(L, H);
  if (O.Range.isBottom())
    return Offset();
  if (L == H) {
    O.Rem = L;
  } else {
    O.Stride = Stride;
    O.Rem = Rem;
  }
  return O;
}

}

Offset Offset::constant(Bound C) {
  return makeOffset(Interval::constant(C), 0, C);
}

Offset Offset::join(const Offset& A, const Offset& B) {
  if (A.isBottom())
    return B;
  if (B.isBottom())
    return A;
  Bound Stride = gcdB(gcdB(A.Stride, B.Stride), A.Rem - B.Rem);
  return makeOffset(Interval::join(A.Range, B.Range), Stride, A.Rem);
}

Offset Offset::widen(const Offset& Old, const Offset& New) {
  if (Old.isBottom())
    return New;
  if (New.isBottom())
    return Old;
  // stride only shrinks to a divisor
  Offset J = join(Old, New);
  return makeOffset(Interval::widen(Old.Range, New.Range), J.Stride, J.Rem);
}

Offset Offset::narrow(const Offset& Old, const Offset& New) {
  if (Old.isBottom() || New.isBottom())
    return Offset();
  return makeOffset(Interval::narrow(Old.Range, New.Range), Old.Stride, Old.Rem);
}

Offset Offset::add(const Interval& Delta, Bound Scale) const {
  if (isBottom() || Delta.isBottom())
    return Offset();
  Interval Bytes = Interval::mul(Delta, Interval::constant(Scale));
  Interval Range = Interval::add(this->Range, Bytes);
  if (Bytes.Lo == Bytes.Hi && finite(Bytes.Lo))
    return makeOffset(Range, Stride, Rem + Bytes.Lo);
  Bound NewStride = gcdB(Stride, Scale);
  return makeOffset(Range, NewStride == 0 ? 1 : NewStride, Rem);
}

Offset Offset::meet(const Interval& R) const {
  return makeOffset(Interval::meet(Range, R), Stride, Rem);
}

std::string Offset::str() const {
  if (Stride <= 1)
    return Range.str();
  return Range.str() + " step " + std::to_string((long long)Stride);
}

PointsTo PointsTo::unknown() {
  PointsTo P;
  P.Unknown = true;
  return P;
}

PointsTo PointsTo::address(const MemoryObject* Object) {
  PointsTo P;
  P.Targets[Object] = Offset::constant(0);
  return P;
}

PointsTo PointsTo::join(const PointsTo& A, const PointsTo& B) {
  PointsTo R = A;
  R.Unknown |= B.Unknown;
  for (auto& E : B.Targets)
    R.Targets[E.first] = Offset::join(R.Targets[E.first], E.second);
  return R;
}

PointsTo PointsTo::widen(const PointsTo& Old, const PointsTo& New) {
  PointsTo R = join(Old, New);
  for (auto& E : R.Targets) {
    auto It = Old.Targets.find(E.first);
    Offset Before = It == Old.Targets.end() ? Offset() : It->second;
    E.second = Offset::widen(Before, E.second);
  }
  return R;
}

PointsTo PointsTo::narrow(const PointsTo& Old, const PointsTo& New) {
  if (Old.Unknown)
    return New;
  if (New.Unknown)
    return Old;
  PointsTo R;
  for (auto& E : Old.Targets) {
    auto It = New.Targets.find(E.first);
    if (It == New.Targets.end())
      continue;
    Offset Narrowed = Offset::narrow(E.second, It->second);
    if (!Narrowed.isBottom())
      R.Targets[E.first] = Narrowed;
  }
  return R;
}

bool PointsTo::isSingleton() const {
  if (Unknown || Targets.size() != 1)
    return false;
  return Targets.begin()->second.isZero();
}

PointsTo FunctionAnalyzer::evalPointer(const Value* V, const State& St) const {
  if (const MemoryObject* Object = getMemoryObject(V))
    return PointsTo::address(Object);
  if (isa<ConstantPointerNull>(V))
    return PointsTo();
  if (auto* C = dyn_cast<ConstantExpr>(V)) {
    if (auto* GEP = dyn_cast<GEPOperator>(C))
      return evalGEP(GEP, St);
    if (C->getOpcode() == Instruction::BitCast ||
        C->getOpcode() == Instruction::AddrSpaceCast)
      return evalPointer(C->getOperand(0), St);
  }
  if (isa<Instruction>(V) || isa<Argument>(V))
    return St.getPointer(V);
  return PointsTo::unknown();
}

PointsTo FunctionAnalyzer::evalGEP(const GEPOperator* GEP, const State& St) const {
  const DataLayout& DL = F.getParent()->getDataLayout();
  PointsTo P = evalPointer(GEP->getPointerOperand(), St);
  for (auto It = gep_type_begin(GEP), End = gep_type_end(GEP); It != End; ++It) {
    Interval Delta;
    Bound Scale;
    if (auto* Struct = It.getStructTypeOrNull()) {
      auto* Field = cast<ConstantInt>(It.getOperand());
      Delta = Interval::constant(1);
      Scale = DL.getStructLayout(Struct)->getElementOffset(Field->getZExtValue());
    } else {
      TypeSize Size = DL.getTypeAllocSize(It.getIndexedType());
      if (Size.isScalable())
        return PointsTo::unknown();
      Delta = eval(It.getOperand(), St);
      Scale = Size.getFixedValue();
    }
    for (auto& E : P.Targets)
      E.second = E.second.add(Delta, Scale);
  }
  return P;
}

void FunctionAnalyzer::loadMemory(const LoadInst* Load, State& St) const {
  Type* T = Load->getType();
  if (!Opt.Pointers) {
    if (T->isIntegerTy()) {
      const Value* Ptr = Load->getPointerOperand();
      St.set(Load, isScalarSlot(Ptr) ? St.get(Ptr) : rangeOfType(T));
    }
    return;
  }
  if (!T->isIntegerTy() && !T->isPointerTy())
    return;
  PointsTo P = evalPointer(Load->getPointerOperand(), St);
  Interval R = P.Unknown ? rangeOfType(T) : Interval::bottom();
  PointsTo RP = P.Unknown ? PointsTo::unknown() : PointsTo();
  for (auto& E : P.Targets) {
    const MemoryObject* Object = E.first;
    bool Exact = E.second.isZero() && Object->slotType() == T;
    if (T->isIntegerTy()) {
      Interval V = Exact ? St.get(Object->Allocation) : rangeOfType(T);
      R = Interval::join(R, V.isBottom() ? rangeOfType(T) : V);
    } else {
      RP = PointsTo::join(RP, Exact ? St.getPointer(Object->Allocation) : PointsTo::unknown());
    }
  }
  if (T->isIntegerTy())
    St.set(Load, R.isBottom() ? rangeOfType(T) : R);
  else
    St.setPointer(Load, RP);
}

void FunctionAnalyzer::storeMemory(const StoreInst* Store, State& St) const {
  if (!Opt.Pointers) {
    const Value* Ptr = Store->getPointerOperand();
    if (isScalarSlot(Ptr))
      St.set(Ptr, eval(Store->getValueOperand(), St));
    return;
  }
  PointsTo P = evalPointer(Store->getPointerOperand(), St);
  const Value* V = Store->getValueOperand();
  Interval R = V->getType()->isIntegerTy() ? eval(V, St) : Interval::top();
  PointsTo RP = V->getType()->isPointerTy() ? evalPointer(V, St) : PointsTo::unknown();
  if (V->getType()->isPointerTy()) {
    bool Escapes = P.Unknown;
    for (auto& E : P.Targets)
      Escapes |= St.Escaped.count(E.first) != 0;
    if (Escapes)
      clobberMemory(RP, St, true);
  }
  if (P.Unknown) {
    clobberMemory(PointsTo::unknown(), St);
    return;
  }
  const DataLayout& DL = F.getParent()->getDataLayout();
  Bound Width = (Bound)DL.getTypeStoreSize(V->getType()).getKnownMinSize();

  for (auto& E : P.Targets) {
    const MemoryObject* Object = E.first;
    const Interval& Range = E.second.Range;
    auto Known = St.Terminators.find(Object);
    if (Known != St.Terminators.end() &&
        Range.Lo < Known->second.first + Known->second.second &&
        Known->second.first < Range.Hi + Width) {
          St.Terminators.erase(Known);
        }
    if (P.Targets.size() == 1 && Range.Lo == Range.Hi && R == Interval::constant(0)) {
      St.Terminators[Object] = {Range.Lo, Width};
    }
      
    const Value* Allocation = Object->Allocation;
    Type* T = Object->slotType();
    bool Exact = E.second.isZero() && T == V->getType();
    if (T && T->isIntegerTy()) {
      Interval New = Exact ? R : rangeOfType(T);
      St.set(Allocation, P.isSingleton() ? New : Interval::join(St.get(Allocation), New));
    } else if (T && T->isPointerTy()) {
      PointsTo New = Exact ? RP : PointsTo::unknown();
      St.setPointer(Allocation, P.isSingleton() ? New : PointsTo::join(St.getPointer(Allocation), New));
    }
  }
}

void FunctionAnalyzer::clobberMemory(const PointsTo& P, State& St, bool Escape) const {
  // an unknown pointer can only reach objects whose address has escaped
  std::vector<const MemoryObject*> Work;
  std::set<const MemoryObject*> Seen;
  auto Push = [&](const PointsTo& Q) {
    for (auto& E : Q.Targets)
      Work.push_back(E.first);
    if (Q.Unknown)
      Work.insert(Work.end(), St.Escaped.begin(), St.Escaped.end());
  };
  Push(P);
  while (!Work.empty()) {
    const MemoryObject* Object = Work.back();
    Work.pop_back();
    if (!Seen.insert(Object).second)
      continue;
    if (Escape)
      St.Escaped.insert(Object);
    St.Terminators.erase(Object);
    const Value* Allocation = Object->Allocation;
    Type* T = Object->slotType();
    if (T && T->isIntegerTy()) {
      St.set(Allocation, rangeOfType(T));
    } else if (T && T->isPointerTy()) {
      Push(St.getPointer(Allocation));
      St.setPointer(Allocation, PointsTo::unknown());
    }
  }
}

void FunctionAnalyzer::escapeMemory(const PointsTo& P, State& St) const {
  std::vector<const MemoryObject*> Work;
  for (auto& E : P.Targets)
    Work.push_back(E.first);
  while (!Work.empty()) {
    const MemoryObject* Object = Work.back();
    Work.pop_back();
    if (!St.Escaped.insert(Object).second)
      continue;
    Type* T = Object->slotType();
    if (T && T->isPointerTy())
      for (auto& E : St.getPointer(Object->Allocation).Targets)
        Work.push_back(E.first);
  }
}

Interval FunctionAnalyzer::stringLength(
    const CallInst* Call, Bound Element, const State& St) const {
  Interval Any = rangeOfType(Call->getType());
  if (!Opt.Pointers || Call->arg_size() != 1) {
    return Any;
  }
    
  PointsTo P = evalPointer(Call->getArgOperand(0), St);
  if (P.Unknown || P.Targets.empty()) {
    return Any;
  }
    
  Bound Max = 0;
  for (auto& E : P.Targets) {
    const MemoryObject* Object = E.first;
    const Interval& Range = E.second.Range;
    if (!Object->ByteSize || Range.isBottom() || Range.Lo < 0 ||
        Range.Hi > *Object->ByteSize - Element) {
          return Any;
        }

    Bound Last = *Object->ByteSize - Element;
    auto T = St.Terminators.find(Object);
    if (T != St.Terminators.end() && T->second.second == Element && Range.Lo == Range.Hi &&
        Range.Lo <= T->second.first && (T->second.first - Range.Lo) % Element == 0) {
          Last = T->second.first;
        }
      
    Max = std::max(Max, (Last - Range.Lo) / Element);
  }
  return Interval::meet(Interval::of(0, Max), Any);
}

}
