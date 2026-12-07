/* ===========================================================================
 * chrono 契约测试：公共头对用户宏的保留（BUG-CXX14-002 chrono 部分回归面）。
 *
 * 黑盒：只 include 模块聚合头 <cxx14/chrono/chrono.hpp>。
 * 契约（docs/test-contract/chrono.md #41）：C++98 模式库头会把 `constexpr`/
 * `noexcept` 临时定义成空宏/throw() 来逐字保留 GCC 原文；这必须用
 * push_macro/pop_macro 成对保存/恢复，**不能无条件 #undef 用户宏**——
 * 用户 TU 常见自带 `#define constexpr const`/`#define noexcept throw()`。
 * 本 TU 在 include 前后检查宏状态与可用性。
 * =========================================================================== */

#include <gtest/gtest.h>

/* 用户自带兼容宏（C++98 常见手法） */
#define constexpr const
#define noexcept throw()

#include <cxx14/chrono/chrono.hpp>

/* include 之后：用户宏必须仍然存在（未被无条件删除/改写） */
#ifdef constexpr
# define CHRONO_TEST_CONSTEXPR_PRESERVED 1
#else
# define CHRONO_TEST_CONSTEXPR_PRESERVED 0
#endif
#ifdef noexcept
# define CHRONO_TEST_NOEXCEPT_PRESERVED 1
#else
# define CHRONO_TEST_NOEXCEPT_PRESERVED 0
#endif

/* 若 noexcept 宏被保留（throw()），下列函数合法；若被删除则 C++98 编译失败。 */
int preserved_noexcept_probe() noexcept
{
	return 42;
}

/* 若 constexpr 宏被保留（const），下列定义合法。 */
constexpr int preserved_constexpr_probe = 7;

/* 恢复干净状态，避免影响后续 gtest 宏展开（gtest 头已在上面包含）。 */
#undef constexpr
#undef noexcept

TEST(ChronoUserMacro, UserMacrosPreservedAcrossInclude)
{
	EXPECT_TRUE((CHRONO_TEST_CONSTEXPR_PRESERVED == 1));
	EXPECT_TRUE((CHRONO_TEST_NOEXCEPT_PRESERVED == 1));
	/* 宏语义仍可用（不是被改成别的 token） */
	EXPECT_TRUE((preserved_noexcept_probe() == 42));
	EXPECT_TRUE((preserved_constexpr_probe == 7));
	/* chrono 本身功能不受影响 */
	EXPECT_TRUE((cxx14::chrono::seconds(2).count() == 2));
}
