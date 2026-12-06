#include "Detectors.h"

namespace interval {

void OverflowDetector::visit(const Instruction& I, const State& St) {
  auto* BO = dyn_cast<BinaryOperator>(&I);
  if (!BO)
    return;
  if (BO->getOpcode() == Instruction::SDiv || BO->getOpcode() == Instruction::SRem) {
    Interval R = rangeOfType(BO->getType());
    Interval X = A.eval(BO->getOperand(0), St), Y = A.eval(BO->getOperand(1), St);
    if (X.contains(R.Lo) && Y.contains(-1))
      Findings.push_back({"INT_OVERFLOW", &I,
                          "dividend " + X.str() + " and divisor " + Y.str() + " allow MIN / -1"});
    return;
  }
  if (!BO->hasNoSignedWrap())
    return;
  Interval Exact;
  A.evalBinary(BO, St, &Exact);
  Interval R = rangeOfType(BO->getType());
  if (!Exact.isBottom() && !Exact.subsetOf(R))
    Findings.push_back(
        {"INT_OVERFLOW", &I, "result " + Exact.str() + " does not fit in " + R.str()});
}

}
