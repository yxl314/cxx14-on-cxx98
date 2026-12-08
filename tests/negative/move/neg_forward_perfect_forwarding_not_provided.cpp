/* C 类边界（契约 move#26）：`cxx14::forward<T>` 只提供 tag/rvalue/裸左值三个
 * 受限入口（契约 #19），不提供 C++14 任意 cv/引用组合的完美转发。显式
 * `forward<int&>(x)` 需要引用折叠（const P& 且 P=int&）→ C++98 语言不可表达
 * （forming reference to reference）。本负向用例锁定“任意类型完美转发确实不提供”。 */
#include <cxx14/move/move.hpp>
// NEG-EXPECT: forming reference|form a reference|reference to reference|pointer to a reference|no matching function|no match|invalid

int main()
{
	int x = 1;
	(void)cxx14::forward<int&>(x); // NEG-LINE: 引用折叠形态不可表达
	return 0;
}
