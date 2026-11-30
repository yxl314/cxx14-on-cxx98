// C++14 [thread.mutex.class]：mutex 不可拷贝/不可赋值（GCC 原文
// `mutex(const mutex&) = delete;`，C++98 改为私有声明）。
#include <cxx14/concurrency/concurrency.hpp>

// NEG-EXPECT: private|is private|no matching|no viable|cannot convert
int main()
{
	cxx14::mutex __m;
	cxx14::mutex __m2(__m); // NEG-LINE
	(void)__m2;
	return 0;
}
