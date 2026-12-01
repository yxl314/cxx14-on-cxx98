// unordered_multimap 没有 operator[]/at：C++14 [unord.multimap] 不提供元素访问
// （等价键可重复，无法定义唯一取值语义）。这是刻意保留的接口边界。
#include <cxx14/container/container.hpp>

// NEG-EXPECT: no match for .*operator\[\]|no match for 'operator\[\]'
int main()
{
	cxx14::unordered_multimap<int, int> m;
	m[1] = 2; // NEG-LINE: unordered_multimap 无 operator[]
	return 0;
}
