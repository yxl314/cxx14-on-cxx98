// ===========================================================================
// neg_type_traits_is_literal_type.cpp —— D 类「is_literal_type」不提供的负向固化
//
// 规格来源：docs/cxx14模拟-01-类型萃取.md §4——is_literal_type 在 C++17 废弃/C++20 移除（P6 不模拟）；本库不提供。
// ===========================================================================
// NEG-EXPECT: not a member|no member|no template named|does not name|expected primary-expression

#include <cxx14/type_traits/type_traits.hpp>

int
main()
{
	return cxx14::is_literal_type<int>::value ? 1 : 0; // NEG-LINE: is_literal_type 按文档不提供
}
