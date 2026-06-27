#pragma once

#include <memory>
#include <memory>

#include "../expressions.cpp"
#include "stdexcept"

struct MustBeScalarException : std::exception {};
struct MustBeLValueException :  std::exception {};
struct TypesMustBeEqualsException : std::exception {};

namespace gvm::expr {
    template<gvmc::ll::OpCode opCode, typename T>
    struct BinaryOperator : Expression {
        bool isLvalue() override {
            return false;
        }

    protected:
        void _construct(gvmc::Builder& builder) override {
            a->construct(builder);
            b->construct(builder);

            val.primitive() = builder.tmp();
            if (a->type->isPrimitive() && b->type->isPrimitive()) {
                builder.bi.extend(opCode, val.primitive(), a->val.primitive(), b->val.primitive());
            } else throw MustBeScalarException();
        }

        ExpressionPtr a{}, b{};
    };

    struct Add : BinaryOperator<gvmc::ll::OpCode::Add, Add> {};
    struct Sub : BinaryOperator<gvmc::ll::OpCode::Add, Sub> {};
    struct Mul : BinaryOperator<gvmc::ll::OpCode::Mul, Mul> {};
    struct Div : BinaryOperator<gvmc::ll::OpCode::Div, Div> {};

    struct Assign : Expression {
        ExpressionPtr a{}, b{};

        bool isLvalue() override {
            return true;
        }


    protected:
        void _construct(gvmc::Builder& builder) override {
            a->construct(builder);
            if (a->isLvalue()) {
                if (b) {
                    b->construct(builder);
                    if (a->type == b->type) {
                        for (int i = 0; i < a->val.values.size(); ++i) {
                            builder.mov(a->val.values[i], b->val.values[i]);
                        }
                    } else throw TypesMustBeEqualsException();
                } else {
                    for (const auto & value : a->val.values) {
                        builder.mov(value, builder.num(0));
                    }
                }
            } else throw MustBeLValueException();

            val = a->val;
        }
    };

    struct Instance : Expression {
        bool isLvalue() override {
            return true;
        }

        bool global = false;
        bool need = true;

    protected:
        void _construct(gvmc::Builder& builder) override {
            if (!need) return;

            if (type->isPrimitive()) {
                val.primitive() = builder.var(global, gvmc::ll::bytes2size(type->getsize()));
            } else {
                for (const auto& p : type->getprimitives()) {
                    val.values.push_back(builder.var(global, gvmc::ll::bytes2size(p.getsize())));
                }
            }

            if (global) return;

            auto a = Assign{};
            a.a = std::make_shared<Instance>(*this);
            a.b = nullptr;
            a.construct(builder);
            val = a.val;
        }
    };

    struct Number : Expression {
        uint64_t n;
        bool isLvalue() override {
            return false;
        }
        protected:
        void _construct(gvmc::Builder& builder) override {
            val.primitive() = builder.num(n);
        }
    };
}
