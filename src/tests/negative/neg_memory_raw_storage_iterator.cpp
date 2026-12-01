// ===========================================================================
// neg_memory_raw_storage_iterator.cpp —— raw_storage_iterator 属 D 类（不提供）
//
// 规格来源：docs/cxx14差分-03-智能指针.md §4 / docs/cxx14模拟-03-智能指针.md §4
//   `raw_storage_iterator` C++17 废弃 → D 类不模拟。
// 本库不提供未初始化存储输出迭代器；对 `cxx14::raw_storage_iterator` 的引用
// 必须编译失败（宿主 `::std::raw_storage_iterator` 与 cxx14 无关）。
// ===========================================================================
// NEG-EXPECT: is not a member|no member named

#include <cxx14/memory/memory.hpp>

int main()
{
	cxx14::raw_storage_iterator<int*, int> it; // NEG-LINE: raw_storage_iterator 不提供
	(void)it;
	return 0;
}
