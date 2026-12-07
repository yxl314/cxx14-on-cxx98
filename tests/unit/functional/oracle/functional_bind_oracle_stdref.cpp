/* ===========================================================================
 * functional_bind_oracle_stdref.cpp —— bind 组 oracle 的 std/C++14 参考侧。
 * 由 CMake 用 C++14 独立编译成 STATIC 库；只 include 标准库头 + 共享用例表。
 * =========================================================================== */
#include <functional>
#include <memory>
#include <typeinfo>
#include <utility>
#include <cstring>

namespace ct = std;

#include "functional_bind_oracle_cases.hpp"

#define FN_ORACLE_CASE(name, expr) { #name, (int)(expr) },
static const FN_BIND_ORACLE_CASE fn_bind_oracle_cases[] =
{
  FN_BIND_ORACLE_CASE_LIST(FN_ORACLE_CASE)
};
#undef FN_ORACLE_CASE

extern "C" const FN_BIND_ORACLE_CASE *
fn_bind_oracle_std_cases(void)
{
  return fn_bind_oracle_cases;
}

extern "C" int
fn_bind_oracle_std_count(void)
{
  return (int)(sizeof(fn_bind_oracle_cases) / sizeof(fn_bind_oracle_cases[0]));
}
