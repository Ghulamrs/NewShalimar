// Lower.cpp - 2026-12-23 - G. R. Akhtar
// A function's frame: every slot and every temporary has eight bytes of its
// own below the frame pointer, slots first, at rising addresses.
// ISO C++14.
#include "Lower.h"

namespace shalimar {

Frame::Frame(const IrFunction& function)
    :  slotCount(static_cast<int>(function.slots.size())) {
    const int words = slotCount + static_cast<int>(function.temps.size());
    size = 16 * ((words + 1) / 2);
}

namespace {

// What a call takes beyond the frame: the return address, saved registers, arguments passed in memory.
const long kLinkage = 256;

long frameOf(const IrModule& module, const std::string& name) {
    for (const IrFunction& function : module.functions)
        if (function.name == name) return Frame(function).size + kLinkage;
    return 0;
}

// The largest frame among the module's functions that this one calls.
long largestCalled(const IrModule& module, const IrFunction& function) {
    long largest = 0;
    for (const IrBlock& block : function.blocks) {
        for (const IrInst& inst : block) {
            const long frame = inst.op == IrInst::Call ? frameOf(module, inst.name) : 0;
            if (frame > largest) largest = frame;
        }
    }
    return largest;
}

void setConstant(IrFunction& function, int temp, long value) {
    for (IrBlock& block : function.blocks)
        for (IrInst& inst : block)
            if (inst.op == IrInst::Const && inst.dst == temp) inst.value = value;
}

}

void tellFrames(IrModule& module, long stack) {
    // The runtime calls the initializer, which says nothing as it is entered, and then main.
    long start = frameOf(module, "shm_user_main");
    for (const IrFunction& function : module.functions) {
        if (function.name != "shm_init_globals") continue;
        const long needed = frameOf(module, function.name) + largestCalled(module, function);
        if (needed > start) start = needed;
    }

    for (IrFunction& function : module.functions) {
        const long called = largestCalled(module, function);
        for (IrBlock& block : function.blocks) {
            for (IrInst& inst : block) {
                if (inst.op != IrInst::Call) continue;
                if (inst.name == "shm_enter_frame") setConstant(function, inst.args[3], called);
                if (inst.name == "shm_stack_room") {
                    setConstant(function, inst.args[0], start);
                    setConstant(function, inst.args[1], stack);
                }
            }
        }
    }
}

}
