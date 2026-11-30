// istream_iterator 必须由流对象构造；标量参数不应匹配任何构造函数。
#include <cxx14/iterator/iterator.hpp>

// NEG-EXPECT: no matching function
int main()
{
	cxx14::istream_iterator<int> it(0); // NEG-LINE: 0 不是 istream
	return 0;
}
