#pragma once

#include <cstdint>
#include <functional>
#include <utility>
#include <vector>
#include <string>
#include <map>
#include <stdexcept>
#include <iostream>
#include <memory>
#include <math.h>
#include "../errors.cpp"

namespace gvmc {
    enum ValueSize {
        x8,
        x16,
        x32,
        x64,
        null
    };

    namespace ll {
        enum struct OpCode {
            Null, Lea, Mov, Movzx, Movsx, Add, Sub, Mul, IMul, Div,
            Jump, Jz, Jnz, RetVal, Ret, Call,
            Push, Pop,
            Halt,
            Label
        };

        enum ValueType {
            Null,
            Const,
            Var,
            Global,
            Temp,
            Label,
            Reg
        };

        std::string size2prefix(ValueSize size) {
            switch (size) {
            case x8:
                return "byte";
            case x16:
                return "word";
            case x32:
                return "dword";
            case x64:
                return "qword";
            }
            rr::error(rr::OpError::InvalidValueSize, std::to_string(size));
            return "unknown";
        }

        int size2bytes(ValueSize size) {
            return static_cast<int>(std::pow(2, static_cast<uint64_t>(size)));
        }

        int size2bits(ValueSize size) {
            return 8 * size2bytes(size);
        }

        ValueSize bytes2size(int bytes) {
            switch (bytes) {
            case 1:
                return ValueSize::x8;
            case 2:
                return ValueSize::x16;
            case 4:
                return ValueSize::x32;
            case 8:
                return ValueSize::x64;
            default:
                throw std::runtime_error("Invalid value size");
            }
        }

        enum struct Register {
            Rax,
            Rbx,
            Rcx,
            Rdx,

            Rbp,
            Rsp,
            Rsi,
            Rdi
        };

        struct ValueInfo {
            uint64_t id;
            ValueSize size;
            ValueType type;
            uint64_t value;
            Register reg;
        };

        struct AsmValue {
            ValueSize size{};
            uint64_t id{};

            virtual ~AsmValue() = default;
            [[nodiscard]] virtual std::string String(ValueSize size) const = 0;
            [[nodiscard]] virtual bool IsPrimitive() const = 0;

            [[nodiscard]] virtual std::string String() const {
                return String(size);
            }

            [[nodiscard]] virtual std::shared_ptr<AsmValue> clone() const = 0;
        };

        using AsmValuePtr = std::shared_ptr<AsmValue>;

        struct Command {
            OpCode op;
            AsmValuePtr a, b, c;
        };

        struct RegisterValue : virtual AsmValue {
            Register reg;

            explicit RegisterValue(Register r, ValueSize size) : reg(r) {
                this->size = size;
            }

            [[nodiscard]] std::string String(ValueSize size) const override {
                switch (size) {
                case x64:
                    switch (reg) {
                    case Register::Rax:
                        return "rax";
                    case Register::Rbx:
                        return "rbx";
                    case Register::Rcx:
                        return "rcx";
                    case Register::Rdx:
                        return "rdx";
                    case Register::Rbp:
                        return "rbp";
                    case Register::Rsp:
                        return "rsp";
                    case Register::Rsi:
                        return "rsi";
                    case Register::Rdi:
                        return "rdi";
                    default: ;
                    }
                    break;
                case x32:
                    switch (reg) {
                    case Register::Rax:
                        return "eax";
                    case Register::Rbx:
                        return "ebx";
                    case Register::Rcx:
                        return "ecx";
                    case Register::Rdx:
                        return "edx";
                    case Register::Rbp:
                        return "ebp";
                    case Register::Rsp:
                        return "esp";
                    case Register::Rsi:
                        return "esi";
                    case Register::Rdi:
                        return "edi";
                    default: ;
                    }
                    break;
                case x16:
                    switch (reg) {
                    case Register::Rax:
                        return "ax";
                    case Register::Rbx:
                        return "bx";
                    case Register::Rcx:
                        return "cx";
                    case Register::Rdx:
                        return "dx";
                    case Register::Rbp:
                        return "bp";
                    case Register::Rsp:
                        return "sp";
                    case Register::Rsi:
                        return "si";
                    case Register::Rdi:
                        return "di";
                    default: ;
                    }
                    break;
                case x8:
                    switch (reg) {
                    case Register::Rax:
                        return "al";
                    case Register::Rbx:
                        return "bl";
                    case Register::Rcx:
                        return "cl";
                    case Register::Rdx:
                        return "dl";
                    default: ;
                    }
                    break;
                case null:
                    throw std::runtime_error("Register size is null");
                }
                throw std::runtime_error("Invalid register");
            }

            [[nodiscard]] bool IsPrimitive() const override {
                return true;
            }

            [[nodiscard]] std::string String() const override {
                return String(size);
            }

            [[nodiscard]] std::shared_ptr<AsmValue> clone() const override {
                return std::make_shared<RegisterValue>(*this);
            }
        };

        struct MemoryValue : AsmValue {
            RegisterValue addr;
            ValueSize arch;
            int64_t offset{};
            bool isLabel{};

            [[nodiscard]] std::string String(ValueSize size) const override {
                const std::string prefix = size2prefix(size);

                if (isLabel)
                    return "_l" + std::to_string(offset);
                if (offset == 0) {
                    return prefix + " [" + addr.String(arch) + "]";
                }
                if (offset > 0) {
                    return prefix + " [" + addr.String(arch) + "+" + std::to_string(offset) + "]";
                }
                return prefix + " [" + addr.String(arch) + std::to_string(offset) + "]";
            }

            explicit MemoryValue() = delete;

            explicit MemoryValue(ValueSize arch, RegisterValue r, ValueSize size, const int off = 0) : arch(arch), addr(std::move(r)), offset(off) {
                this->size = size;
            }

            explicit MemoryValue(ValueSize arch, const int64_t id) : arch(arch), addr(Register::Rax, x8) {
                isLabel = true;
                offset = id;
            }

            [[nodiscard]] bool IsPrimitive() const override {
                return false;
            }

            [[nodiscard]] std::string String() const override {
                return String(size);
            }

            [[nodiscard]] std::shared_ptr<AsmValue> clone() const override {
                return std::make_shared<MemoryValue>(*this);
            }
        };

        struct GlobalValue : AsmValue {
            uint64_t value;

            [[nodiscard]] std::string String(ValueSize size) const override {
                return "[" + Name() + "]";
            }

            [[nodiscard]] std::string String() const override {
                return String(size);
            }

            [[nodiscard]] std::string Name() const {
                return "_gv" + std::to_string(id);
            }

            [[nodiscard]] std::string Setup() const {
                return Name() + " " + std::string("d") + size2prefix(size)[0] + " " + std::to_string(value);
            }

            [[nodiscard]] bool IsPrimitive() const override {
                return false;
            }

            [[nodiscard]] std::shared_ptr<AsmValue> clone() const override {
                return std::make_shared<GlobalValue>(*this);
            }

            GlobalValue(ValueSize size, uint64_t id, uint64_t value) : AsmValue() {
                this->size = size;
                this->id = id;
                this->value = value;
            }
        };

        struct ConstValue : virtual AsmValue {
            uint64_t value{};

            [[nodiscard]] std::string String(ValueSize size) const override {
                return std::to_string(value);
            }

            [[nodiscard]] bool IsPrimitive() const override {
                return true;
            }

            ConstValue(const uint64_t v) : value(v) {}

            [[nodiscard]] std::string String() const override {
                return String(size);
            }

            [[nodiscard]] std::shared_ptr<AsmValue> clone() const override {
                return std::make_shared<ConstValue>(*this);
            }
        };

        struct AsmBuilder;

        struct BuilderInfo {
            std::map<ll::Register, bool>& busy;
            ValueSize& archv;
            int mem_offset;
            AsmBuilder* builder;

            ll::AsmValuePtr allocate(ValueSize size, bool isVar = false) {
                if (!isVar) {
                    for (const auto& [reg, b] : busy) {
                        if (!b) {
                            busy[reg] = true;
                            return std::make_unique<ll::RegisterValue>(reg, size);
                        }
                    }
                    rr::warning(rr::OpWarning::TmpSpilled);
                }

                mem_offset += size2bytes(size);

                return std::make_unique<ll::MemoryValue>(archv, RegisterValue(Register::Rbp, size), size,
                                                         -mem_offset);
            }

            std::pair<ll::AsmValuePtr, bool> allocregister(ValueSize size) {
                for (const auto& [reg, b] : busy) {
                    if (!b) {
                        busy[reg] = true;
                        return {std::make_unique<ll::RegisterValue>(reg, size), false};
                    }
                }
                return {std::make_unique<ll::RegisterValue>(ll::Register::Rax, size), true};
            }

            void deallocate(const ll::AsmValuePtr& v) {
                if (const auto reg = dynamic_cast<ll::RegisterValue*>(v.get())) {
                    busy[reg->reg] = false;
                }
            }

            void tempreg(ValueSize, const std::function<void(AsmValuePtr)>&);

            void extend(OpCode op, const AsmValuePtr& res, const AsmValuePtr& a, const AsmValuePtr& b);
            void extend(std::string op, const AsmValuePtr& res, const AsmValuePtr& a, const AsmValuePtr& b);
        };

        ValueSize cjudge(const AsmValuePtr& a, const AsmValuePtr& b) {
            ValueSize judge = null;

            if (a && b) {
                if (a->IsPrimitive() && !b->IsPrimitive()) {
                    judge = b->size;
                } else if (a && b && !a->IsPrimitive() && b->IsPrimitive()) {
                    judge = a->size;
                } else {
                    judge = std::max(a->size, b->size);
                }
            }

            return judge;
        }

        struct AsmBuilder {
            std::ostream& out = std::cout;

            void emit(const std::string& command, const std::string& a = "", const std::string& b = "",
                      const std::string& c = "") {
                out << "    " << command;
                if (!a.empty())
                    out << " " << a;
                if (!b.empty())
                    out << ", " << b;
                if (!c.empty())
                    out << ", " << c;
                out << std::endl;
            }

            void emit(BuilderInfo& bi, OpCode op, const AsmValuePtr& a = nullptr, const AsmValuePtr& b = nullptr,
                      const AsmValuePtr& c = nullptr) {
                ValueSize judge = cjudge(a, b);


                switch (op) {
                case OpCode::Null:
                    throw std::runtime_error("Null OPCODE");
                case OpCode::Lea:
                    emit("lea", a->String(), b->String());
                    break;
                case OpCode::Mov:
                    emit("mov", a->String(judge), b->String(judge));
                    break;
                case OpCode::Movzx:
                    if (a->IsPrimitive()) {
                        emit("movzx", a->String(), b->String());
                    }
                    break;
                case OpCode::Movsx:
                    if (a->IsPrimitive()) {
                        emit("movsx", a->String(), b->String());
                    }
                    break;
                case OpCode::Add:
                    emit("add", a->String(judge), b->String(judge));
                    break;
                case OpCode::Sub:
                    emit("sub", a->String(judge), b->String(judge));
                    break;
                case OpCode::Mul:
                    emit("mul", a->String(judge), b->String(judge));
                    break;
                case OpCode::IMul:
                    bi.extend("imul", a, b, c);
                    break;
                case OpCode::Div:
                    emit("div", a->String(judge), b->String(judge));
                    break;
                case OpCode::Jump:
                    emit("jmp", a->String());
                    break;
                case OpCode::Jz:
                    emit("jz", a->String());
                    break;
                case OpCode::Jnz:
                    emit("jnz", a->String());
                    break;
                case OpCode::RetVal:
                    emit(bi, OpCode::Mov, std::make_shared<RegisterValue>(Register::Rax, a->size), a, nullptr);
                    emit("ret");
                    break;
                case OpCode::Ret:
                    emit("ret");
                    break;
                case OpCode::Call:
                    emit("call", a->String(bi.archv));
                    break;
                case OpCode::Push:
                    emit("push", a->String(bi.archv));
                    break;
                case OpCode::Pop:
                    emit("pop", a->String(bi.archv));
                    break;
                case OpCode::Halt:
                    emit("hlt");
                    break;
                default:
                    throw std::runtime_error("invalid op");
                }
            }
        };

        void BuilderInfo::tempreg(ValueSize size, const std::function<void(AsmValuePtr)>& func) {
            auto [reg, needpush] = allocregister(size);
            if (needpush) {
                builder->emit(*this, OpCode::Push, reg);
            }

            func(reg);

            if (needpush) {
                builder->emit(*this, OpCode::Pop, reg);
            } else {
                deallocate(reg);
            }
        }

        void BuilderInfo::extend(OpCode op, const AsmValuePtr& res, const AsmValuePtr& a, const AsmValuePtr& b) {
            ValueSize judge = cjudge(a, b);

            if (res->IsPrimitive() && res == a) {
                builder->emit(*this, op, res, b);
                return;
            }

            tempreg(judge,
                        [&](AsmValuePtr reg) {
                            builder->emit("mov", reg->String(judge), a->String(judge));
                            builder->emit(*this, op, reg, b);
                            builder->emit("mov", res->String(judge), reg->String(judge));
                        }
                    );
        }

        void BuilderInfo::extend(std::string op, const AsmValuePtr& res, const AsmValuePtr& a, const AsmValuePtr& b) {
            ValueSize judge = cjudge(a, b);

            if (res->IsPrimitive() && res == a) {
                builder->emit(op, res->String(judge), b->String(judge));
                return;
            }

            tempreg(judge,
                        [&](const AsmValuePtr& reg) {
                            builder->emit("mov", reg->String(judge), a->String(judge));
                            builder->emit(op, reg->String(judge), b->String(judge));
                            builder->emit("mov", res->String(judge), reg->String(judge));
                        }
                    );
        }

        struct Bomb {
            std::vector<Command>& commands;
            uint64_t position;

            [[nodiscard]] Command& get() const {
                return commands[position];
            }
        };
    }
}
