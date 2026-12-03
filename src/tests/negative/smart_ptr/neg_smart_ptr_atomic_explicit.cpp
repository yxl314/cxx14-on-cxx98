// ===========================================================================
// neg_smart_ptr_atomic_explicit.cpp —— 不提供 *_explicit（显式内存序）函数面
//
// 规格来源：docs/cxx14差分-04-并发套件.md §1.7
//   shared_ptr 的原子面只有非 explicit 版本：
//     atomic_load / atomic_store / atomic_exchange /
//     atomic_compare_exchange_weak / atomic_compare_exchange_strong
//   全部 `*_explicit` 版本已随 memory_order 类型一起删除，任何调用都必须编译
//   失败（不存在同名自由函数，也不存在接受 order 实参的重载）。
// ===========================================================================
// NEG-EXPECT: is not a member|no member named|no matching function

#include <cxx14/smart_ptr/smart_ptr.hpp>

int main()
{
	cxx14::shared_ptr<int> p(new int(1));
	// 旧 C++11/14 用法：atomic_load_explicit(p, seq_cst)——单序政策下不存在
	cxx14::shared_ptr<int> q =
		cxx14::atomic_load_explicit(&p, 0); // NEG-LINE: *_explicit 面已删除
	(void)q;
	return 0;
}
