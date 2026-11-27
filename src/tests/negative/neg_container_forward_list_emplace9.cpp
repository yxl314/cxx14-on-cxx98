// ===========================================================================
// neg_container_forward_list_emplace9.cpp —— forward_list emplace 只有 0~8 元
//
// 与 list 相同：forward_list::emplace_after / emplace_front 采用 0~8 元定长
// 重载；9 个实参必须无匹配函数。
// ===========================================================================
// NEG-EXPECT: no matching function|candidate

#include <cxx14/container/container.hpp>

struct Big
{
	Big(int, int, int, int, int, int, int, int, int) { }
};

int main()
{
	cxx14::forward_list<Big> l;
	l.emplace_after(l.before_begin(), 1, 2, 3, 4, 5, 6, 7, 8, 9); // NEG-LINE: 9 元 emplace_after
	return 0;
}
