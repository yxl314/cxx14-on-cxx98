// ===========================================================================
// neg_container_list_emplace9.cpp —— emplace 只有 0~8 元定长重载
//
// C++98 无可变参数模板，emplace/emplace_back 采用 0~8 元定长重载；9 个实参
// 必须无匹配，而不是悄悄退化成别的调用。
// ===========================================================================
// NEG-EXPECT: no matching function|candidate

#include <cxx14/container/container.hpp>

struct Big
{
	Big(int, int, int, int, int, int, int, int, int) { }
};

int main()
{
	cxx14::list<Big> l;
	l.emplace_back(1, 2, 3, 4, 5, 6, 7, 8, 9); // NEG-LINE: 9 元 emplace 无重载
	return 0;
}
