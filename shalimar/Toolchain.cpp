// Toolchain.cpp - 2026-12-26 - G. R. Akhtar
// The commands. C90 goes through GRIDE's c90 and C++11 through its cpp11; for a system target both go
// through the system's compilers.
// ISO C++14.
#include "Toolchain.h"
#include "Text.h"
#include "Tools.h"

#include <cstdlib>
#include <iostream>

namespace shalimar {

namespace {

// GRIDE sets these to the programs of its own that go with the target.
const char* const kAssembler = "SHALIMAR_AS";
const char* const kLinker = "SHALIMAR_LD";

// One flat memory. The two numbers are the stack's and the heap's bytes.
std::string linkCommands(std::int64_t stack) {
    std::string text = "--rom_model\n--stack_size=" + decimal(stack) + "\n--heap_size=0x100000\n"
                       "MEMORY\n{\n    RAM : origin = 0xC0000000, length = 0x04000000\n}\nSECTIONS\n{\n";
    for (const char* section : {".text", ".const", ".data", ".bss", ".far", ".fardata", ".neardata", ".rodata", ".cinit",
                                ".init_array", ".switch", ".cio", ".stack", ".sysmem", ".vm6747.eh"})
        text += std::string("    ") + section + " > RAM\n";
    return text + "}\n";
}

// GRIDE's runtime for Windows is five layers over kernel32; the Shalimar runtime comes before them.
const char* const kWindowsLibraries[] = {"grtstart", "grtcompat", "grtcxx", "grtc", "grtwin", "kernel32"};

}

Toolchain::Toolchain(const Target& target, const ToolPlaces& places, const Debugging& debugging)
    : target_(target), places_(places), debugging_(debugging), gride_(places.named.empty() ? places.compiler : places.named) {}

std::string Toolchain::gride(const std::string& name) const {
    for (const char* folder : {"/", "/bin/"})
        for (const char* ending : {".exe", ""})
            if (isFile(gride_ + folder + name + ending)) return quoted(gride_ + folder + name + ending);
    return places_.named.empty() ? name : quoted(gride_ + "/" + name);
}

std::string Toolchain::grideOr(const char* variable, const std::string& name) const {
    const char* const path = std::getenv(variable);
    return path && *path ? quoted(path) : gride(name);
}

std::string Toolchain::compiling(bool isCpp, const std::string& source, const std::string& folder, const std::string& assembly) const {
    const std::string files = " " + quoted("-I" + folder) + " " + quoted(source) + " -o " + quoted(assembly);
    const std::string how = debugging_.information ? " -O0 -g" : " -O2";
    // In C90 'int f(a) int a;' is no more than an older way to write it, whatever clang says of later standards.
    if (target_.isSystem)
        return (isCpp ? "c++ -std=c++11 -Werror=narrowing" : "cc -std=c90 -Wno-deprecated-non-prototype") + std::string(" -S") + how + files;
    const char* const syntax = target_.machine == Target::X64Windows ? " -masm=masm" : "";
    return gride(isCpp ? "cpp11" : "c90") + " -S -nologo" + how + " -arch " + target_.name + syntax + files;
}

bool Toolchain::isHere() const {
    if (!target_.isSystem || target_.machine == hostTarget().machine) return true;
    std::cerr << "shalimar: " << target_.name << " programs are finished on that system; -S writes the assembly\n";
    return false;
}

bool Toolchain::compile(bool isCpp, const std::string& source, const std::string& folder, const std::string& assembly) const {
    return isHere() && run(compiling(isCpp, source, folder, assembly));
}

bool Toolchain::accepts(bool isCpp, const std::string& source, const std::string& folder, const std::string& answer, bool isShown) const {
    const std::string command = compiling(isCpp, source, folder, answer);
    return isShown ? run(command) : succeeds(command);
}

bool Toolchain::assemble(const std::string& assembly, const std::string& object) const {
    const std::string files = " " + quoted(assembly) + " -o " + quoted(object);
    if (target_.machine == Target::X64Windows) return run(grideOr(kAssembler, "masm") + " -t x64" + files);
    if (target_.machine == Target::Tms6747) return run(grideOr(kAssembler, "asm6x") + files);
    return isHere() && run("cc -c" + files);
}

std::string Toolchain::linkingSystem(const std::string& objects, const std::string& output) const {
    const std::string runtime = places_.runtime.empty() ? places_.compiler + "/lib/shmrt-" + target_.name + (debugging_.runtime ? "-debug.a" : ".a") : places_.runtime;
    return "c++ -o " + quoted(output) + objects + " " + quoted(runtime) + " -lm";
}

std::string Toolchain::linkingWindows(const std::string& objects, const std::string& output) const {
    std::string command = grideOr(kLinker, "link") + " /nologo /subsystem:console" + (debugging_.information ? " /debug /incremental:no" : "") + " /stack:" + decimal(target_.stack) + " /out:" + quoted(output) + objects;
    const std::string folder = gride_ + "/lib/" + target_.name + "/";
    command += " " + quoted(folder + (debugging_.runtime ? "shmrtd.lib" : "shmrt.lib"));
    for (const char* library : kWindowsLibraries) command += " " + quoted(folder + library + ".lib");
    return command;
}

std::string Toolchain::linkingTms6747(const std::string& objects, const std::string& output, const std::string& commands) const {
    return grideOr(kLinker, "lnk6x") + " -mv6740 --abi=eabi -i " + quoted(gride_ + "/lib/" + target_.name) + " " + quoted(commands) + objects +
           (debugging_.runtime ? " -l shmrt6xd.lib" : " -l shmrt6x.lib") + " -l rts6x.lib -o " + quoted(output);
}

// On macOS the information stays in the objects, which go with the working folder, until dsymutil gathers it
// into <program>.dSYM.
bool Toolchain::gathered(const std::string& program) const {
    return !debugging_.information || target_.machine != Target::Arm64Darwin || run("dsymutil " + quoted(program));
}

bool Toolchain::link(const std::vector<std::string>& objects, const std::string& output, WorkFolder& work) const {
    const std::string all = quotedAll(objects);
    if (target_.machine == Target::X64Windows) return run(linkingWindows(all, output));
    if (target_.isSystem) return run(linkingSystem(all, output)) && gathered(output);

    const std::string commands = work.file("program.cmd");
    if (writeFile(commands, linkCommands(target_.stack))) return run(linkingTms6747(all, output, commands));
    std::cerr << "shalimar: cannot write " << commands << "\n";
    return false;
}

}
