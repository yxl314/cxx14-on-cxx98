// cxx14 伞头单元测试（四）：宏纪律（用户宏保留 / 内部 shim 宏恢复 / 宿主宏
// 环境不变 / 库宏残留面）。
//
// 契约来源：docs/test-contract/cxx14.md 的 §1 A/B 行
//   #4 用户预定义宏在伞头 include 后原样保留（push_macro/pop_macro 窗口恢复）；
//   #5 ext_shim 内部 shim 宏在 include 后恢复（库内部宏不得泄漏到用户 TU）；
//   #6 宿主宏环境不改变（不得改写/删除宿主宏）；
//   #7 库宏残留面白名单（CXX14_DEBUG_PEDASSERT 与公开能力宏长期可用）。
//
// 观测手段：字符串化快照（#x）——宏未定义时字符串化为其拼写，已定义时字符串化
// 为展开结果，因此「被删除 / 被改写 / 泄漏」都可观察，且不需要任何 #if 探测。
//
// 平台边界（本 TU 只锁可移植子集，契约 A/B/C/D 与计数不改）：
//   * #4 的「关键字宏」形态（`#define noexcept throw()` / `#define constexpr const`
//     等）在 MSVC 为 D 类：MSVC 标准头 <xkeycheck.h> 直接 #error 拒绝宏化关键字；
//     该形态还依赖「宿主 STL 头先于宏 include」的包含顺序，libstdc++/libc++ 头
//     集合不同 → 跨编译器不可移植。本 TU 改为正向可移植子集：只锁「用户宏在
//     include 前后逐字保留、字符串化稳定、语义仍可用」的通用 push/pop 纪律。
//   * #6 的 `_GLIBCXX_*` / `__GTHREAD_*` / `__glibcxx_*` 是 libstdc++ 宿主专有宏，
//     libc++/MSVC STL 上不存在（快照两边都是拼写 = 空验证）→ 本 TU 只锁可移植
//     形态：include 前已展开的宿主 C 标准宏快照逐字不变。
//   * #5 的 `__glibcxx_*` / `__try` / `__catch` / `__throw_exception_again` 同为
//     libstdc++ 专有名字，本 TU 只快照本库自己的 `CXX14_*` shim 宏是否泄漏。

#include <gtest/gtest.h>

#include <climits>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

#define CXX14_TEST_STRINGIZE_RAW(x) #x
#define CXX14_TEST_STRINGIZE(x) CXX14_TEST_STRINGIZE_RAW(x)

// ---- 契约 #4：用户宏在伞头之前定义（模拟用户 TU；普通名字，不宏化关键字） ----
#define CXX14_TEST_USER_OBJECT 0x2A
#define CXX14_TEST_USER_FUNCTION(x) ((x) + 1)
#define CXX14_TEST_USER_TWO_LEVEL CXX14_TEST_USER_OBJECT

namespace
{

// include 之前的用户宏快照（含字符串化稳定性探针）。
const char *const user_before_object =
  CXX14_TEST_STRINGIZE(CXX14_TEST_USER_OBJECT);
const char *const user_before_function =
  CXX14_TEST_STRINGIZE(CXX14_TEST_USER_FUNCTION(2));
const char *const user_before_two_level =
  CXX14_TEST_STRINGIZE(CXX14_TEST_USER_TWO_LEVEL);

// ---- 契约 #6：宿主宏基线快照（都在 <climits>/<cstdlib> 中保证定义；
//      include 伞头后必须逐字一致——库头不得改写/删除宿主宏） ----
const char *const host_before_char_bit = CXX14_TEST_STRINGIZE(CHAR_BIT);
const char *const host_before_int_max = CXX14_TEST_STRINGIZE(INT_MAX);
const char *const host_before_rand_max = CXX14_TEST_STRINGIZE(RAND_MAX);
const char *const host_before_exit_success =
  CXX14_TEST_STRINGIZE(EXIT_SUCCESS);

} // namespace

#include <cxx14/cxx14.hpp>

// ---- 契约 #4/#5/#6：include 伞头之后的快照 ----
namespace
{

const char *const user_after_object =
  CXX14_TEST_STRINGIZE(CXX14_TEST_USER_OBJECT);
const char *const user_after_function =
  CXX14_TEST_STRINGIZE(CXX14_TEST_USER_FUNCTION(2));
const char *const user_after_two_level =
  CXX14_TEST_STRINGIZE(CXX14_TEST_USER_TWO_LEVEL);

// 契约 #5：ext_shim 内部 shim 宏在 include 后必须恢复（正常用户 TU 中未定义，
// 字符串化即其拼写；泄漏则字符串化为 shim 展开结果）。只快照本库自己的
// CXX14_* shim 宏；宿主专有的 __glibcxx_*/__try/__catch 不在此断言。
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

const char *const host_after_char_bit = CXX14_TEST_STRINGIZE(CHAR_BIT);
const char *const host_after_int_max = CXX14_TEST_STRINGIZE(INT_MAX);
const char *const host_after_rand_max = CXX14_TEST_STRINGIZE(RAND_MAX);
const char *const host_after_exit_success =
  CXX14_TEST_STRINGIZE(EXIT_SUCCESS);

} // namespace

// CONTRACT: cxx14:4 —— 用户宏在伞头 include 后逐字保留（快照 + 字符串化稳定）
TEST(UmbrellaMacro, UserMacrosPreservedAcrossUmbrella)
{
  EXPECT_STREQ(user_before_object, user_after_object);
  EXPECT_STREQ(user_before_function, user_after_function);
  EXPECT_STREQ(user_before_two_level, user_after_two_level);

  // 防真空：快照必须是宏展开结果，而不是宏名拼写本身。
  EXPECT_STRNE("CXX14_TEST_USER_OBJECT", user_after_object);
  EXPECT_STRNE("CXX14_TEST_USER_FUNCTION(2)", user_after_function);
  EXPECT_STREQ("0x2A", user_after_object);
  EXPECT_STREQ("0x2A", user_after_two_level);
}

// CONTRACT: cxx14:4 —— 用户宏在伞头之后仍按用户语义参与编译
TEST(UmbrellaMacro, UserMacroSemanticsStillCompile)
{
  int argument = 2;
  EXPECT_EQ(0x2A, CXX14_TEST_USER_OBJECT);
  EXPECT_EQ(3, CXX14_TEST_USER_FUNCTION(argument));
  EXPECT_EQ(0x2A, CXX14_TEST_USER_TWO_LEVEL);

  // 宏展开后仍是合法的 C++98 表达式（函数宏参与重载决议/运算）。
  EXPECT_EQ(42, CXX14_TEST_USER_FUNCTION(41));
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

// CONTRACT: cxx14:6 —— 宿主宏环境不改变（include 前已展开的宿主宏快照不变）
TEST(UmbrellaMacro, HostMacroEnvironmentUnchanged)
{
  EXPECT_STREQ(host_before_char_bit, host_after_char_bit);
  EXPECT_STREQ(host_before_int_max, host_after_int_max);
  EXPECT_STREQ(host_before_rand_max, host_after_rand_max);
  EXPECT_STREQ(host_before_exit_success, host_after_exit_success);

  // 防真空：CHAR_BIT/INT_MAX 必须是已展开的数值（未定义时字符串化回拼写）。
  EXPECT_STRNE("CHAR_BIT", host_after_char_bit);
  EXPECT_STRNE("INT_MAX", host_after_int_max);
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
