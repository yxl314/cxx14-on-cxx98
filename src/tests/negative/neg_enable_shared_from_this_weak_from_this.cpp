// ===========================================================================
// neg_enable_shared_from_this_weak_from_this.cpp —— weak_from_this 属 C++17，不提供
//
// 规格来源：docs/cxx14兼容说明.md（口径：C++11 计入 C++14；C++17 及以后排除）
//   与 docs/cxx14差分-03-智能指针.md §2.1 的条目说明。
// `enable_shared_from_this::weak_from_this()` 是 C++17 新增成员；本库按 C++14
// 接口面只提供 C++11 的 shared_from_this()，weak_from_this 必须编译失败。
// ===========================================================================
// NEG-EXPECT: no member named|has no member|is not a member

#include <cxx14/smart_ptr/smart_ptr.hpp>

struct Obj : cxx14::enable_shared_from_this<Obj>
{
};

int main()
{
	cxx14::shared_ptr<Obj> p(new Obj);
	cxx14::weak_ptr<Obj> w = p->weak_from_this(); // NEG-LINE: C++17 成员，不提供
	(void)w;
	return 0;
}
