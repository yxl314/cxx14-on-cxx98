/* oracle 双标准差分：并发枚举/错误类语义（cxx14 侧，-std=c++98）。 */
#include <cxx14/concurrency/concurrency.hpp>

#include <gtest/gtest.h>

#include <cstring>
#include <string>

#include "concurrency_enums_cases.hpp"

namespace
{

#define CC_CASE(name, expr) { #name, (int)(expr) },
static const Cxx14OracleCase local_cases[] = {
  CC_CASE(future_errc_broken, cxx14::future_errc::broken_promise)
  CC_CASE(future_errc_retrieved, cxx14::future_errc::future_already_retrieved)
  CC_CASE(future_errc_satisfied, cxx14::future_errc::promise_already_satisfied)
  CC_CASE(future_errc_no_state, cxx14::future_errc::no_state)
  CC_CASE(status_ready, cxx14::future_status::ready)
  CC_CASE(status_timeout, cxx14::future_status::timeout)
  CC_CASE(status_deferred, cxx14::future_status::deferred)
  CC_CASE(launch_async, cxx14::launch::async)
  CC_CASE(launch_deferred, cxx14::launch::deferred)
  CC_CASE(launch_or, cxx14::launch::async | cxx14::launch::deferred)
  CC_CASE(launch_and, cxx14::launch::async & cxx14::launch::async)
  CC_CASE(launch_xor, cxx14::launch::async ^ cxx14::launch::async)
  CC_CASE(cv_no_timeout, cxx14::cv_status::no_timeout)
  CC_CASE(cv_timeout, cxx14::cv_status::timeout)
  CC_CASE(category_name_future,
          std::strcmp(cxx14::future_category().name(), "future"))
  CC_CASE(make_error_code_category,
          &cxx14::make_error_code(cxx14::future_errc::broken_promise).category()
              == &cxx14::future_category())
  CC_CASE(make_error_condition_category,
          &cxx14::make_error_condition(cxx14::future_errc::no_state).category()
              == &cxx14::future_category())
  CC_CASE(message_non_empty,
          !cxx14::make_error_code(cxx14::future_errc::broken_promise)
               .message()
               .empty())
  CC_CASE(error_code_value_1, cxx14::future_errc::future_already_retrieved)
  CC_CASE(error_code_value_2, cxx14::future_errc::promise_already_satisfied)
  CC_CASE(error_code_value_3, cxx14::future_errc::no_state)
  CC_CASE(error_code_value_4, cxx14::future_errc::broken_promise)
};
#undef CC_CASE

const int local_count = (int)(sizeof(local_cases) / sizeof(local_cases[0]));

} // namespace

TEST(OracleEnums, MatchStd)
{
  const Cxx14OracleCase *std_cases = cxx14_oracle_enums_cases();
  const int std_count = cxx14_oracle_enums_count();
  ASSERT_EQ(local_count, std_count);
  for (int i = 0; i < std_count; ++i)
    {
      EXPECT_STREQ(local_cases[i].name, std_cases[i].name) << "case #" << i;
      EXPECT_EQ(local_cases[i].value, std_cases[i].value) << local_cases[i].name;
    }
}
