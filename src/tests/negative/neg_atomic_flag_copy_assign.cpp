// C++14 [atomics.flag]：atomic_flag 不可拷贝赋值。
#include <cxx14/atomic/atomic.hpp>

// NEG-EXPECT: private
int main()
{
	cxx14::atomic_flag a;
	cxx14::atomic_flag b;
	b = a; // NEG-LINE: atomic_flag 的拷贝赋值被封印
	return b.test_and_set() ? 0 : 1;
}
