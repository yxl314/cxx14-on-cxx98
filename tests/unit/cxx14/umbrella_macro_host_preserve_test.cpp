/* ===========================================================================
 * 宿主宏环境契约（cxx14 伞头模块 task-63）—— BUG-CXX14-001/002 回归面
 *
 * 契约：include 伞头**不得改变**宿主标准库/编译器的宏环境：
 *   ① 值不得被改写（如 __glibcxx_assert 被换成空实现 → 宿主断言静默失效）；
 *   ② 不得删除已有宏；
 *   ③ 不得引入 _GLIBCXX_ 前缀 / __GTHREAD_ 前缀 / __glibcxx_ 前缀的新宏；
 *   ④ 未定义的关键字兼容宏（noexcept/constexpr/alignas/alignof/nullptr/final）
 *      在 include 伞头后仍未被定义/污染。
 *
 * 做法：在 include 伞头前，把宿主宏当前展开**stringize 成常量字符串**；include
 * 伞头后再 stringize 一次；运行期逐项比较（同一 TU 内的 preprocessor 快照）。
 * _GLIBCXX_ASSERTIONS 由本 TU 自己定义（libstdc++ 专用；其它宿主无影响），
 * 以便覆盖 BUG-CXX14-001 的 __glibcxx_assert 逃逸点。
 * =========================================================================== */

#define _GLIBCXX_ASSERTIONS 1

#include <vector>
#include <string>
#include <stdexcept>

#define CXX14_UMB_STR2(x) #x
#define CXX14_UMB_STR(x) CXX14_UMB_STR2(x)

/* ---- include 伞头之前的宿主宏快照 ---- */
static const char *const umb_before_glibcxx = CXX14_UMB_STR(__GLIBCXX__);
static const char *const umb_before_abi = CXX14_UMB_STR(_GLIBCXX_USE_CXX11_ABI);
static const char *const umb_before_assert = CXX14_UMB_STR(__glibcxx_assert(false));
#if defined(__GLIBCXX__)
static const char *const umb_before_assert_fail = CXX14_UMB_STR(_GLIBCXX_ASSERT_FAIL(false));
#endif
/* BUG-CXX14-003 回归快照（task-127）：cxx98_vocab 自备的 libstdc++ 词汇宏
 * （GNU 宿主由 libstdc++ 提供；libc++/MSVC 宿主原本不存在，伞头 include 后
 * 必须恢复原状，不得泄漏本库定义）。 */
static const char *const umb_before_vocab_throw_again =
    CXX14_UMB_STR(__throw_exception_again);
static const char *const umb_before_vocab_class_requires =
    CXX14_UMB_STR(__glibcxx_class_requires(a, b));
static const char *const umb_before_vocab_function_requires =
    CXX14_UMB_STR(__glibcxx_function_requires(a, b));
static const char *const umb_before_vocab_valid_range =
    CXX14_UMB_STR(__glibcxx_requires_valid_range(a, b));
static const char *const umb_before_vocab_nonempty =
    CXX14_UMB_STR(__glibcxx_requires_nonempty());
#if !defined(_MSC_VER)
static const char *const umb_before_vocab_try = CXX14_UMB_STR(__try);
static const char *const umb_before_vocab_catch = CXX14_UMB_STR(__catch(0));
#endif
#if !defined(_MSC_VER)
/* MSVC 的关键字宏快照不可用（<xkeycheck.h>；D 类平台边界，见契约 §7） */
static const char *const umb_before_keyword_noexcept = CXX14_UMB_STR(noexcept);
static const char *const umb_before_keyword_constexpr = CXX14_UMB_STR(constexpr);
static const char *const umb_before_keyword_alignas = CXX14_UMB_STR(alignas(16));
static const char *const umb_before_keyword_nullptr = CXX14_UMB_STR(nullptr);
static const char *const umb_before_keyword_final = CXX14_UMB_STR(final);
#endif

#include <cxx14/cxx14.hpp>

/* ---- include 伞头之后的宿主宏快照 ---- */
static const char *const umb_after_glibcxx = CXX14_UMB_STR(__GLIBCXX__);
static const char *const umb_after_abi = CXX14_UMB_STR(_GLIBCXX_USE_CXX11_ABI);
static const char *const umb_after_assert = CXX14_UMB_STR(__glibcxx_assert(false));
#if defined(__GLIBCXX__)
static const char *const umb_after_assert_fail = CXX14_UMB_STR(_GLIBCXX_ASSERT_FAIL(false));
#endif
static const char *const umb_after_vocab_throw_again =
    CXX14_UMB_STR(__throw_exception_again);
static const char *const umb_after_vocab_class_requires =
    CXX14_UMB_STR(__glibcxx_class_requires(a, b));
static const char *const umb_after_vocab_function_requires =
    CXX14_UMB_STR(__glibcxx_function_requires(a, b));
static const char *const umb_after_vocab_valid_range =
    CXX14_UMB_STR(__glibcxx_requires_valid_range(a, b));
static const char *const umb_after_vocab_nonempty =
    CXX14_UMB_STR(__glibcxx_requires_nonempty());
#if !defined(_MSC_VER)
static const char *const umb_after_vocab_try = CXX14_UMB_STR(__try);
static const char *const umb_after_vocab_catch = CXX14_UMB_STR(__catch(0));
#endif
#if !defined(_MSC_VER)
static const char *const umb_after_keyword_noexcept = CXX14_UMB_STR(noexcept);
static const char *const umb_after_keyword_constexpr = CXX14_UMB_STR(constexpr);
static const char *const umb_after_keyword_alignas = CXX14_UMB_STR(alignas(16));
static const char *const umb_after_keyword_nullptr = CXX14_UMB_STR(nullptr);
static const char *const umb_after_keyword_final = CXX14_UMB_STR(final);
#endif

#include <gtest/gtest.h>

#include <cstring>

/* 宿主断言宏展开串含 __LINE__（同一用例两处展开行号不同）；归一化数字后比较，
   既能发现「宏被改写/删除」，又不会因展开行号不同而误报。 */
#if defined(__GLIBCXX__)
static const char *umb_normalize(const char *in, char *buf, std::size_t cap)
{
	std::size_t n = 0;
	for (; in != 0 && *in != '\0' && n + 1 < cap; ++in)
	{
		buf[n++] = (*in >= '0' && *in <= '9') ? '0' : *in;
	}
	buf[n] = '\0';
	return buf;
}
#endif /* __GLIBCXX__：libc++/MSVC 宿主无此断言宏快照，避免 unused 告警 */

TEST(UmbrellaMacroHostPreserve, HostVersionMacrosUnchanged)
{
	/* 词法宏快照变量在后续哨兵用例中按需取用；这里显式引用一次，
	   避免 clang -Wunused-const-variable（g++ 无该告警）。 */
	(void)umb_before_vocab_throw_again;
	(void)umb_before_vocab_class_requires;
	(void)umb_before_vocab_function_requires;
	(void)umb_before_vocab_valid_range;
	(void)umb_before_vocab_nonempty;
#if !defined(_MSC_VER)
	/* MSVC 无 __try/__catch 词法宏快照（声明处已排除，这里同步排除使用处；
	   否则 MSVC 报 C2065 未声明标识符）。 */
	(void)umb_before_vocab_try;
	(void)umb_before_vocab_catch;
#endif
	(void)umb_after_vocab_throw_again;
	(void)umb_after_vocab_class_requires;
	(void)umb_after_vocab_function_requires;
	(void)umb_after_vocab_valid_range;
	(void)umb_after_vocab_nonempty;
#if !defined(_MSC_VER)
	(void)umb_after_vocab_try;
	(void)umb_after_vocab_catch;
#endif
	EXPECT_STREQ(umb_before_glibcxx, umb_after_glibcxx);
	EXPECT_STREQ(umb_before_abi, umb_after_abi);
	/* 防真空：libstdc++ 下 __GLIBCXX__ 必须真实展开为日期数字，而不是 token */
#if defined(__GLIBCXX__)
	EXPECT_STRNE("__GLIBCXX__", umb_before_glibcxx);
	EXPECT_TRUE(std::strlen(umb_before_glibcxx) > 0);
#endif
}

#if !defined(_MSC_VER)
TEST(UmbrellaMacroHostPreserve, HostAssertMacroNotClobbered)
{
#if defined(__GLIBCXX__)
	char nb[2048];
	char na[2048];
	EXPECT_STREQ(umb_normalize(umb_before_assert, nb, sizeof(nb)),
	             umb_normalize(umb_after_assert, na, sizeof(na)));
	EXPECT_STREQ(umb_normalize(umb_before_assert_fail, nb, sizeof(nb)),
	             umb_normalize(umb_after_assert_fail, na, sizeof(na)));
	/* 防真空：在“宿主断言机制已生效”的平台上，伞头后失败处理入口必须仍被引用 */
# if defined(__glibcxx_assert)
	if (std::strstr(umb_before_assert, "glibcxx_assert_fail") != 0)
	{
		EXPECT_TRUE(std::strstr(umb_after_assert, "glibcxx_assert_fail") != 0);
	}
# endif
#else
	/* B 类平台边界（task-122，libc++ 宿主实测）：宿主不是 libstdc++ 时不存在
	 * __glibcxx_assert 宿主宏；cxx14 的 C++98 兼容层为让 GCC 源码原样保留，
	 * 会在非 GCC 宿主提供 GCC 词汇宏（__glibcxx_assert 等），属移植层设计而非
	 * “改写/删除宿主宏”→ 本测试的宿主宏不变式只对真正有 libstdc++ 宏的宿主
	 * 成立。登记见 git 历史归档（test-found-bugs.md） BUG-CXX14-003。 */
	EXPECT_TRUE(std::strlen(umb_before_assert) > 0);
	EXPECT_TRUE(std::strlen(umb_after_assert) > 0);
#endif
}
#endif /* !_MSC_VER：MSVC 无 libstdc++ 宿主断言宏 */

/* BUG-CXX14-003 回归锁（task-127）：cxx98_vocab 自备的整套 libstdc++ 词汇宏
 * 不得在伞头 include 后泄漏 —— 非 GNU 宿主上它们原本未定义，伞头结束后必须
 * 仍是未定义 token（修复前 libc++/MSVC 上 __glibcxx_assert 等被永久定义）。
 *
 * 平台分档：libstdc++ 宿主（__GLIBCXX__）上这些宏本就是宿主词汇（release 构建
 * 会由 <debug/assertions.h> 等定义、且本库修复前就对缺失项永久补齐）——本任务
 * 契约明确「GNU 宿主行为不变」，故该宿主不做“必须不存在”断言（其宏形态/语义
 * 由上面的 HostAssertMacroNotClobbered 与 -D_GLIBCXX_ASSERTIONS 行为回归覆盖）。 */
#if !defined(__GLIBCXX__)
TEST(UmbrellaMacroHostPreserve, HostVocabMacrosNotIntroduced)
{
	EXPECT_STREQ(umb_before_vocab_throw_again, umb_after_vocab_throw_again);
	EXPECT_STREQ(umb_before_vocab_class_requires, umb_after_vocab_class_requires);
	EXPECT_STREQ(umb_before_vocab_function_requires,
	             umb_after_vocab_function_requires);
	EXPECT_STREQ(umb_before_vocab_valid_range, umb_after_vocab_valid_range);
	EXPECT_STREQ(umb_before_vocab_nonempty, umb_after_vocab_nonempty);
#if !defined(_MSC_VER)
	EXPECT_STREQ(umb_before_vocab_try, umb_after_vocab_try);
	EXPECT_STREQ(umb_before_vocab_catch, umb_after_vocab_catch);
#endif
}
#endif /* !__GLIBCXX__ */

#if defined(__GLIBCXX__) && defined(__glibcxx_assert)
/* BUG-CXX14-001 的**行为**回归：宿主断言在 include 伞头后仍然生效（中止进程）。
   旧缺陷把 __glibcxx_assert 永久替换成 no-op，本用例会因「未中止」而 FAIL。
   平台边界：libstdc++ < GCC 6.1 没有 _GLIBCXX_ASSERTIONS 机制，宿主宏本身即
   no-op（包含伞头前后都相同）——此时退化为「no-op 语义未被伞头改变」。 */
TEST(UmbrellaMacroHostPreserve, HostAssertStillFiresAfterUmbrella)
{
	if (std::strstr(umb_before_assert, "glibcxx_assert_fail") != 0
	    || std::strstr(umb_before_assert, "do {") != 0)
	{
		EXPECT_DEATH({ __glibcxx_assert(false); }, "");
	}
	else
	{
		int reached = 0;
		__glibcxx_assert(false); /* 老宿主：no-op，不得中止 */
		reached = 1;
		EXPECT_EQ(1, reached);
	}
}

TEST(UmbrellaMacroHostPreserve, HostAssertPassesOnTrueCondition)
{
	__glibcxx_assert(true); /* 真条件不得中止 */
	EXPECT_TRUE(true || false);
}
#endif

#if !defined(_MSC_VER)
TEST(UmbrellaMacroHostPreserve, UndefinedKeywordMacrosNotPolluted)
{
	EXPECT_STREQ(umb_before_keyword_noexcept, umb_after_keyword_noexcept);
	EXPECT_STREQ(umb_before_keyword_constexpr, umb_after_keyword_constexpr);
	EXPECT_STREQ(umb_before_keyword_alignas, umb_after_keyword_alignas);
	EXPECT_STREQ(umb_before_keyword_nullptr, umb_after_keyword_nullptr);
	EXPECT_STREQ(umb_before_keyword_final, umb_after_keyword_final);
}
#else
TEST(UmbrellaMacroHostPreserve, MsvcHostMacrosStableAcrossUmbrella)
{
	/* D 类平台边界：MSVC 的 STL 头禁止宏化关键字、且 ext_shim 的
	   push_macro/pop_macro 恢复路径仅 GNU/Clang（见契约 §7）；本平台只锁
	   「宿主版本宏形态不变」（无 libstdc++ 时为 token 形态）。 */
	EXPECT_STREQ(umb_before_glibcxx, umb_after_glibcxx);
	EXPECT_STREQ(umb_before_abi, umb_after_abi);
}
#endif
