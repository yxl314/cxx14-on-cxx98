// ===========================================================================
// neg_smart_ptr_atomic_volatile.cpp —— shared_ptr 原子函数不提供 volatile 重载
//
// 规格来源：docs/cxx14差分-03-智能指针.md §4 / docs/cxx14模拟-03-智能指针.md §4
//   D 类：`shared_ptr` 原子函数的 `volatile` 重载（C++20 废弃形态）不模拟。
// GCC 6.4 的 C++14 面本身只有 `const shared_ptr<T>*` 形参；本库遵循单序政策
// 只提供非 volatile 重载，因此把 `volatile shared_ptr<T>*` 传进原子自由函数
// 必须编译失败（volatile 指针无法转换成 `const shared_ptr<T>*`）。
// ===========================================================================
// NEG-EXPECT: no matching function|invalid conversion|discards qualifiers

#include <cxx14/smart_ptr/smart_ptr.hpp>

int main()
{
	cxx14::shared_ptr<int> p(new int(1));
	volatile cxx14::shared_ptr<int>* vp = &p;
	cxx14::shared_ptr<int> q = cxx14::atomic_load(vp); // NEG-LINE: 无 volatile 重载
	(void)q;
	return 0;
}
