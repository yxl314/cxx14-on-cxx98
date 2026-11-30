// tuple 元数上限：C++98 定长实现支持 0~8 元；9 元超过上限必须编译失败
// （docs/tuple_utility_对齐.md 记录的文档化边界）。
#include <cxx14/tuple/tuple.hpp>

int main()
{
	// NEG-EXPECT: wrong number of template arguments|too many template arguments
	cxx14::tuple<int, int, int, int, int, int, int, int, int> t; // NEG-LINE
	(void)t;
	return 0;
}
