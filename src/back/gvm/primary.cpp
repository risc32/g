#include <memory>
#include <memory>

#include "gvm.cpp"
#include "expr/variable.cpp"

namespace gvm {
    struct Return : Expression {
        ExpressionPtr expr;

        bool isLvalue() override {
            if (!expr) return false;
            return expr->isLvalue();
        }

    protected:
        void _construct(gvmc::Builder& builder) override {
            if (expr->type->isPrimitive()) {
                builder.epilogue(expr->val.primitive());
            } else {
                expr->construct(builder);
                builder.lea(builder.reg(gvmc::ll::Register::Rax, builder.archv), expr->val.values[0]);
                builder.epilogue();
            }
        }
    };

    struct Body {
        std::vector<ExpressionPtr> expressions;
        std::map<std::string, ExpressionPtr> variables;
        std::map<std::string, Type> types;

        void construct(gvmc::Builder& builder) {
            for (const auto& expression : expressions) {
                expression->construct(builder);
            }
        }

        Type& Struct(const std::string& name, const std::vector<VarDeclare>& body) {
            Type type;
            auto& f = std::get<std::vector<Type::Field>>(type.fields);

            for (const auto& field : body) {
                f.push_back(Type::Field{field.type, field.name, field._default});
            }

            return types[name] = type;
        }

        static VarDeclare field(const std::string& name, const Type* type) {
            VarDeclare res{};
            res.name = name;
            res.type = type;
            return res;
        }

        ExpressionPtr field(const ExpressionPtr& var, const std::string& f) {
            auto& fields = std::get<std::vector<Type::Field>>(var->type->fields);
            for (const auto& field : fields) {
                if (field.name == f) {

                    //return ;
                }
            }
        }

        void var_decl(const Type* type, const std::string& name, const ExpressionPtr& _default = nullptr) {
            auto v = std::make_shared<VarDeclare>();

            v->type = type;
            v->_default = _default;
            v->name = name;

            variables[name] = v;

            expressions.push_back(v);
        }

        void assign(const ExpressionPtr& dest, const ExpressionPtr& src) {
            auto v = std::make_shared<expr::Assign>();
            v->a = dest;
            v->b = src;
            expressions.push_back(v);
        }

        void _return(const ExpressionPtr& expression = nullptr) {
            std::shared_ptr<Return> ret = std::make_shared<Return>();
            ret->expr = expression;
            expressions.push_back(ret);
        }

        ExpressionPtr var(const std::string& name) {
            return variables[name];
        }
    };

    struct Function : Primary {
        Body body;
        ExpressionPtr funcptr;

        void construct(gvmc::Builder& builder) override {
            builder.label(funcptr->val.primitive());
            auto bomb = builder.prologue();
            body.construct(builder);

            auto stack = builder.bi.mem_offset + 16;
            stack += 16 - (stack % 16);

            bomb.get().b = builder.num(stack);
            builder.epilogue(builder.num(0));
        }
    };

    struct FunctionExpr : Expression {
        std::shared_ptr<Function> function;

        bool isLvalue() override {
            return true;
        }

        void _construct(gvmc::Builder& builder) override {}
    };

    struct VarDeclarePrimary : Primary {
        std::shared_ptr<VarDeclare> var;

        void construct(gvmc::Builder& builder) override {
            var->construct(builder);
        }
    };
}