/* ===========================================================================
 * functional_function_oracle_stdref.cpp —— function 组 oracle 的 std/C++14 参考侧。
 *
 * 本 TU 由 CMake 用 **C++14** 独立编译成 STATIC 库并链接进
 * cxx14_test_unit_functional_functional_function_oracle_test；参考侧只 include
 * 标准库头 + 本 oracle 目录内的共享用例表（禁止 include <cxx14/...>）。
 * =========================================================================== */
#include <functional>
#include <memory>
#include <typeinfo>
#include <utility>
#include <string>

namespace ct = std;

#include "functional_function_oracle_cases.hpp"

#define FN_ORACLE_CASE(name, expr) { #name, (int)(expr) },
static const FN_FUNCTION_ORACLE_CASE fn_function_oracle_cases[] =
{
  FN_FUNCTION_ORACLE_CASE_LIST(FN_ORACLE_CASE)
};
#undef FN_ORACLE_CASE

extern "C" const FN_FUNCTION_ORACLE_CASE *
fn_function_oracle_std_cases(void)
{
  return fn_function_oracle_cases;
}

extern "C" int
fn_function_oracle_std_count(void)
{
  return (int)(sizeof(fn_function_oracle_cases) /
               sizeof(fn_function_oracle_cases[0]));
}
