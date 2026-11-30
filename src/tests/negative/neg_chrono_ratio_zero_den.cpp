// C++14 [ratio]：ratio<Num, Den> 要求 Den != 0（GCC 6.4 原文 static_assert
// "denominator cannot be zero"）。C++98 用未定义的断言模板特化表达。
#include <cxx14/chrono/chrono.hpp>

// NEG-EXPECT: incomplete type.*__ratio_assert_denominator_nonzero
int main()
{
	cxx14::ratio<1, 0> r; // NEG-LINE: 分母为 0 必须编译失败
	(void)r;
	return 0;
}
