// pair 的 tuple 接口只有 0/1 两个下标：get<2> 必须无匹配（[pair.astuple]）。
// NEG-EXPECT: no matching (function|constructor)|no match for
#include <cxx14/utility/utility.hpp>

void case_get2()
{
	cxx14::pair<int, int> p(1, 2);
	(void)cxx14::get<2>(p); // NEG-LINE
}
