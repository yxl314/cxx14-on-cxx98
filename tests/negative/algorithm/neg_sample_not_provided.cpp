/* C 类（C++17 新增）：sample 超出 C++14 目标范围，本库不提供。 */
#include <cxx14/algorithm/algorithm.hpp>

// NEG-EXPECT: is not a member of|no member named

int main()
{
	int src[5] = {1, 2, 3, 4, 5};
	int dst[2] = {0, 0};
	int n = cxx14::sample(src, src + 5, dst, dst + 2, src); // NEG-LINE: sample 未提供
	return n;
}
