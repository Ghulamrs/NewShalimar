// Ir.h - 2026-12-23 - G. R. Akhtar
// The intermediate representation: functions of basic blocks whose
// instructions assign each temporary once. Variables are frame slots.
// ISO C++14.
#pragma once

#include <string>
#include <vector>

namespace shalimar {

// What a value is: an int or char, a 64-bit count, a real, an address. An
// address is as wide as the target makes it; every slot has room for any kind.
enum IrKind { IrNone, IrI32, IrI64, IrF64, IrPtr };

// Instructions (t is the destination temporary, a and b argument temporaries):
//   const / fconst      t = immediate
//   bytes               t = the address of the module's byte string [value]
//   loadlocal           t = slot[value]            storelocal    slot[value] = a
//   addrlocal           t = &slot[value]           addrglobal    t = &global[value]
//   loadglobal          t = global[value]          storeglobal   global[value] = a
//   loadmem             t = *a                     storemem      *a = b
//   sext                t = a widened to 64 bits   trunc         t = the low 32 bits of a
//   call                t = name(args) or name(args)
//   br                  to block [target]
//   condbr              to [target] when a is not zero, else to [otherwise]
//   ret                 with a, or with nothing
struct IrInst {
    enum Op { Const, FConst, Bytes, LoadLocal, StoreLocal, AddrLocal, LoadGlobal, StoreGlobal, AddrGlobal,
              LoadMem, StoreMem, Sext, Trunc, Call, Br, CondBr, Ret };

    Op               op;
    IrKind           kind;        // of the value made, loaded or stored
    int              dst = -1;    // the temporary assigned, or -1
    std::vector<int> args;
    long             value = 0;   // an int constant, a slot, a global, a byte string
    double           real = 0.0;
    std::string      name;        // the function called
    int              target = -1;
    int              otherwise = -1;

    IrInst(Op operation, IrKind valueKind)
        : op(operation), kind(valueKind) {}

    bool isTerminator() const { return op == Br || op == CondBr || op == Ret; }
};

using IrBlock = std::vector<IrInst>;

struct IrFunction {
    std::string          name;     // the symbol
    std::vector<IrKind>  slots;    // the frame: parameters first, then variables and scratch
    int                  paramCount = 0;
    std::vector<IrKind>  temps;    // the kind of each temporary
    std::vector<IrBlock> blocks;   // blocks[0] is the entry; each ends in a terminator
    IrKind               result;

    IrFunction() : result(IrNone) {}
};

struct IrModule {
    std::string              source;
    int                      globalCount = 0;
    std::vector<std::string> bytes;
    std::vector<IrFunction>  functions;

    std::string text() const;   // a listing, for --ir
};

}
