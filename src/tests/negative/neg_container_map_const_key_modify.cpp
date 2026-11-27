// map 的 key 是 const（value_type = pair<const Key,T>），迭代器不能改写 key。
#include <cxx14/container/container.hpp>

// NEG-EXPECT: assignment of read-only|read-only member|discards qualifiers
int main()
{
	cxx14::map<int, int> m;
	m.insert(cxx14::pair<const int, int>(1, 2));
	m.begin()->first = 3; // NEG-LINE: key 为 const，不能赋值
	return 0;
}
