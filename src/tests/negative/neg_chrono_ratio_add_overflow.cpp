// C++14 [ratio]：ratio_add 的结果必须可由 intmax_t 表示（GCC 6.4 原文
// static_assert "overflow in addition"）。C++98 用 __safe_add 的断言特化表达。
#include <cxx14/chrono/chrono.hpp>

namespace
{
const cxx14::intmax_t k_max = cxx14::intmax_t(cxx14::uint64_t(-1) >> 1);
}

// NEG-EXPECT: incomplete type.*__ratio_assert_no_overflow
int main()
{
	typedef cxx14::ratio_add<cxx14::ratio<k_max, 2>,
				 cxx14::ratio<k_max, 2> > bad_t; // NEG-LINE
	bad_t b;
	(void)b;
	return 0;
}
