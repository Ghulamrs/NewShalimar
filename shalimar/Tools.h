// Tools.h - 2026-12-25 - G. R. Akhtar
// Files by name, and the programs of a toolchain run on them.
// ISO C++14.
#pragma once

#include <string>
#include <vector>

namespace shalimar {

bool writeFile(const std::string& path, const std::string& text);

std::string withoutExtension(const std::string& path);

// The folder a file is in, "." when its name has none.
std::string folderOf(const std::string& path);

std::string quoted(const std::string& path);
std::string quotedAll(const std::vector<std::string>& paths);

// Runs a command; one that fails is shown on standard error.
bool run(const std::string& command);

// Whether a command succeeds, without a word of what it says.
bool succeeds(const std::string& command);

// A program of the toolchain: in its folder or its bin/, with or without .exe; else left to the PATH.
std::string tool(const std::string& toolchain, const std::string& name);

}
