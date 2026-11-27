// C++14 [atomics.flag]：atomic_flag 不可拷贝构造（GCC 6.4 用 = delete）。
#include <cxx14/atomic/atomic.hpp>

// NEG-EXPECT: private
int main()
{
	cxx14::atomic_flag a;
	cxx14::atomic_flag b(a); // NEG-LINE: atomic_flag 的拷贝构造被封印
	return b.test_and_set() ? 0 : 1;
}
