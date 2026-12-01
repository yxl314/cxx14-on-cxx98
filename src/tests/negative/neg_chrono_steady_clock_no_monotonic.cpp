// C++14 [time.clock.steady]：steady_clock 的语义前提是"单调、不倒退"。
// 本库的 C 类判定（docs/cxx14模拟-05-时间.md）：无单调时钟源的平台**不提供**
// steady_clock，而不是退化成墙钟再谎称 is_steady == true。
//
// 本用例在源码内把特性宏显式覆盖成 0，在任意平台上复现"无单调时钟源"的降级
// 路径：此时 steady_clock 类型必须不存在（同 CXX14_HAS_ITANIUM_EH 的覆盖约定，
// 头注释"已知边界"有说明）。
#define CXX14_CHRONO_HAS_STEADY_CLOCK 0
#include <cxx14/chrono/chrono.hpp>

// NEG-EXPECT: steady_clock.*has not been declared|no member named 'steady_clock'
int main()
{
	cxx14::chrono::steady_clock::now(); // NEG-LINE
	return 0;
}
