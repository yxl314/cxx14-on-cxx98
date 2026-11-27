// ===========================================================================
// neg_move_const_object.cpp —— 对 const 对象显式移动，必须无法到达移动入口
//
// 规格来源（参考项目 Docs/移动语义.md 表 6.3 / 7.2）：
//   * const 对象不满足「被移动对象允许被搬空」的前提，所以 tag<T> 的构造
//     拒绝 const T&；
//   * C++11 std::move(const T&) 返回 const T&&，绑定到 T&& 形参失败——同样是
//     在消费点失败。本库的失败面与之一致：
//         sink(cxx14::move(cb))  // cb 为 const Buffer&
//     必须在编译期被拒绝（无论错误出在 move 入口还是 sink 形参）。
// ===========================================================================
// NEG-EXPECT: invalid initialization of reference|no matching function for call to 'move|cannot convert

#include <cxx14/move/move.hpp>

struct Buffer
{
	int handle;
};

void sink(const cxx14::tag<Buffer>&);

int main()
{
	Buffer b;
	b.handle = 1;
	const Buffer& cb = b;
	sink(cxx14::move(cb)); // NEG-LINE: const 对象不可被移动
	return 0;
}
