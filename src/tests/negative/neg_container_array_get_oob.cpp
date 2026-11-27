// cxx14::get<I>(array<T,N>) 的下标由编译期断言约束（GCC 6.4 用
// static_assert(_Int < _Nm)）。越界下标必须编译失败。
#include <cxx14/container/container.hpp>

// NEG-EXPECT: static_assertion|incomplete type|no matching function
int main()
{
	cxx14::array<int, 3> a = {{1, 2, 3}};
	return cxx14::get<3>(a); // NEG-LINE: 下标 >= _Nm
}
