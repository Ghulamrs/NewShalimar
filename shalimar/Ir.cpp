// Ir.cpp - 2026-12-23 - G. R. Akhtar
// The listing of a module's intermediate representation, as --ir prints it:
// one line an instruction, blocks and functions under their names.
// ISO C++14.
#include "Ir.h"
#include "Text.h"

#include <cstdio>

namespace shalimar {

namespace {

const char* const kOps[] = {"const", "fconst", "bytes", "loadlocal", "storelocal", "addrlocal", "loadglobal",
                            "storeglobal", "addrglobal", "loadmem", "storemem", "sext", "trunc", "call", "br", "condbr", "ret"};
const char* const kKinds[] = {"", "i32", "i64", "f64", "ptr"};

std::string temp(int id) { return "t" + decimal(id); }

std::string line(const IrInst& inst) {
    std::string out = "    ";
    if (inst.dst >= 0) out += temp(inst.dst) + " = ";
    out += kOps[inst.op];
    if (inst.kind != IrNone) out += std::string(" ") + kKinds[inst.kind];

    switch (inst.op) {
    case IrInst::FConst: {
        char number[40];
        std::snprintf(number, sizeof number, " %.17g", inst.real);
        out += number;
        break;
    }
    case IrInst::Const:
    case IrInst::Bytes:
    case IrInst::LoadLocal:
    case IrInst::StoreLocal:
    case IrInst::AddrLocal:
    case IrInst::LoadGlobal:
    case IrInst::StoreGlobal:
    case IrInst::AddrGlobal:
        out += " " + decimal(inst.value);
        break;
    case IrInst::Call:
        out += " " + inst.name;
        break;
    case IrInst::Br:
        out += " b" + decimal(inst.target);
        break;
    case IrInst::CondBr:
        out += " b" + decimal(inst.target) + " b" + decimal(inst.otherwise);
        break;
    default:
        break;
    }
    for (int argument : inst.args) out += " " + temp(argument);
    return out + "\n";
}

}

std::string IrModule::text() const {
    std::string out = "module " + source + ": " + decimal(globalCount) + " globals, " +
                      decimal(static_cast<long>(bytes.size())) + " byte strings\n";
    for (const IrFunction& function : functions) {
        out += "\nfunction " + function.name + ": " + decimal(function.paramCount) + " parameters, " +
               decimal(static_cast<long>(function.slots.size())) + " slots\n";
        for (std::vector<IrBlock>::size_type b = 0; b < function.blocks.size(); ++b) {
            out += "  b" + decimal(static_cast<long>(b)) + ":\n";
            for (const IrInst& inst : function.blocks[b]) out += line(inst);
        }
    }
    return out;
}

}
