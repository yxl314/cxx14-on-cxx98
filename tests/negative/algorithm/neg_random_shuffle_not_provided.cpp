/* D 类（docs/cxx14差分-02-STL.md §7）：random_shuffle 在 C++14 弃用、C++17 移除，
 * 本库按 P6 红线**不提供**。本用例证明该名字真的不存在。 */
#include <cxx14/algorithm/algorithm.hpp>

// NEG-EXPECT: is not a member of|no member named

int main()
{
	int a[5] = {1, 2, 3, 4, 5};
	cxx14::random_shuffle(a, a + 5); // NEG-LINE: random_shuffle 显式不提供
	return 0;
}
