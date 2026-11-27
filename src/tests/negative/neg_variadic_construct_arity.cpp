// ===========================================================================
// neg_variadic_construct_arity.cpp —— construct 的实参个数必须与类型表元数
// 严格一致
//
// 规格来源：cxx14::variadic::construct<T, typelist<...> > 按类型表元数选中
// 0~8 元特化；实参个数不匹配时没有可调用的 apply，必须编译失败。
// ===========================================================================
// NEG-EXPECT: no matching function|too many arguments

#include <cxx14/variadic/variadic.hpp>

struct Widget
{
	Widget(int, int) { }
};

int main()
{
	typedef cxx14::typelist<int, cxx14::null_type> one_arg;
	Widget *p = cxx14::variadic::construct<Widget, one_arg>::apply(1, 2); // NEG-LINE
	(void)p;
	return 0;
}
