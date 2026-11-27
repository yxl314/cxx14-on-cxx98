// C++14 [atomics.types.generic]：atomic 不可拷贝赋值。
// GCC 6.4 原文：atomic& operator=(const atomic&) = delete;（含 volatile 形参）
#include <cxx14/atomic/atomic.hpp>

// NEG-EXPECT: private
int main()
{
	cxx14::atomic<int> a(1);
	cxx14::atomic<int> b(2);
	b = a; // NEG-LINE: atomic 的拷贝赋值被封印
	return b.load();
}
