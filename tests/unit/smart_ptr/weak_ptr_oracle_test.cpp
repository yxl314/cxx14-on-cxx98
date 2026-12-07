// ===========================================================================
// weak_ptr_oracle_test.cpp —— weak_ptr / owner_less / enable_shared_from_this /
// shared_ptr 原子自由函数的双标准 oracle 差分（std 参考侧独立 C++14 编译）。
// ===========================================================================
#include <gtest/gtest.h>

#include <cxx14/smart_ptr/smart_ptr.hpp>

#include <memory>
#include <utility>

namespace ct = cxx14;

#include "oracle/weak_ptr_oracle_cases.hpp"

#define SP_ORACLE_CASE(name, expr) { #name, (int)(expr) },
static const SP_WEAK_ORACLE_CASE sp_weak_oracle_local_cases[] =
{
  SP_WEAK_ORACLE_CASE_LIST(SP_ORACLE_CASE)
};
#undef SP_ORACLE_CASE

TEST(SmartPtrWeakPtrOracle, MatchesStdWeakPtr)
{
  const SP_WEAK_ORACLE_CASE *__std = sp_weak_oracle_std_cases();
  const int __std_count = sp_weak_oracle_std_count();
  const int __local_count =
      (int)(sizeof(sp_weak_oracle_local_cases) /
            sizeof(sp_weak_oracle_local_cases[0]));
  ASSERT_EQ(__local_count, __std_count);
  for (int __i = 0; __i < __std_count; ++__i)
    {
      EXPECT_STREQ(sp_weak_oracle_local_cases[__i].name, __std[__i].name)
          << "case #" << __i;
      EXPECT_EQ(sp_weak_oracle_local_cases[__i].value, __std[__i].value)
          << sp_weak_oracle_local_cases[__i].name;
    }
}
