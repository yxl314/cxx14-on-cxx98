// C++14 [atomics.types.generic]/[atomics.types.operations.req]：atomic 不可拷贝构造。
// GCC 6.4 原文：atomic(const atomic&) = delete;（C++98 用私有未定义声明等价封印）
#include <cxx14/atomic/atomic.hpp>

// NEG-EXPECT: private
int main()
{
	cxx14::atomic<int> a(1);
	cxx14::atomic<int> b(a); // NEG-LINE: atomic 的拷贝构造被封印
	return b.load();
}
