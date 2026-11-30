// future<int>::get() 返回 int（C++14 是 int&&→按值），不是左值，不能赋值。
// NEG-EXPECT: lvalue|左值|rvalue|右值
#include <cxx14/concurrency/concurrency.hpp>

int main()
{
	cxx14::promise<int> p;
	cxx14::future<int> f = p.get_future();
	p.set_value(1);
	f.get() = 2; // NEG-LINE: get() 结果不可赋值
	return 0;
}
