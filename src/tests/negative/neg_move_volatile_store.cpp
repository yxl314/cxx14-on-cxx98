// ===========================================================================
// neg_move_volatile_store.cpp —— volatile 的 move 结果不能存进/构造普通对象
// （no-op 引用，拷贝入口拒绝 volatile 源）
//
// 规格来源：C++14 `std::move(volatile T&)` 返回 `volatile T&&`，无法绑定到
// `const T&` 拷贝构造，也无法绑定到 `T&&` 移动构造 → 消费失败。本库返回
// `volatile T&`，同样无法作为拷贝构造的实参（const T& 不能绑定 volatile）。
// 与 neg_move_volatile_object.cpp 的差别：那一条验“移动入口形参拒绝”，本条
// 验“普通拷贝构造也拒绝”——两条合起来刻画 volatile 结果不可被消费的边界。
// ===========================================================================
// NEG-EXPECT: invalid initialization|binding reference|discards qualifiers|no matching constructor|no matching function|no viable

#include <cxx14/move/move.hpp>

struct Buffer
{
	int handle;
	Buffer() : handle(0) { }
	Buffer(const Buffer& o) : handle(o.handle) { }
};

int main()
{
	Buffer b;
	volatile Buffer& vb = b;
	Buffer d(cxx14::move(vb)); // NEG-LINE: volatile 的 move 结果不能构造普通对象
	(void)d;
	return 0;
}
