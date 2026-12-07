/* ===========================================================================
 * type_traits · 无现代内建后端（fallback）契约测试（task-132）
 *
 * 覆盖率缺口背景：默认 GCC/Clang 后端走 __is_convertible/__is_constructible
 * 内建精确路径，N1/N2 修复的模板近似路径（表达式 SFINAE、拷贝构造探针、
 * 同型源分派、目标形态分派）在默认配置下是未实例化/未编译代码，普通
 * EXPECT_* 与编译期断言都碰不到 → 变异杀伤率低。
 *
 * 本 TU 的构造方式：
 *   1) 先包含 gtest（系统标准库头需要 __has_builtin，必须在 undef 之前包含）；
 *   2) `#undef __has_builtin` 后包含库头 → 平台探测落到
 *      「GCC 5–9 档」：CXX14_TT_CLASSIC 启用（类别判定精确）、
 *      CXX14_TT_CONSTRUCTIBLE/CONVERTIBLE 不启用（近似路径真实编译）、
 *      CXX14_TT_CONSTRUCT_EXPR_SFINAE 启用（表达式 SFINAE 精确近似）。
 *      这是库头文档定义的「测试可按能力宏分档」用法，不改库实现。
 *   3) 包含默认编译期矩阵 + fallback 矩阵，把近似路径的语义固化为断言。
 *
 * 可移植性：断言按能力宏守卫（见 fallback_contract_matrix.hpp），
 * GCC 4.4.7 / 老 Clang 等保守近似档不会误红；本 TU 在所有编译器上编译，
 * 只是精确档断言按能力启用。
 * =========================================================================== */

/* 预热平台层会拉入的宿主标准头：它们内部用 __has_builtin 做 C++23 能力判定，
 * 必须在 undef 之前完成包含（之后仅剩已含头 + 库自身的条件编译）。 */
#include <cstddef>
#include <cstdlib>
#include <cstring>
#include <ctime>

#include <gtest/gtest.h>

/* task-148：库头在「__has_builtin 未定义」时走经典集/模板近似路径，其中
 * __has_trivial_* / __has_nothrow_* 内建在 Clang 17 已弃用；显式压掉
 * -Wdeprecated-builtins（仅 clang；GCC 面没有该告警组）。 */
#if defined(__clang__) && defined(__clang_major__) && (__clang_major__ >= 15)
# pragma clang diagnostic push
# pragma clang diagnostic ignored "-Wdeprecated-builtins"
#endif
#include "oracle/no_has_builtin.hpp" /* #undef __has_builtin（system_header 静默 undef 告警） */

#include <cxx14/type_traits/type_traits.hpp>

#include "static_contract_matrix.hpp"
#include "fallback_contract_matrix.hpp"
#if defined(__clang__) && defined(__clang_major__) && (__clang_major__ >= 15)
# pragma clang diagnostic pop
#endif

/* 运行时兜底用例：保证本 TU 作为 gtest 目标有真实执行的断言
 * （编译期矩阵本身已由上面的 include 完成检查）。 */
TEST(TypeTraitsFallbackBackend, ApproximateBackendStillExposesPublicContract)
{
	EXPECT_TRUE((cxx14::is_same<int, int>::value));
	EXPECT_FALSE((cxx14::is_same<int, long>::value));
	EXPECT_TRUE((cxx14::is_class<tt_static_matrix::base>::value));
	EXPECT_FALSE((cxx14::is_class<int>::value));
}
