// ===========================================================================
// neg_type_traits_is_final.cpp —— C 类「is_final」不提供的负向固化
//
// 规格来源：docs/cxx14模拟-01-类型萃取.md §3——C++98 无 final 语义，无法判定；原“恒 false 近似”已删除（近似即误导），改为负向测试固化（C 类）。
// ===========================================================================
// NEG-EXPECT: not a member|no member|no template named|does not name|expected primary-expression

#include <cxx14/type_traits/type_traits.hpp>

int
main()
{
	return cxx14::is_final<int>::value ? 1 : 0; // NEG-LINE: is_final 按文档不提供
}
