// C++14 透明查找的 SFINAE 边界（set 侧）：非透明比较器的 set<int> 用
// const char* 查找必须编译失败（成员模板被 enable_if 移除）。
#include <cxx14/container/container.hpp>

// NEG-EXPECT: no matching function|no matching|invalid conversion|conversion from
int main()
{
	cxx14::set<int> s;
	s.insert(1);
	s.count("one"); // NEG-LINE: 非透明比较器下异构实参不得参与查找
	return 0;
}
