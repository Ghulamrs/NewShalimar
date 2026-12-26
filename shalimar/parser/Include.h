// Include.h - 2026-12-23 - G. R. Akhtar
// Reads a program and the files it includes into one Source. include "file"
// stands on a line of its own outside every function; a file is taken once.
// ISO C++14.
#pragma once

#include "Diag.h"
#include "Source.h"

#include <string>

namespace shalimar {

// False when the program's own file cannot be read. What is wrong with an
// include line goes to the diagnostics.
bool loadSource(const std::string& path, Source& source, Diagnostics& diagnostics);

}
