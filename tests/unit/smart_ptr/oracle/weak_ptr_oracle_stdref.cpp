/* ===========================================================================
 * weak_ptr_oracle_stdref.cpp —— weak_ptr/owner_less/esft/atomic 组 oracle 的
 * std/C++14 参考侧。由 CMake 用 C++14 独立编译；只 include 标准库头 + 共享表。
 * =========================================================================== */
#include <memory>
#include <utility>

namespace ct = std;

/* task-184（ODR 卫生）：同 shared_ptr_oracle_stdref.cpp，按侧改名隔离
 * WK_ORACLE_ESFT（-flto -Wodr 实证的 ODR 违规）。*/
#define WK_ORACLE_USE_STD 1

#include "weak_ptr_oracle_cases.hpp"

#undef WK_ORACLE_USE_STD

#define SP_ORACLE_CASE(name, expr) { #name, (int)(expr) },
static const SP_WEAK_ORACLE_CASE sp_weak_oracle_cases[] =
{
  SP_WEAK_ORACLE_CASE_LIST(SP_ORACLE_CASE)
};
#undef SP_ORACLE_CASE

extern "C" const SP_WEAK_ORACLE_CASE *
sp_weak_oracle_std_cases(void)
{
  return sp_weak_oracle_cases;
}

extern "C" int
sp_weak_oracle_std_count(void)
{
  return (int)(sizeof(sp_weak_oracle_cases) /
               sizeof(sp_weak_oracle_cases[0]));
}
