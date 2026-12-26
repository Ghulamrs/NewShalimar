// WorkFolder.h - 2026-12-26 - G. R. Akhtar
// Where a build keeps its working files: a new folder of its own among the system's temporary ones,
// so that none of them can stand where a file of the user's does.
// ISO C++14.
#pragma once

#include <string>
#include <vector>

namespace shalimar {

class WorkFolder {
public:
    WorkFolder();
    ~WorkFolder();   // removes the files it named, and the folder

    WorkFolder(const WorkFolder&) = delete;
    WorkFolder& operator=(const WorkFolder&) = delete;

    bool isMade() const { return !path_.empty(); }
    std::string file(const std::string& name);

private:
    std::string              path_;
    std::vector<std::string> files_;
};

}
