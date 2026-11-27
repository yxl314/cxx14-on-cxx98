// ===========================================================================
// neg_move_swap_const_array.cpp —— const 元素数组不能被 swap
//
// 规格（对齐 C++14 std::swap 的数组重载）：元素为 const 时不满足
// is_swappable，重载被 SFINAE 移除 → 调用点报“无匹配函数”。
// ===========================================================================
// NEG-EXPECT: no matching function for call to .swap|candidate

#include <cxx14/move/move.hpp>

int main()
{
	const int a[2] = { 1, 2 };
	const int b[2] = { 3, 4 };
	cxx14::swap(a, b); // NEG-LINE: const 元素数组不可 swap
	return 0;
}
