#include "expressions.cpp"

namespace gvm {
    const Type Char  = {false, Type::PrimitiveT{Primitive::Char, false, false}};
    const Type Short = {false, Type::PrimitiveT{Primitive::Short, false, false}};
    const Type Int   = {false, Type::PrimitiveT{Primitive::Int, false, false}};
    const Type Int64 = {false, Type::PrimitiveT{Primitive::Long, false, false}};

    const Type Byte  = {false, Type::PrimitiveT{Primitive::Char, true, false}};
    const Type Word  = {false, Type::PrimitiveT{Primitive::Short, true, false}};
    const Type Dword = {false, Type::PrimitiveT{Primitive::Int, true, false}};
    const Type Qword = {false, Type::PrimitiveT{Primitive::Long, true, false}};

}