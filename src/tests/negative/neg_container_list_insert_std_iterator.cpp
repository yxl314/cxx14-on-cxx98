// ===========================================================================
// neg_container_list_insert_std_iterator.cpp —— 不能混用 std 容器迭代器
//
// cxx14::list::insert 只接受本容器的 iterator/const_iterator；把
// std::list<int>::iterator 传进来必须无匹配函数，而不是静默转换。
// ===========================================================================
// NEG-EXPECT: no matching function|candidate

#include <cxx14/container/container.hpp>

#include <list>

int main()
{
	cxx14::list<int> l;
	std::list<int> s;
	std::list<int>::iterator it = s.begin();
	l.insert(it, 1); // NEG-LINE: 混用 std::list 迭代器
	return 0;
}
