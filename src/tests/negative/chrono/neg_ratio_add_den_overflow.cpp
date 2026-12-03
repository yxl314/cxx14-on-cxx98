// C++14 [ratio.arithmetic] 20.4/3：ratio_add 的最终分母必须可由 intmax_t 表示
// （1/max + 1/(max-1) 的精确分母 max*(max-1) 不可表示 → ill-formed）。
#include <cxx14/chrono/chrono.hpp>

namespace
{
const cxx14::intmax_t k_max = cxx14::intmax_t(cxx14::uint64_t(-1) >> 1);
const cxx14::intmax_t k_near = k_max - 1;
}

// NEG-EXPECT: incomplete type|invalid use of incomplete|implicit instantiation of undefined template
int main()
{
	typedef cxx14::ratio_add<cxx14::ratio<1, k_max>,
				 cxx14::ratio<1, k_near> > bad_t; // NEG-LINE
	bad_t b;
	(void)b;
	return 0;
}
