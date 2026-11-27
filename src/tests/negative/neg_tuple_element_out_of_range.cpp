// ===========================================================================
// neg_tuple_element_out_of_range.cpp —— tuple_element 下标必须落在 [0, N) 内
//
// 规格来源：cxx14::tuple_element<I, TL> 只在 0 <= I < tuple_size<TL> 上有
// 定义；越界没有匹配特化，必须编译失败（而不是静默给 void）。
// ===========================================================================
// NEG-EXPECT: incomplete type|undefined template

#include <cxx14/variadic/variadic.hpp>

int main()
{
	typedef cxx14::typelist<int, cxx14::null_type> one;
	cxx14::tuple_element<2, one>::type *p = 0; // NEG-LINE: 下标越界
	(void)p;
	return 0;
}
