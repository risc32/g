#include <memory>

#include "../gvm.cpp"
#include "basic.cpp"

namespace gvm {
    struct VarDeclare : Expression {
        bool isLvalue() override {
            return true;
        }

        ExpressionPtr _default;
        std::string name;
        bool global = false;

    protected:
        void _construct(gvmc::Builder& builder) override {
            auto i = expr::Instance{};
            i.type = type;
            i.global = global;
            i.construct(builder);
            val = i.val;

            if (global) {
                if (!_default) return;
                if (_default->type != type) throw TypesMustBeEqualsException();

                if (auto p = dynamic_cast<expr::Instance*>(_default.get())) {
                    p->need = false;
                }
                _default->construct(builder);
                for (int i = 0; i < _default->val.values.size(); ++i) {
                    if (dynamic_cast<gvmc::ll::GlobalValue*>(_default->val.values[i].get())) {
                        val.values[i] = _default->val.values[i];
                    }
                }
                return;
            }



            if (_default) {
                _default->construct(builder);
                auto a = expr::Assign{};
                a.a = std::make_shared<VarDeclare>(*this);
                a.b = _default;
                a.construct(builder);
            }
        }
    };
}
