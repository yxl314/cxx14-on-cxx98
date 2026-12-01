// ===========================================================================
// neg_type_traits_disjunction.cpp —— C++17「disjunction」不提供的负向固化
//
// 规格来源：docs/cxx14差分-01-类型萃取.md §1 口径（C++17 及以后排除）——disjunction 是 C++17 接口，且 C++98 无法实现其短路实例化语义，2026-12 合规清理删除。
// ===========================================================================
// NEG-EXPECT: not a member|no member|no template named|does not name|expected primary-expression

#include <cxx14/type_traits/type_traits.hpp>

int
main()
{
	return cxx14::disjunction<int>::value ? 1 : 0; // NEG-LINE: disjunction 按文档不提供
}
