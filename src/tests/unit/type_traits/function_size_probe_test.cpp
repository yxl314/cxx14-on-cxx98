/* ===========================================================================
 * type_traits · 函数形态判定「sizeof 探针」后端配置测试（task-132）
 *
 * 背景：is_function 有两条实现路径（见 type_traits.hpp 顶部与
 * detail/platform/compiler/type_traits_probe.hpp）：
 *   - 默认：函数指针不能隐式转 void* 的形态无关判定；
 *   - CXX14_TT_FUNCTION_SIZE_PROBE（MSVC N2 修复）：MSVC 允许函数指针转
 *     void*，改用 `sizeof(test<T>(0))` 的 sizeof 探针判函数类型。
 * 默认 GCC/Clang 配置下 size 探针是预处理器未实例化代码，变异 011 无法被
 * 默认矩阵杀掉。本 TU 在非 MSVC 上预定义该能力宏（generic C++98 探针实现，
 * 与编译器无关），把 size 探针路径真实编译并用静态矩阵断言 is_function 语义；
 * MSVC 上平台层会自动定义同宏，本 TU 只需正常 include。
 *
 * 可移植性：非 MSVC 且 real GCC/Clang 时启用模拟；其它编译器退化为普通
 * 冒烟用例（不构造其它编译器未验证的组合）。
 * =========================================================================== */

#include <gtest/gtest.h>

#if !defined(_MSC_VER)
/* 显式打开 MSVC N2 的 sizeof 探针后端（generic C++98 实现）。 */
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
