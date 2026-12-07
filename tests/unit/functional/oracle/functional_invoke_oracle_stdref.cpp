/* ===========================================================================
 * functional_invoke_oracle_stdref.cpp —— invoke/mem_fn 组 oracle 的
 * std/C++14 参考侧。只 include 标准库头 + 共享用例表。
 * =========================================================================== */
#include <functional>
#include <memory>
#include <typeinfo>
#include <utility>
#include <cstring>

/* 参考侧旧库兼容：GCC 5.4（libstdc++ 20160609）的 _Mem_fn 对 reference_wrapper
 * 存在已知重载二义（详见 shared cases hpp 中 memfn_refwrap 用例的注释）。
 * clang 3.8 虽然也用 libstdc++ 5.4 头，但其重载解析不受影响，故排除 __clang__；
 * g++-9/g++-15 的 __GLIBCXX__ 已远新于阈值，不触发。 */
#if defined(__GLIBCXX__) && defined(__GNUC__) && !defined(__clang__) && \
    (__GLIBCXX__ < 20170101)
#  define CXX14_ORACLE_STDREF_MEMFN_REFWRAP_VIA_GET 1
#endif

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
