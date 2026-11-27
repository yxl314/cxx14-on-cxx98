// ===========================================================================
// neg_traits_enable_if_no_type.cpp —— enable_if<false> 不得提供 type
//
// 规格来源：C++14 [meta.trans.other] enable_if：只有 B 为 true 时才有成员
// type；条件不满足时对 type 的引用必须编译失败。这是本库 SFINAE 设施
// （enable_if / conditional 组合）的根基，写反方向会导致大量调用点静默通过。
// ===========================================================================
// NEG-EXPECT: no type named|does not name a type

#include <cxx14/type_traits/type_traits.hpp>

struct must_not_have_type
{
	typedef cxx14::enable_if<false, int>::type type; // NEG-LINE: 条件为假时 type 必须不存在
};

int main()
{
	return 0;
}
