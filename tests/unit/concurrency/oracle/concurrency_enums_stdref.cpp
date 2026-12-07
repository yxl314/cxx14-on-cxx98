/* oracle 双标准差分参考侧（-std=c++14，只用 std::）。 */
#include <condition_variable>
#include <cstring>
#include <future>
#include <string>
#include <system_error>

#include "concurrency_enums_cases.hpp"

namespace
{

#define CC_CASE(name, expr) { #name, (int)(expr) },
static const Cxx14OracleCase std_cases[] = {
  CC_CASE(future_errc_broken, std::future_errc::broken_promise)
  CC_CASE(future_errc_retrieved, std::future_errc::future_already_retrieved)
  CC_CASE(future_errc_satisfied, std::future_errc::promise_already_satisfied)
  CC_CASE(future_errc_no_state, std::future_errc::no_state)
  CC_CASE(status_ready, std::future_status::ready)
  CC_CASE(status_timeout, std::future_status::timeout)
  CC_CASE(status_deferred, std::future_status::deferred)
  CC_CASE(launch_async, std::launch::async)
  CC_CASE(launch_deferred, std::launch::deferred)
  CC_CASE(launch_or, std::launch::async | std::launch::deferred)
  CC_CASE(launch_and, std::launch::async & std::launch::async)
  CC_CASE(launch_xor, std::launch::async ^ std::launch::async)
  CC_CASE(cv_no_timeout, std::cv_status::no_timeout)
  CC_CASE(cv_timeout, std::cv_status::timeout)
  CC_CASE(category_name_future,
          std::strcmp(std::future_category().name(), "future"))
  CC_CASE(make_error_code_category,
          &std::make_error_code(std::future_errc::broken_promise).category()
              == &std::future_category())
  CC_CASE(make_error_condition_category,
          &std::make_error_condition(std::future_errc::no_state).category()
              == &std::future_category())
  CC_CASE(message_non_empty,
          !std::make_error_code(std::future_errc::broken_promise)
               .message()
               .empty())
  CC_CASE(error_code_value_1, static_cast<int>(std::future_errc::future_already_retrieved))
  CC_CASE(error_code_value_2, static_cast<int>(std::future_errc::promise_already_satisfied))
  CC_CASE(error_code_value_3, static_cast<int>(std::future_errc::no_state))
  CC_CASE(error_code_value_4, static_cast<int>(std::future_errc::broken_promise))
};
#undef CC_CASE

} // namespace

extern "C" const Cxx14OracleCase *cxx14_oracle_enums_cases(void)
{
  return std_cases;
}

extern "C" int cxx14_oracle_enums_count(void)
{
  return (int)(sizeof(std_cases) / sizeof(std_cases[0]));
}
