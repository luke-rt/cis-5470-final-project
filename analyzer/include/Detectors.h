#ifndef DETECTORS_H
#define DETECTORS_H

#include "IntervalAnalysis.h"

#include <string>
#include <vector>

namespace interval {

struct Finding {
  std::string Kind;
  const Instruction *Inst;
  std::string Detail;
};

class Detector {
public:
  explicit Detector(const FunctionAnalyzer &A) : A(A) {}
  virtual ~Detector() = default;
  virtual void visit(const Instruction &I, const State &St) = 0;

  std::vector<Finding> Findings;

protected:
  const FunctionAnalyzer &A;
};

class OverflowDetector : public Detector {
public:
  using Detector::Detector;
  void visit(const Instruction &I, const State &St) override;
};

class OOBDetector : public Detector {
public:
  using Detector::Detector;
  void visit(const Instruction &I, const State &St) override;

private:
  void checkSubobject(const Instruction &I, const Value *Ptr, const State &St);
};

} // namespace interval

#endif
