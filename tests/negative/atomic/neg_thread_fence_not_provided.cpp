// ===========================================================================
// neg_thread_fence_not_provided.cpp —— atomic_thread_fence 不提供
//
// C 类：无 memory_order 模型，也就没有 [atomics.fences] 的独立栅栏接口；
// 原子操作自身即 seq_cst 全栅栏。需要栅栏语义时使用原子 RMW 操作。
// ===========================================================================
// NEG-EXPECT: not declared|not a member|no member named|undeclared identifier

#include <cxx14/atomic/atomic.hpp>

int main()
{
	cxx14::atomic_thread_fence(); // NEG-LINE: 无独立栅栏接口（C 类）
	return 0;
}
