// ===========================================================================
// neg_type_traits_result_of.cpp —— D 类「result_of」不提供的负向固化
//
// 规格来源：docs/cxx14模拟-01-类型萃取.md §4——result_of 在 C++17 废弃/C++20 移除（P6 不模拟）；C++98 亦有 decltype 不可表达问题，本库不提供。
// ===========================================================================
// NEG-EXPECT: not a member|no member|no template named|does not name|expected primary-expression

#include <cxx14/type_traits/type_traits.hpp>

int
main()
{
	return cxx14::result_of<int>::value ? 1 : 0; // NEG-LINE: result_of 按文档不提供
}
