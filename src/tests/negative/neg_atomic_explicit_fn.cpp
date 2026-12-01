// `*_explicit` 家族删除的负向固化（docs/cxx14差分-04-并发套件.md §6：C 类不提供）。
//
// 所有操作只有默认（seq_cst）形态，因此 GCC/C++11 的 `_explicit` 自由
// 函数家族整体删除（不保留转发壳）。本用例证明 `atomic_load_explicit` 不存在。
#include <cxx14/atomic/atomic.hpp>

// NEG-EXPECT: not a member of|not declared in this scope|has not been declared
int main()
{
	cxx14::atomic<int> a(0);
	cxx14::atomic_load_explicit(&a); // NEG-LINE: T1 已删除 *_explicit 家族
	return 0;
}
