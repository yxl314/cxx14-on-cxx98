// ===========================================================================
// functional_bind_oracle_test.cpp —— bind 的双标准 oracle 差分（§3 机制）。
// 同一张用例表由 cxx14/C++98 与 std/C++14 两侧各自求值，运行期逐项比对。
// 已知差异（move-only 可调用体等）不进入本表，见契约 §2 差异清单。
// ===========================================================================
#include <gtest/gtest.h>

#include <cxx14/functional/functional.hpp>

#include <cstring>
#include <typeinfo>
#include <utility>

namespace ct = cxx14;

#include "functional_bind_oracle_cases.hpp"

#define FN_ORACLE_CASE(name, expr) { #name, (int)(expr) },
static const FN_BIND_ORACLE_CASE fn_bind_oracle_local_cases[] =
{
  FN_BIND_ORACLE_CASE_LIST(FN_ORACLE_CASE)
};
#undef FN_ORACLE_CASE

TEST(FunctionalBindOracle, MatchesStdBind)
{
  const FN_BIND_ORACLE_CASE *__std = fn_bind_oracle_std_cases();
  const int __std_count = fn_bind_oracle_std_count();
  const int __local_count =
      (int)(sizeof(fn_bind_oracle_local_cases) /
            sizeof(fn_bind_oracle_local_cases[0]));
  ASSERT_EQ(__local_count, __std_count);
  for (int __i = 0; __i < __std_count; ++__i)
    {
      EXPECT_STREQ(fn_bind_oracle_local_cases[__i].name, __std[__i].name)
          << "case #" << __i;
      EXPECT_EQ(fn_bind_oracle_local_cases[__i].value, __std[__i].value)
          << fn_bind_oracle_local_cases[__i].name;
    }
}
