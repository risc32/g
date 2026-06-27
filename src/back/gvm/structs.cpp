#pragma once
#include <map>
#include <ranges>
#include <string>
#include <stdexcept>
#include <utility>
#include "asm/builder.cpp"

namespace gvm {
    enum struct Primitive {
        Char,
        Short,
        Int,
        Long,
        Float,
        Double,
        Bool,
        Void,
        Function
    };

    struct Expression;


    struct Type {
        bool isConst{};

        struct PrimitiveT {
            Primitive type;
            bool isUnsigned;
            bool isPointer;
        };

        struct Field {
            const Type* type;
            std::string name;
            std::shared_ptr<Expression> _default;
        };

        std::variant<std::vector<Field>, PrimitiveT> fields;

        [[nodiscard]] bool isPrimitive() const {
            return std::holds_alternative<PrimitiveT>(fields);
        }

        [[nodiscard]] int getsize() const {
            return std::visit([](auto&& arg) -> int {
                using T = std::decay_t<decltype(arg)>;

                if constexpr (std::is_same_v<T, PrimitiveT>) {
                    switch (arg.type) {
                        case Primitive::Char: return 1;
                        case Primitive::Short: return 2;
                        case Primitive::Int: return 4;
                        case Primitive::Long: return 8;
                        case Primitive::Float: return 4;
                        case Primitive::Double: return 8;
                        case Primitive::Bool: return 1;
                        case Primitive::Void: return 0;
                    }
                    throw std::runtime_error("Invalid primitive type");
                } else {
                    int sum = 0;
                    for (const auto& [type, name, _default] : arg) {
                        sum += type->getsize();
                    }
                    return sum;
                }
            }, fields);
        }

        [[nodiscard]] std::vector<Type> getprimitives() const {
            std::vector<Type> res;

            std::visit([&res, this](auto&& arg) {
                using T = std::decay_t<decltype(arg)>;

                if constexpr (std::is_same_v<T, PrimitiveT>) {
                    res.push_back(*this);
                } else {
                    for (const auto& [type, name, _default]  : arg) {
                        auto sub = type->getprimitives();
                        res.insert(res.end(), sub.begin(), sub.end());
                    }
                }
            }, fields);

            return res;
        }
    };
}