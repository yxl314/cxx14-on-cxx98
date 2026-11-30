// C++14 [thread.lock.unique.cons]：unique_lock 不可拷贝（GCC 原文
// `unique_lock(const unique_lock&) = delete;`，C++98 改为私有声明）。
#include <cxx14/concurrency/concurrency.hpp>

// NEG-EXPECT: private|is private|no matching|no viable|cannot convert
int main()
{
	cxx14::mutex __m;
	cxx14::unique_lock<cxx14::mutex> __a(__m);
	cxx14::unique_lock<cxx14::mutex> __b(__a); // NEG-LINE
	(void)__b;
	return 0;
}
