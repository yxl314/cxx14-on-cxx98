// C++14 deque::emplace_back 的 C++98 定长实现上限是 8 元（与 variadic 支撑层
// 的 0~8 元契约一致）；9 元实参必须编译失败，不能静默退化。
#include <cxx14/container/container.hpp>

// NEG-EXPECT: no matching function
int main()
{
	cxx14::deque<int> d;
	d.emplace_back(1, 2, 3, 4, 5, 6, 7, 8, 9); // NEG-LINE: emplace_back 最多 8 元
	return 0;
}
