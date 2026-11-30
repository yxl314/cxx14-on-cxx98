// ===========================================================================
// neg_memory_allocator_traits_missing_allocate.cpp
//
// allocator_traits::allocate 必须转发到 allocator 的 allocate(n)；分配器
// 没有 allocate 时应编译失败（GCC 6.4 alloc_traits.h 语义：直接调用
// a.allocate(n)）。本用例钉死该诊断。
// ===========================================================================
// NEG-EXPECT: no member named .allocate.|has no member named
#include <cxx14/memory/memory.hpp>
#include <cstddef>
struct value_only_allocator
{
	typedef int value_type;
};
int main()
{
	value_only_allocator a;
	int* p = cxx14::allocator_traits<value_only_allocator>::allocate(a, 1); // NEG-LINE
	(void)p;
	return 0;
}
