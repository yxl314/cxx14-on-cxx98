// 去 volatile 政策的负向固化（docs/cxx14差分-04-并发套件.md §6/§8：volatile 操作 D 类）。
//
// 本库删除了并发/原子层全部 volatile 成员函数与 volatile 形参：原子对象
// 不再支持 `volatile atomic<T>` 使用（volatile 会抑制编译器优化且不提供任何
// 同步语义；本库以 seq_cst 单一强序替代）。本用例证明对 volatile 原子对象调用
// 成员必须编译失败（GCC: "discards qualifiers"）。
#include <cxx14/atomic/atomic.hpp>

// NEG-EXPECT: discards qualifiers|not viable|no matching (member )?function
int main()
{
	volatile cxx14::atomic<int> a(0);
	a.store(1); // NEG-LINE: volatile 原子对象没有可调用的 store（无 volatile 限定）
	return 0;
}
