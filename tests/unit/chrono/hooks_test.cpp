// chrono 配置/宏契约单元测试：docs/test-contract/chrono.md 的 A/B 行 #40、#41。
//
// 契约 #40：POSIX 文档化钩子 CXX14_DETAIL_POSIX_CLOCK_FORCE_GETTIMEOFDAY 定义后
//           聚合头必须可编译，能力宏自洽（无单调源不假实现；非 POSIX 平台钩子无效）。
// 契约 #41：include 前后用户自定义的 constexpr/noexcept 兼容宏状态不变（push/pop_macro）。
//
// 本 TU 刻意在 include 聚合头之前定义上述宏（模拟用户 TU），因此 include 顺序是契约的一部分。

#include <gtest/gtest.h>

#include <cxx14/type_traits/type_traits.hpp>

#include <ctime>

// 用户文档化钩子（平台层在非 POSIX 平台忽略它，不会造成平台分支）。
#define CXX14_DETAIL_POSIX_CLOCK_FORCE_GETTIMEOFDAY 1

// 用户兼容宏：C++98 里 constexpr/noexcept 不是关键字，用户 TU 可自带同名宏。
#define constexpr const
#define noexcept throw()

#include <cxx14/chrono/chrono.hpp>

// include 之后 constexpr 必须仍是用户定义的 const：只读对象的 const 性可被观察。
constexpr int user_defined_constant = 42;

namespace
{

int user_defined_noexcept_function() noexcept
{
  return 7;
}

// const 性探针：参数为 const int* 时非模板重载胜出，为 int* 时模板胜出。
template <typename T>
bool pointee_is_const(T *)
{
  return false;
}

bool pointee_is_const(const int *)
{
  return true;
}

} // namespace

// CONTRACT: chrono:40 —— 文档化钩子：定义后聚合头可编译，能力宏自洽且不破坏墙钟 API
TEST(ChronoHooks, ForceGettimeofdayHeaderCompilesAndCapabilitiesStayHonest)
{
  EXPECT_TRUE(CXX14_CHRONO_HAS_STEADY_CLOCK == 0
              || CXX14_CHRONO_HAS_STEADY_CLOCK == 1);

  // steady_clock 的存在性必须与「有单调时钟源」一致（不允许拿墙钟冒充单调时钟）。
  EXPECT_EQ(CXX14_CHRONO_HAS_STEADY_CLOCK != 0,
            CXX14_CHRONO_HAS_MONOTONIC_CLOCK != 0);

  // 钩子不影响 system_clock 的可观察行为：类型面与秒级往返仍正常。
  EXPECT_TRUE((cxx14::is_same<cxx14::chrono::system_clock::duration,
                              cxx14::chrono::nanoseconds>::value));
  const cxx14::chrono::system_clock::time_point sample =
    cxx14::chrono::system_clock::now();
  const std::time_t as_time_t = cxx14::chrono::system_clock::to_time_t(sample);
  EXPECT_EQ(as_time_t,
            cxx14::chrono::system_clock::to_time_t(
              cxx14::chrono::system_clock::from_time_t(as_time_t)));
  EXPECT_EQ(static_cast<std::time_t>(0),
            cxx14::chrono::system_clock::to_time_t(
              cxx14::chrono::system_clock::time_point()));
}

// CONTRACT: chrono:41 —— 用户 constexpr/noexcept 宏在 include 后按用户定义继续生效
TEST(ChronoHooks, UserMacrosPreservedAcrossInclude)
{
  EXPECT_EQ(42, user_defined_constant);

  // 若宏被库头无条件 #undef（或残留成库自己的空宏），下面两行都无法体现用户语义。
  EXPECT_TRUE(pointee_is_const(&user_defined_constant));
  EXPECT_EQ(7, user_defined_noexcept_function());

  // 同时验证库类型在用户宏生效的环境下仍正常可用。
  const cxx14::chrono::milliseconds duration(1500);
  EXPECT_EQ(cxx14::int64_t(1500), duration.count());
  EXPECT_EQ(cxx14::int64_t(1),
            cxx14::chrono::duration_cast<cxx14::chrono::seconds>(
              duration).count());
}
