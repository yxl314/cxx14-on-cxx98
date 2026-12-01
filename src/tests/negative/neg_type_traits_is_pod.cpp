// ===========================================================================
// neg_type_traits_is_pod.cpp —— D 类「is_pod」不提供的负向固化
//
// 规格来源：docs/cxx14模拟-01-类型萃取.md §4——is_pod 在 C++20 被废弃（P6 废弃不模拟）；本库不提供该名字（内部近似只用编译器内建 __is_pod，不暴露公开名）。
// ===========================================================================
// NEG-EXPECT: not a member|no member|no template named|does not name|expected primary-expression

#include <cxx14/type_traits/type_traits.hpp>

int
main()
{
	return cxx14::is_pod<int>::value ? 1 : 0; // NEG-LINE: is_pod 按文档不提供
}
