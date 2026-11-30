// ===========================================================================
// neg_algorithm_sort_forward.cpp —— sort 需要随机访问迭代器
//
// GCC 6.4 bits/stl_algo.h 的 sort/__introsort_loop/__final_insertion_sort 要求
// 随机访问迭代器（__first + 1、__last - __first、operator<）。双向链表迭代器
// 应在实例化处编译失败；本库 C++98 无 _RequireRandomAccessIter 的 SFINAE
// 约束，错误在内部算术处暴露（诊断措辞与 GCC 不同，验收只钉编译失败）。
// ===========================================================================
// NEG-EXPECT: no match|no operator|invalid operands|no such
#include <cxx14/container/container.hpp>
#include <cxx14/algorithm/algorithm.hpp>
int main()
{
	cxx14::list<int> lst;
	lst.push_back(2);
	lst.push_back(1);
	cxx14::sort(lst.begin(), lst.end()); // NEG-LINE: 双向迭代器不能 sort
	return 0;
}
