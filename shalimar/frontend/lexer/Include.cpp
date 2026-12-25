// Include.cpp - 2026-12-23 - G. R. Akhtar
// Reads a program and the files it includes into one Source. include "file"
// stands on a line of its own outside every function; a file is taken once.
// ISO C++14.
#include "Include.h"
#include "Token.h"

#include <fstream>
#include <map>
#include <set>
#include <sstream>

namespace shalimar {

namespace {

struct Directive {
    std::string name;
    int         col;
    bool        inFunction;
};

// A path as the names in it spell it: either slash, no "." and no "name/..", so that one file
// reached two ways is known to be one. Nothing is asked of the disc, and no link is followed.
std::string plain(const std::string& path) {
    std::vector<std::string> names;
    const bool rooted = !path.empty() && (path[0] == '/' || path[0] == '\\');
    std::string::size_type at = 0;
    while (at <= path.size()) {
        std::string::size_type end = path.find_first_of("/\\", at);
        if (end == std::string::npos) end = path.size();
        const std::string name = path.substr(at, end - at);
        at = end + 1;
        if (name.empty() || name == ".") continue;
        if (name == ".." && !names.empty() && names.back() != "..") names.pop_back();
        else if (name != ".." || !rooted) names.push_back(name);
    }
    std::string spelled = rooted ? "/" : "";
    for (std::vector<std::string>::size_type i = 0; i < names.size(); ++i) spelled += (i ? "/" : "") + names[i];
    return spelled;
}

class Loader {
public:
    Loader(Source& source, Diagnostics& diagnostics) : source_(source), diag_(diagnostics) {}

    bool load(const std::string& path) {
        std::string text;
        if (!read(path, text)) return false;
        taken_.insert(plain(path));

        const int file = static_cast<int>(source_.files.size());
        source_.files.push_back(path);
        const std::map<int, Directive> directives = find(text);

        int number = 0;
        std::string::size_type at = 0;
        while (at < text.size()) {
            std::string::size_type end = text.find('\n', at);
            if (end == std::string::npos) end = text.size();
            const std::string line = text.substr(at, end - at);
            at = end + 1;
            ++number;

            const std::map<int, Directive>::const_iterator found = directives.find(number);
            const int whole = source_.add(file, number, line, found != directives.end());
            if (found != directives.end()) include(found->second, path, whole);
        }
        return true;
    }

private:
    Source&               source_;
    Diagnostics&          diag_;
    std::set<std::string> taken_;

    static bool read(const std::string& path, std::string& into) {
        std::ifstream in(path.c_str(), std::ios::binary);
        if (!in) return false;
        std::ostringstream buffer;
        buffer << in.rdbuf();
        into = buffer.str();
        return true;
    }

    // The include lines of a text: the word include starting a line, then a
    // text literal that ends it. Whatever else the word does is the parser's to judge.
    static std::map<int, Directive> find(const std::string& text) {
        std::map<int, Directive> directives;
        const std::vector<Token> tokens = tokenize(text).tokens;
        int depth = 0;
        for (std::vector<Token>::size_type i = 0; i < tokens.size(); ++i) {
            const Token& word = tokens[i];
            if (word.kind == Token::BraceOpen) ++depth;
            if (word.kind == Token::BraceClose) --depth;

            const bool startsLine = i == 0 || tokens[i - 1].line != word.line;
            if (!startsLine || word.kind != Token::Identifier || word.text != "include") continue;
            if (i + 1 >= tokens.size() || tokens[i + 1].kind != Token::StringLiteral || tokens[i + 1].line != word.line) continue;
            if (i + 2 < tokens.size() && tokens[i + 2].line == word.line) continue;

            Directive directive;
            directive.name = tokens[i + 1].text;
            directive.col = tokens[i + 1].col;
            directive.inFunction = depth > 0;
            directives[word.line] = directive;
        }
        return directives;
    }

    void include(const Directive& directive, const std::string& from, int line) {
        if (directive.inFunction) {
            diag_.error(line, "'include' belongs outside every function");
            return;
        }
        const std::string::size_type slash = from.find_last_of("/\\");
        const bool rooted = !directive.name.empty() && (directive.name[0] == '/' || directive.name[0] == '\\');
        const std::string path = slash == std::string::npos || rooted ? directive.name
                                                                     : from.substr(0, slash + 1) + directive.name;
        if (taken_.count(plain(path))) return;
        if (!load(path)) diag_.error(line, directive.col, "cannot read \"" + directive.name + "\"");
    }
};

}

bool loadSource(const std::string& path, Source& source, Diagnostics& diagnostics) {
    return Loader(source, diagnostics).load(path);
}

}
