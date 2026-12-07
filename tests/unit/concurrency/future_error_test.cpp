/* future_error / future_errc / future_status / launch / future_category、
 * make_error_code/make_error_condition 的契约测试。
 * 标准依据：[futures.errors] 30.6.5（future_error/future_errc）、
 *           [futures.unique_future]/[futures.shared_future]（future_status）、
 *           [futures.async] 30.6.8（launch）。 */
#include <cxx14/concurrency/concurrency.hpp>

#include <gtest/gtest.h>

#include <cstring>
#include <string>

namespace
{

const char *kPrefix = "std::future_error: ";

} // namespace

TEST(FutureError, ErrcValuesMatchStandardOrdering)
{
  /* 标准 [futures.errors]：broken_promise/future_already_retrieved/
   * promise_already_satisfied/no_state 是 future_errc 的枚举值。这里验证
   * 四个枚举都存在、可比较、互不相等（顺序不是标准要求，不做断言）。 */
  cxx14::future_errc a = cxx14::future_errc::broken_promise;
  cxx14::future_errc b = cxx14::future_errc::future_already_retrieved;
  cxx14::future_errc c = cxx14::future_errc::promise_already_satisfied;
  cxx14::future_errc d = cxx14::future_errc::no_state;
  EXPECT_NE(static_cast<int>(a), static_cast<int>(b));
  EXPECT_NE(static_cast<int>(a), static_cast<int>(c));
  EXPECT_NE(static_cast<int>(a), static_cast<int>(d));
  EXPECT_NE(static_cast<int>(b), static_cast<int>(c));
  EXPECT_NE(static_cast<int>(b), static_cast<int>(d));
  EXPECT_NE(static_cast<int>(c), static_cast<int>(d));
}

TEST(FutureError, FutureCategoryNameAndMessages)
{
  const cxx14::error_category &cat = cxx14::future_category();
  EXPECT_STREQ(cat.name(), "future");
  /* 标准要求 error_code 的 message 非空；具体文案实现定义，只验证与
   * make_error_code 的 category 一致性。 */
  cxx14::error_code ec = cxx14::make_error_code(cxx14::future_errc::broken_promise);
  EXPECT_EQ(&ec.category(), &cxx14::future_category());
  EXPECT_FALSE(ec.message().empty());
  cxx14::error_condition cond =
      cxx14::make_error_condition(cxx14::future_errc::no_state);
  EXPECT_EQ(&cond.category(), &cxx14::future_category());
}

TEST(FutureError, IsErrorCodeEnumTrait)
{
  /* 标准 [futures.errors]：is_error_code_enum<future_errc> 必须为 true，
   * 从而 error_code 可由 future_errc 隐式构造。 */
  EXPECT_TRUE((cxx14::is_error_code_enum<cxx14::future_errc>::value));
  cxx14::error_code ec =
      cxx14::make_error_code(cxx14::future_errc::future_already_retrieved);
  EXPECT_EQ(&ec.category(), &cxx14::future_category());
}

TEST(FutureError, WhatHasStdPrefix)
{
  /* 历史缺陷：what() 文本前缀必须是 "std::future_error: "（无前导 ':'，
   * 且以 std:: 开头）；GCC libstdc++ 的 future_error 构造方式与之一致。 */
  cxx14::future_error err(cxx14::make_error_code(cxx14::future_errc::broken_promise));
  const char *w = err.what();
  ASSERT_TRUE(w != 0);
  EXPECT_EQ(std::string(w, std::strlen(kPrefix)), std::string(kPrefix));
  EXPECT_EQ(err.code(), cxx14::make_error_code(cxx14::future_errc::broken_promise));
}

TEST(FutureError, ThrownAndCaughtAsLogicError)
{
  /* 标准 [futures.errors]：future_error 派生自 logic_error。 */
  try
    {
      throw cxx14::future_error(
          cxx14::make_error_code(cxx14::future_errc::no_state));
    }
  catch (const std::logic_error &e)
    {
      EXPECT_EQ(std::string(e.what(), std::strlen(kPrefix)),
                std::string(kPrefix));
      return;
    }
  FAIL() << "future_error 未按 logic_error 捕获";
}

TEST(FutureStatus, EnumeratorsDistinct)
{
  cxx14::future_status ready = cxx14::future_status::ready;
  cxx14::future_status timeout = cxx14::future_status::timeout;
  cxx14::future_status deferred = cxx14::future_status::deferred;
  EXPECT_NE(static_cast<int>(ready), static_cast<int>(timeout));
  EXPECT_NE(static_cast<int>(ready), static_cast<int>(deferred));
  EXPECT_NE(static_cast<int>(timeout), static_cast<int>(deferred));
}

TEST(Launch, PolicyBitsAndOperators)
{
  /* 标准 [futures.async]：launch::async 与 launch::deferred 是可按位或的
   * launch 值；按位或组合后与两者都不同。 */
  cxx14::launch both = cxx14::launch::async | cxx14::launch::deferred;
  EXPECT_NE(static_cast<int>(both), static_cast<int>(cxx14::launch::async));
  EXPECT_NE(static_cast<int>(both), static_cast<int>(cxx14::launch::deferred));
  cxx14::launch a = cxx14::launch::async;
  cxx14::launch d = cxx14::launch::deferred;
  EXPECT_EQ(static_cast<int>(a & d), 0);
  EXPECT_EQ(static_cast<int>(a & a), static_cast<int>(a));
  EXPECT_EQ(static_cast<int>(a ^ a), 0);
}

/* 注：future_error::message() 的 "unknown future error" default 分支不可测：
 * 构造非枚举值的 future_errc 是 UB（UBSan: load of invalid value for '_enum'），
 * 测试不得故意制造 UB；该防御分支登记为 coverage-exception。 */
