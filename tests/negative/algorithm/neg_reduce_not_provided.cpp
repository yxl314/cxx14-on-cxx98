/* C 类（C++17 新增 <numeric>）：reduce 超出 C++14 目标范围，本库不提供。 */
#include <cxx14/algorithm/algorithm.hpp>

// NEG-EXPECT: is not a member of|no member named

int main()
{
	int a[3] = {1, 2, 3};
	int r = cxx14::reduce(a, a + 3); // NEG-LINE: reduce 为 C++17 名字，未提供
	return r;
}
