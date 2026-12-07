/* B 类边界（文档“已知局限”）：cxx14::swap 的泛型重载只覆盖类/联合类型；
 * 标量请用 std::swap（智能指针内部的 `using std::swap; swap(指针,指针)` 依赖
 * 这一点，若本重载覆盖标量会与 std::swap 二义）。 */
#include <cxx14/move/move.hpp>
// NEG-EXPECT: no matching function|no match for

int main()
{
	int a = 1;
	int b = 2;
	cxx14::swap(a, b); // NEG-LINE: 标量不在 cxx14::swap 重载面内（用 std::swap）
	return a + b;
}
