// ===========================================================================
// neg_traits_base_of_private.cpp —— 私有基类的 is_base_of 是"已记录硬错误边界"
//
// 规格来源：本库用 `static_cast<D*>(0) -> B*` 探针实现 is_base_of；访问控制
// 检查不参与 SFINAE，私有/保护基类会让探针 **硬错误**，而不是像 std 那样
// 返回 true。docs/cxx14差分-01-类型萃取.md §5.6 记录此边界；本负向用例把
// "必须硬错误"钉死，防止将来被改成静默的错误布尔值（那比报错更危险）。
// ===========================================================================
// NEG-EXPECT: inaccessible base|private base class

#include <cxx14/type_traits/type_traits.hpp>

struct nb_private_base
{
};

struct nb_private_derived : private nb_private_base
{
};

int main()
{
	// NEG-LINE: 私有基类：本库硬错误（文档化边界，非静默 false）
	return cxx14::is_base_of<nb_private_base, nb_private_derived>::value
	           ? 1
	           : 0;
}
