#pragma once
#include <cmath>
#include <cstdint>
#include <utility>
#include <vector>
#include <string>
#include <map>
#include <stdexcept>
#include <iostream>
#include <memory>
#include "asm.cpp"
#include "../errors.cpp"

namespace gvmc {
    struct Builder {
        std::vector<ll::Command> commands;
        std::vector<std::shared_ptr<ll::GlobalValue>> globals;
        std::map<uint64_t, ll::AsmValuePtr> vars;
        ValueSize archv;
        std::ostream& out;
        ll::AsmBuilder asmb{out};
        std::map<ll::Register, bool> busy {
                {ll::Register::Rax, false},
                {ll::Register::Rbx, false},
                {ll::Register::Rcx, false},
                {ll::Register::Rdx, false}
        };

        ll::BuilderInfo bi {
            busy,
            archv,
            0,
            &asmb
        };

        ll::AsmValuePtr reg(ll::Register reg, const ValueSize size = null) {
            return getAV({0, size, ll::Reg, 0, reg});
        }

        ll::AsmValuePtr num(const uint64_t& n, const ValueSize size = null) {
            return getAV({0, size, ll::Const, n});
        }

        ll::AsmValuePtr getAV(ll::ValueInfo val) {
            ll::AsmValuePtr res;
            if (val.type == ll::Const) {
                res = std::make_shared<ll::ConstValue>(val.value);
            } else if (val.type == ll::Global) {
                auto r = std::make_shared<ll::GlobalValue>(val.size, val.id, val.value);
                globals.push_back(r);
                res = r;
            } else if (val.id && !vars.contains(val.id)) {
                res = vars[val.id] = bi.allocate(val.size, val.type == ll::Var);
            } else if (val.type == ll::Reg) {
                res = vars[val.id] = std::make_shared<ll::RegisterValue>(
                    val.reg, null);
            } else if (val.type) {
                res = vars[val.id]->clone();
            }
            if (val.type) res->size = val.size != null ? val.size : archv;
            res->id = val.id;
            return res;
        }

        ll::AsmValuePtr var(bool global, const ValueSize size = x32) {
            if (!global) return getAV({vars.size()+1, size, ll::Var, 0});
            return global_var(0, size);
        }

        ll::AsmValuePtr global_var(uint64_t value, const ValueSize size = x32) {
            return getAV({globals.size()+1, size, ll::Global, value});
        }

        ll::AsmValuePtr tmp(const ValueSize size = x32) {
            return getAV({vars.size()+1, size, ll::Temp, 0});
        }

        void mov(const ll::AsmValuePtr& a, const ll::AsmValuePtr& b) {
            emit({ll::OpCode::Mov, a, b});
        }

        void movzx(const ll::AsmValuePtr& a, const ll::AsmValuePtr& b) {
            if (a->size == b->size ||
                a->size < b->size ||
                b->size == x32)
                return;
            emit({ll::OpCode::Movzx, a, b});
        }

        void movzx(const ll::AsmValuePtr& target) {
            ll::AsmValuePtr cop = target;
            cop->size = archv;
            movzx(cop, target);
        }

        void movsx(const ll::AsmValuePtr& a, const ll::AsmValuePtr& b) {
            if (a->size == b->size ||
                a->size < b->size ||
                b->size == x32)
                return;
            emit({ll::OpCode::Movsx, a, b});
        }

        void movsx(const ll::AsmValuePtr& target) {
            ll::AsmValuePtr cop = target;
            cop->size = archv;
            movsx(cop, target);
        }

        void jump(const ll::AsmValuePtr& target) {
            emit({ll::OpCode::Jump, target});
        }

        void lea(const ll::AsmValuePtr& a, const ll::AsmValuePtr& b) {
            emit({ll::OpCode::Lea, a, b});
        }

        void add(const ll::AsmValuePtr& a, const ll::AsmValuePtr& b) {
            emit({ll::OpCode::Add, a, b});
        }

        void sub(const ll::AsmValuePtr& a, const ll::AsmValuePtr& b) {
            emit({ll::OpCode::Sub, a, b});
        }

        void imul(const ll::AsmValuePtr& res, const ll::AsmValuePtr& a, const ll::AsmValuePtr& b) {
            emit({ll::OpCode::IMul, res, a, b});
        }

        void jz(const ll::AsmValuePtr& label) {
            emit({ll::OpCode::Jz, label});
        }

        void jnz(const ll::AsmValuePtr& label) {
            emit({ll::OpCode::Jnz, label});
        }

        void ret(const ll::AsmValuePtr& value) {
            emit({ll::OpCode::RetVal, value});
        }

        void ret() {
            emit({ll::OpCode::Ret});
        }

        void push(const ll::AsmValuePtr& value) {
            emit({ll::OpCode::Push, value});
        }

        void pop(const ll::AsmValuePtr& value) {
            emit({ll::OpCode::Pop, value});
        }

        void prologue(size_t alloc) {
            push(reg(ll::Register::Rbp));
            mov(reg(ll::Register::Rbp), reg(ll::Register::Rsp));
            sub(reg(ll::Register::Rsp), num(alloc));
        }

        ll::Bomb prologue() {
            push(reg(ll::Register::Rbp));
            mov(reg(ll::Register::Rbp), reg(ll::Register::Rsp));

            ll::Bomb res = {
                commands,
                commands.size()
            };

            sub(reg(ll::Register::Rsp), nullptr);

            return res;
        }

        void epilogue() {
            mov(reg(ll::Register::Rsp), reg(ll::Register::Rbp));
            pop(reg(ll::Register::Rbp));
            ret();
        }

        void epilogue(const ll::AsmValuePtr& retv) {
            mov(reg(ll::Register::Rax), retv);
            mov(reg(ll::Register::Rsp), reg(ll::Register::Rbp));
            pop(reg(ll::Register::Rbp));
            ret();
        }

        ll::AsmValuePtr label(bool commit = true) {
            ll::AsmValuePtr label = getAV({vars.size()+1, archv, ll::Label});
            if (commit) {
                emit({ll::OpCode::Label, label});
            }
            return label;
        }

        void label(const ll::AsmValuePtr& _label) {
            emit({ll::OpCode::Label, _label});
        }

        void halt() {
            emit({ll::OpCode::Halt});
        }

        explicit Builder(const ValueSize arch = x64) : archv(arch), out(std::cout) {
            init();
        }

        Builder(std::ostream& out, const ValueSize arch = x64) : archv(arch), out(out) {
            init();
        }

        [[nodiscard]] int getbits() const {
            return ll::size2bits(archv);
        }

        [[nodiscard]] int getbytes() const {
            return ll::size2bytes(archv);
        }

        void init() {
            asmb.emit("format PE64 console");
            asmb.emit("entry _l1");
            asmb.emit("use" + std::to_string(getbits()));
            asmb.emit("section '.text' code readable executable");
        }

        void emit(ll::Command comm) {
            commands.push_back(comm);
        }

        void compile() {
            std::map<uint64_t, ll::AsmValuePtr> symbols{};

            for (const auto& comm : commands) {
                ll::AsmValuePtr a = comm.a, b = comm.b, c = comm.c;

                if (comm.op != ll::OpCode::Label) {
                    if (a && b && !a->IsPrimitive() && !b->IsPrimitive()) {
                        bi.tempreg(b->size, [&](ll::AsmValuePtr reg){
                            asmb.emit("mov", reg->String(), b->String());
                            std::swap(b, reg);
                            asmb.emit(bi, comm.op, a, b, c);
                            std::swap(b, reg);
                        });
                        continue;
                    }
                } else {
                    symbols[comm.a->id] = std::make_unique<ll::MemoryValue>(archv, comm.a->id);
                    out << "_l" << comm.a->id << ":\n";
                    continue;
                }

                asmb.emit(bi, comm.op, a, b, c);
            }

            asmb.emit("section '.data' data readable writeable");
            if (globals.empty()) {
                asmb.emit("db 0");
            }
            for (const auto& global : globals) {
                asmb.emit(global->Setup());
            }
        }
    };
}
