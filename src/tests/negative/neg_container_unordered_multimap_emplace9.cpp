// emplace 族变参上限 0~8（B 类边界）：unordered_multimap 的 9 个实参
// （key + 8 个 mapped 构造实参）必须编译失败（第 9 个实参无对应定长重载）。
#include <cxx14/container/container.hpp>

// NEG-EXPECT: no matching function|no matching|too many arguments
int main()
{
	cxx14::unordered_multimap<int, int> m;
	m.emplace(1, 2, 3, 4, 5, 6, 7, 8, 9); // NEG-LINE: 超出 0~8 元上限
	return 0;
}
