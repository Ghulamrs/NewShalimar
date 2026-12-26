// Tools.h - 2026-12-25 - G. R. Akhtar
// Files by name, and the programs of a toolchain run on them.
// ISO C++14.
#pragma once

#include <string>
#include <vector>

namespace shalimar {

bool writeFile(const std::string& path, const std::string& text);

// Whether a path begins at the root of a disc rather than in the current folder.
bool isRooted(const std::string& path);

std::string currentFolder();

// The path from the root of the disc.
std::string wholePath(const std::string& path);

// A file there to be read, and no folder.
bool isFile(const std::string& path);

// The same for every way of naming one file, and different for two files.
std::string identityOf(const std::string& path);

std::string withoutExtension(const std::string& path);

// The name alone, without the folders before it.
std::string nameIn(const std::string& path);

// The folder a file is in, "." when its name has none.
std::string folderOf(const std::string& path);

// As one word of a command line, whatever is in it.
std::string quoted(const std::string& path);
std::string quotedAll(const std::vector<std::string>& paths);

// Runs a command; one that fails is shown on standard error.
bool run(const std::string& command);

// Whether a command succeeds, without a word of what it says.
bool succeeds(const std::string& command);

}
