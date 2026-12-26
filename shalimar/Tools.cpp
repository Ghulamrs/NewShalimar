// Tools.cpp - 2026-12-25 - G. R. Akhtar
// Files by name, and the programs of a toolchain run on them.
// ISO C++14.
#include "Tools.h"

#include <cstdlib>
#include <fstream>
#include <iostream>
#include <sys/stat.h>
#ifdef _WIN32
#include <direct.h>
#else
#include <unistd.h>
#endif

namespace shalimar {

namespace {

bool exists(const std::string& path) { return std::ifstream(path.c_str()).good(); }

// cmd takes the first and last quotes off a command line, so it is given a pair to take.
#ifdef _WIN32
std::string shellLine(const std::string& command) { return "\"" + command + "\""; }
#else
std::string shellLine(const std::string& command) { return command; }
#endif

}

bool isRooted(const std::string& path) {
    const bool hasDrive = path.size() > 1 && path[1] == ':';
    return hasDrive || (!path.empty() && (path[0] == '/' || path[0] == '\\'));
}

std::string currentFolder() {
    char folder[4096];
#ifdef _WIN32
    return _getcwd(folder, sizeof folder) ? folder : ".";
#else
    return getcwd(folder, sizeof folder) ? folder : ".";
#endif
}

std::string wholePath(const std::string& path) { return isRooted(path) ? path : currentFolder() + "/" + path; }

bool isFile(const std::string& path) {
    struct stat found;
    return stat(path.c_str(), &found) == 0 && (found.st_mode & S_IFMT) != S_IFDIR && exists(path);
}

#ifdef _WIN32
// Windows takes either slash and either case, and drops "." and "name/..".
std::string identityOf(const std::string& path) {
    const std::string whole = wholePath(path);

    std::vector<std::string> names;
    std::string::size_type at = 0;
    while (at <= whole.size()) {
        std::string::size_type end = whole.find_first_of("/\\", at);
        if (end == std::string::npos) end = whole.size();
        const std::string name = whole.substr(at, end - at);
        at = end + 1;
        if (name == ".." && !names.empty()) names.pop_back();
        else if (!name.empty() && name != ".") names.push_back(name);
    }
    std::string spelled;
    for (const std::string& name : names) spelled += "/" + name;
    for (char& c : spelled)
        if (c >= 'A' && c <= 'Z') c = static_cast<char>(c - 'A' + 'a');
    return spelled;
}
#else
std::string identityOf(const std::string& path) {
    struct stat found;
    if (stat(path.c_str(), &found) != 0) return path;
    return std::to_string(found.st_dev) + ":" + std::to_string(found.st_ino);
}
#endif

bool writeFile(const std::string& path, const std::string& text) {
    std::ofstream out(path.c_str(), std::ios::binary);
    out << text;
    return out.good();
}

std::string nameIn(const std::string& path) {
    const std::string::size_type slash = path.find_last_of("/\\");
    return slash == std::string::npos ? path : path.substr(slash + 1);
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
// cmd puts a variable's value for %NAME% even between quotes. A ^ ends that, and only outside them.
std::string quoted(const std::string& path) {
    std::string out = "\"";
    for (char c : path) out += c == '%' ? "\"^%\"" : std::string(1, c);
    return out + "\"";
}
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

}
