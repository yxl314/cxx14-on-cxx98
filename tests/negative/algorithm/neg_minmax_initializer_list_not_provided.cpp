/* C 类（C++11 新增 initializer_list 重载）：min/max/minmax 的花括号实参形态
 * 需要 initializer_list（C++98 不可书写/模拟），本库只提供两值版本。
 * 证明三值/initializer_list 形态的名字不存在（不是"提供但语义错误"）。 */
#include <cxx14/algorithm/algorithm.hpp>

// NEG-EXPECT: cannot be used as a function|no matching function|no match for|called object type.*is not a function|is not a function or function pointer

int main()
{
	int a = 1, b = 2, c = 3;
	int v = cxx14::min(a, b, c); // NEG-LINE: initializer_list/三值 min 形态未提供
	(void)cxx14::max(a, b, c);
	(void)cxx14::minmax(a, b, c);
	return v;
}
