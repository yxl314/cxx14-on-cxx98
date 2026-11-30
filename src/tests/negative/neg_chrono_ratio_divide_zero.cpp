// C++14 [ratio]：ratio_divide<R1, R2> 要求 R2 != 0（GCC 6.4 原文
// static_assert "division by 0"）。
#include <cxx14/chrono/chrono.hpp>

// NEG-EXPECT: incomplete type.*__ratio_assert_divisor_nonzero
int main()
{
	typedef cxx14::ratio_divide<cxx14::ratio<1, 2>,
				    cxx14::ratio<0, 1> > bad_t; // NEG-LINE
	bad_t b;
	(void)b;
	return 0;
}
