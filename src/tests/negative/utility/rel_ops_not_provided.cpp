// std::rel_ops 是 C++20 移除的废弃接口（[function.objects] rel_ops），
// 本库按 D 类“显式不提供”：命名空间不存在，而不是提供半套。
// NEG-EXPECT: has not been declared|is not a member|no member named
#include <cxx14/utility/utility.hpp>

void case_rel_ops()
{
	cxx14::pair<int, int> a(1, 2), b(3, 4);
	(void)cxx14::rel_ops::operator!=(a, b); // NEG-LINE
}
