// Build.cpp - 2026-12-23 - G. R. Akhtar
// From assembly text to a program. Linux: the system's c++ driver. Windows:
// GRIDE's masm and link. The C6747: GRIDE's asm6x and lnk6x.
// ISO C++14.
#include "Build.h"
#include "Foreign.h"
#include "Tools.h"

#include <cstdio>
#include <iostream>

namespace shalimar {

namespace {

bool linkLinux(const BuildRequest& request, const std::string& assembly, const std::string& output) {
#ifdef _WIN32
    (void)assembly;
    (void)output;
    std::cerr << "shalimar: x86_64-linux programs are assembled and linked on Linux; " << request.input
              << " was written as assembly only\n";
    return false;
#else
    const std::string runtime = request.runtime.empty() ? request.compilerDir + "/lib/shmrt-x86_64-linux.a"
                                                        : request.runtime;
    return run("c++ -o " + quoted(output) + " " + quoted(assembly) + quotedAll(request.libraries) + " " +
               quoted(runtime) + " -lm");
#endif
}

// GRIDE's runtime for Windows is five layers over kernel32; the Shalimar runtime comes before them.
bool linkWindows(const BuildRequest& request, const std::string& assembly, const std::string& output) {
    static const char* const libraries[] = {"shmrt", "grtstart", "grtcompat", "grtcxx", "grtc", "grtwin", "kernel32"};
    const std::string object = withoutExtension(output) + ".obj";
    const std::string lib = request.toolchain + "/lib/x86_64-windows/";

    std::string link = tool(request.toolchain, "link") + " /nologo /subsystem:console /stack:8388608 /out:" +
                       quoted(output) + " " + quoted(object) + quotedAll(request.libraries);
    for (const char* library : libraries) link += " " + quoted(lib + library + ".lib");

    const bool built = run(tool(request.toolchain, "masm") + " -t x64 " + quoted(assembly) + " -o " + quoted(object)) &&
                       run(link);
    std::remove(object.c_str());
    return built;
}

// One flat memory. The stack is a megabyte: until the optimizer shares slots, a frame holds every temporary.
const char* const kLinkCommands =
    "--rom_model\n"
    "--stack_size=0x100000\n"
    "--heap_size=0x100000\n"
    "MEMORY\n"
    "{\n"
    "    RAM : origin = 0xC0000000, length = 0x04000000\n"
    "}\n"
    "SECTIONS\n"
    "{\n"
    "    .text        > RAM\n"
    "    .const       > RAM\n"
    "    .data        > RAM\n"
    "    .bss         > RAM\n"
    "    .far         > RAM\n"
    "    .fardata     > RAM\n"
    "    .neardata    > RAM\n"
    "    .rodata      > RAM\n"
    "    .cinit       > RAM\n"
    "    .init_array  > RAM\n"
    "    .switch      > RAM\n"
    "    .cio         > RAM\n"
    "    .stack       > RAM\n"
    "    .sysmem      > RAM\n"
    "    .vm6747.eh   > RAM\n"
    "}\n";

bool linkTms6747(const BuildRequest& request, const std::string& assembly, const std::string& output) {
    const std::string object = withoutExtension(output) + ".obj";
    const std::string commands = output + ".lnk.cmd";
    if (!writeFile(commands, kLinkCommands)) {
        std::cerr << "shalimar: cannot write " << commands << "\n";
        return false;
    }
    const bool built =
        run(tool(request.toolchain, "asm6x") + " " + quoted(assembly) + " -o " + quoted(object)) &&
        run(tool(request.toolchain, "lnk6x") + " -mv6740 --abi=eabi -i " + quoted(request.toolchain + "/lib/tms6747") +
            " " + quoted(commands) + " " + quoted(object) + quotedAll(request.libraries) +
            " -l shmrt6x.lib -l rts6x.lib -o " + quoted(output));
    std::remove(object.c_str());
    std::remove(commands.c_str());
    return built;
}

}

// What the link lines above ask for: /stack: for Windows, --stack_size for the C6747. Linux gives a
// program eight megabytes unless the user's limit says otherwise.
long stackBytes(const std::string& target) { return target == "tms6747" ? 0x100000 : 8388608; }

int build(const BuildRequest& given, const std::string& assembly) {
    BuildRequest request = given;
    if (request.toolchain.empty()) request.toolchain = request.compilerDir;

    const bool windows = request.target == "x86_64-windows";
    const bool tms = request.target == "tms6747";
    const char* const assemblyExtension = windows ? ".asm" : ".s";
    const char* const programExtension = windows ? ".exe" : tms ? ".out" : "";

    const std::string stem = withoutExtension(request.input);
    const std::string output = request.output.empty() ? stem + programExtension : request.output;
    const std::string assemblyPath = !request.assemblyOnly ? withoutExtension(output) + assemblyExtension
                                   : request.output.empty() ? stem + assemblyExtension : request.output;
    if (!writeFile(assemblyPath, assembly)) {
        std::cerr << "shalimar: cannot write " << assemblyPath << "\n";
        return 2;
    }
    if (request.assemblyOnly) return 0;

    std::vector<std::string> made;
    const bool built = compileForeign(request.target, request.toolchain, withoutExtension(output) + ".foreign", request.bridges, request.libraries, made) &&
                       (windows ? linkWindows(request, assemblyPath, output)
                        : tms   ? linkTms6747(request, assemblyPath, output)
                                : linkLinux(request, assemblyPath, output));
    for (const std::string& path : made) std::remove(path.c_str());
    std::remove(assemblyPath.c_str());
    return built ? 0 : 2;
}

}
