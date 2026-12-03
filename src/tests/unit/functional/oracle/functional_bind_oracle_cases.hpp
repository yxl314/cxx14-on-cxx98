/* ===========================================================================
 * src/tests/unit/functional/oracle/functional_bind_oracle_cases.hpp
 *
 * 双标准 oracle 差分（bind 组）共享用例表声明。两侧在 include 前各自定义
 * `namespace ct = std;` / `namespace ct = cxx14;`，用例实现只经 `ct::`。
 * 纯 C++98 语法。
 * =========================================================================== */
#ifndef CXX14_TESTS_FUNCTIONAL_BIND_ORACLE_CASES_HPP
#define CXX14_TESTS_FUNCTIONAL_BIND_ORACLE_CASES_HPP 1

#include <cstring>
#include <typeinfo>

struct FN_BIND_ORACLE_CASE
{
  const char *name;
  int value;
};

extern "C" const FN_BIND_ORACLE_CASE *fn_bind_oracle_std_cases(void);
extern "C" int fn_bind_oracle_std_count(void);

/* ---- 两侧共享输入对象 ---- */
struct FN_BIND_FUN2
{
  typedef int result_type;
  int operator()(int __a, int __b) const { return __a * 10 + __b; }
};

struct FN_BIND_FUN8
{
  typedef int result_type;
  int operator()(int a, int b, int c, int d, int e, int f, int g, int h) const
  {
    return a + b + c + d + e + f + g + h + 8;
  }
};

struct FN_BIND_WIDGET
{
  int m;
  explicit FN_BIND_WIDGET(int __v) : m(__v) {}
  int add(int __d) const { return m + __d; }
};

struct FN_BIND_HELPER
{
  int base;
  explicit FN_BIND_HELPER(int __b) : base(__b) {}
  int add(int __x) const { return base + __x; }
};

static int fn_bind_add2(int __a, int __b) { return __a + __b; }
static int fn_bind_twice(int __x) { return 2 * __x; }
static int fn_bind_len(const char *__s) { return (int)std::strlen(__s); }
static void fn_bind_assign(int &__dst, int __v) { __dst = __v; }

/* const 绑定对象调用（BUG-FUNCTIONAL-010） */
template <typename _B>
static int fn_bind_call_const0(const _B &__b)
{
  return __b();
}

template <typename _B, typename _A1>
static int fn_bind_call_const1(const _B &__b, _A1 &__a1)
{
  return __b(__a1);
}

/* 占位符/绑定表达式 traits（黑盒：模板推导 + 公开 traits） */
template <typename _Tp>
static int fn_bind_is_bind_expr(const _Tp &)
{
  return ct::is_bind_expression<_Tp>::value ? 1 : 0;
}

template <typename _Tp>
static int fn_bind_placeholder_index(const _Tp &)
{
  return ct::is_placeholder<_Tp>::value;
}

/* ---- 用例实现 ---- */
static int fn_bind_case_values()
{
  FN_BIND_FUN2 __f2;
  return ct::bind(__f2, 3, 4)();
}

static int fn_bind_case_reorder()
{
  FN_BIND_FUN2 __f2;
  int __a = 2, __b = 3;
  return ct::bind(__f2, ct::placeholders::_2, ct::placeholders::_1)(__a, __b);
}

static int fn_bind_case_duplicate_placeholder()
{
  int __a = 2;
  return ct::bind(&fn_bind_add2, ct::placeholders::_1,
                  ct::placeholders::_1)(__a);
}

static int fn_bind_case_mixed_value_placeholder()
{
  int __b = 3;
  return ct::bind(&fn_bind_add2, 2, ct::placeholders::_1)(__b);
}

static int fn_bind_case_nested()
{
  int __a = 2, __b = 3;
  return ct::bind(&fn_bind_add2,
                  ct::bind(&fn_bind_twice, ct::placeholders::_1),
                  ct::bind(&fn_bind_add2, ct::placeholders::_1,
                           ct::placeholders::_2))(__a, __b);
}

static int fn_bind_case_member_fn()
{
  FN_BIND_WIDGET __w(10);
  int __d = 5;
  return ct::bind(&FN_BIND_WIDGET::add, __w, ct::placeholders::_1)(__d);
}

static int fn_bind_case_member_data_ref()
{
  FN_BIND_WIDGET __w(1);
  ct::bind(&FN_BIND_WIDGET::m, ct::placeholders::_1)(__w) = 7;
  return __w.m;
}

static int fn_bind_case_string_decay()
{
  return ct::bind(&fn_bind_len, "hello")();
}

static int fn_bind_case_ref_mutation()
{
  int __x = 1;
  ct::bind(&fn_bind_assign, ct::ref(__x), 9)();
  return __x;
}

static int fn_bind_case_explicit_result()
{
  int __a = 5;
  long __r = ct::bind<long>(&fn_bind_twice, ct::placeholders::_1)(__a);
  return (int)__r;
}

static int fn_bind_case_eight_args()
{
  FN_BIND_FUN8 __f8;
  int __a1 = 1, __a2 = 2, __a3 = 3, __a4 = 4, __a5 = 5, __a6 = 6,
      __a7 = 7, __a8 = 8;
  /* C++98 边界：bind 结果的调用实参按左值引用接收（std 侧转发引用可接右值） */
  return ct::bind(__f8, ct::placeholders::_1, ct::placeholders::_2,
                  ct::placeholders::_3, ct::placeholders::_4,
                  ct::placeholders::_5, ct::placeholders::_6,
                  ct::placeholders::_7, ct::placeholders::_8)(
      __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8);
}

static int fn_bind_case_const_binder()
{
  int __a = 3;
  return fn_bind_call_const1(
      ct::bind(&fn_bind_twice, ct::placeholders::_1), __a);
}

static int fn_bind_case_traits()
{
  return fn_bind_is_bind_expr(ct::bind(&fn_bind_add2, 1, 2)) * 10 +
         fn_bind_placeholder_index(ct::placeholders::_1);
}

#define FN_BIND_ORACLE_CASE_LIST(FN_CASE)                                      \
  FN_CASE(bind_values, fn_bind_case_values())                                  \
  FN_CASE(bind_reorder, fn_bind_case_reorder())                                \
  FN_CASE(bind_duplicate_placeholder,                                          \
          fn_bind_case_duplicate_placeholder())                                \
  FN_CASE(bind_mixed_value_placeholder,                                        \
          fn_bind_case_mixed_value_placeholder())                              \
  FN_CASE(bind_nested, fn_bind_case_nested())                                  \
  FN_CASE(bind_member_fn, fn_bind_case_member_fn())                            \
  FN_CASE(bind_member_data_ref, fn_bind_case_member_data_ref())                \
  FN_CASE(bind_string_decay, fn_bind_case_string_decay())                      \
  FN_CASE(bind_ref_mutation, fn_bind_case_ref_mutation())                      \
  FN_CASE(bind_explicit_result, fn_bind_case_explicit_result())                \
  FN_CASE(bind_eight_args, fn_bind_case_eight_args())                          \
  FN_CASE(bind_const_binder, fn_bind_case_const_binder())                      \
  FN_CASE(bind_traits, fn_bind_case_traits())

#endif /* CXX14_TESTS_FUNCTIONAL_BIND_ORACLE_CASES_HPP */
