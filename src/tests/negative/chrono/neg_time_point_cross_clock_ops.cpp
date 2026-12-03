// C++14 [time.point.arithmetic] 20.11.6.3：不同 clock 的 time_point 之间
// 没有算术/比较运算符（减/比较只允许同一 Clock）。
#include <cxx14/chrono/chrono.hpp>

// NEG-EXPECT: no match for|no operator|no viable|invalid operands to binary expression
int main()
{
	cxx14::chrono::system_clock::time_point a;
	cxx14::chrono::steady_clock::time_point b; // NEG-LINE
	return (int)(a - b).count();
}
