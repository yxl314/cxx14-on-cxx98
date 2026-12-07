// 分段构造 pair(piecewise_construct_t, tuple<...>, tuple<...>) 需要变参模板与
// tuple 解包；C++98 口径下不提供（docs/cxx14兼容说明.md 记录的 C 类边界），
// 构造入口必须不存在而不是静默接受。
// NEG-EXPECT: no matching (function|constructor)|no match for
#include <cxx14/tuple/tuple.hpp>
#include <cxx14/utility/utility.hpp>

void case_piecewise()
{
	cxx14::pair<int, int> p(cxx14::piecewise_construct,
	                        cxx14::tuple<int>(1),
	                        cxx14::tuple<int>(2)); // NEG-LINE
	(void)p;
}
