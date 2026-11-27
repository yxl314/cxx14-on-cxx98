// ===========================================================================
// neg_traits_static_assert_false.cpp —— CXX14_STATIC_ASSERT 必须是真门禁
//
// 规格来源：C++14 static_assert 语义。本库的 CXX14_STATIC_ASSERT 用
// detail::static_assertion<true> 提供 type、<false> 故意不完整；条件为假时
// 取 ::type 必须编译失败（不能变成 no-op）。
// ===========================================================================
// NEG-EXPECT: incomplete|undefined template|does not name a type

#include <cxx14/type_traits/type_traits.hpp>

struct must_fail_static_assert
{
	CXX14_STATIC_ASSERT((cxx14::is_same<int, long>::value), neg_traits_assert_); // NEG-LINE: 条件为假必须报错
};

int main()
{
	return 0;
}
