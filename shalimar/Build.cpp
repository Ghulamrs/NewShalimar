// Build.cpp - 2026-12-23 - G. R. Akhtar
// From assembly text to a program. Linux: the system's c++ driver. Windows:
// GRIDE's masm and link. The C6747: GRIDE's asm6x and lnk6x.
// ISO C++14.
#include "Build.h"
#include "Foreign.h"
#include "Tools.h"
#include "WorkFolder.h"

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
bool linkWindows(const BuildRequest& request, WorkFolder& work, const std::string& assembly, const std::string& output) {
    static const char* const libraries[] = {"shmrt", "grtstart", "grtcompat", "grtcxx", "grtc", "grtwin", "kernel32"};
    const std::string object = work.file("program.obj");
    const std::string lib = request.toolchain + "/lib/x86_64-windows/";

    std::string link = tool(request.toolchain, "link") + " /nologo /subsystem:console /stack:8388608 /out:" +
                       quoted(output) + " " + quoted(object) + quotedAll(request.libraries);
    for (const char* library : libraries) link += " " + quoted(lib + library + ".lib");

    return run(tool(request.toolchain, "masm") + " -t x64 " + quoted(assembly) + " -o " + quoted(object)) && run(link);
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

bool writeAssembly(const std::string& path, const std::string& assembly) {
    if (writeFile(path, assembly)) return true;
    std::cerr << "shalimar: cannot write " << path << "\n";
    return false;
}

bool linkTms6747(const BuildRequest& request, WorkFolder& work, const std::string& assembly, const std::string& output) {
    const std::string object = work.file("program.obj");
    const std::string commands = work.file("program.cmd");
    if (!writeFile(commands, kLinkCommands)) {
        std::cerr << "shalimar: cannot write " << commands << "\n";
        return false;
    }
    return run(tool(request.toolchain, "asm6x") + " " + quoted(assembly) + " -o " + quoted(object)) &&
           run(tool(request.toolchain, "lnk6x") + " -mv6740 --abi=eabi -i " + quoted(request.toolchain + "/lib/tms6747") +
               " " + quoted(commands) + " " + quoted(object) + quotedAll(request.libraries) +
               " -l shmrt6x.lib -l rts6x.lib -o " + quoted(output));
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
    if (request.assemblyOnly) {
        const std::string written = request.output.empty() ? stem + assemblyExtension : request.output;
        return writeAssembly(written, assembly) ? 0 : 2;
    }

    WorkFolder work;
    if (!work.isMade()) {
        std::cerr << "shalimar: cannot make a folder for the working files where the system keeps temporary ones\n";
        return 2;
    }
    const std::string assemblyPath = work.file(std::string("program") + assemblyExtension);
    const bool built = writeAssembly(assemblyPath, assembly) &&
                       compileForeign(request.target, request.toolchain, work, request.bridges, request.libraries) &&
                       (windows ? linkWindows(request, work, assemblyPath, output)
                        : tms   ? linkTms6747(request, work, assemblyPath, output)
                                : linkLinux(request, assemblyPath, output));
    return built ? 0 : 2;
}

}
