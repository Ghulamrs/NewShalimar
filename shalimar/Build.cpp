// Build.cpp - 2026-12-23 - G. R. Akhtar
// From assembly text to a program, with the target's tools.
// ISO C++14.
#include "Build.h"
#include "Foreign.h"
#include "Tools.h"
#include "WorkFolder.h"

#include <iostream>

namespace shalimar {

namespace {

bool writeAssembly(const std::string& path, const std::string& assembly) {
    if (writeFile(path, assembly)) return true;
    std::cerr << "shalimar: cannot write " << path << "\n";
    return false;
}

bool isReady(const WorkFolder& work) {
    if (work.isMade()) return true;
    std::cerr << "shalimar: cannot make a folder for the working files where the system keeps temporary ones\n";
    return false;
}

const char* endingOf(BuildRequest::Result result, const Target& target) {
    return result == BuildRequest::Assembly ? target.assembly : result == BuildRequest::Object ? target.object : target.program;
}

// The assembly or the object alone would call a bridge that nobody has compiled, and so checked.
bool standsAlone(const BuildRequest& request) {
    if (request.result == BuildRequest::Program || request.bridges.empty()) return true;
    std::cerr << "shalimar: '" << request.bridges[0].function << "' comes from C or C++, and a call to it is checked as the whole program"
                 " is built - leave out -S and -c\n";
    return false;
}

}

int check(const std::vector<Bridge>& bridges, const Toolchain& toolchain) {
    if (bridges.empty()) return 0;
    WorkFolder work;
    return isReady(work) && checkForeign(toolchain, work, bridges) ? 0 : 2;
}

int build(const BuildRequest& request, const Toolchain& toolchain, const std::string& assembly) {
    const Target& target = toolchain.target();
    const std::string output = request.output.empty() ? withoutExtension(request.input) + endingOf(request.result, target) : request.output;
    if (!standsAlone(request)) return 2;
    if (request.result == BuildRequest::Assembly) return writeAssembly(output, assembly) ? 0 : 2;

    WorkFolder work;
    if (!isReady(work)) return 2;
    const std::string text = work.file(std::string("program") + target.assembly);
    if (request.result == BuildRequest::Object) return writeAssembly(text, assembly) && toolchain.assemble(text, output) ? 0 : 2;

    std::vector<std::string> objects(1, work.file("program.obj"));
    const bool built = writeAssembly(text, assembly) && toolchain.assemble(text, objects[0]) &&
                       compileForeign(toolchain, work, request.bridges, request.libraries, objects) &&
                       toolchain.link(objects, output, work);
    return built ? 0 : 2;
}

}
