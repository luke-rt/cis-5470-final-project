#include "Detectors.h"

namespace interval {

void OverflowDetector::visit(const Instruction& I, const State& St) {
  auto* BO = dyn_cast<BinaryOperator>(&I);
  if (!BO || !BO->hasNoSignedWrap())
    return;
  Interval Exact;
  A.evalBinary(BO, St, &Exact);
  Interval R = rangeOfType(BO->getType());
  if (!Exact.isBottom() && !Exact.subsetOf(R))
    Findings.push_back(
        {"INT_OVERFLOW", &I, "result " + Exact.str() + " does not fit in " + R.str()});
}

}
