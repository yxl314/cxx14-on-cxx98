// C++14 move_iterator::operator* 返回 value_type&&（类类型为 tag 载体）；
// 非类类型返回 value_type 副本，不能绑定到非 const 左值引用。
#include <cxx14/iterator/iterator.hpp>

// NEG-EXPECT: invalid initialization of non-const reference|cannot bind non-const
int main()
{
	int v = 1;
	cxx14::move_iterator<int*> it(&v);
	int& r = *it; // NEG-LINE: 解引用是值，不能绑定 int&
	(void)r;
	return 0;
}
