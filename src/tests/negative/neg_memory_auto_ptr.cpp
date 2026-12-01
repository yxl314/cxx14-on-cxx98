// ===========================================================================
// neg_memory_auto_ptr.cpp —— auto_ptr 属 D 类（不提供）
//
// 规格来源：docs/cxx14差分-03-智能指针.md §4 / docs/cxx14模拟-03-智能指针.md §4
//   `auto_ptr` C++11 废弃 / C++17 移除 → D 类不模拟。
// 本库不定义、也不转发 `::std::auto_ptr`；对 `cxx14::auto_ptr` 的任何引用必须
// 编译失败（C++98 标准库的 ::std::auto_ptr 与 cxx14 无关）。
// ===========================================================================
// NEG-EXPECT: is not a member|no member named

#include <cxx14/memory/memory.hpp>

int main()
{
	cxx14::auto_ptr<int> p(new int(1)); // NEG-LINE: auto_ptr 不提供
	(void)p;
	return 0;
}
