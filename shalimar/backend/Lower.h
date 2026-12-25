// Lower.h - 2026-12-23 - G. R. Akhtar
// A function's frame: every slot and every temporary has eight bytes of its
// own below the frame pointer, slots first, at rising addresses.
// ISO C++14.
#pragma once

#include "Ir.h"

namespace shalimar {

struct Frame {
    int size = 0;   // bytes, a multiple of 16
    int slotCount;

    explicit Frame(const IrFunction& function);

    // Offsets from the frame pointer; consecutive slots are consecutive in memory.
    int slot(int index) const { return 8 * index - size; }
    int temp(int index) const { return 8 * (slotCount + index) - size; }
};

// Writes into a module what the runtime must be told to stop a program before its stack ends: into each
// function's shm_enter_frame the largest frame of the functions it calls, and into shm_stack_room what
// the start needs and the bytes of stack the target gives.
void tellFrames(IrModule& module, long stack);

}
