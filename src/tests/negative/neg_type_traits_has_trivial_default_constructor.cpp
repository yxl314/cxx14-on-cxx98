// ===========================================================================
// neg_type_traits_has_trivial_default_constructor.cpp —— D 类「has_trivial_default_constructor」不提供的负向固化
//
// 规格来源：docs/cxx14差分-01-类型萃取.md §7——has_trivial_* 族在 C++17 废弃（P6 废弃不模拟）；本库不提供，trivial 判定用 C++11 接口 is_trivially_default_constructible（B 类）。
// ===========================================================================
// NEG-EXPECT: not a member|no member|no template named|does not name|expected primary-expression

#include <cxx14/type_traits/type_traits.hpp>

int
main()
{
	return cxx14::has_trivial_default_constructor<int>::value ? 1 : 0; // NEG-LINE: has_trivial_default_constructor 按文档不提供
}
