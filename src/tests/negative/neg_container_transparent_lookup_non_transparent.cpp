// C++14 透明查找的 SFINAE 边界：比较器不带嵌套 `is_transparent` typedef 时，
// find/count/... 的成员模板必须从候选集移除；用「无法隐式转换到 key_type」
// 的异构实参（const char* 查 map<int,int>）必须编译失败（与 C++14 一致）。
#include <cxx14/container/container.hpp>

// NEG-EXPECT: no matching function|invalid conversion|cannot convert
int main()
{
	cxx14::map<int, int> m;
	m.insert(cxx14::make_pair(1, 2));
	m.find("one"); // NEG-LINE: 非透明比较器下异构实参不得参与查找
	return 0;
}
