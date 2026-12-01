// ===========================================================================
// neg_variadic_construct_ten_args.cpp —— construct 的元数上限是 8（10 元拒绝）
//
// 规格来源（docs/cxx14兼容说明.md §5.2–§5.4）：
//   * cxx14::variadic::construct 只提供 0~8 元偏特化；
//   * 9 元及以上没有特化，主模板是不完整类型，使用处必须编译失败（诚实不可用）；
//   * 全库变参接口上限统一 8，不允许个别接口私扩到 16。
// 现有 neg_variadic_construct_nine_args 覆盖 9 元；本用例把上限之外再推一档到
// 10 元，锁住“第 9、10 元都不会被静默接受”。
// ===========================================================================
// NEG-EXPECT: incomplete type|implicit instantiation of undefined

#include <cxx14/variadic/variadic.hpp>

struct Widget
{
	Widget(int, int, int, int, int, int, int, int, int, int) { }
};

int main()
{
	typedef cxx14::typelist<int, cxx14::typelist<int, cxx14::typelist<int,
		cxx14::typelist<int, cxx14::typelist<int, cxx14::typelist<int,
		cxx14::typelist<int, cxx14::typelist<int, cxx14::typelist<int,
		cxx14::typelist<int, cxx14::null_type> > > > > > > > > > ten_args;
	Widget* p = cxx14::variadic::construct<Widget, ten_args>::apply(
		1, 2, 3, 4, 5, 6, 7, 8, 9, 10); // NEG-LINE: 超出 8 元上限
	(void)p;
	return 0;
}
