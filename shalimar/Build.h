// Build.h - 2026-12-23 - G. R. Akhtar
// From assembly text to a program: the assembler and the linker of the
// target, and the libraries a Shalimar program is linked with.
// ISO C++14.
#pragma once

#include "Bridge.h"

#include <string>
#include <vector>

namespace shalimar {

struct BuildRequest {
    std::string target;
    std::string input;                    // the source file, which names the outputs that are not named
    std::string output;                   // the program, or with assemblyOnly the assembly; may be empty
    bool        assemblyOnly = false;
    std::string compilerDir;              // where shalimar itself is: its lib/ holds the Linux runtime
    std::string toolchain;                // GRIDE's programs and lib/<target>/; the compiler's folder when empty
    std::string runtime;                  // the Linux runtime library, when not the one in lib/
    std::vector<std::string> libraries;   // objects and libraries holding the functions declared with 'uses <...> = name(...)',
                                          // or their C and C++ sources, compiled here
    std::vector<Bridge> bridges;
};

// The bytes of stack a program is linked with for a target.
long stackBytes(const std::string& target);

// 0 when the program, or the assembly asked for, was written; 2 otherwise, the reason on standard error.
int build(const BuildRequest& request, const std::string& assembly);

}
