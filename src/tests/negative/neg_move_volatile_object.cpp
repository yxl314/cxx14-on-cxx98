// ===========================================================================
// neg_move_volatile_object.cpp —— volatile 对象不可被移动：必须在 move()
// 调用点编译失败。
//
// 规格来源：《参考移动模块分析.md》D.1 #14（我们有意的更严约束：const /
// volatile 左值都不提供 move 重载，失败面在 move 调用点而不是消费点）。
// C++11 的 std::move(volatile T&) 是合法表达式（返回 volatile T&&），但消费它
// 需要“能从 volatile 构造”的路径；本库选择更早拒绝：volatile 对象的内容
// 不允许被搬走，与 const 同待遇。
// ===========================================================================
// NEG-EXPECT: no matching function for call to .move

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
	volatile Buffer& vb = b;
	sink(cxx14::move(vb)); // NEG-LINE: volatile 对象不可被移动
	return 0;
}
