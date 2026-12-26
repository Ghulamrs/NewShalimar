// WorkFolder.cpp - 2026-12-26 - G. R. Akhtar
// A folder is taken by making it, which only one build can do; a name already there is passed over.
// ISO C++14.
#include "WorkFolder.h"
#include "Text.h"

#include <cerrno>
#include <cstdio>
#include <cstdlib>
#ifdef _WIN32
#include <direct.h>
#else
#include <sys/stat.h>
#include <unistd.h>
#endif

namespace shalimar {

namespace {

const long kMostFolders = 100000;

#ifdef _WIN32
bool makeFolder(const std::string& path) { return _mkdir(path.c_str()) == 0; }
void removeFolder(const std::string& path) { _rmdir(path.c_str()); }
const char* const kVariables[] = {"TEMP", "TMP"};
const char* const kUsual = ".";
#else
bool makeFolder(const std::string& path) { return mkdir(path.c_str(), 0700) == 0; }
void removeFolder(const std::string& path) { rmdir(path.c_str()); }
const char* const kVariables[] = {"TMPDIR"};
const char* const kUsual = "/tmp";
#endif

std::string temporaryFolder() {
    for (const char* variable : kVariables) {
        const char* const value = std::getenv(variable);
        if (value && *value) return value;
    }
    return kUsual;
}

}

WorkFolder::WorkFolder() {
    const std::string base = temporaryFolder() + "/shalimar-";
    for (long number = 0; number < kMostFolders && path_.empty(); ++number) {
        const std::string path = base + decimal(number);
        if (makeFolder(path)) path_ = path;
        else if (errno != EEXIST) return;
    }
}

WorkFolder::~WorkFolder() {
    for (const std::string& path : files_) std::remove(path.c_str());
    if (isMade()) removeFolder(path_);
}

std::string WorkFolder::file(const std::string& name) {
    const std::string path = path_ + "/" + name;
    files_.push_back(path);
    return path;
}

}
