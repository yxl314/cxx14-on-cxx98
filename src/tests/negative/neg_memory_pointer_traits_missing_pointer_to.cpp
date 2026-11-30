// ===========================================================================
// neg_memory_pointer_traits_missing_pointer_to.cpp
//
// GCC 6.4 bits/ptr_traits.h 的 pointer_traits::pointer_to 要求指针类提供
// 静态 member pointer_to（内建指针偏特化除外）。缺失时应编译失败。
// ===========================================================================
// NEG-EXPECT: no member named .pointer_to.|.pointer_to. is not a member|has no member named
#include <cxx14/memory/memory.hpp>
struct no_pointer_to
{
	typedef int element_type;
};
int main()
{
	no_pointer_to p;
	int x = 0;
	cxx14::pointer_traits<no_pointer_to>::pointer_to(x); // NEG-LINE
	(void)p;
	return 0;
}
