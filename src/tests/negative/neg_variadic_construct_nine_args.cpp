// ===========================================================================
// neg_variadic_construct_nine_args.cpp —— construct 的元数上限是 8
//
// 规格来源：cxx14::variadic::construct 只有 0~8 元特化；9 元类型表没有
// 对应特化，主模板是不完整类型，使用处必须编译失败（见 variadic.hpp 已知局限 1）。
// ===========================================================================
// NEG-EXPECT: incomplete type|implicit instantiation of undefined

#include <cxx14/variadic/variadic.hpp>

struct W
{
	W(int, int, int, int, int, int, int, int, int) { }
};

int main()
{
	typedef cxx14::typelist<int, cxx14::typelist<int, cxx14::typelist<int,
		cxx14::typelist<int, cxx14::typelist<int, cxx14::typelist<int,
		cxx14::typelist<int, cxx14::typelist<int, cxx14::typelist<int,
		cxx14::null_type> > > > > > > > > nine_args;
	W *p = cxx14::variadic::construct<W, nine_args>::apply(
		1, 2, 3, 4, 5, 6, 7, 8, 9); // NEG-LINE: 超出 8 元上限
	(void)p;
	return 0;
}
