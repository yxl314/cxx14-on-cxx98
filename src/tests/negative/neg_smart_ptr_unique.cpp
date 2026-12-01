// ===========================================================================
// neg_smart_ptr_unique.cpp —— shared_ptr::unique() 属 D 类（不提供）
//
// 规格来源：docs/cxx14差分-03-智能指针.md §4 / docs/cxx14模拟-03-智能指针.md §4
//   `shared_ptr::unique()` C++17 废弃 / C++20 移除 → D 类不模拟。
// C++11/14 的 shared_ptr 虽有 unique()，但项目按「D 类不提供废弃/移除接口」
// 政策删除该成员；判「是否唯一持有」写 use_count() == 1。对 unique() 的任何
// 调用必须编译失败。
//
// 实现位置：src/include/cxx14/smart_ptr/shared_ptr_base.hpp 的
// __shared_ptr 成员区已删除该成员并留 D 类删除说明。
// ===========================================================================
// NEG-EXPECT: no member named|has no member|is not a member

#include <cxx14/smart_ptr/smart_ptr.hpp>

int main()
{
	cxx14::shared_ptr<int> p(new int(1));
	bool u = p.unique(); // NEG-LINE: shared_ptr::unique() 不提供
	(void)u;
	(void)p;
	return 0;
}
