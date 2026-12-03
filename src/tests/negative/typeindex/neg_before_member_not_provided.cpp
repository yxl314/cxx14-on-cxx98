/* 负向用例：type_index 不提供 before() 成员（C/D 类：before 属 type_info 且
 * C++11 起弃用、C++20 移除；std::type_index 从未提供 before）
 *
 * 契约：正确写法是 `a < b`（type_index 的 operator< 已委托 type_info::before）。
 * 判据：本 TU 必须编译失败，且 error 诊断命中 NEG-EXPECT（措辞无关正则）。
 */
#include <cxx14/typeindex/typeindex.hpp>

#include <typeinfo>

// NEG-EXPECT: no member named .before.|has no member named .before.
void ti_neg_before_member()
{
	cxx14::type_index a(typeid(int));
	cxx14::type_index b(typeid(double));
	bool result = a.before(b);  // NEG-LINE: type_index 无 before 成员（应使用 operator<）
	(void)result;
}
