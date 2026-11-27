// C++17 insert_or_assign 不在本库 C++14 公开面中（文档明确不实现）。
#include <cxx14/container/container.hpp>

// NEG-EXPECT: has no member named .insert_or_assign|no member named .insert_or_assign
int main()
{
	cxx14::map<int, int> m;
	m.insert_or_assign(1, 2); // NEG-LINE: C++17 接口未实现
	return 0;
}
