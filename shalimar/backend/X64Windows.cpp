// X64Windows.cpp - 2026-12-23 - G. R. Akhtar
// x86-64 assembly for Windows, in MASM's syntax and the Windows x64 calling
// convention. Each instruction works from the frame and back to it.
// ISO C++14.
#include "BackEnd.h"
#include "Lower.h"
#include "Text.h"

#include <set>

namespace shalimar {

namespace {

// An argument's register goes by its position, whatever its kind; the fifth
// and later arguments go on the stack above the four the callee may spill.
const char* const kArgs64[] = {"rcx", "rdx", "r8", "r9"};
const char* const kArgs32[] = {"ecx", "edx", "r8d", "r9d"};
const int kRegisterArgs = 4;
const int kPage = 4096;

class Emitter {
public:
    explicit Emitter(const IrModule& module) : module_(module) {}

    std::string run() {
        for (std::vector<IrFunction>::size_type i = 0; i < module_.functions.size(); ++i) {
            index_ = static_cast<int>(i);
            function(module_.functions[i]);
        }

        std::string out = "; " + module_.source + "\nOPTION\tCASEMAP:NONE\n";
        for (const std::string& name : called_) {
            bool own = false;
            for (const IrFunction& function : module_.functions)
                if (function.name == name) own = true;
            if (!own) out += "EXTRN\t" + name + ":PROC\n";
        }
        out += "\n_TEXT\tSEGMENT\n" + out_ + "_TEXT\tENDS\n";
        if (module_.globalCount > 0)
            out += "\n_BSS\tSEGMENT\nshm_globals\tQWORD\t" + decimal(module_.globalCount) + " DUP (0)\n_BSS\tENDS\n";
        return out + data() + "END\n";
    }

private:
    const IrModule&          module_;
    const IrFunction*        function_ = nullptr;
    const Frame*             frame_ = nullptr;
    int                      index_ = 0;
    std::vector<double>      reals_;
    std::vector<std::string> called_;   // in the order first called
    std::set<std::string>    seen_;
    std::string              out_;

    void line(const std::string& text) { out_ += "\t" + text + "\n"; }
    void move(const char* op, const std::string& to, const std::string& from) { line(std::string(op) + "\t" + to + ", " + from); }

    static std::string at(const char* base, int offset) {
        return std::string("[") + base + (offset < 0 ? "-" : "+") + decimal(offset < 0 ? -offset : offset) + "]";
    }
    static std::string sized(IrKind kind, const std::string& address) {
        return std::string(kind == IrI32 ? "DWORD" : "QWORD") + " PTR " + address;
    }

    std::string temp(int id, IrKind kind) const { return sized(kind, at("rbp", frame_->temp(id))); }
    std::string temp(int id) const { return temp(id, function_->temps[id]); }
    std::string slot(long id, IrKind kind) const { return sized(kind, at("rbp", frame_->slot(static_cast<int>(id)))); }
    std::string label(int block) const { return "Lshm" + decimal(index_) + "_" + decimal(block); }

    // Through the accumulator: eax for 32 bits, rax for 64 and for a real's bits.
    static const char* acc(IrKind kind) { return kind == IrI32 ? "eax" : "rax"; }

    void copy(IrKind kind, const std::string& to, const std::string& from) {
        move("mov", acc(kind), from);
        move("mov", to, acc(kind));
    }

    // Below the slots and temporaries: room for the arguments of the widest call made.
    int outgoing(const IrFunction& function) const {
        std::vector<int>::size_type widest = kRegisterArgs;
        for (const IrBlock& block : function.blocks)
            for (const IrInst& inst : block)
                if (inst.op == IrInst::Call && inst.args.size() > widest) widest = inst.args.size();
        return 16 * ((static_cast<int>(widest) + 1) / 2);
    }

    // Windows adds to the stack only the page below the last one touched, so a
    // frame of several pages touches each in turn.
    void reserve(int size) {
        if (size >= kPage) {
            const std::string probe = "Lshmp" + decimal(index_);
            move("mov", "eax", decimal(size / kPage));
            out_ += probe + ":\n";
            move("sub", "rsp", decimal(kPage));
            move("mov", "QWORD PTR [rsp]", "0");
            move("sub", "eax", "1");
            line("jne\t" + probe);
        }
        move("sub", "rsp", decimal(size % kPage));
    }

    void function(const IrFunction& function) {
        const Frame frame(function);
        function_ = &function;
        frame_ = &frame;

        out_ += "\nPUBLIC\t" + function.name + "\n" + function.name + "\tPROC\n";
        line("push\trbp");
        move("mov", "rbp", "rsp");
        reserve(frame.size + outgoing(function));

        for (int i = 0; i < function.paramCount; ++i) {
            const IrKind kind = function.slots[i];
            if (i >= kRegisterArgs) copy(IrI64, slot(i, IrI64), sized(IrI64, at("rbp", 16 + 8 * i)));
            else if (kind == IrF64) move("movsd", slot(i, kind), "xmm" + decimal(i));
            else move("mov", slot(i, kind), kind == IrI32 ? kArgs32[i] : kArgs64[i]);
        }

        for (std::vector<IrBlock>::size_type b = 0; b < function.blocks.size(); ++b) {
            out_ += label(static_cast<int>(b)) + ":\n";
            for (const IrInst& inst : function.blocks[b]) instruction(inst);
        }
        out_ += function.name + "\tENDP\n";
    }

    void instruction(const IrInst& inst) {
        const IrKind kind = inst.kind;
        switch (inst.op) {
        case IrInst::Const:
            move("mov", temp(inst.dst), decimal(inst.value));
            break;
        case IrInst::FConst:
            reals_.push_back(inst.real);
            copy(IrI64, temp(inst.dst), "QWORD PTR Lshmr" + decimal(static_cast<long>(reals_.size()) - 1));
            break;
        case IrInst::Bytes:
            move("lea", "rax", "Lshmb" + decimal(inst.value));
            move("mov", temp(inst.dst), "rax");
            break;
        case IrInst::LoadLocal:
            copy(kind, temp(inst.dst), slot(inst.value, kind));
            break;
        case IrInst::StoreLocal:
            copy(kind, slot(inst.value, kind), temp(inst.args[0]));
            break;
        case IrInst::AddrLocal:
            move("lea", "rax", at("rbp", frame_->slot(static_cast<int>(inst.value))));
            move("mov", temp(inst.dst), "rax");
            break;
        case IrInst::LoadGlobal:
            move("lea", "r11", "shm_globals");
            copy(kind, temp(inst.dst), sized(kind, at("r11", static_cast<int>(8 * inst.value))));
            break;
        case IrInst::StoreGlobal:
            move("lea", "r11", "shm_globals");
            copy(kind, sized(kind, at("r11", static_cast<int>(8 * inst.value))), temp(inst.args[0]));
            break;
        case IrInst::AddrGlobal:
            move("lea", "r11", "shm_globals");
            move("lea", "rax", at("r11", static_cast<int>(8 * inst.value)));
            move("mov", temp(inst.dst), "rax");
            break;
        case IrInst::LoadMem:
            move("mov", "r11", temp(inst.args[0]));
            copy(kind, temp(inst.dst), sized(kind, "[r11]"));
            break;
        case IrInst::StoreMem:
            move("mov", "r11", temp(inst.args[0]));
            copy(kind, sized(kind, "[r11]"), temp(inst.args[1]));
            break;
        case IrInst::Sext:
            move("movsxd", "rax", temp(inst.args[0]));
            move("mov", temp(inst.dst), "rax");
            break;
        case IrInst::Trunc:
            copy(IrI32, temp(inst.dst), temp(inst.args[0], IrI32));
            break;
        case IrInst::Call:
            call(inst);
            break;
        case IrInst::Br:
            line("jmp\t" + label(inst.target));
            break;
        case IrInst::CondBr:
            move("cmp", temp(inst.args[0]), "0");
            line("jne\t" + label(inst.target));
            line("jmp\t" + label(inst.otherwise));
            break;
        case IrInst::Ret:
            if (kind == IrF64) move("movsd", "xmm0", temp(inst.args[0]));
            else if (kind != IrNone) move("mov", acc(kind), temp(inst.args[0]));
            move("mov", "rsp", "rbp");
            line("pop\trbp");
            line("ret");
            break;
        }
    }

    void call(const IrInst& inst) {
        if (seen_.insert(inst.name).second) called_.push_back(inst.name);

        for (std::vector<int>::size_type i = inst.args.size(); i-- > 0;) {
            const int argument = inst.args[i];
            const IrKind kind = function_->temps[argument];
            if (static_cast<int>(i) >= kRegisterArgs) {
                move("mov", "rax", temp(argument, IrI64));
                move("mov", sized(IrI64, at("rsp", 8 * static_cast<int>(i))), "rax");
            } else if (kind == IrF64) {
                move("movsd", "xmm" + decimal(static_cast<long>(i)), temp(argument));
            } else {
                move("mov", kind == IrI32 ? kArgs32[i] : kArgs64[i], temp(argument));
            }
        }
        line("call\t" + inst.name);

        if (inst.dst < 0) return;
        if (inst.kind == IrF64) move("movsd", temp(inst.dst), "xmm0");
        else move("mov", temp(inst.dst), acc(inst.kind));
    }

    // Sixteen bytes a line: MASM limits a line's length.
    std::string data() const {
        std::string out = "\nCONST\tSEGMENT\n";
        for (std::vector<std::string>::size_type i = 0; i < module_.bytes.size(); ++i) {
            const std::string text = module_.bytes[i] + std::string(1, '\0');
            out += "Lshmb" + decimal(static_cast<long>(i));
            for (std::string::size_type k = 0; k < text.size(); ++k) {
                out += k % 16 == 0 ? std::string(k ? "\n" : "") + "\tDB\t" : ", ";
                out += decimal(static_cast<unsigned char>(text[k]));
            }
            out += "\n";
        }
        for (std::vector<double>::size_type i = 0; i < reals_.size(); ++i)
            out += "Lshmr" + decimal(static_cast<long>(i)) + "\tQWORD\t0" + bitsOf(reals_[i]) + "h\n";
        return out + "CONST\tENDS\n";
    }
};

}

std::string emitX64Windows(const IrModule& module) {
    return Emitter(module).run();
}

}
