/* C 类（C++17 新增）：for_each_n 超出 C++14 目标范围，本库不提供。 */
#include <cxx14/algorithm/algorithm.hpp>

// NEG-EXPECT: is not a member of|no member named

struct F
{
	void operator()(int) const {}
};

int main()
{
	int a[3] = {1, 2, 3};
	F f;
	cxx14::for_each_n(a, 3, f); // NEG-LINE: for_each_n 为 C++17 名字，未提供
	return 0;
}
