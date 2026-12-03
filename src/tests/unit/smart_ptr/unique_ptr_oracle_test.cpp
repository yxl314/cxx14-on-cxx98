// ===========================================================================
// unique_ptr_oracle_test.cpp —— unique_ptr 的双标准 oracle 差分。
// 同一张用例表由 cxx14/C++98 与 std/C++14 两侧各自求值，运行期逐项比对。
// 已知差异（C++98 侧用 tag 移动载体、异常文本不同）不进入本表，见契约 §2。
// ===========================================================================
#include <gtest/gtest.h>

#include <cxx14/smart_ptr/smart_ptr.hpp>

#include <memory>
#include <utility>

namespace ct = cxx14;

#include "oracle/unique_ptr_oracle_cases.hpp"

#define SP_ORACLE_CASE(name, expr) { #name, (int)(expr) },
static const SP_UNIQUE_ORACLE_CASE sp_unique_oracle_local_cases[] =
{
  SP_UNIQUE_ORACLE_CASE_LIST(SP_ORACLE_CASE)
};
#undef SP_ORACLE_CASE

TEST(SmartPtrUniquePtrOracle, MatchesStdUniquePtr)
{
  const SP_UNIQUE_ORACLE_CASE *__std = sp_unique_oracle_std_cases();
  const int __std_count = sp_unique_oracle_std_count();
  const int __local_count =
      (int)(sizeof(sp_unique_oracle_local_cases) /
            sizeof(sp_unique_oracle_local_cases[0]));
  ASSERT_EQ(__local_count, __std_count);
  for (int __i = 0; __i < __std_count; ++__i)
    {
      EXPECT_STREQ(sp_unique_oracle_local_cases[__i].name, __std[__i].name)
          << "case #" << __i;
      EXPECT_EQ(sp_unique_oracle_local_cases[__i].value, __std[__i].value)
          << sp_unique_oracle_local_cases[__i].name;
    }
}
