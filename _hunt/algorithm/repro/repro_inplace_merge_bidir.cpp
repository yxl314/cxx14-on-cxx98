/* P? 最小复现：cxx14::inplace_merge 对双向迭代器（如 std::list）无法编译。
 * 预期（C++14 [alg.merge]）：inplace_merge 要求 BidirectionalIterator，std::list 合法。
 * 实际：模板实例化到 __move_merge_backward 时使用 `__last - 1`（随机访问运算），
 *       双向迭代器无 operator-(int) → 编译错误。 */
#include <list>
#include <cstdio>
#include <cxx14/algorithm/algorithm.hpp>

int main()
{
	std::list<int> l;
	l.push_back(3); l.push_back(1); l.push_back(2); l.push_back(0);
	std::list<int>::iterator mid = l.begin();
	++mid; ++mid;
	/* 两半分别有序：手工作出 [0,1] + [2,3] 形态 */
	l.clear();
	l.push_back(0); l.push_back(1); l.push_back(2); l.push_back(3);
	mid = l.begin(); ++mid; ++mid;
	cxx14::inplace_merge(l.begin(), mid, l.end());
	for (std::list<int>::iterator it = l.begin(); it != l.end(); ++it)
		std::printf("%d ", *it);
	std::printf("\n");
	return 0;
}
