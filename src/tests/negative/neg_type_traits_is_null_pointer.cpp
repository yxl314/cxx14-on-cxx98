// ===========================================================================
// neg_type_traits_is_null_pointer.cpp —— C 类「is_null_pointer」不提供的负向固化
//
// 规格来源：docs/cxx14模拟-01-类型萃取.md §3——C++98 无 nullptr_t，接口恒 false 属误导；原近似实现已删除，改为负向测试固化（C 类）。
// ===========================================================================
// NEG-EXPECT: not a member|no member|no template named|does not name|expected primary-expression

#include <cxx14/type_traits/type_traits.hpp>

int
main()
{
	return cxx14::is_null_pointer<int>::value ? 1 : 0; // NEG-LINE: is_null_pointer 按文档不提供
}
