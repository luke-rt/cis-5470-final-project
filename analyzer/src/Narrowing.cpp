#include "IntervalAnalysis.h"

namespace interval {

namespace {

State narrowState(const State& Old, const State& New) {
  if (!Old.Reachable || !New.Reachable)
    return State();
  State R = Old;
  for (auto& E : Old.Vals) {
    Type* T = isa<AllocaInst>(E.first)
                  ? cast<AllocaInst>(E.first)->getAllocatedType()
                  : E.first->getType();
    R.set(E.first, Interval::narrow(E.second, New.get(E.first), rangeOfType(T)));
  }
  for (auto& E : Old.Pointers)
    R.setPointer(E.first, PointsTo::narrow(E.second, New.getPointer(E.first)));
  return R;
}

}

void FunctionAnalyzer::narrow(const std::vector<const BasicBlock*>& Order) {
  // revisit every block so tighter loop bounds reach exits/later blocks
  for (unsigned Round = 0; Round < Opt.NarrowRounds; ++Round) {
    bool Changed = false;
    for (const BasicBlock* B : Order) {
      ++BlockVisits;
      State NewIn = computeIn(B);
      if (Headers.count(B))
        NewIn = narrowState(In[B], NewIn);
      if (NewIn == In[B])
        continue;
      In[B] = NewIn;
      Out[B] = transferBlock(*B, NewIn);
      Changed = true;
    }
    if (!Changed)
      break;
  }
}

}
