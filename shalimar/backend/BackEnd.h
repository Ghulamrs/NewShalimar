// BackEnd.h - 2026-12-23 - G. R. Akhtar
// From a module's intermediate representation to a target's assembly text.
// One emitter a target; a target without one yet is reported as such.
// ISO C++14.
#pragma once

#include "Ir.h"

#include <string>

namespace shalimar {

bool hasBackEnd(const std::string& target);

std::string emitAssembly(const IrModule& module, const std::string& target);

std::string emitX64Linux(const IrModule& module);
std::string emitX64Windows(const IrModule& module);
std::string emitTms6747(const IrModule& module);

}
