// C 类（不提供）：`max(initializer_list)` 需要 initializer_list 语法，
// C++98 无法诚实提供（docs/cxx14模拟-02-STL.md §5）。本用例证明
// `cxx14::max({...})` 不存在；两值形态 max(a, b) 可用。
#include <cxx14/algorithm/algorithm.hpp>

// NEG-EXPECT: no matching function|no match for|expected expression
int main()
{
	return cxx14::max({1, 2}); // NEG-LINE: 无 initializer_list 重载
}
