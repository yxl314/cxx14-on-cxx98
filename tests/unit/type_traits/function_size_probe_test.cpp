/* type_traits · 函数形态判定「sizeof 探针」后端配置测试。
 * 背景：is_function 有两条实现路径（见 type_traits.hpp 顶部与
 * detail/platform/compiler/type_traits_probe.hpp）——默认的「函数指针不能隐式
 * 转 void*」形态无关判定，与 MSVC 用的 CXX14_TT_FUNCTION_SIZE_PROBE
 * （MSVC 允许函数指针转 void*，改用 `sizeof(test<T>(0))` 探针）。
 * 默认 GCC/Clang 下 size 探针是未实例化的预处理代码，本 TU 在非 MSVC 上显式
 * 预定义该宏（generic C++98 实现在此真实编译）并用静态矩阵断言 is_function；
 * 其它编译器退化为普通冒烟用例（不构造未验证组合）。 */

#include <gtest/gtest.h>

#if !defined(_MSC_VER)
/* 显式打开 sizeof 探针后端（generic C++98 实现）。 */
#define CXX14_TT_FUNCTION_SIZE_PROBE 1
#endif

#include <cxx14/type_traits/type_traits.hpp>

#include "static_contract_matrix.hpp"

TEST(TypeTraitsFunctionSizeProbeBackend, IsFunctionSemanticsAcrossProbeBackend)
{
	/* 编译期矩阵（static_contract_matrix.hpp 的 is_function/is_object 段）
	 * 已在 include 时完成检查；这里补运行时冒烟。 */
	EXPECT_TRUE((cxx14::is_function<tt_static_matrix::fn0>::value));
	EXPECT_FALSE((cxx14::is_function<int>::value));
	EXPECT_FALSE((cxx14::is_function<tt_static_matrix::base>::value));
	EXPECT_TRUE((cxx14::is_object<int>::value));
}
