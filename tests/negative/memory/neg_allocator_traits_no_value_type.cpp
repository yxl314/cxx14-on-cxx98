// A 类约束（[allocator.requirements]）：allocator_traits<A> 要求 A::value_type；
// 缺失时必须硬错，不得静默回退到错误类型。
// NEG-EXPECT: no type named .value_type.|has no member named .value_type.
#include <cxx14/memory/memory.hpp>

struct NoValueTypeAlloc
{
};

typedef cxx14::allocator_traits<NoValueTypeAlloc>::value_type bad_value_type; // NEG-LINE
