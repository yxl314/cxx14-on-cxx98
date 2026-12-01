// ===========================================================================
// neg_move_tag_implicit_from_lvalue.cpp —— tag 只能由 cxx14::move 显式产生
//
// 规格来源（docs/cxx14兼容说明.md §4.2/§4.4，模拟-02-STL §7 要点 4）：
//   * tag<T> 的构造是 explicit，普通左值不会隐式包装成移动标记；
//   * “忘记写 cxx14::move”必须在编译期失败，而不是悄悄触发移动或静默拷贝。
// 本用例把左值直接 copy-init 成 tag<Buffer>，约束失效则测试失败。
// ===========================================================================
// NEG-EXPECT: no viable conversion|conversion from .* to non-scalar type

#include <cxx14/move/move.hpp>

struct Buffer
{
	int handle;
	Buffer() : handle(0) { }
	Buffer(const Buffer& __o) : handle(__o.handle) { }
};

int main()
{
	Buffer b;
	cxx14::tag<Buffer> t = b; // NEG-LINE: 左值不会隐式变成移动标记
	(void)t;
	return 0;
}
