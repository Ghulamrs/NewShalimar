// Foreign.cpp - 2026-12-25 - G. R. Akhtar
// C90 goes through GRIDE's c90 and C++11 through its cpp11; on Linux both go through the system's compilers.
// ISO C++14.
#include "Foreign.h"
#include "Text.h"
#include "Tools.h"

#include <iostream>

namespace shalimar {

namespace {

bool endsWith(const std::string& text, const std::string& end) {
    return text.size() >= end.size() && text.compare(text.size() - end.size(), end.size(), end) == 0;
}

bool isCppSource(const std::string& path) { return endsWith(path, ".cpp") || endsWith(path, ".cc") || endsWith(path, ".cxx"); }

class Compiler {
public:
    Compiler(const std::string& target, const std::string& toolchain, WorkFolder& work)
        : target_(target), toolchain_(toolchain), work_(work) {}

    // 'folder' is where the source's headers are looked for first.
    // The object is <name>.obj among the working files.
    bool compile(bool isCpp, const std::string& source, const std::string& folder, const std::string& name) {
        const std::string object = work_.file(name + ".obj");
        if (target_ == "x86_64-linux")
            return run(std::string(isCpp ? "c++ -std=c++11 -Werror=narrowing" : "cc -std=c90") + " -O2 -I" + quoted(folder) + " -c " +
                       quoted(source) + " -o " + quoted(object));
        const bool windows = target_ == "x86_64-windows";
        const std::string assembly = work_.file(name + (windows ? ".asm" : ".s"));
        return run(tool(toolchain_, isCpp ? "cpp11" : "c90") + " -S -nologo -O2 -arch " + target_ + (windows ? " -masm=masm " : " ") +
                   quoted("-I" + folder) + " " + quoted(source) + " -o " + quoted(assembly)) &&
               run(tool(toolchain_, windows ? "masm" : "asm6x") + (windows ? " -t x64 " : " ") + quoted(assembly) + " -o " + quoted(object));
    }

    // A source in C90 that is compiled to see whether it can be; the compiler's words are shown on demand.
    bool accepts(const std::string& text, const std::string& folder, const std::string& name, bool isShown) {
        const std::string source = work_.file(name + ".c");
        const std::string answer = work_.file(name + ".c.out");
        if (!writeFile(source, text)) return false;
        const std::string command =
            (target_ == "x86_64-linux" ? "cc -std=c90 -S -I" + quoted(folder)
                                       : tool(toolchain_, "c90") + " -S -nologo -arch " + target_ + " " + quoted("-I" + folder)) +
            " " + quoted(source) + " -o " + quoted(answer);
        return isShown ? run(command) : succeeds(command);
    }

private:
    std::string target_, toolchain_;
    WorkFolder& work_;
};

}

namespace {

bool takeNothing(Compiler& compiler, const Bridge& bridge, const std::string& name) {
    for (const Probe& probe : bridge.probes) {
        if (!compiler.accepts(probe.right, bridge.folder, name, true)) return false;
        if (!compiler.accepts(probe.wrong, bridge.folder, name, false)) continue;
        std::cerr << probe.place << ":1: error: '" << probe.name
                  << "' is declared to take nothing, and the header does not say so: it has () where C90 needs (void)\n";
        return false;
    }
    return true;
}

}

bool compileForeign(const std::string& target, const std::string& toolchain, WorkFolder& work,
                    const std::vector<Bridge>& bridges, std::vector<std::string>& libraries) {
    Compiler compiler(target, toolchain, work);
    std::vector<std::string> objects;
    for (const Bridge& bridge : bridges) {
        const std::string name = "foreign" + decimal(static_cast<long>(objects.size()));
        const std::string source = work.file(name + ".cpp");
        if (!writeFile(source, bridge.text) || !compiler.compile(true, source, bridge.folder, name) ||
            !takeNothing(compiler, bridge, name))
            return false;
        objects.push_back(work.file(name + ".obj"));
    }
    for (const std::string& path : libraries) {
        if (!isCppSource(path) && !endsWith(path, ".c")) {
            objects.push_back(path);
            continue;
        }
        const std::string name = "foreign" + decimal(static_cast<long>(objects.size()));
        if (!compiler.compile(isCppSource(path), path, folderOf(path), name)) return false;
        objects.push_back(work.file(name + ".obj"));
    }
    libraries = objects;
    return true;
}

}
