// ===========================================================================
// shared_ptr_oracle_test.cpp —— shared_ptr 的双标准 oracle 差分。
// 同一张用例表由 cxx14/C++98 与 std/C++14 两侧各自求值，运行期逐项比对。
// 已知差异（-m32/void 边界、fancy pointer）不进入本表，见契约 §2。
// ===========================================================================
#include <gtest/gtest.h>

#include <cxx14/smart_ptr/smart_ptr.hpp>

#include <memory>
#include <utility>

namespace ct = cxx14;

#include "oracle/shared_ptr_oracle_cases.hpp"

#define SP_ORACLE_CASE(name, expr) { #name, (int)(expr) },
static const SP_SHARED_ORACLE_CASE sp_shared_oracle_local_cases[] =
{
  SP_SHARED_ORACLE_CASE_LIST(SP_ORACLE_CASE)
};
#undef SP_ORACLE_CASE

TEST(SmartPtrSharedPtrOracle, MatchesStdSharedPtr)
{
  const SP_SHARED_ORACLE_CASE *__std = sp_shared_oracle_std_cases();
  const int __std_count = sp_shared_oracle_std_count();
  const int __local_count =
      (int)(sizeof(sp_shared_oracle_local_cases) /
            sizeof(sp_shared_oracle_local_cases[0]));
  ASSERT_EQ(__local_count, __std_count);
  for (int __i = 0; __i < __std_count; ++__i)
    {
      EXPECT_STREQ(sp_shared_oracle_local_cases[__i].name, __std[__i].name)
          << "case #" << __i;
      EXPECT_EQ(sp_shared_oracle_local_cases[__i].value, __std[__i].value)
          << sp_shared_oracle_local_cases[__i].name;
    }
}
