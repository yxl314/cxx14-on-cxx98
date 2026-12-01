// ===========================================================================
// neg_move_tag_bind_to_ref.cpp —— tag<T> 不能隐式转换回 T&
//
// 规格来源（docs/cxx14兼容说明.md §4.2 要点 / 模拟-02-STL §4）：
//   * tag<T> 只是“一条完整表达式内”的右值借用凭证，不提供到 T& 的隐式转换；
//   * 否则 cxx14::move(x) 可以被当作普通左值使用，移动标记被静默丢掉，
//     调用方会误以为发生了移动（应显式写 cxx14::move 的消费端）。
// 本用例把 move() 的结果直接绑定到非 const 左值引用，必须编译失败。
// ===========================================================================
// NEG-EXPECT: cannot bind|invalid initialization of non-const reference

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
	Buffer& r = cxx14::move(b); // NEG-LINE: tag 不隐式转回 T&
	(void)r;
	return 0;
}
