/* ===========================================================================
 * 宏哨兵契约（cxx14 伞头模块 task-63）—— BUG-CXX14-002 回归面
 *
 * 契约：用户 TU 在 include 伞头**之前**预定义的 C++98 兼容宏
 * （noexcept/constexpr/alignas/alignof/static_assert/nullptr/final）在 include
 * 伞头之后必须**原样保留**（库内部只在 push_macro/pop_macro 窗口内临时覆盖）。
 *
 * MSVC 边界（D 类平台限制）：MSVC 的 STL 头以 <xkeycheck.h> 禁止宏化关键字，
 * 无法在 MSVC 上复现「用户预定义关键字宏」场景；该平台退化为「伞头可编译 +
 * 未定义关键字宏不被污染」，见下方 #else 分支（契约 §1 B-3 登记）。
 * =========================================================================== */

#if !defined(_MSC_VER)
# define noexcept throw()
# define constexpr const
# define alignas(x)
# define alignof(x) __alignof__(x)
# define static_assert(a, b)
# define nullptr 0
# define final
#endif

#include <cxx14/cxx14.hpp>

#include <gtest/gtest.h>

#include <cstring>

#define CXX14_UMB_STR2(x) #x
#define CXX14_UMB_STR(x) CXX14_UMB_STR2(x)

#if !defined(_MSC_VER)
/* 用户宏在 include 伞头后仍按用户定义展开（stringize 快照）。 */
TEST(UmbrellaMacroSentinel, UserKeywordMacrosPreservedAfterUmbrella)
{
	EXPECT_STREQ("throw()", CXX14_UMB_STR(noexcept));
	EXPECT_STREQ("const", CXX14_UMB_STR(constexpr));
	EXPECT_STREQ("", CXX14_UMB_STR(alignas(16)));
	EXPECT_STREQ("__alignof__(int)", CXX14_UMB_STR(alignof(int)));
#if defined(_LIBCPP_VERSION)
	/* B 类平台边界（task-122，Apple clang17/libc++ 实测）：libc++ 的 C++98
	 * <__config> 自身把 static_assert/nullptr 宏化，用户预定义在宿主头展开时
	 * 被覆盖（非伞头行为）；此处只锁定伞头未进一步改写（仍可正常展开）。 */
	EXPECT_STRNE("", CXX14_UMB_STR(static_assert(sizeof(int) >= 0, "probe")));
	EXPECT_STRNE("0", CXX14_UMB_STR(nullptr));
#else
	EXPECT_STREQ("", CXX14_UMB_STR(static_assert(sizeof(int) >= 0, "probe")));
	EXPECT_STREQ("0", CXX14_UMB_STR(nullptr));
#endif
	EXPECT_STREQ("", CXX14_UMB_STR(final));
}

/* 用户宏仍按用户语义参与编译（编译级证据，非字符串比较）。 */
namespace
{

struct umbrella_sentinel_final final
{
	int value;
};

void umbrella_sentinel_noexcept_fn() noexcept {}

} // namespace

TEST(UmbrellaMacroSentinel, UserMacroSemanticsStillCompile)
{
	umbrella_sentinel_final v;
	v.value = 1;
	EXPECT_EQ(1, v.value);
	int x = 0;
	int *p = nullptr; /* 用户宏 nullptr → 0 */
	(void)p;
	umbrella_sentinel_noexcept_fn(); /* 用户宏 noexcept → throw() 仍可声明/调用 */
	EXPECT_EQ(0, x);
}
#else /* _MSC_VER */
/* D 类平台边界（<xkeycheck.h>）：MSVC 的 STL 头禁止宏化关键字，无法建立
   「用户预定义关键字宏」哨兵；也不承诺 MSVC 下关键字宏状态恢复（见契约 §7）。
   本平台退化为「伞头可编译 + 聚合导出可用」的编译级证据。 */
TEST(UmbrellaMacroSentinel, MsvcKeywordMacroBoundaryCompilesOnly)
{
	cxx14::pair<int, long> p = cxx14::make_pair(1, 2L);
	EXPECT_EQ(1, p.first);
	EXPECT_EQ(2L, p.second);
	EXPECT_EQ(2, (int)(cxx14::tuple_size<cxx14::pair<int, long> >::value));
	int x = 0;
	EXPECT_TRUE(cxx14::hash<int *>()(&x) == cxx14::hash<int *>()(&x));
}
#endif
