// R03（A/B 类·设计边界）：cxx14::atomic 是单一 seq_cst 政策：无 memory_order 枚举、
// 无 order 形参、无 atomic_thread_fence/atomic_signal_fence。CQ 的 288 个 order 实参
// 在移植中全部删除；9 处栅栏改走 cxx14::atomic_contract::atomic_ref_fence_acq_rel()。
// 编译：g++ -std=c++11 -I<worktree>/include -fsyntax-only r03_atomic_no_memory_order.cpp
#include <cxx14/cxx14.hpp>
int main() {
	cxx14::atomic<int> a;
	a.store(1, cxx14::memory_order_relaxed);   // EXPECTED: no memory_order in cxx14
	int v = a.load(cxx14::memory_order_acquire); // EXPECTED: no order-parameter overload
	cxx14::atomic_thread_fence(cxx14::memory_order_seq_cst); // EXPECTED: not provided
	return v;
}
