// 通用 swap 只对类/联合与数组参与重载；标量交换由宿主 std::swap 提供，
// 本库刻意不重载标量以避免二义（契约文件 B 类边界）。
// NEG-EXPECT: no matching function|no match for
#include <cxx14/utility/utility.hpp>

void case_scalar_swap()
{
	int a = 1, b = 2;
	cxx14::swap(a, b); // NEG-LINE
}
