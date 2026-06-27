#pragma once

#include <memory>
#include <memory>
#include <memory>

#include "asm/builder.cpp"

namespace gvm {
    struct Primary {
        virtual ~Primary() = default;
        virtual void construct(gvmc::Builder&) = 0;
    };

    using PrimaryPtr = std::shared_ptr<Primary>;
}


#include "structs.cpp"
#include "expressions.cpp"
#include "primary.cpp"
#include "types.cpp"

namespace gvm {
    struct Graph {
        std::map<std::string, PrimaryPtr> primaries;
        std::map<std::string, ExpressionPtr> globals;
        gvmc::Builder builder;

        explicit Graph(gvmc::ValueSize arch, std::ostream& out) : builder(out, arch) {

        };

        std::shared_ptr<Function> function(const std::string& name) {
            std::shared_ptr<Function> f = std::make_shared<Function>();

            ExpressionPtr funcptr = std::make_shared<FunctionExpr>();
            funcptr->val.primitive() = builder.label(false);

            f->funcptr = funcptr;

            globals[name] = funcptr;
            primaries[name] = f;
            return f;
        }

        void var_decl(const Type* type, const std::string& name, const ExpressionPtr& _default = nullptr) {
            auto v = std::make_shared<VarDeclare>();
            auto vp = std::make_shared<VarDeclarePrimary>();

            v->type = type;
            v->_default = _default;
            v->name = name;
            v->global = true;

            vp->var = v;


            globals[name] = v;
            primaries[name] = vp;
        }

        static ExpressionPtr instance(const Type* type) {
            auto i = std::make_shared<expr::Instance>();
            i->type = type;
            return i;
        }

        void compile() {
            for (const auto& global : primaries) {
                global.second->construct(builder);
            }
            builder.compile();
        }
    };

    ExpressionPtr num(uint64_t n, const Type* type = &Int) {
        auto v = std::make_shared<expr::Number>();
        v->n = n;
        v->type = type;
        return v;
    }
}
