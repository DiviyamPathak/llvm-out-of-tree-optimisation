#include <llvm/IR/PassManager.h>
#include "llvm/Passes/PassBuilder.h"
#include "llvm/Passes/PassPlugin.h"
#include "llvm/IR/Function.h"
#include "llvm/IR/Instructions.h"
#include "llvm/IR/IRBuilder.h"
#include "llvm/IR/Constants.h"

using namespace llvm;

namespace {

// Define the pass by inheriting from PassInfoMixin
struct MyMulToShlPass : public PassInfoMixin<MyMulToShlPass> {
    PreservedAnalyses run(Function &F, FunctionAnalysisManager &FAM) {
        bool Modified = false;

        // Iterate over all Basic Blocks in the Function
        for (auto &BB : F) {
            // Iterate over all Instructions in the Basic Block.
            // We use a post-increment iterator pattern because we might erase instructions.
            for (auto InstIt = BB.begin(); InstIt != BB.end(); ) {
                Instruction &I = *InstIt++; 

                // Check if the instruction is a BinaryOperator
                if (auto *BinOp = dyn_cast<BinaryOperator>(&I)) {
                    // Check if it's a multiplication
                    if (BinOp->getOpcode() == Instruction::Mul) {
                        Value *Op0 = BinOp->getOperand(0);
                        Value *Op1 = BinOp->getOperand(1);

                        // Since multiplication is commutative, the constant '2' could be either operand
                        ConstantInt *CI = dyn_cast<ConstantInt>(Op1);
                        Value *VariableOp = Op0;

                        if (!CI) {
                            CI = dyn_cast<ConstantInt>(Op0);
                            VariableOp = Op1;
                        }

                        // If one operand is exactly the integer 2
                        if (CI && CI->getValue() == 2) {
                            // Set up an IRBuilder at the location of the multiplication
                            IRBuilder<> Builder(BinOp);
                            
                            // Create a constant integer '1' of the same type as the variable
                            Value *One = ConstantInt::get(CI->getType(), 1);
                            
                            // Create the shift left (<< 1) instruction
                            Value *Shl = Builder.CreateShl(VariableOp, One, "mul_to_shl");

                            // Replace all uses of the old Mul with the new Shl
                            BinOp->replaceAllUsesWith(Shl);
                            
                            // Erase the old Mul instruction
                            BinOp->eraseFromParent();
                            
                            Modified = true;
                        }
                    }
                }
            }
        }

        // Return PreservedAnalyses::none() if we changed the IR, otherwise all()
        return Modified ? PreservedAnalyses::none() : PreservedAnalyses::all();
    }
};

} // namespace

// This is the core interface for the New Pass Manager Plugin
llvm::PassPluginLibraryInfo getMyMulToShlPassPluginInfo() {
    return {
        LLVM_PLUGIN_API_VERSION,
        "MyMulToShlPass",
        LLVM_VERSION_STRING,
        [](PassBuilder &PB) {
            // Register a callback to parse our pass name from the command line
            PB.registerPipelineParsingCallback(
                [](StringRef Name, FunctionPassManager &FPM,
                   ArrayRef<PassBuilder::PipelineElement>) {
                    if (Name == "my-mul-to-shl") {
                        FPM.addPass(MyMulToShlPass());
                        return true;
                    }
                    return false;
                });
        }};
}

// This macro exports the plugin entry point so LLVM can load it dynamically
extern "C" LLVM_ATTRIBUTE_WEAK ::llvm::PassPluginLibraryInfo
llvmGetPassPluginInfo() {
    return getMyMulToShlPassPluginInfo();
}
