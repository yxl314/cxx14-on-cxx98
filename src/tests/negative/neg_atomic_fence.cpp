// 公开栅栏 API 删除的负向固化（docs/cxx14差分-04-并发套件.md §6：C 类不提供）。
//
// `atomic_thread_fence` / `atomic_signal_fence` 不再公开——单一 seq_cst
// 下每个原子操作本身已含全屏障，单独的栅栏无独立语义、且无外部消费者。
// 本用例证明 `atomic_thread_fence` 不在 cxx14 命名空间。
#include <cxx14/atomic/atomic.hpp>

// NEG-EXPECT: not a member of|not declared in this scope|has not been declared
int main()
{
	cxx14::atomic_thread_fence(); // NEG-LINE: T1 已删除公开栅栏接口
	return 0;
}
