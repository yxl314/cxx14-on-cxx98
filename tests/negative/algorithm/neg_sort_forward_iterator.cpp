/* A 类约束违反：sort 要求随机访问迭代器；前向迭代器（std::list）必须被拒绝，
 * 而不是静默编译通过。 */
#include <cxx14/algorithm/algorithm.hpp>
#include <list>

// NEG-EXPECT: no matching function|no match for .operator-|invalid operands

int main()
{
	std::list<int> l(3, 1);
	cxx14::sort(l.begin(), l.end()); // NEG-LINE: sort 要求随机访问迭代器
	return 0;
}
