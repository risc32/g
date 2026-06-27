#pragma once

#include "structs.cpp"
#include "asm/builder.cpp"

namespace gvm {
    enum struct ExpressionType {
        Variable,
        Call,
        BinaryOp,
        UnaryOp,
        Cast,
        MemberAccess,
        Index,
        Ternary,
        SizeOf,
        AlignOf,
        Compound,
        Assignment,
        Update,
        Statement,
        Label,
        Goto,
        If,
        Switch,
        While,
        DoWhile,
        For,
        Break,
        Continue,
        Return,
        Asm,
        Null
    };

    struct mVal {
        std::vector<gvmc::ll::AsmValuePtr> values;

        gvmc::ll::AsmValuePtr& primitive() {
            if (values.empty()) {
                values.push_back(nullptr);
            }
            return values[0];
        }
    };

    struct Expression {
        virtual ~Expression() = default;

        const Type* type{};

        mVal val;
        bool have_constructed = false;

        virtual bool isLvalue() = 0;
        // {
        //     throw std::runtime_error("not implemented");
        // }
        void construct(gvmc::Builder& builder) {
            if (!have_constructed) {
                have_constructed = true;

                _construct(builder);
            }
        }

    protected:
        virtual void _construct(gvmc::Builder&) = 0;
        // {
        //     throw std::runtime_error("not implemented");
        // }
    };

    using ExpressionPtr = std::shared_ptr<gvm::Expression>;
}


#include "expr/basic.cpp"
