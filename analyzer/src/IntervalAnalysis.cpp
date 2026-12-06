#include "Detectors.h"

#include "llvm/IR/DebugInfoMetadata.h"
#include "llvm/IR/InstIterator.h"
#include "llvm/IR/Module.h"
#include "llvm/IR/PassManager.h"
#include "llvm/Passes/PassBuilder.h"
#include "llvm/Passes/PassPlugin.h"

#include <functional>

namespace interval {

namespace {

std::string jsonEscape(const std::string &In) {
  std::string Out;
  for (char C : In) {
    if (C == '"' || C == '\\')
      Out += '\\';
    if ((unsigned char)C >= 0x20)
      Out += C;
  }
  return Out;
}

struct IntervalPass : PassInfoMixin<IntervalPass> {
  Options Opt;
  explicit IntervalPass(Options O) : Opt(O) {}

  PreservedAnalyses run(Module &M, ModuleAnalysisManager &) {
    std::map<const Function *, std::set<Function *>> Calls;
    std::set<const Function *> Called;
    for (auto &F : M) {
      if (F.isDeclaration())
        continue;
      for (auto &I : instructions(F))
        if (auto *Call = dyn_cast<CallInst>(&I))
          if (Function *Callee = directCallee(Call); Callee && !Callee->isDeclaration()) {
            Calls[&F].insert(Callee);
            Called.insert(Callee);
          }
    }

    std::vector<Function *> Roots;
    std::set<const Function *> Covered;
    auto AddRoot = [&](Function &F) {
      Roots.push_back(&F);
      std::vector<const Function *> Work = {&F};
      while (!Work.empty()) {
        const Function *Current = Work.back();
        Work.pop_back();
        if (!Covered.insert(Current).second)
          continue;
        for (auto *Callee : Calls[Current])
          Work.push_back(Callee);
      }
    };
    for (auto &F : M)
      if (!F.isDeclaration() &&
          (!Opt.Interprocedural || !F.hasLocalLinkage() || F.hasAddressTaken() || !Called.count(&F)))
        AddRoot(F);
    // Also check disconnected recursive components. Use graph reachability,
    // rather than analyzed contexts, so dead call sites do not seed helpers.
    for (auto &F : M)
      if (!F.isDeclaration() && !Covered.count(&F))
        AddRoot(F);

    struct Result {
      std::vector<Finding> Findings;
      uint64_t BlockVisits = 0;
      uint64_t Micros = 0;
    };
    std::map<const Function *, Result> Results;
    std::set<Function *> QueuedRoots(Roots.begin(), Roots.end());
    std::function<void(FunctionAnalyzer &)> Collect = [&](FunctionAnalyzer &A) {
      if (Opt.Dump)
        A.dump();
      OverflowDetector Overflow(A);
      OOBDetector OOB(A);
      std::set<const CallInst *> ReachedCalls;
      A.forEachInstruction([&](const Instruction &I, const State &St) {
        Overflow.visit(I, St);
        OOB.visit(I, St);
        if (auto *Call = dyn_cast<CallInst>(&I))
          ReachedCalls.insert(Call);
      });
      auto &R = Results[&A.function()];
      R.Findings.insert(R.Findings.end(), Overflow.Findings.begin(), Overflow.Findings.end());
      R.Findings.insert(R.Findings.end(), OOB.Findings.begin(), OOB.Findings.end());
      R.BlockVisits += A.BlockVisits;
      R.Micros += A.AnalysisMicros;
      // Replay the caller first, then visit only contexts reachable in its
      // final states. Intermediate widening iterations can leave stale contexts.
      for (auto *Call : ReachedCalls) {
        auto Fallback = A.fallbackCallees().find(Call);
        if (Fallback != A.fallbackCallees().end() && QueuedRoots.insert(Fallback->second).second)
          Roots.push_back(Fallback->second);
        auto It = A.callees().find(Call);
        if (It != A.callees().end())
          Collect(*It->second);
      }
    };
    for (size_t I = 0; I < Roots.size(); ++I) {
      FunctionAnalyzer A(*Roots[I], Opt);
      A.run();
      Collect(A);
    }

    for (auto &F : M) {
      auto It = Results.find(&F);
      if (It == Results.end())
        continue;
      const auto &R = It->second;
      std::set<std::pair<std::string, unsigned>> Seen;
      for (auto &Fd : R.Findings) {
        auto &Loc = Fd.Inst->getDebugLoc();
        unsigned Line = Loc ? Loc.getLine() : 0;
        if (!Seen.insert({Fd.Kind, Line}).second)
          continue;
        if (Opt.Dump) {
          errs() << "  >> " << F.getName() << ": " << Fd.Kind << " at line " << Line << ": " << Fd.Detail << "\n";
          continue;
        }
        outs() << "{\"kind\":\"" << Fd.Kind << "\",\"file\":\"" << jsonEscape(Loc ? Loc->getFilename().str() : "")
               << "\",\"func\":\"" << jsonEscape(F.getName().str()) << "\",\"line\":" << Line << ",\"detail\":\""
               << jsonEscape(Fd.Detail) << "\"}\n";
      }
      if (Opt.Dump && R.Findings.empty())
        errs() << "  >> " << F.getName() << ": no bugs found\n";
      if (Opt.Stats)
        outs() << "{\"kind\":\"STATS\",\"func\":\"" << jsonEscape(F.getName().str())
               << "\",\"block_visits\":" << R.BlockVisits << ",\"time_us\":" << R.Micros << "}\n";
    }
    return PreservedAnalyses::all();
  }
};

bool parseOptions(StringRef Name, Options &Opt) {
  if (Name == "interval")
    return true;
  if (!Name.consume_front("interval<") || !Name.consume_back(">"))
    return false;
  SmallVector<StringRef, 4> Params;
  Name.split(Params, ';', -1, false);
  for (StringRef P : Params) {
    if (P == "no-refine")
      Opt.Refine = false;
    else if (P == "no-pointers")
      Opt.Pointers = false;
    else if (P == "no-const-heap")
      Opt.ConstHeap = false;
    else if (P == "no-narrow")
      Opt.Narrow = false;
    else if (P == "no-subobject")
      Opt.Subobject = false;
    else if (P == "no-interproc")
      Opt.Interprocedural = false;
    else if (P == "dump")
      Opt.Dump = true;
    else if (P == "stats")
      Opt.Stats = true;
    else
      return false;
  }
  return true;
}

} // namespace
} // namespace interval

extern "C" LLVM_ATTRIBUTE_WEAK PassPluginLibraryInfo llvmGetPassPluginInfo() {
  return {LLVM_PLUGIN_API_VERSION, "Interval", "0.1", [](PassBuilder &PB) {
            PB.registerPipelineParsingCallback(
                [](StringRef Name, ModulePassManager &MPM, ArrayRef<PassBuilder::PipelineElement>) {
                  interval::Options Opt;
                  if (!interval::parseOptions(Name, Opt))
                    return false;
                  MPM.addPass(interval::IntervalPass(Opt));
                  return true;
                });
          }};
}
