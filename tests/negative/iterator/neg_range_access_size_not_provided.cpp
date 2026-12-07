/* C 类（C++17 [iterator.range]）：非成员 size/empty/data 超出 C++14 目标范围，
 * 本库不提供。本用例证明 cxx14::size 名字不存在（负向：真的没有）。 */
#include <cxx14/iterator/iterator.hpp>
#include <vector>
// NEG-EXPECT: is not a member of|no member named|has not been declared

int main()
{
	std::vector<int> v(3, 1);
	return (int)cxx14::size(v); // NEG-LINE: C++17 非成员 size 未提供
}
