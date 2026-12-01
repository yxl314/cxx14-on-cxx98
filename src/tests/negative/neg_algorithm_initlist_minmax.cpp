// C 类（不提供）：`minmax(initializer_list)` 需要 initializer_list 语法，
// C++98 无法诚实提供（docs/cxx14模拟-02-STL.md §5）。本用例证明四元
// `cxx14::minmax({...})` 不存在；两值形态 minmax(a, b) 可用。
#include <cxx14/algorithm/algorithm.hpp>

// NEG-EXPECT: no matching function|no match for|expected expression
int main()
{
	cxx14::pair<int, int> p = cxx14::minmax({1, 2}); // NEG-LINE: 无 initializer_list 重载
	return p.first;
}
