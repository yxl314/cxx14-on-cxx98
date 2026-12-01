// C++14 [ratio]：ratio_add 的**最终结果**必须可由 intmax_t 表示（GCC 6.4 原文
// static_assert "overflow in addition"）。C++98 用 __big_div 之后的
// __ratio_assert_no_overflow 未定义特化表达。
//
// 注意口径：非负分支的分子用 __big_mul/__big_add 以任意精度计算，只在最终
// num/den 超出 intmax_t 时报错——所以 "max/2 + max/2 = max/1"、"max/1 + (-max/2)
// = max/2" 这类中间量超宽但结果可表示的实例是**合法**的（与 std::ratio 一致，
// 见正向测试 test_ratio_big_arith_boundary）。本用例选真正不可表示的
// max/1 + 1/1 = max+1。
#include <cxx14/chrono/chrono.hpp>

namespace
{
const cxx14::intmax_t k_max = cxx14::intmax_t(cxx14::uint64_t(-1) >> 1);
}

// NEG-EXPECT: (incomplete type|undefined template).*__ratio_assert_no_overflow
int main()
{
	typedef cxx14::ratio_add<cxx14::ratio<k_max, 1>,
				 cxx14::ratio<1, 1> > bad_t; // NEG-LINE
	bad_t b;
	(void)b;
	return 0;
}
