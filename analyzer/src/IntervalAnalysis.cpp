#include "Detectors.h"

#include "llvm/IR/DebugInfoMetadata.h"
#include "llvm/IR/Module.h"
#include "llvm/IR/PassManager.h"
#include "llvm/Passes/PassBuilder.h"
#include "llvm/Passes/PassPlugin.h"

#include <chrono>

namespace interval {

namespace {

std::string jsonEscape(const std::string& In) {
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

  PreservedAnalyses run(Module& M, ModuleAnalysisManager&) {
    for (auto& F : M) {
      if (F.isDeclaration())
        continue;
      auto Start = std::chrono::steady_clock::now();
      FunctionAnalyzer A(F, Opt);
      A.run();
      OverflowDetector Overflow(A);
      OOBDetector OOB(A);
      A.forEachInstruction([&](const Instruction& I, const State& St) {
        Overflow.visit(I, St);
        OOB.visit(I, St);
      });
      auto Micros = std::chrono::duration_cast<std::chrono::microseconds>(
          std::chrono::steady_clock::now() - Start)
                        .count();

      std::vector<Finding> Findings = Overflow.Findings;
      Findings.insert(Findings.end(), OOB.Findings.begin(), OOB.Findings.end());
      std::set<std::pair<std::string, unsigned>> Seen;
      for (auto& Fd : Findings) {
        auto& Loc = Fd.Inst->getDebugLoc();
        unsigned Line = Loc ? Loc.getLine() : 0;
        if (!Seen.insert({Fd.Kind, Line}).second)
          continue;
        if (Opt.Dump) {
          errs() << "  >> " << Fd.Kind << " at line " << Line << ": " << Fd.Detail << "\n";
          continue;
        }
        outs() << "{\"kind\":\"" << Fd.Kind << "\",\"file\":\""
               << jsonEscape(Loc ? Loc->getFilename().str() : "") << "\",\"func\":\""
               << F.getName() << "\",\"line\":" << Line << ",\"detail\":\""
               << jsonEscape(Fd.Detail) << "\"}\n";
      }
      if (Opt.Dump && Findings.empty())
        errs() << "  >> no bugs found\n";
      if (Opt.Stats)
        outs() << "{\"kind\":\"STATS\",\"func\":\"" << F.getName()
               << "\",\"block_visits\":" << A.BlockVisits << ",\"time_us\":" << Micros
               << "}\n";
    }
    return PreservedAnalyses::all();
  }
};

bool parseOptions(StringRef Name, Options& Opt) {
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
    else if (P == "dump")
      Opt.Dump = true;
    else if (P == "stats")
      Opt.Stats = true;
    else
      return false;
  }
  return true;
}

}
}

extern "C" LLVM_ATTRIBUTE_WEAK PassPluginLibraryInfo llvmGetPassPluginInfo() {
  return {LLVM_PLUGIN_API_VERSION, "Interval", "0.1", [](PassBuilder& PB) {
            PB.registerPipelineParsingCallback(
                [](StringRef Name,
                    ModulePassManager& MPM,
                    ArrayRef<PassBuilder::PipelineElement>) {
                  interval::Options Opt;
                  if (!interval::parseOptions(Name, Opt))
                    return false;
                  MPM.addPass(interval::IntervalPass(Opt));
                  return true;
                });
          }};
}
