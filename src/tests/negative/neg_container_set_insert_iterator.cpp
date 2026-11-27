// C++14 [associative.reqmts]：set::insert 的实参必须是 value_type
// （或 hint+value），而不是迭代器本身；不存在的形参应被拒绝。
#include <cxx14/container/container.hpp>

// NEG-EXPECT: no matching (member )?function
int main()
{
	cxx14::set<int> s;
	s.insert(s.begin()); // NEG-LINE: 迭代器不是 value_type，无此重载
	return 0;
}
