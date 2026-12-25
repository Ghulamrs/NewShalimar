// main.cpp - 2026-12-23 - G. R. Akhtar
// The command line. A program is read, parsed, checked, turned into the
// intermediate representation and then assembly, assembled and linked.
// ISO C++14.
#include "BackEnd.h"
#include "Bridge.h"
#include "Build.h"
#include "Diag.h"
#include "Include.h"
#include "IrGen.h"
#include "Lower.h"
#include "Prelude.h"
#include "Parser.h"
#include "Sema.h"
#include "Tools.h"

#include <iostream>

using namespace shalimar;

namespace {

const char* const kTargets[] = {"x86_64-windows", "x86_64-linux", "tms6747"};

#ifdef _WIN32
const char* const kHost = "x86_64-windows";
#else
const char* const kHost = "x86_64-linux";
#endif

struct Options {
    std::string input;
    std::string output;
    std::string target;
    std::string runtime;
    std::string toolchain;
    std::vector<std::string> libraries;
    bool        checkOnly = false;
    bool        printIr = false;
    bool        printBridge = false;
    bool        assemblyOnly = false;
    Options() : target(kHost) {}
};

int usage() {
    std::cerr << "usage: shalimar [options] <file>\n"
                 "  -o <path>          the program, or with -S the assembly\n"
                 "  -S                 stop at the assembly text\n"
                 "  --check            check the program and stop\n"
                 "  --ir               print the intermediate representation and stop\n"
                 "  --target=<name>    x86_64-windows, x86_64-linux or tms6747; this machine's by default\n"
                 "  --bridge           print the C and C++ written for functions declared with from, and stop\n"
                 "  --with=<path>      a C or C++ source, an object or a library holding functions declared with uses\n"
                 "  --toolchain=<dir>  GRIDE's masm, link, asm6x, lnk6x and lib/<target>/, when not beside the compiler\n"
                 "  --runtime=<path>   the Linux runtime library, when not lib/shmrt-x86_64-linux.a beside the compiler\n";
    return 2;
}

bool startsWith(const std::string& text, const char* prefix, std::string& rest) {
    const std::string start = prefix;
    if (text.compare(0, start.size(), start) != 0) return false;
    rest = text.substr(start.size());
    return true;
}

bool parse(int argc, char** argv, Options& options) {
    std::string library;
    for (int i = 1; i < argc; ++i) {
        const std::string argument = argv[i];
        if (argument == "-o" && i + 1 < argc) options.output = argv[++i];
        else if (argument == "-S") options.assemblyOnly = true;
        else if (argument == "--check") options.checkOnly = true;
        else if (argument == "--bridge") options.printBridge = true;
        else if (argument == "--ir") options.printIr = true;
        else if (startsWith(argument, "--target=", options.target)) continue;
        else if (startsWith(argument, "--runtime=", options.runtime)) continue;
        else if (startsWith(argument, "--toolchain=", options.toolchain)) continue;
        else if (startsWith(argument, "--with=", library)) options.libraries.push_back(library);
        else if (!argument.empty() && argument[0] == '-') return false;
        else if (options.input.empty()) options.input = argument;
        else return false;
    }
    return !options.input.empty();
}

bool isTarget(const std::string& name) {
    for (const char* target : kTargets)
        if (name == target) return true;
    return false;
}

}

int main(int argc, char** argv) {
    Options options;
    if (!parse(argc, argv, options)) return usage();
    if (!isTarget(options.target)) {
        std::cerr << "shalimar: unknown target " << options.target << "\n";
        return 2;
    }

    Source source;
    Diagnostics diagnostics;
    diagnostics.setSource(source);
    if (!loadSource(options.input, source, diagnostics)) {
        std::cerr << "shalimar: cannot read " << options.input << "\n";
        return 2;
    }

    Arena arena;
    Program program;

    if (!diagnostics.hasErrors()) {
        const LexResult lexed = tokenize(source.text());
        if (lexed.failed) {
            diagnostics.error(lexed.errorLine, lexed.errorCol, lexed.error);
        } else if (Parser(lexed.tokens, diagnostics, arena).parse(program)) {
            addPrelude(program, diagnostics, arena);
            Sema sema(diagnostics, arena);
            if (options.target == "tms6747") sema.forC6747();
            sema.check(program);
        }
    }

    std::cout << diagnostics.text() << std::flush;
    if (diagnostics.hasErrors()) return 1;
    if (options.checkOnly) return 0;
    if (options.printBridge) {
        for (const Bridge& bridge : writeBridges(program, source)) std::cout << "// ---- " << bridge.function << "\n" << bridge.text;
        return 0;
    }

    IrModule module;
    IrGen generator;
    if (options.target == "tms6747") generator.forC6747();
    generator.run(program, source, module);
    tellFrames(module, stackBytes(options.target));
    if (options.printIr) {
        std::cout << module.text();
        return 0;
    }
    if (!hasBackEnd(options.target)) {
        std::cerr << "shalimar: the " << options.target << " back end is not built yet\n";
        return 2;
    }
    BuildRequest request;
    request.target = options.target;
    request.input = options.input;
    request.output = options.output;
    request.assemblyOnly = options.assemblyOnly;
    request.compilerDir = folderOf(argv[0]);
    request.toolchain = options.toolchain;
    request.runtime = options.runtime;
    request.libraries = options.libraries;
    request.bridges = writeBridges(program, source);
    return build(request, emitAssembly(module, options.target));
}
