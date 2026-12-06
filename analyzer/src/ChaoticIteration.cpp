#include "IntervalAnalysis.h"
#include "llvm/ADT/PostOrderIterator.h"
#include "llvm/IR/CFG.h"
#include "llvm/IR/DebugLoc.h"
#include "llvm/IR/Dominators.h"

#include <chrono>

namespace interval {

State FunctionAnalyzer::initialState() const {
  if (Entry)
    return *Entry;
  State St;
  St.Reachable = true;
  for (auto &A : F.args())
    if (A.getType()->isIntegerTy())
      St.set(&A, rangeOfType(A.getType()));
    else if (Opt.Pointers && A.getType()->isPointerTy())
      St.setPointer(&A, PointsTo::unknown());
  return St;
}

State joinStates(const State &A, const State &B) {
  if (!A.Reachable)
    return B;
  if (!B.Reachable)
    return A;
  State R = A;
  for (auto &E : B.Vals)
    R.set(E.first, Interval::join(R.get(E.first), E.second));
  for (auto &E : B.Pointers)
    R.setPointer(E.first, PointsTo::join(R.getPointer(E.first), E.second));
  R.Escaped.insert(B.Escaped.begin(), B.Escaped.end());
  for (auto It = R.Terminators.begin(); It != R.Terminators.end();) {
    auto BIt = B.Terminators.find(It->first);
    if (BIt == B.Terminators.end() || BIt->second != It->second) {
      It = R.Terminators.erase(It);
    } else {
      ++It;
    }
  }
  return R;
}

State FunctionAnalyzer::computeIn(const BasicBlock *B) const {
  if (B == &F.getEntryBlock())
    return initialState();
  State Acc;
  for (const BasicBlock *P : predecessors(B)) {
    auto It = Out.find(P);
    if (It == Out.end() || !It->second.Reachable)
      continue;
    State E = It->second;
    if (Opt.Refine)
      refineEdge(E, P, B);
    State WithPhis = E;
    if (Opt.Pointers)
      for (auto &I : *B) {
        auto *Phi = dyn_cast<PHINode>(&I);
        if (!Phi)
          break;
        if (Phi->getType()->isPointerTy())
          WithPhis.setPointer(Phi, evalPointer(Phi->getIncomingValueForBlock(P), E));
      }
    Acc = joinStates(Acc, WithPhis);
  }
  return Acc;
}

void FunctionAnalyzer::run() {
  auto Start = std::chrono::steady_clock::now();
  uint64_t NestedBefore = CalleeMicros;
  In.clear();
  Out.clear();
  Headers.clear();
  Order.clear();
  initializeMemoryObjects();
  for (const BasicBlock *B : ReversePostOrderTraversal<Function *>(&F))
    Order.push_back(B);
  std::map<const BasicBlock *, unsigned> Index;
  for (unsigned I = 0; I < Order.size(); ++I)
    Index[Order[I]] = I;

  DominatorTree DT(F);
  for (const BasicBlock *B : Order)
    for (const BasicBlock *Succ : successors(B))
      if (DT.dominates(Succ, B))
        Headers.insert(Succ);

  std::set<unsigned> Work = {0};
  std::map<const BasicBlock *, unsigned> Visits;
  while (!Work.empty()) {
    const BasicBlock *B = Order[*Work.begin()];
    Work.erase(Work.begin());
    BlockVisits++;
    unsigned V = ++Visits[B];

    State NewIn = computeIn(B);
    if (Headers.count(B) && V > 1) {
      State Old = In[B];
      NewIn = joinStates(Old, NewIn);
      if (V > Opt.WidenDelay) {
        for (auto &E : NewIn.Vals) {
          Interval W = Interval::widen(Old.get(E.first), E.second);
          Type *T = isa<AllocaInst>(E.first) ? cast<AllocaInst>(E.first)->getAllocatedType() : E.first->getType();
          E.second = Interval::meet(W, rangeOfType(T));
        }
        for (auto &E : NewIn.Pointers)
          E.second = PointsTo::widen(Old.getPointer(E.first), E.second);
      }
    }
    if (V > 1 && NewIn == In[B])
      continue;
    In[B] = NewIn;

    State NewOut = transferBlock(*B, NewIn);
    if (V == 1 || NewOut != Out[B]) {
      Out[B] = NewOut;
      for (const BasicBlock *Succ : successors(B))
        Work.insert(Index[Succ]);
    }
  }

  if (Opt.Narrow && !Headers.empty())
    narrow(Order);

  auto Micros = std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now() - Start).count();
  AnalysisMicros += Micros - (CalleeMicros - NestedBefore);
}

static void printVars(const char *Label, const State &St) {
  errs() << "    " << Label << ":";
  bool Any = false;
  for (auto &E : St.Vals) {
    if (!isa<AllocaInst>(E.first) || E.first->getName() == "retval")
      continue;
    errs() << "  " << E.first->getName() << "=" << E.second.str();
    Any = true;
  }
  errs() << (Any ? "\n" : "  (no variables set yet)\n");
}

void FunctionAnalyzer::dump() const {
  errs() << "=== " << F.getName() << " ===\n";
  for (auto &B : F) {
    auto It = In.find(&B);
    if (It == In.end() || !It->second.Reachable)
      continue;
    errs() << "  " << B.getName() << (Headers.count(&B) ? " (loop header)" : "") << ":\n";
    printVars("in ", It->second);
    auto OutIt = Out.find(&B);
    if (OutIt != Out.end())
      printVars("out", OutIt->second);
  }
}

} // namespace interval
