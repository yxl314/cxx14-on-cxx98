// emplace 族变参上限 0~8（B 类边界）：unordered_map 的 9 元 emplace 必须编译失败
// （第 9 个实参无对应定长重载；GCC 原文 variadic 版同样不接受）。
#include <cxx14/container/container.hpp>

// NEG-EXPECT: no matching function|no matching|too many arguments
int main()
{
	cxx14::unordered_map<int, int> m;
	m.emplace(1, 2, 3, 4, 5, 6, 7, 8, 9); // NEG-LINE: 超出 0~8 元上限
	return 0;
}
