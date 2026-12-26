// Tools.cpp - 2026-12-25 - G. R. Akhtar
// Files by name, and the programs of a toolchain run on them.
// ISO C++14.
#include "Tools.h"

#include <cstdlib>
#include <fstream>
#include <iostream>

namespace shalimar {

namespace {

bool exists(const std::string& path) { return std::ifstream(path.c_str()).good(); }

// cmd takes the first and last quotes off a command line, so it is given a pair to take.
#ifdef _WIN32
std::string shellLine(const std::string& command) { return quoted(command); }
#else
std::string shellLine(const std::string& command) { return command; }
#endif

}

bool writeFile(const std::string& path, const std::string& text) {
    std::ofstream out(path.c_str(), std::ios::binary);
    out << text;
    return out.good();
}

std::string withoutExtension(const std::string& path) {
    const std::string::size_type dot = path.rfind('.');
    const std::string::size_type slash = path.find_last_of("/\\");
    const bool hasExtension = dot != std::string::npos && (slash == std::string::npos || dot > slash);
    return hasExtension ? path.substr(0, dot) : path;
}

std::string folderOf(const std::string& path) {
    const std::string::size_type slash = path.find_last_of("/\\");
    return slash == std::string::npos ? "." : path.substr(0, slash);
}

#ifdef _WIN32
std::string quoted(const std::string& path) { return "\"" + path + "\""; }
#else
std::string quoted(const std::string& path) {
    std::string out = "'";
    for (char c : path) out += c == '\'' ? "'\\''" : std::string(1, c);
    return out + "'";
}
#endif

std::string quotedAll(const std::vector<std::string>& paths) {
    std::string out;
    for (const std::string& path : paths) out += " " + quoted(path);
    return out;
}

bool run(const std::string& command) {
    if (std::system(shellLine(command).c_str()) == 0) return true;
    std::cerr << "shalimar: a build step failed - the command was:\n  " << command << "\n";
    return false;
}

bool succeeds(const std::string& command) {
#ifdef _WIN32
    const char* const nowhere = " > nul 2>&1";
#else
    const char* const nowhere = " > /dev/null 2>&1";
#endif
    return std::system(shellLine(command + nowhere).c_str()) == 0;
}

std::string tool(const std::string& toolchain, const std::string& name) {
    const std::string places[] = {toolchain + "/" + name + ".exe", toolchain + "/" + name,
                                  toolchain + "/bin/" + name + ".exe", toolchain + "/bin/" + name};
    for (const std::string& place : places)
        if (exists(place)) return quoted(place);
    return name;
}

}
