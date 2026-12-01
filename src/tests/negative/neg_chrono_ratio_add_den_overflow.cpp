// C++14 [ratio]：ratio_add 的结果分母必须可由 intmax_t 表示（GCC 6.4 原文
// static_assert "overflow in addition" 的 __d_final 检查）。
// 1/max + 1/(max-1) 的精确分母是 max*(max-1) > intmax_t，必须编译失败；
// 分子 2*max-1 同样超宽，任一断言触发都算正确拒绝（正则匹配 __ratio_assert_no_overflow）。
#include <cxx14/chrono/chrono.hpp>

namespace
{
const cxx14::intmax_t k_max = cxx14::intmax_t(cxx14::uint64_t(-1) >> 1);
const cxx14::intmax_t k_near_max = k_max - 1;
}

// NEG-EXPECT: (incomplete type|undefined template).*__ratio_assert_no_overflow
int main()
{
	typedef cxx14::ratio_add<cxx14::ratio<1, k_max>,
				 cxx14::ratio<1, k_near_max> > bad_t; // NEG-LINE
	bad_t b;
	(void)b;
	return 0;
}
