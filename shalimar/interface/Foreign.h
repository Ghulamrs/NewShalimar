// Foreign.h - 2026-12-25 - G. R. Akhtar
// Compiles the bridges, and the C and C++ sources that --with names, with the target's own compilers.
// ISO C++14.
#pragma once

#include "Bridge.h"

#include <string>
#include <vector>

namespace shalimar {

// Each bridge becomes an object, and each source among 'libraries' is replaced by its own. The files are
// named after 'stem' and listed in 'made', to be removed when the program is linked.
bool compileForeign(const std::string& target, const std::string& toolchain, const std::string& stem,
                    const std::vector<Bridge>& bridges, std::vector<std::string>& libraries, std::vector<std::string>& made);

}
