// pair<const K,V> 的 const 首元素不可赋值：转换/拷贝赋值必须被约束拒绝
// （C++14 std::pair 的 is_assignable 语义；C++98 移植用条件形参退化实现）。
// NEG-EXPECT: no match for .operator=|no viable overloaded|no matching
#include <cxx14/utility/utility.hpp>

void case_const_assign()
{
	cxx14::pair<const int, int> a(1, 2);
	cxx14::pair<int, int> b(3, 4);
	a = b; // NEG-LINE
}
