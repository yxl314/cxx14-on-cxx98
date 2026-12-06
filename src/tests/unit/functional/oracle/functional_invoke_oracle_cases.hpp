/* ===========================================================================
 * src/tests/unit/functional/oracle/functional_invoke_oracle_cases.hpp
 *
 * 双标准 oracle 差分（mem_fn 组）共享用例表声明。C++14 std 无公开 std::invoke
 * （C++17 设施），cxx14::invoke 只能在 gtest 侧黑盒验证、无法双标准对拍，故本组
 * 只对拍 std::mem_fn 与 cxx14::mem_fn 的行为等价。两侧在 include 前
 * 各自定义 `namespace ct = std;` / `namespace ct = cxx14;`，用例只经 `ct::`。
 * 纯 C++98 语法。
 * =========================================================================== */
#ifndef CXX14_TESTS_FUNCTIONAL_INVOKE_ORACLE_CASES_HPP
#define CXX14_TESTS_FUNCTIONAL_INVOKE_ORACLE_CASES_HPP 1

#include <cstdarg>
#include <memory>
#include <typeinfo>

struct FN_INVOKE_ORACLE_CASE
{
  const char *name;
  int value;
};

extern "C" const FN_INVOKE_ORACLE_CASE *fn_invoke_oracle_std_cases(void);
extern "C" int fn_invoke_oracle_std_count(void);

/* ---- 两侧共享输入对象 ---- */
struct FN_INVOKE_FUN2
{
  typedef int result_type;
  int operator()(int __a, int __b) const { return __a * 10 + __b; }
};

struct FN_INVOKE_WIDGET
{
  int m;
  explicit FN_INVOKE_WIDGET(int __v) : m(__v) {}
  int get() const { return m; }
  int add(int __d) const { return m + __d; }
  void set(int __v) { m = __v; }
  int sum(int __n, ...)
  {
    va_list __ap;
    va_start(__ap, __n);
    int __s = 0;
    for (int __i = 0; __i < __n; ++__i)
      __s += va_arg(__ap, int);
    va_end(__ap);
    return m + __s;
  }
};


/* ---- 用例实现（mem_fn 组：std::mem_fn 与 cxx14::mem_fn 行为对拍） ---- */
static int fn_invoke_case_memfn_0()
{
  FN_INVOKE_WIDGET __w(10);
  return ct::mem_fn(&FN_INVOKE_WIDGET::get)(__w);
}

static int fn_invoke_case_memfn_1()
{
  FN_INVOKE_WIDGET __w(10);
  int __d = 5;
  return ct::mem_fn(&FN_INVOKE_WIDGET::add)(__w, __d);
}

static int fn_invoke_case_memfn_data()
{
  FN_INVOKE_WIDGET __w(10);
  return ct::mem_fn(&FN_INVOKE_WIDGET::m)(__w);
}

static int fn_invoke_case_memfn_data_const()
{
  const FN_INVOKE_WIDGET __w(11);
  return (int)ct::mem_fn(&FN_INVOKE_WIDGET::m)(__w);
}

static int fn_invoke_case_memfn_refwrap()
{
  FN_INVOKE_WIDGET __w(7);
  int __d = 2;
#ifdef CXX14_ORACLE_STDREF_MEMFN_REFWRAP_VIA_GET
  /* 参考侧旧库兼容（GCC 5.4 / libstdc++ 20160609）：
   * libstdc++ 5.4 的 _Mem_fn 对 member function + reference_wrapper 存在
   * **已知重载二义**（“Handle reference wrappers” 与 “Handle smart pointers”
   * 两个 operator() 模板的约束在默认模板实参里，GCC 5.4 无法排序；GCC 6 的
   * __invoke 重构后修复，g++-9/15 与 clang 均已实测可编）。
   * 该旧库上没有等价的 refwrap 直传写法（显式指定 operator() 模板实参也会
   * 落到 `*refwrap` 路径而失败），故 std 参考侧改经 reference_wrapper::get()
   * 传入同一左值对象，可观察值（7+2=9）与产品侧 refwrap 路径完全一致。
   * 仅 stdref 在老 GCC 下定义该宏；产品侧、clang、新库仍走 refwrap 原路径。 */
  return ct::mem_fn(&FN_INVOKE_WIDGET::add)(ct::ref(__w).get(), __d);
#else
  return ct::mem_fn(&FN_INVOKE_WIDGET::add)(ct::ref(__w), __d);
#endif
}

static int fn_invoke_case_memfn_shared_ptr()
{
  ct::shared_ptr<FN_INVOKE_WIDGET> __sp =
      ct::make_shared<FN_INVOKE_WIDGET>(5);
  return ct::mem_fn(&FN_INVOKE_WIDGET::get)(__sp);
}

static int fn_invoke_case_memfn_vararg()
{
  FN_INVOKE_WIDGET __w(10);
  return ct::mem_fn(&FN_INVOKE_WIDGET::sum)(__w, 2, 3, 4);
}

static int fn_invoke_case_memfn_temp_object()
{
  /* 临时对象 + 右值实参（R2 行为；std 与 cxx14 都可调用） */
  return ct::mem_fn(&FN_INVOKE_WIDGET::add)(FN_INVOKE_WIDGET(5), 2);
}

static int fn_invoke_case_memfn_temp_data()
{
  return (int)ct::mem_fn(&FN_INVOKE_WIDGET::m)(FN_INVOKE_WIDGET(9));
}

static int fn_invoke_case_memfn_set_lvalue()
{
  FN_INVOKE_WIDGET __w(1);
  int __v = 5;
  ct::mem_fn(&FN_INVOKE_WIDGET::set)(__w, __v);
  return __w.m;
}

/* ---- 用例表 ---- */
#define FN_INVOKE_ORACLE_CASE_LIST(FN_CASE)                                    \
  FN_CASE(memfn_0, fn_invoke_case_memfn_0())                                   \
  FN_CASE(memfn_1, fn_invoke_case_memfn_1())                                   \
  FN_CASE(memfn_data, fn_invoke_case_memfn_data())                             \
  FN_CASE(memfn_data_const, fn_invoke_case_memfn_data_const())                 \
  FN_CASE(memfn_refwrap, fn_invoke_case_memfn_refwrap())                       \
  FN_CASE(memfn_shared_ptr, fn_invoke_case_memfn_shared_ptr())                 \
  FN_CASE(memfn_vararg, fn_invoke_case_memfn_vararg())                         \
  FN_CASE(memfn_temp_object, fn_invoke_case_memfn_temp_object())               \
  FN_CASE(memfn_temp_data, fn_invoke_case_memfn_temp_data())                   \
  FN_CASE(memfn_set_lvalue, fn_invoke_case_memfn_set_lvalue())

#endif /* CXX14_TESTS_FUNCTIONAL_INVOKE_ORACLE_CASES_HPP */
