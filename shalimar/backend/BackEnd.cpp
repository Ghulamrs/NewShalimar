// BackEnd.cpp - 2026-12-23 - G. R. Akhtar
// From a module's intermediate representation to a target's assembly text.
// One emitter a target; a target without one yet is reported as such.
// ISO C++14.
#include "BackEnd.h"

namespace shalimar {

bool hasBackEnd(const std::string& target) {
    return target == "x86_64-linux" || target == "x86_64-windows" || target == "tms6747";
}

std::string emitAssembly(const IrModule& module, const std::string& target) {
    if (target == "x86_64-linux") return emitX64Linux(module);
    if (target == "x86_64-windows") return emitX64Windows(module);
    if (target == "tms6747") return emitTms6747(module);
    return std::string();
}

}
