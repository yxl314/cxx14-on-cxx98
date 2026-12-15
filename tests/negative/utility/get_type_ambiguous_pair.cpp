// 按类型 get(pair)：T 在 pair 中出现两次时两个重载都匹配 → 必须二义失败
// （C++14 [pair.astuple]/4-7；std::get<int>(pair<int,int>) 同为编译期错误）。
// NEG-EXPECT: ambiguous|no matching (function|constructor)|no match for
#include <cxx14/utility/utility.hpp>

void case_get_type_ambiguous()
{
	cxx14::pair<int, int> p(1, 2);
	(void)cxx14::get<int>(p); // NEG-LINE
}
