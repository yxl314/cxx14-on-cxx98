// 伞头契约：std::apply 是 C++17 接口（[tuple.apply]），GCC 6.4 C++14 也没有；
// 伞头不得导出 cxx14::apply（tuple 契约登记为 D 类）。
// NEG-EXPECT: no member named|is not a member|has not been declared
#include <cxx14/cxx14.hpp>

void case_cxx17_apply()
{
	(void)&cxx14::apply; // NEG-LINE
}
