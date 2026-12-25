// Tms6747.cpp - 2026-12-23 - G. R. Akhtar
// TMS320C6747 assembly, in TI's syntax and the C6000 EABI's calling
// convention. Each instruction works from the frame and back to it.
// ISO C++14.
#include "BackEnd.h"
#include "Lower.h"
#include "Text.h"

#include <set>

namespace shalimar {

namespace {

// The first ten arguments travel in these registers, a 64-bit one in the pair
// with the register above; the rest go on the stack, each aligned to its size.
const char* const kArgLow[]  = {"A4", "B4", "A6", "B6", "A8", "B8", "A10", "B10", "A12", "B12"};
const char* const kArgHigh[] = {"A5", "B5", "A7", "B7", "A9", "B9", "A11", "B11", "A13", "B13"};
const int kRegisterArgs = 10;

// The callee's registers among those: a function that fills them for a call saves them first.
const char* const kSaved[] = {"B3", "A10", "A11", "A12", "A13", "B10", "B11", "B12", "B13"};
const int kSavedCount = 9;
const int kSavedBytes = 40;
const int kOwnArgs = 6;

bool isWide(IrKind kind) { return kind == IrI64 || kind == IrF64; }

struct Places {
    std::vector<int> stack;   // the offset from the stack pointer at the call, or -1 for a register
    int              end = 0;

    explicit Places(const std::vector<IrKind>& kinds)  {
        int offset = 4;
        for (std::vector<IrKind>::size_type i = 0; i < kinds.size(); ++i) {
            if (static_cast<int>(i) < kRegisterArgs) { stack.push_back(-1); continue; }
            const int size = isWide(kinds[i]) ? 8 : 4;
            offset = (offset + size - 1) / size * size;
            stack.push_back(offset);
            offset += size;
            end = offset;
        }
    }
};

class Emitter {
public:
    explicit Emitter(const IrModule& module)
        : module_(module) {}

    std::string run() {
        out_ = "; " + module_.source + "\n\t.text\n";
        for (std::vector<IrFunction>::size_type i = 0; i < module_.functions.size(); ++i) {
            index_ = static_cast<int>(i);
            function(module_.functions[i]);
        }
        if (module_.globalCount > 0)
            out_ += "\n\t.global\tshm_globals\n\t.bss\tshm_globals, " + decimal(8L * module_.globalCount) + ", 8\n";

        out_ += "\n\t.sect\t\".const\"\n";
        for (std::vector<std::string>::size_type i = 0; i < module_.bytes.size(); ++i) {
            const std::string text = module_.bytes[i] + std::string(1, '\0');
            out_ += "Lshmb" + decimal(static_cast<long>(i)) + ":";
            for (std::string::size_type k = 0; k < text.size(); ++k) {
                out_ += k % 16 == 0 ? "\n\t.byte\t" : ", ";
                out_ += decimal(static_cast<unsigned char>(text[k]));
            }
            out_ += "\n";
        }
        for (const std::string& name : called_) {
            bool own = false;
            for (const IrFunction& function : module_.functions)
                if (function.name == name) own = true;
            if (!own) out_ += "\t.ref\t" + name + "\n";
        }
        return out_;
    }

private:
    const IrModule&       module_;
    const IrFunction*     function_ = nullptr;
    const Frame*          frame_ = nullptr;
    int                   index_ = 0;
    int                   returns_ = 0;
    bool                  savesArgs_ = false;
    std::set<std::string> called_;
    std::string           out_;

    void line(const std::string& text) { out_ += "\t" + text + "\n"; }
    void op(const char* name, const std::string& a, const std::string& b) { line(std::string(name) + "\t" + a + ", " + b); }

    std::string label(int block) const { return "Lshm" + decimal(index_) + "_" + decimal(block); }

    void constant(const std::string& value, const char* reg) {
        op("MVKL", value, reg);
        op("MVKH", value, reg);
    }

    // The frame pointer is A15; slots and temporaries lie below the saved registers.
    int slotAt(long index) const { return frame_->slot(static_cast<int>(index)) - kSavedBytes; }
    int tempAt(int id) const { return frame_->temp(id) - kSavedBytes; }

    void address(const char* base, int offset, const char* reg) {
        constant(decimal(offset), reg);
        line(std::string("ADD\t") + base + ", " + reg + ", " + reg);
    }

    // Values pass through A0, or A1:A0 when they are 64 bits wide; A3 holds the address.
    void load(IrKind kind, int offset) {
        address("A15", offset, "A3");
        if (isWide(kind)) op("LDDW", "*A3", "A1:A0");
        else op("LDW", "*A3", "A0");
        line("NOP\t4");
    }

    void store(IrKind kind, int offset) {
        address("A15", offset, "A3");
        if (isWide(kind)) op("STDW", "A1:A0", "*A3");
        else op("STW", "A0", "*A3");
    }

    void loadTemp(int id) { load(function_->temps[id], tempAt(id)); }
    void storeTemp(int id) { store(function_->temps[id], tempAt(id)); }

    void globalAddress(long index) {
        constant("shm_globals", "A3");
        constant(decimal(8 * index), "A2");
        line("ADD\tA3, A2, A3");
    }

    void function(const IrFunction& function) {
        const Frame frame(function);
        function_ = &function;
        frame_ = &frame;

        int stackEnd = 0;
        savesArgs_ = false;
        for (const IrBlock& block : function.blocks) {
            for (const IrInst& inst : block) {
                if (inst.op != IrInst::Call) continue;
                if (static_cast<int>(inst.args.size()) > kOwnArgs) savesArgs_ = true;
                const int end = Places(kindsOf(inst.args)).end;
                if (end > stackEnd) stackEnd = end;
            }
        }

        out_ += "\n\t.global\t" + function.name + "\n" + function.name + ":\n";
        op("STW", "A15", "*B15");
        op("MV", "B15", "A15");
        for (int i = 0; i < (savesArgs_ ? kSavedCount : 1); ++i)
            op("STW", kSaved[i], "*-A15(" + decimal(4 * (i + 1)) + ")");
        constant(decimal(kSavedBytes + frame.size + 8 + (stackEnd + 7) / 8 * 8), "A3");
        line("SUB\tB15, A3, B15");

        const std::vector<IrKind> params(function.slots.begin(), function.slots.begin() + function.paramCount);
        const Places places(params);
        for (int i = 0; i < function.paramCount; ++i) {
            if (places.stack[i] >= 0) continue;
            op("MV", kArgLow[i], "A0");
            if (isWide(params[i])) op("MV", kArgHigh[i], "A1");
            store(params[i], slotAt(i));
        }
        for (int i = 0; i < function.paramCount; ++i) {
            if (places.stack[i] < 0) continue;
            load(params[i], places.stack[i]);
            store(params[i], slotAt(i));
        }

        for (std::vector<IrBlock>::size_type b = 0; b < function.blocks.size(); ++b) {
            out_ += label(static_cast<int>(b)) + ":\n";
            for (const IrInst& inst : function.blocks[b]) instruction(inst);
        }

        out_ += "\t.sect\t\".c6xabi.exidx:.text\"\n\t.align\t4\n\t.ulong\t$EXIDX_FUNC(" + function.name +
                ")\n\t.ulong\t0x83ff0207\n\t.text\n";
    }

    std::vector<IrKind> kindsOf(const std::vector<int>& temps) const {
        std::vector<IrKind> kinds;
        for (int id : temps) kinds.push_back(function_->temps[id]);
        return kinds;
    }

    void instruction(const IrInst& inst) {
        const IrKind kind = inst.kind;
        switch (inst.op) {
        case IrInst::Const:
            constant(decimal(inst.value), "A0");
            storeTemp(inst.dst);
            break;
        case IrInst::FConst: {
            const std::string bits = bitsOf(inst.real);
            constant("0x" + bits.substr(8), "A0");
            constant("0x" + bits.substr(0, 8), "A1");
            storeTemp(inst.dst);
            break;
        }
        case IrInst::Bytes:
            constant("Lshmb" + decimal(inst.value), "A0");
            storeTemp(inst.dst);
            break;
        case IrInst::LoadLocal:
            load(kind, slotAt(inst.value));
            storeTemp(inst.dst);
            break;
        case IrInst::StoreLocal:
            loadTemp(inst.args[0]);
            store(kind, slotAt(inst.value));
            break;
        case IrInst::AddrLocal:
            address("A15", slotAt(inst.value), "A0");
            storeTemp(inst.dst);
            break;
        case IrInst::LoadGlobal:
            globalAddress(inst.value);
            if (isWide(kind)) op("LDDW", "*A3", "A1:A0");
            else op("LDW", "*A3", "A0");
            line("NOP\t4");
            storeTemp(inst.dst);
            break;
        case IrInst::StoreGlobal:
            loadTemp(inst.args[0]);
            globalAddress(inst.value);
            if (isWide(kind)) op("STDW", "A1:A0", "*A3");
            else op("STW", "A0", "*A3");
            break;
        case IrInst::AddrGlobal:
            globalAddress(inst.value);
            op("MV", "A3", "A0");
            storeTemp(inst.dst);
            break;
        case IrInst::LoadMem:
            loadTemp(inst.args[0]);
            op("MV", "A0", "A2");
            if (isWide(kind)) op("LDDW", "*A2", "A1:A0");
            else op("LDW", "*A2", "A0");
            line("NOP\t4");
            storeTemp(inst.dst);
            break;
        case IrInst::StoreMem:
            loadTemp(inst.args[0]);
            op("MV", "A0", "A2");
            loadTemp(inst.args[1]);
            if (isWide(kind)) op("STDW", "A1:A0", "*A2");
            else op("STW", "A0", "*A2");
            break;
        case IrInst::Sext:
            loadTemp(inst.args[0]);
            line("SHR\tA0, 31, A1");
            storeTemp(inst.dst);
            break;
        case IrInst::Trunc:
            load(IrI32, tempAt(inst.args[0]));
            storeTemp(inst.dst);
            break;
        case IrInst::Call:
            call(inst);
            break;
        case IrInst::Br:
            line("B\t" + label(inst.target));
            line("NOP\t5");
            break;
        case IrInst::CondBr:
            loadTemp(inst.args[0]);
            op("MV", "A0", "A1");
            line("[A1]\tB\t" + label(inst.target));
            line("NOP\t5");
            line("B\t" + label(inst.otherwise));
            line("NOP\t5");
            break;
        case IrInst::Ret:
            if (kind != IrNone) {
                loadTemp(inst.args[0]);
                op("MV", "A0", "A4");
                if (isWide(kind)) op("MV", "A1", "A5");
            }
            for (int i = 0; i < (savesArgs_ ? kSavedCount : 1); ++i)
                op("LDW", "*-A15(" + decimal(4 * (i + 1)) + ")", kSaved[i]);
            op("MV", "A15", "B15");
            op("LDW", "*A15", "A15");
            line("NOP\t4");
            line("B\tB3");
            line("NOP\t5");
            break;
        }
    }

    void call(const IrInst& inst) {
        called_.insert(inst.name);
        const std::vector<IrKind> kinds = kindsOf(inst.args);
        const Places places(kinds);

        for (std::vector<int>::size_type i = 0; i < inst.args.size(); ++i) {
            if (places.stack[i] < 0) continue;
            loadTemp(inst.args[i]);
            address("B15", places.stack[i], "A2");
            if (isWide(kinds[i])) op("STDW", "A1:A0", "*A2");
            else op("STW", "A0", "*A2");
        }
        for (std::vector<int>::size_type i = 0; i < inst.args.size(); ++i) {
            if (places.stack[i] >= 0) continue;
            loadTemp(inst.args[i]);
            op("MV", "A0", kArgLow[i]);
            if (isWide(kinds[i])) op("MV", "A1", kArgHigh[i]);
        }

        const std::string back = "Lshmr" + decimal(returns_++);
        constant(back, "B3");
        line("B\t" + inst.name);
        line("NOP\t5");
        out_ += back + ":\n";

        if (inst.dst < 0) return;
        op("MV", "A4", "A0");
        if (isWide(inst.kind)) op("MV", "A5", "A1");
        storeTemp(inst.dst);
    }
};

}

std::string emitTms6747(const IrModule& module) {
    return Emitter(module).run();
}

}
