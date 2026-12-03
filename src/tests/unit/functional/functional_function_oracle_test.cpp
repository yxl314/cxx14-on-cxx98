// ===========================================================================
// src/tests/unit/functional/functional_function_oracle_test.cpp
//
// 契约簇：function 的双标准 oracle 差分（cxx14/C++98 vs std/C++14）。
// 同一张用例表由两侧各自求值，运行期逐项比对「行为等价」。
// 标准依据：C++14 [func.wrap.func] 全节；已知语义差异（移动后源状态等）不进
// 本表，由 docs/test-contract/functional.md §2 的差异清单单独登记。
// ===========================================================================
#include <gtest/gtest.h>

#include <cxx14/functional/functional.hpp>

#include <typeinfo>
#include <utility>

namespace ct = cxx14;

#include "functional_function_oracle_cases.hpp"

#define FN_ORACLE_CASE(name, expr) { #name, (int)(expr) },
static const FN_FUNCTION_ORACLE_CASE fn_function_oracle_local_cases[] =
{
  FN_FUNCTION_ORACLE_CASE_LIST(FN_ORACLE_CASE)
};
#undef FN_ORACLE_CASE

TEST(FunctionalFunctionOracle, MatchesStdFunction)
{
  const FN_FUNCTION_ORACLE_CASE *__std = fn_function_oracle_std_cases();
  const int __std_count = fn_function_oracle_std_count();
  const int __local_count =
      (int)(sizeof(fn_function_oracle_local_cases) /
            sizeof(fn_function_oracle_local_cases[0]));
  ASSERT_EQ(__local_count, __std_count);
  for (int __i = 0; __i < __std_count; ++__i)
    {
      EXPECT_STREQ(fn_function_oracle_local_cases[__i].name,
                   __std[__i].name)
          << "case #" << __i;
      EXPECT_EQ(fn_function_oracle_local_cases[__i].value, __std[__i].value)
          << fn_function_oracle_local_cases[__i].name;
    }
}
