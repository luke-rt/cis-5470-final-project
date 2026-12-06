#include "IntervalAnalysis.h"

#include <chrono>

namespace interval {

Function *directCallee(const CallInst *Call) {
  return dyn_cast<Function>(Call->getCalledOperand()->stripPointerCasts());
}

namespace {

// Include pointees of pointer slots, so effects through int ** and aliases are
// visible too. Unknown pointers can reach any previously escaped object.
std::set<const MemoryObject *> reachableObjects(const PointsTo &Pointers, const State &St) {
  std::set<const MemoryObject *> Objects;
  std::vector<const MemoryObject *> Work(St.Escaped.begin(), St.Escaped.end());
  for (auto &E : Pointers.Targets)
    Work.push_back(E.first);
  while (!Work.empty()) {
    const MemoryObject *Object = Work.back();
    Work.pop_back();
    if (!Objects.insert(Object).second)
      continue;
    Type *T = Object->slotType();
    if (T && T->isPointerTy())
      for (auto &E : St.getPointer(Object->Allocation).Targets)
        Work.push_back(E.first);
  }
  return Objects;
}

void copyObject(const MemoryObject *Object, const State &From, State &To) {
  const Value *Slot = Object->Allocation;
  if (Type *T = Object->slotType()) {
    if (T->isIntegerTy()) {
      Interval R = From.get(Slot);
      To.set(Slot, R.isBottom() ? rangeOfType(T) : R);
    } else {
      To.setPointer(Slot, From.Pointers.count(Slot) ? From.getPointer(Slot) : PointsTo::unknown());
    }
  }
  To.Terminators.erase(Object);
  auto It = From.Terminators.find(Object);
  if (It != From.Terminators.end())
    To.Terminators.insert(*It);
}

} // namespace

bool FunctionAnalyzer::transferCall(const CallInst *Call, State &St) const {
  Function *Callee = directCallee(Call);
  if (!Callee || Callee->isDeclaration())
    return false;
  if (Callee->isVarArg() || Call->getFunctionType() != Callee->getFunctionType()) {
    FallbackCallees[Call] = Callee;
    return false;
  }

  // At a recursive edge, check one generalized context for bugs in deeper
  // invocations. Its top inputs cover all recursive iterations. A second edge
  // to that generalized context uses the ordinary conservative call transfer.
  bool Recursive = false;
  unsigned Depth = 0;
  for (auto *Ancestor = this; Ancestor; Ancestor = Ancestor->Caller) {
    ++Depth;
    if (&Ancestor->F == Callee) {
      if (Ancestor->Conservative)
        return false;
      Recursive = true;
    }
  }
  if (!Recursive && Depth > Opt.MaxCallDepth) {
    // Still check the body independently, even though this call's return and
    // memory effects use the external-call fallback.
    FallbackCallees[Call] = Callee;
    return false;
  }

  State Input;
  Input.Reachable = true;
  PointsTo Passed;
  for (auto &Formal : Callee->args()) {
    const Value *Actual = Call->getArgOperand(Formal.getArgNo());
    if (Formal.getType()->isIntegerTy())
      Input.set(&Formal, Recursive ? rangeOfType(Formal.getType()) : eval(Actual, St));
    else if (Opt.Pointers && Formal.getType()->isPointerTy()) {
      PointsTo P = evalPointer(Actual, St);
      Input.setPointer(&Formal, P);
      Passed = PointsTo::join(Passed, P);
    }
  }

  std::set<const MemoryObject *> Objects;
  if (Opt.Pointers) {
    Input.Escaped = St.Escaped;
    Objects = reachableObjects(Passed, St);
    for (auto *Object : Objects)
      copyObject(Object, St, Input);
  }
  if (Recursive) {
    // Recursive invocations may advance pointers or change shared contents.
    for (auto &E : Input.Vals) {
      Type *T = isScalarSlot(E.first) ? cast<AllocaInst>(E.first)->getAllocatedType() : E.first->getType();
      E.second = rangeOfType(T);
    }
    for (auto &E : Input.Pointers)
      for (auto &Target : E.second.Targets) {
        Target.second.Range = Interval::top();
        Target.second.Stride = 1;
        Target.second.Rem = 0;
      }
    Input.Terminators.clear();
  }

  // One context per call site in this caller context. Keep its memory objects
  // alive even when its input changes: returned pointers refer to those objects.
  auto &Context = Callees[Call];
  if (!Context) {
    Context = std::make_unique<FunctionAnalyzer>(*Callee, Opt);
    Context->Caller = this;
    Context->Conservative = Recursive;
  }
  if (!Context->Entry || *Context->Entry != Input) {
    Context->Entry = Input;
    auto Start = std::chrono::steady_clock::now();
    Context->run();
    CalleeMicros +=
        std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now() - Start).count();
  }
  if (Recursive)
    return false;

  State Exit;
  Interval Result;
  PointsTo ResultPointer;
  for (auto &B : *Callee) {
    auto *Ret = dyn_cast<ReturnInst>(B.getTerminator());
    auto It = Context->Out.find(&B);
    if (!Ret || It == Context->Out.end() || !It->second.Reachable)
      continue;
    const State &ReturnState = It->second;
    Exit = joinStates(Exit, ReturnState);
    if (const Value *V = Ret->getReturnValue()) {
      if (V->getType()->isIntegerTy())
        Result = Interval::join(Result, Context->eval(V, ReturnState));
      else if (Opt.Pointers && V->getType()->isPointerTy())
        ResultPointer = PointsTo::join(ResultPointer, Context->evalPointer(V, ReturnState));
    }
  }
  if (!Exit.Reachable) {
    St.Reachable = false;
    return true;
  }

  if (Opt.Pointers) {
    // Copy back shared memory, including new objects returned or stored through
    // an argument. Caller SSA values and callee-local slots remain separate.
    PointsTo Visible = PointsTo::join(Passed, ResultPointer);
    auto ReturnedObjects = reachableObjects(Visible, Exit);
    Objects.insert(ReturnedObjects.begin(), ReturnedObjects.end());
    for (auto *Object : Objects)
      copyObject(Object, Exit, St);
    St.Escaped.insert(Exit.Escaped.begin(), Exit.Escaped.end());
  } else {
    // Pointer propagation stays disabled in this ablation.
    for (auto &Arg : Call->args())
      if (isScalarSlot(Arg))
        St.set(Arg, rangeOfType(cast<AllocaInst>(Arg)->getAllocatedType()));
  }
  if (Call->getType()->isIntegerTy())
    St.set(Call, Result);
  else if (Opt.Pointers && Call->getType()->isPointerTy())
    St.setPointer(Call, ResultPointer);
  return true;
}

} // namespace interval
