/* P4 文档化边界（[iterator.traits] 24.4.1）：C++14 DR2408 的 SFINAE-friendly
 * iterator_traits 在 C++98 无法用 alias template 表达，本库按 GCC C++98 回退分支
 * 直接转发五件套 typedef——缺少 pointer/reference 等成员的自定义迭代器在实例化
 * 时是硬错误（C++14 参考实现会 SFINAE 静默）。负向用例锁定该编译期诊断差异。 */
#include <cxx14/iterator/iterator.hpp>
// NEG-EXPECT: no type named|is not a member of|has no member

struct SparseIter
{
	typedef int value_type;
	typedef long difference_type;
};

int main()
{
	typedef cxx14::iterator_traits<SparseIter>::pointer P; // NEG-LINE: 缺 pointer 成员 → 硬错误
	P p = 0;
	(void)p;
	return 0;
}
