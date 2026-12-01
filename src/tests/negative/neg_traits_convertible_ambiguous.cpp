// ===========================================================================
// neg_traits_convertible_ambiguous.cpp —— 歧义基类转换是"已记录硬错误边界"
//
// 规格来源：本库 is_convertible 用 `static_cast<D*>(0) -> B*` 探针；歧义基类
// 的指针转换让探针 **硬错误**，而不是像 std 那样返回 false。
// docs/cxx14差分-01-类型萃取.md §5.6 记录此边界；本负向用例把"必须硬错误"钉死，
// 防止将来被改成静默的错误布尔值。
// ===========================================================================
// NEG-EXPECT: ambiguous base|ambiguous conversion

#include <cxx14/type_traits/type_traits.hpp>

struct nb_ambiguous_base
{
};

struct nb_ambiguous_left : nb_ambiguous_base
{
};

struct nb_ambiguous_right : nb_ambiguous_base
{
};

struct nb_ambiguous_derived : nb_ambiguous_left, nb_ambiguous_right
{
};

int main()
{
	// NEG-LINE: 歧义基类指针转换：本库硬错误（文档化边界，非静默 false）
	return cxx14::is_convertible<nb_ambiguous_derived *,
	                             nb_ambiguous_base *>::value
	           ? 1
	           : 0;
}
