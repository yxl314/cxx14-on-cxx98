// C++14 [associative.reqmts]：set 的迭代器是常量迭代器（键只读），
// 不允许通过 iterator 改写键（GCC 6.4 用 const_iterator 作 iterator）。
#include <cxx14/container/container.hpp>

// NEG-EXPECT: read-only
int main()
{
	cxx14::set<int> s;
	s.insert(1);
	*s.begin() = 2; // NEG-LINE: set 的键只读，不能通过迭代器改写
	return 0;
}
