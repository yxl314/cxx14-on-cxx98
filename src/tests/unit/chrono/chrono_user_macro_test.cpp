// src/tests/unit/chrono/chrono_user_macro_test.cpp
// chrono 模块回归用例（修复 BUG-CXX14-002 的 chrono 部分）：
//
// chrono.hpp / ratio.hpp 为了让 GCC 6.4 原文的 constexpr/noexcept 关键字逐字保留，
// 在 C++98 模式下会临时 #define 这两个名字（chrono: constexpr→空、noexcept→throw()；
// ratio: constexpr→const）。**用户 TU 可能已经自带同名兼容宏**（C++98 兼容层常见
// 手法），因此公共头必须用 push_macro/pop_macro 成对保存/恢复，不能覆盖后无条件
// #undef——否则 #include 之后用户宏被永久删除，破坏用户代码。
//
// 本 TU：先定义哨兵宏（用户视角），再 include 头文件，然后用字符串化检查宏仍按
// **用户定义**展开（不依赖编译成功、不受实现细节影响）：
//   #define constexpr          → 字符串化应为 ""
//   #define noexcept throw()   → 字符串化应为 "throw()"
// 只包含模块聚合头 chrono.hpp（内部先含 ratio，两个头各自 push/pop，验证可嵌套）。
//
// MSVC 例外：MSVC 标准库 <xkeycheck.h> **禁止宏化 constexpr/noexcept 等关键字**
// （include 标准头即 #error），因此 MSVC 用户不可能在 include 前预定义这两个宏；
// 该平台本用例退化为"能编译"检查（chrono/ratio 已用 push_macro/pop_macro 守卫）。
//
// 编译（手动，最小闭环）：
//   g++ -std=c++98 -O2 -pthread -Wall -Wextra -pedantic -I src/include
//       -I src/third_party/googletest/include
//       src/tests/unit/chrono/chrono_user_macro_test.cpp
//       <gtest-all.o> <gtest_main.o> -o t && ./t

#if defined(__cplusplus) && __cplusplus < 201103L && !defined(_MSC_VER)
# define constexpr
# define noexcept throw()
# define CXX14_TEST_USER_MACRO 1
#endif

#include <gtest/gtest.h>
#include <cxx14/chrono/chrono.hpp>	// 模块聚合头（内部含 ratio；L6 只允许聚合头）

#if defined(CXX14_TEST_USER_MACRO)

// 字符串化：宏仍按用户定义展开时得到 "" / "throw()"。
# define CXX14_STR1(x) #x
# define CXX14_STR(x) CXX14_STR1(x)

TEST(ChronoUserMacro, preserved_after_include)
{
  EXPECT_STREQ("", CXX14_STR(constexpr));
  EXPECT_STREQ("throw()", CXX14_STR(noexcept));
}

# undef CXX14_STR
# undef CXX14_STR1

#else

// C++11+ 模式：constexpr/noexcept 是关键字，标准不允许同名宏（本库此时也不
// 定义/不删除任何宏）；MSVC：标准库禁止宏化关键字。均退化为"能编译"检查。
TEST(ChronoUserMacro, macro_predefine_unavailable)
{
  EXPECT_TRUE(true);
}

#endif
