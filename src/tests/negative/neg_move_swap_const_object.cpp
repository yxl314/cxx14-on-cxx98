// ===========================================================================
// neg_move_swap_const_object.cpp —— const 对象不能被 swap
//
// 规格（对齐 C++14 std::swap）：swap 要求实参可写（移动/拷贝赋值目标），
// const 对象不满足。本库的泛型 swap 用 enable_if 把 const/volatile 排除在
// 重载集外，调用点必须报“无匹配函数”，而不是掉进三交换内部报赋值错误。
// （本轮修复点：早期实现会在 swap_dispatch 内部实例化 a = b 时给出难懂的
//  级联错误；现在干净地重载失败，与 std::swap 的 SFINAE 拒绝同形。）
// ===========================================================================
// NEG-EXPECT: no matching function for call to .swap|candidate

#include <cxx14/move/move.hpp>

struct C
{
	int v;
};

int main()
{
	const C a = { 1 };
	const C b = { 2 };
	cxx14::swap(a, b); // NEG-LINE: const 对象不可 swap
	return 0;
}
