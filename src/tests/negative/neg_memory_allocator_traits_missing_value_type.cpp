// ===========================================================================
// neg_memory_allocator_traits_missing_value_type.cpp
//
// GCC 6.4 bits/alloc_traits.h 的 allocator_traits 要求 _Alloc 提供
// value_type（所有标准分配器都提供）；缺失时应在实例化处硬错误，
// 而不是静默回退。本用例钉死该诊断。
// ===========================================================================
// NEG-EXPECT: no type named .value_type.|value_type. in
#include <cxx14/memory/memory.hpp>
struct not_an_allocator { };
int main()
{
	cxx14::allocator_traits<not_an_allocator> t; // NEG-LINE: 缺 value_type
	(void)t;
	return 0;
}
