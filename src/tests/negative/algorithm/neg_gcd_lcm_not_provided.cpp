/* C 类（C++17 新增 [numeric.ops]）：gcd/lcm 超出 C++14 目标范围，本库不提供。 */
#include <cxx14/algorithm/algorithm.hpp>

// NEG-EXPECT: is not a member of|no member named

int main()
{
	int g = cxx14::gcd(12, 18); // NEG-LINE: gcd 为 C++17 名字，未提供
	return g;
}
