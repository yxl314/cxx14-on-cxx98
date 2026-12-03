/* ===========================================================================
 * unique_ptr_oracle_stdref.cpp —— unique_ptr 组 oracle 的 std/C++14 参考侧。
 * 由 CMake 用 C++14 独立编译成 STATIC 库；只 include 标准库头 + 共享用例表。
 * =========================================================================== */
#include <memory>
#include <utility>

namespace ct = std;

#include "unique_ptr_oracle_cases.hpp"

#define SP_ORACLE_CASE(name, expr) { #name, (int)(expr) },
static const SP_UNIQUE_ORACLE_CASE sp_unique_oracle_cases[] =
{
  SP_UNIQUE_ORACLE_CASE_LIST(SP_ORACLE_CASE)
};
#undef SP_ORACLE_CASE

extern "C" const SP_UNIQUE_ORACLE_CASE *
sp_unique_oracle_std_cases(void)
{
  return sp_unique_oracle_cases;
}

extern "C" int
sp_unique_oracle_std_count(void)
{
  return (int)(sizeof(sp_unique_oracle_cases) /
               sizeof(sp_unique_oracle_cases[0]));
}
