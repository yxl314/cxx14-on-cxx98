/* chrono 契约测试：公共头宏卫生（无残留宏）+ 聚合头自足性。本 TU 先 include 聚合头，
 * 再 include gtest，验证：① 聚合头单独 include 即可编译；② 头文件临时宏覆盖在末尾
 * pop_macro 恢复，未定义用户宏时 include 后不残留（不污染用户 TU）；③ 公开头不泄漏
 * 与标准库/用户代码冲突风险最高的 constexpr/noexcept 名字。 */

#include <cxx14/chrono/chrono.hpp>

#include <gtest/gtest.h>

#ifdef constexpr
# define CHRONO_TEST_CONSTEXPR_LEFTOVER 1
#else
# define CHRONO_TEST_CONSTEXPR_LEFTOVER 0
#endif
#ifdef noexcept
# define CHRONO_TEST_NOEXCEPT_LEFTOVER 1
#else
# define CHRONO_TEST_NOEXCEPT_LEFTOVER 0
#endif

TEST(ChronoHeadersHygiene, NoLeftoverMacros)
{
	/* 未定义用户宏时，include 后 constexpr/noexcept 必须仍是“未定义”。 */
	EXPECT_TRUE((CHRONO_TEST_CONSTEXPR_LEFTOVER == 0));
	EXPECT_TRUE((CHRONO_TEST_NOEXCEPT_LEFTOVER == 0));
}

TEST(ChronoHeadersHygiene, AggregatorSelfContained)
{
	/* 聚合头单 include 即可使用 ratio/duration/time_point/clock 全部公开面 */
	EXPECT_TRUE((cxx14::ratio<2, 4>::num == 1));
	EXPECT_TRUE((cxx14::chrono::seconds(1) == cxx14::chrono::milliseconds(1000)));
	EXPECT_TRUE((cxx14::chrono::system_clock::is_steady == false));
}
