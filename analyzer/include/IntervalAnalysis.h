#ifndef INTERVAL_ANALYSIS_H
#define INTERVAL_ANALYSIS_H

#include "Interval.h"
#include "llvm/IR/Function.h"
#include "llvm/IR/Instructions.h"
#include "llvm/IR/Operator.h"

#include <cstdint>
#include <map>
#include <memory>
#include <optional>
#include <set>
#include <string>
#include <vector>

using namespace llvm;

namespace interval {

struct Options {
  bool Refine = true;
  bool Pointers = true;
  bool ConstHeap = true;
  bool Narrow = true;
  bool Subobject = true;
  bool Interprocedural = true;
  bool Dump = false;
  bool Stats = false;
  unsigned WidenDelay = 2;
  unsigned NarrowRounds = 8;
  unsigned MaxCallDepth = 8;
};

struct MemoryObject {
  const Value *Allocation;
  std::optional<Bound> ByteSize; // none means it is not modeled

  Type *slotType() const; // nullptr for other objects
};

// byte offset into an object. every value is Rem % Stride.
struct Offset {
  Interval Range;
  Bound Stride = 0;
  Bound Rem = 0;

  static Offset constant(Bound C);
  static Offset join(const Offset &A, const Offset &B);
  static Offset widen(const Offset &Old, const Offset &New);
  static Offset narrow(const Offset &Old, const Offset &New);
  // offset + Delta * Scale
  Offset add(const Interval &Delta, Bound Scale) const;
  // intersect with R and round to the stride
  Offset meet(const Interval &R) const;

  bool isBottom() const { return Range.isBottom(); }
  bool isZero() const { return Range == Interval::constant(0); }
  bool operator==(const Offset &O) const { return Range == O.Range && Stride == O.Stride && Rem == O.Rem; }
  bool operator!=(const Offset &O) const { return !(*this == O); }
  std::string str() const;
};

struct PointsTo {
  bool Unknown = false; // if true, allows targets outside of this set (arguments, external calls, unsupported ptr vals)
  std::map<const MemoryObject *, Offset> Targets;

  static PointsTo unknown();
  static PointsTo address(const MemoryObject *Object);
  static PointsTo join(const PointsTo &A, const PointsTo &B);
  static PointsTo widen(const PointsTo &Old, const PointsTo &New);
  static PointsTo narrow(const PointsTo &Old, const PointsTo &New);
  bool isSingleton() const;
  bool operator==(const PointsTo &O) const { return Unknown == O.Unknown && Targets == O.Targets; }
};

struct State {
  bool Reachable = false;
  std::map<const Value *, Interval> Vals;
  // alloca key holds the slots contents not address
  std::map<const Value *, PointsTo> Pointers;
  std::set<const MemoryObject *> Escaped;
  // byte offset and width of an element known to be 0
  std::map<const MemoryObject *, std::pair<Bound, Bound>> Terminators;

  Interval get(const Value *V) const {
    auto It = Vals.find(V);
    return It == Vals.end() ? Interval::bottom() : It->second;
  }
  void set(const Value *V, const Interval &I) {
    if (I.isBottom())
      Vals.erase(V);
    else
      Vals[V] = I;
  }
  PointsTo getPointer(const Value *V) const {
    auto It = Pointers.find(V);
    return It == Pointers.end() ? PointsTo() : It->second;
  }
  void setPointer(const Value *V, const PointsTo &P) {
    if (!P.Unknown && P.Targets.empty())
      Pointers.erase(V);
    else
      Pointers[V] = P;
  }
  bool operator==(const State &O) const {
    return Reachable == O.Reachable && (!Reachable || (Vals == O.Vals && Pointers == O.Pointers &&
                                                       Escaped == O.Escaped && Terminators == O.Terminators));
  }
  bool operator!=(const State &O) const { return !(*this == O); }
};

class FunctionAnalyzer {
public:
  FunctionAnalyzer(Function &F, const Options &Opt) : F(F), Opt(Opt) {}
  void run();
  void dump() const;

  const std::map<const BasicBlock *, State> &in() const { return In; }
  const std::map<const BasicBlock *, State> &out() const { return Out; }
  void forEachInstruction(function_ref<void(const Instruction &, const State &)> Visit) const;

  const Function &function() const { return F; }
  const Options &options() const { return Opt; }
  const std::map<const CallInst *, std::unique_ptr<FunctionAnalyzer>> &callees() const { return Callees; }
  const std::map<const CallInst *, Function *> &fallbackCallees() const { return FallbackCallees; }
  Interval eval(const Value *V, const State &St) const;
  PointsTo evalPointer(const Value *V, const State &St) const;
  PointsTo evalGEP(const GEPOperator *GEP, const State &St) const;
  Interval evalBinary(const BinaryOperator *BO, const State &St, Interval *Exact) const;

  unsigned BlockVisits = 0;
  uint64_t AnalysisMicros = 0;

private:
  Function &F;
  Options Opt;
  const FunctionAnalyzer *Caller = nullptr;
  bool Conservative = false;
  std::optional<State> Entry;
  mutable std::map<const CallInst *, std::unique_ptr<FunctionAnalyzer>> Callees;
  mutable std::map<const CallInst *, Function *> FallbackCallees;
  mutable uint64_t CalleeMicros = 0;
  std::map<const Value *, MemoryObject> Objects;
  std::map<const BasicBlock *, State> In, Out;
  std::set<const BasicBlock *> Headers;
  std::vector<const BasicBlock *> Order;

  State computeIn(const BasicBlock *B) const;
  State initialState() const;
  void narrow(const std::vector<const BasicBlock *> &Order);

  void initializeMemoryObjects();
  const MemoryObject *getMemoryObject(const Value *Allocation) const;
  void loadMemory(const LoadInst *Load, State &St) const;
  void storeMemory(const StoreInst *Store, State &St) const;
  void clobberMemory(const PointsTo &P, State &St, bool Escape = false) const;
  void escapeMemory(const PointsTo &P, State &St) const;
  Interval stringLength(const CallInst *Call, Bound Element, const State &St) const;
  void transfer(const Instruction &I, State &St) const;
  bool transferCall(const CallInst *Call, State &St) const;
  State transferBlock(const BasicBlock &B, State St) const;

  void refineEdge(State &St, const BasicBlock *Pred, const BasicBlock *Succ) const;
  void refineFloatEdge(State &St, const FCmpInst *Cmp, bool TrueEdge, const BranchInst *Br) const;
  void refineValue(State &St, const Value *V, Interval I, const BranchInst *Br) const;
  void refinePointerEdge(State &St, const ICmpInst *Cmp, CmpInst::Predicate P, const BranchInst *Br) const;
};

Interval rangeOfType(const Type *T);
State joinStates(const State &A, const State &B);
Function *directCallee(const CallInst *Call);
bool isScalarSlot(const Value *V);
const Value *absArgument(const Value *V);
bool writesMemory(const CallInst *Call);
Interval absOf(const Interval &X, const Type *T);
std::optional<std::pair<double, double>> constFloat(const Value *V);

} // namespace interval

#endif
