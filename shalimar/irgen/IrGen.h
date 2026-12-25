// IrGen.h - 2026-12-23 - G. R. Akhtar
// From the checked syntax tree to the intermediate representation. What the
// language does to arrays, text, numbers and the console becomes runtime calls.
// ISO C++14.
#pragma once

#include "Ast.h"
#include "Ir.h"
#include "Source.h"

#include <map>
#include <set>
#include <string>
#include <vector>

namespace shalimar {

class IrGen {
public:
    IrGen();

    // The C6747's runtime has its own names for a few library functions.
    void forC6747() { c6747_ = true; }

    void run(Program& program, const Source& source, IrModule& module);

private:
    struct Loop {
        int breakTo;
        int continueTo;
        Loop(int breakBlock, int continueBlock) : breakTo(breakBlock), continueTo(continueBlock) {}
    };

    const Source*                lines_ = nullptr;
    IrModule*                    module_ = nullptr;
    IrFunction*                  fn_ = nullptr;
    int                          kept_ = 0;                // text literals the runtime keeps, so far
    int                          line_ = 0;                // of the statement or condition being built
    const Function*              source_ = nullptr;        // 0 while the globals' initializer is built
    int                          block_ = 0;
    int                          exit_ = 0;
    int                          resultSlot_ = -1;
    int                          outBase_ = -1;            // the slots holding the pointers to a function's several outputs
    bool                         checksGlobals_ = false;   // the globals' initializer can reach this function
    bool                         c6747_ = false;           // which also has no files, so no prelude
    std::map<const Symbol*, int> slots_;
    std::vector<Loop>            loops_;
    std::set<std::string>        initializerReaches_;

    // IrGen.cpp: functions, and the instructions' builders
    void nameFiles();
    void findInitializerReach(const Program& program);
    void begin(const std::string& name);
    void function(const Function& function);
    void initializer(const Program& program);

    int     temp(IrKind kind);
    int     slot(IrKind kind, int count = 1);
    int     newBlock();
    void    enter(int block);
    IrInst& emit(IrInst::Op op, IrKind kind);
    int     define(IrInst::Op op, IrKind kind, long value = 0);
    void    jump(int block);
    void    branch(int condition, int then, int otherwise);

    int  constant(long value) { return define(IrInst::Const, IrI32, value); }
    int  real(double value);
    int  bytes(const std::string& text);
    int  loadLocal(IrKind kind, int slot) { return define(IrInst::LoadLocal, kind, slot); }
    void storeLocal(IrKind kind, int slot, int value);
    int  addressOf(int slot) { return define(IrInst::AddrLocal, IrPtr, slot); }
    int  reference(const Symbol& symbol);
    int  widen(int value) { return unary(IrInst::Sext, IrI64, value); }
    int  narrow(int value) { return unary(IrInst::Trunc, IrI32, value); }
    int  unary(IrInst::Op op, IrKind kind, int value);
    int  makeArray(int elementCode, int rank, int extents);
    int  call(const std::string& name, IrKind kind, const std::vector<int>& args);
    int  call(const std::string& name, IrKind kind, int a = -1, int b = -1, int c = -1);

    int  slotOf(const Symbol& symbol);
    int  read(const Symbol& symbol);
    void write(const Symbol& symbol, int value);

    // IrGenExpr.cpp
    int value(Expr& node);
    int condition(Expr& node);
    int variable(Expr& node);
    int literal(Expr& node);
    int blankRow(const Type* type, int written);
    int binary(Expr& node);
    int convert(int value, const Type* from, const Type* to);
    int libraryCall(Expr& node);
    std::string library(const std::string& cName) const;
    std::string foreignOrOwn(const Prototype& proto) const;
    int userCall(Expr& node, int& outputs);
    int element(const Type* type, int base, int index);
    void setElement(const Type* type, int base, int index, int value);

    // IrGenStmt.cpp
    void statement(Stmt& node);
    void at(int line, const char* teller);
    bool keepsRoom(const Type* row) const;
    int  reading(Expr& node);
    void replace(const Type* type, int base, int index, Expr& given);
    void fitting(const Expr& node, int given, int array);
    void spent(const Expr& node, int text, bool made = false);
    void block(Block& body);
    void declare(Stmt& node);
    void assign(Stmt& node);
    void compoundAssign(Stmt& node);
    void multiAssign(Stmt& node);
    void print(Stmt& node);
    void branches(Stmt& node);
    void whileLoop(Stmt& node);
    void intLoop(Stmt& node);
    void realLoop(Stmt& node);
    void returns(Stmt& node);
    void loopBody(Stmt& node, int continueTo, int done);
};

IrKind      kindOf(const Type* type);
std::string symbolOf(const std::string& function);

}
