// ===========================================================================
// neg_signal_fence_not_provided.cpp —— atomic_signal_fence 不提供
//
// C 类：同 thread_fence，[atomics.fences] 的 signal fence 不在本库公开面。
// ===========================================================================
// NEG-EXPECT: not declared|not a member|no member named|undeclared identifier

#include <cxx14/atomic/atomic.hpp>

int main()
{
	cxx14::atomic_signal_fence(); // NEG-LINE: 无 signal fence（C 类）
	return 0;
}
