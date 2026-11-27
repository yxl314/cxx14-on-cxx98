// multimap 没有 operator[]/at（C++14 [multimap] 不提供元素访问）。
#include <cxx14/container/container.hpp>

// NEG-EXPECT: no match for .*operator\[\]|no match for 'operator\[\]'
int main()
{
	cxx14::multimap<int, int> m;
	m[1] = 2; // NEG-LINE: multimap 无 operator[]
	return 0;
}
