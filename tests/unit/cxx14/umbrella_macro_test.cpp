// cxx14 伞头单元测试（四）：宏纪律（用户关键字宏 / 内部 shim 宏 / 宿主宏环境 /
// 库宏残留面）。
//
// 契约来源：docs/test-contract/cxx14.md 的 §1 A/B 行
//   #4 用户预定义关键字宏在伞头 include 后原样保留（push_macro/pop_macro 窗口恢复）；
//   #5 ext_shim 内部 shim 宏在 include 后恢复（库内部宏不得泄漏到用户 TU）；
//   #6 宿主宏环境不改变（_GLIBCXX_* / __GTHREAD_* / __glibcxx_* 不得被改写/删除）；
//   #7 库宏残留面白名单（CXX14_DEBUG_PEDASSERT 与公开能力宏长期可用）。
//
// 观测手段：字符串化快照（#x）——宏未定义时字符串化为其拼写，已定义时字符串化
// 为展开结果，因此「被删除 / 被改写 / 泄漏」都可观察，且不需要任何 #if 探测。
//
// 平台边界：契约 #4 在 MSVC 为 D 类（<xkeycheck.h> 禁止宏化关键字）；本 TU 是
// GNU/Clang 的 A 类正向证据，不含平台/编译器分支。

#include <gtest/gtest.h>

#include <algorithm>
#include <cstring>
#include <stdexcept>
#include <string>
#include <vector>

#define CXX14_TEST_STRINGIZE_RAW(x) #x
#define CXX14_TEST_STRINGIZE(x) CXX14_TEST_STRINGIZE_RAW(x)

// ---- 契约 #6：宿主宏基线快照（在伞头 include 之前） ----
// 宿主头先展开（gtest/标准库已在上面 include），基线代表真实宿主环境。
namespace
{

const char *const host_before_glibcxx = CXX14_TEST_STRINGIZE(__GLIBCXX__);
const char *const host_before_abi =
  CXX14_TEST_STRINGIZE(_GLIBCXX_USE_CXX11_ABI);
const char *const host_before_assert =
  CXX14_TEST_STRINGIZE(__glibcxx_assert(false));
const char *const host_before_function_requires =
  CXX14_TEST_STRINGIZE(__glibcxx_function_requires(0));
const char *const host_before_valid_range =
  CXX14_TEST_STRINGIZE(__glibcxx_requires_valid_range(0, 0));
const char *const host_before_exception_again =
  CXX14_TEST_STRINGIZE(__throw_exception_again);
const char *const host_before_try = CXX14_TEST_STRINGIZE(__try);
const char *const host_before_catch = CXX14_TEST_STRINGIZE(__catch(0));

} // namespace

// ---- 契约 #4：用户 TU 在伞头之前预定义 C++98 兼容的关键字宏 ----
#define noexcept throw()
#define constexpr const
#define alignas(x)
#define alignof(x) __alignof__(x)
#define static_assert(a, b)
#define nullptr 0
#define final

namespace
{

const char *const keyword_before_noexcept = CXX14_TEST_STRINGIZE(noexcept);
const char *const keyword_before_constexpr = CXX14_TEST_STRINGIZE(constexpr);
const char *const keyword_before_alignas = CXX14_TEST_STRINGIZE(alignas(16));
const char *const keyword_before_alignof = CXX14_TEST_STRINGIZE(alignof(int));
const char *const keyword_before_static_assert =
  CXX14_TEST_STRINGIZE(static_assert(sizeof(int) > 0, "probe"));
const char *const keyword_before_nullptr = CXX14_TEST_STRINGIZE(nullptr);
const char *const keyword_before_final = CXX14_TEST_STRINGIZE(final);

} // namespace

#include <cxx14/cxx14.hpp>

// ---- 契约 #4/#5/#6：include 伞头之后的快照 ----
namespace
{

const char *const keyword_after_noexcept = CXX14_TEST_STRINGIZE(noexcept);
const char *const keyword_after_constexpr = CXX14_TEST_STRINGIZE(constexpr);
const char *const keyword_after_alignas = CXX14_TEST_STRINGIZE(alignas(16));
const char *const keyword_after_alignof = CXX14_TEST_STRINGIZE(alignof(int));
const char *const keyword_after_static_assert =
  CXX14_TEST_STRINGIZE(static_assert(sizeof(int) > 0, "probe"));
const char *const keyword_after_nullptr = CXX14_TEST_STRINGIZE(nullptr);
const char *const keyword_after_final = CXX14_TEST_STRINGIZE(final);

// 契约 #5：ext_shim 内部 shim 宏在 include 后必须恢复（正常用户 TU 中未定义，
// 字符串化即其拼写；泄漏则字符串化为 shim 展开结果）。
const char *const shim_after_namespace_begin =
  CXX14_TEST_STRINGIZE(CXX14_BEGIN_NAMESPACE_VERSION);
const char *const shim_after_namespace_end =
  CXX14_TEST_STRINGIZE(CXX14_END_NAMESPACE_VERSION);
const char *const shim_after_throw_or_abort =
  CXX14_TEST_STRINGIZE(CXX14_THROW_OR_ABORT(0));
const char *const shim_after_sync_before =
  CXX14_TEST_STRINGIZE(CXX14_SYNCHRONIZATION_HAPPENS_BEFORE(0));
const char *const shim_after_sync_after =
  CXX14_TEST_STRINGIZE(CXX14_SYNCHRONIZATION_HAPPENS_AFTER(0));

// 契约 #7：白名单内的长期残留宏（debug_pedassert.hpp 有意长期定义）。
const char *const residual_debug_pedassert =
  CXX14_TEST_STRINGIZE(CXX14_DEBUG_PEDASSERT(0));

const char *const host_after_glibcxx = CXX14_TEST_STRINGIZE(__GLIBCXX__);
const char *const host_after_abi = CXX14_TEST_STRINGIZE(_GLIBCXX_USE_CXX11_ABI);
const char *const host_after_assert =
  CXX14_TEST_STRINGIZE(__glibcxx_assert(false));
const char *const host_after_function_requires =
  CXX14_TEST_STRINGIZE(__glibcxx_function_requires(0));
const char *const host_after_valid_range =
  CXX14_TEST_STRINGIZE(__glibcxx_requires_valid_range(0, 0));
const char *const host_after_exception_again =
  CXX14_TEST_STRINGIZE(__throw_exception_again);
const char *const host_after_try = CXX14_TEST_STRINGIZE(__try);
const char *const host_after_catch = CXX14_TEST_STRINGIZE(__catch(0));

// 宿主断言宏展开含 __LINE__；归一化数字后比较，既能发现改写/删除，
// 又不会因展开行号不同而误报。
std::string normalize_digits(const char *text)
{
  // 连续数字（__LINE__ 展开）折叠成单个 0：只屏蔽行号差异，保留宏结构差异。
  std::string normalized;
  bool in_digits = false;
  for (const char *cursor = text; cursor != 0 && *cursor != '\0'; ++cursor)
    {
      if (*cursor >= '0' && *cursor <= '9')
        {
          if (!in_digits)
            normalized.push_back('0');
          in_digits = true;
        }
      else
        {
          normalized.push_back(*cursor);
          in_digits = false;
        }
    }
  return normalized;
}

// 用户关键字宏的语义仍然可用（编译级证据，不只是字符串比较）。
struct user_final_macro_probe final
{
  int value;
};

void user_noexcept_macro_probe() noexcept {}

} // namespace

// CONTRACT: cxx14:4 —— 用户预定义关键字宏在伞头 include 后逐字保留
TEST(UmbrellaMacro, UserKeywordMacrosPreservedVerbatim)
{
  EXPECT_STREQ(keyword_before_noexcept, keyword_after_noexcept);
  EXPECT_STREQ(keyword_before_constexpr, keyword_after_constexpr);
  EXPECT_STREQ(keyword_before_alignas, keyword_after_alignas);
  EXPECT_STREQ(keyword_before_alignof, keyword_after_alignof);
  EXPECT_STREQ(keyword_before_static_assert, keyword_after_static_assert);
  EXPECT_STREQ(keyword_before_nullptr, keyword_after_nullptr);
  EXPECT_STREQ(keyword_before_final, keyword_after_final);

  // 防真空：这些快照是用户定义后的展开结果，不是宏名本身。
  EXPECT_STRNE("noexcept", keyword_after_noexcept);
  EXPECT_STRNE("constexpr", keyword_after_constexpr);
  EXPECT_STRNE("final", keyword_after_final);
  EXPECT_STREQ("0", keyword_after_nullptr);
}

// CONTRACT: cxx14:4 —— 用户关键字宏在伞头之后仍按用户语义参与编译
TEST(UmbrellaMacro, UserKeywordMacroSemanticsStillCompile)
{
  user_final_macro_probe value;
  value.value = 1;
  EXPECT_EQ(1, value.value);

  int *pointer = nullptr;
  EXPECT_TRUE(pointer == 0);
  user_noexcept_macro_probe();

  constexpr int compile_time_constant = 5;
  EXPECT_EQ(5, compile_time_constant);

  static_assert(sizeof(int) > 0, "user static_assert macro must still work");
  alignas(16) int aligned_value = 0;
  EXPECT_EQ(0, aligned_value);
  EXPECT_TRUE(alignof(int) > 0);
}

// CONTRACT: cxx14:5 —— ext_shim 内部 shim 宏在 include 伞头后不泄漏
TEST(UmbrellaMacro, InternalShimMacrosRestoredAfterUmbrella)
{
  EXPECT_STREQ("CXX14_BEGIN_NAMESPACE_VERSION", shim_after_namespace_begin);
  EXPECT_STREQ("CXX14_END_NAMESPACE_VERSION", shim_after_namespace_end);
  EXPECT_STREQ("CXX14_THROW_OR_ABORT(0)", shim_after_throw_or_abort);
  EXPECT_STREQ("CXX14_SYNCHRONIZATION_HAPPENS_BEFORE(0)",
               shim_after_sync_before);
  EXPECT_STREQ("CXX14_SYNCHRONIZATION_HAPPENS_AFTER(0)",
               shim_after_sync_after);
}

// CONTRACT: cxx14:6 —— 宿主宏环境不改变（快照逐项一致）
TEST(UmbrellaMacro, HostMacroEnvironmentUnchanged)
{
  EXPECT_STREQ(host_before_glibcxx, host_after_glibcxx);
  EXPECT_STREQ(host_before_abi, host_after_abi);
  EXPECT_STREQ(normalize_digits(host_before_assert).c_str(),
               normalize_digits(host_after_assert).c_str());
  EXPECT_STREQ(normalize_digits(host_before_function_requires).c_str(),
               normalize_digits(host_after_function_requires).c_str());
  EXPECT_STREQ(normalize_digits(host_before_valid_range).c_str(),
               normalize_digits(host_after_valid_range).c_str());
  EXPECT_STREQ(host_before_exception_again, host_after_exception_again);
  EXPECT_STREQ(host_before_try, host_after_try);
  EXPECT_STREQ(host_before_catch, host_after_catch);
}

// CONTRACT: cxx14:7 —— 库宏残留面：白名单内的公开能力宏/长期内部宏可用
TEST(UmbrellaMacro, DocumentedResidualMacrosRemainUsable)
{
  // CXX14_DEBUG_PEDASSERT 是 debug_pedassert.hpp 有意长期定义的内部实现宏
  //（残差白名单项），因此 include 伞头后仍应已定义（字符串化不等于拼写）。
  EXPECT_STRNE("CXX14_DEBUG_PEDASSERT(0)", residual_debug_pedassert);

  // 公开能力宏：CXX14_STATIC_ASSERT 与 CXX14_TYPELIST_* 在伞头下直接可用。
  CXX14_STATIC_ASSERT(sizeof(int) >= sizeof(char), umbrella_residual_probe);
  typedef CXX14_TYPELIST_2(int, char) two_types;
  EXPECT_EQ(2u, (unsigned)(cxx14::tuple_size<two_types>::value));
  EXPECT_TRUE((bool)(cxx14::contains<two_types, char>::value));
}
