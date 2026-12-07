/* A 类约束（[utility.swap]）：const 对象不可交换。cxx14::swap 的泛型重载用
 * enable_if 排除 const/volatile，与 std::swap 一样“无匹配”拒绝。 */
#include <cxx14/move/move.hpp>
// NEG-EXPECT: no matching function|no match for|cannot bind|discards qualifiers

struct ConstSwapType
{
	int v;
	explicit ConstSwapType(int x) : v(x) {}
	ConstSwapType(const ConstSwapType &o) : v(o.v) {}
};

int main()
{
	const ConstSwapType a(1);
	const ConstSwapType b(2);
	cxx14::swap(a, b); // NEG-LINE: const 对象不参与 swap 重载
	return 0;
}
