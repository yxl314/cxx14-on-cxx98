// ===========================================================================
// neg_volatile_atomic_store_not_provided.cpp —— volatile 原子操作不提供
//
// D 类：C++20 起 volatile 原子操作被弃用/移除；本库成员函数无 volatile 版本，
// volatile atomic<T> 上调用 store 必须编译失败（防止误用无同步保证的访问）。
// ===========================================================================
// NEG-EXPECT: no matching function|discards.*qualifier|no viable|cannot convert|is not marked const|is not marked volatile

#include <cxx14/atomic/atomic.hpp>

int main()
{
	volatile cxx14::atomic<int> a(0);
	a.store(1); // NEG-LINE: 成员非 volatile（volatile 原子操作不提供）
	return 0;
}
