// emplace 定长 0~8 元：9 个实参没有匹配重载，必须编译失败。
#include <cxx14/container/container.hpp>

// NEG-EXPECT: no matching (member )?function
int main()
{
	cxx14::map<int, int> m;
	m.emplace(1, 2, 3, 4, 5, 6, 7, 8, 9); // NEG-LINE: 9 元无重载
	return 0;
}
