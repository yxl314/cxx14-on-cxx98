/* ===========================================================================
 * functional_invoke_oracle_stdref.cpp —— invoke/mem_fn 组 oracle 的
 * std/C++14 参考侧。只 include 标准库头 + 共享用例表。
 * =========================================================================== */
#include <functional>
#include <memory>
#include <typeinfo>
#include <utility>
#include <cstring>

namespace ct = std;

#include "functional_invoke_oracle_cases.hpp"

#define FN_ORACLE_CASE(name, expr) { #name, (int)(expr) },
static const FN_INVOKE_ORACLE_CASE fn_invoke_oracle_cases[] =
{
  FN_INVOKE_ORACLE_CASE_LIST(FN_ORACLE_CASE)
};
#undef FN_ORACLE_CASE

extern "C" const FN_INVOKE_ORACLE_CASE *
fn_invoke_oracle_std_cases(void)
{
  return fn_invoke_oracle_cases;
}

extern "C" int
fn_invoke_oracle_std_count(void)
{
  return (int)(sizeof(fn_invoke_oracle_cases) /
               sizeof(fn_invoke_oracle_cases[0]));
}
