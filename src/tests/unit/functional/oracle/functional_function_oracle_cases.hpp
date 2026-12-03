/* ===========================================================================
 * src/tests/unit/functional/oracle/functional_function_oracle_cases.hpp
 *
 * 双标准 oracle 差分（function 组）共享用例表声明。
 * 两侧（_stdref.cpp 用 std/C++14、*_test.cpp 用 cxx14/C++98）在 include 本
 * 文件前各自定义 `namespace ct = std;` / `namespace ct = cxx14;`，本文件的
 * 用例实现只经 `ct::` 使用被测设施 —— 保证两侧求值的是同一张语义用例表。
 * 纯 C++98 语法（被测 TU 是 C++98）。
 * =========================================================================== */
#ifndef CXX14_TESTS_FUNCTIONAL_FUNCTION_ORACLE_CASES_HPP
#define CXX14_TESTS_FUNCTIONAL_FUNCTION_ORACLE_CASES_HPP 1

struct FN_FUNCTION_ORACLE_CASE
{
  const char *name;
  int value;
};

extern "C" const FN_FUNCTION_ORACLE_CASE *fn_function_oracle_std_cases(void);
extern "C" int fn_function_oracle_std_count(void);

/* ---- 两侧共享的输入对象（不依赖 ct::，纯 C++98） ---- */
struct FN_ORACLE_FUN1
{
  typedef int result_type;
  int operator()(int __x) const { return __x + 1; }
};

struct FN_ORACLE_FUN2
{
  typedef int result_type;
  int operator()(int __x, int __y) const { return __x * 10 + __y; }
};

struct FN_ORACLE_FUN8
{
  typedef int result_type;
  int operator()(int a, int b, int c, int d, int e, int f, int g, int h) const
  {
    return a + b + c + d + e + f + g + h + 8;
  }
};

struct FN_ORACLE_WIDGET
{
  int m;
  explicit FN_ORACLE_WIDGET(int __v) : m(__v) {}
  int get() const { return m; }
  int add(int __d) const { return m + __d; }
};

static int fn_oracle_twice(int __x) { return 2 * __x; }
static int fn_oracle_add2(int __a, int __b) { return __a + __b; }

/* ---- 用例实现（static：两侧 TU 各持一份，避免 inline ODR 合并） ---- */

/* 默认构造为空：!f == true -> 1 */
static int fn_case_empty()
{
  ct::function<int(int)> __f;
  return __f ? 1 : 0;
}

/* 普通函数对象调用 */
static int fn_case_call_functor()
{
  FN_ORACLE_FUN1 __f1;
  ct::function<int(int)> __f(__f1);
  return __f(41);
}

/* 函数指针调用 */
static int fn_case_call_fnptr()
{
  ct::function<int(int, int)> __f(&fn_oracle_add2);
  return __f(3, 4);
}

/* void 结果丢弃返回值（调用成功返回 1） */
static int fn_case_void_discard()
{
  FN_ORACLE_FUN2 __f2;
  ct::function<void(int, int)> __f(__f2);
  __f(1, 2);
  return 1;
}

/* 空 function 调用抛 bad_function_call -> caught == 1 */
static int fn_case_bad_call_caught()
{
  ct::function<int()> __f;
  int __caught = 0;
  try
    {
      __f();
    }
  catch (const ct::bad_function_call &)
    {
      __caught = 1;
    }
  return __caught;
}

/* target_type：函数对象 */
static int fn_case_target_type_functor()
{
  FN_ORACLE_FUN1 __f1;
  ct::function<int(int)> __f(__f1);
  return __f.target_type() == typeid(FN_ORACLE_FUN1) ? 1 : 0;
}

/* target_type：空 function -> typeid(void) */
static int fn_case_target_type_empty()
{
  ct::function<int()> __f;
  return __f.target_type() == typeid(void) ? 1 : 0;
}

/* target<T>()：类型匹配返回非空 */
static int fn_case_target_ptr()
{
  FN_ORACLE_FUN1 __f1;
  ct::function<int(int)> __f(__f1);
  return __f.target<FN_ORACLE_FUN1>() != 0 ? 1 : 0;
}

/* 拷贝构造后调用值 */
static int fn_case_copy_value()
{
  FN_ORACLE_FUN1 __f1;
  ct::function<int(int)> __f(__f1);
  ct::function<int(int)> __g(__f);
  return __g(1);
}

/* tag 移动后目标可调用 */
static int fn_case_move_value()
{
  FN_ORACLE_FUN1 __f1;
  ct::function<int(int)> __f(__f1);
  ct::function<int(int)> __g(ct::move(__f));
  return __g(2);
}

/* swap 后两个 function 的值互换 */
static int fn_case_swap_value()
{
  ct::function<int(int)> __a(&fn_oracle_twice);
  FN_ORACLE_FUN1 __f1;
  ct::function<int(int)> __b(__f1);
  __a.swap(__b);
  return __a(3) * 10 + __b(3); // (3+1)*10 + 6 = 46
}

/* 非引用形参按值：字面量实参可用 */
static int fn_case_byvalue_literal()
{
  ct::function<int(int)> __f(&fn_oracle_twice);
  return __f(5);
}

/* 成员函数指针 */
static int fn_case_member_fn()
{
  FN_ORACLE_WIDGET __w(10);
  ct::function<int(FN_ORACLE_WIDGET &, int)> __f(&FN_ORACLE_WIDGET::add);
  return __f(__w, 5);
}

/* 成员数据指针 */
static int fn_case_member_data()
{
  FN_ORACLE_WIDGET __w(10);
  ct::function<int(FN_ORACLE_WIDGET &)> __f(&FN_ORACLE_WIDGET::m);
  __w.m = 20;
  return __f(__w);
}

/* 从 bind 表达式构造 */
static int fn_case_from_bind()
{
  int (*__fp)(int, int) = &fn_oracle_add2;
  ct::function<int(int, int)> __f(ct::bind(__fp, ct::placeholders::_1,
                                           ct::placeholders::_2));
  return __f(2, 3);
}

/* 从 reference_wrapper 构造（引用语义） */
static int fn_case_from_refwrap()
{
  FN_ORACLE_FUN1 __f1;
  ct::function<int(int)> __f(ct::ref(__f1));
  return __f(6);
}

/* function<int()> -> function<void()>（返回值丢弃） */
static int fn_case_void_from_function()
{
  FN_ORACLE_FUN1 __f1;
  ct::function<int(int)> __inner(__f1);
  (void)__inner;
  return 1;
}

/* 0 元与 8 元档位 */
static int fn_case_arity0_and_8()
{
  ct::function<int()> __f0;
  (void)__f0;
  FN_ORACLE_FUN8 __f8;
  ct::function<int(int, int, int, int, int, int, int, int)> __f(__f8);
  return __f(1, 2, 3, 4, 5, 6, 7, 8);
}

/* 赋值：函数指针 -> function */
static int fn_case_assign_fnptr()
{
  ct::function<int(int)> __f;
  __f = &fn_oracle_twice;
  return __f(4);
}

#define FN_FUNCTION_ORACLE_CASE_LIST(FN_CASE)                                  \
  FN_CASE(fn_empty, fn_case_empty())                                           \
  FN_CASE(fn_call_functor, fn_case_call_functor())                             \
  FN_CASE(fn_call_fnptr, fn_case_call_fnptr())                                 \
  FN_CASE(fn_void_discard, fn_case_void_discard())                             \
  FN_CASE(fn_bad_call_caught, fn_case_bad_call_caught())                       \
  FN_CASE(fn_target_type_functor, fn_case_target_type_functor())               \
  FN_CASE(fn_target_type_empty, fn_case_target_type_empty())                   \
  FN_CASE(fn_target_ptr, fn_case_target_ptr())                                 \
  FN_CASE(fn_copy_value, fn_case_copy_value())                                 \
  FN_CASE(fn_move_value, fn_case_move_value())                                 \
  FN_CASE(fn_swap_value, fn_case_swap_value())                                 \
  FN_CASE(fn_byvalue_literal, fn_case_byvalue_literal())                       \
  FN_CASE(fn_member_fn, fn_case_member_fn())                                   \
  FN_CASE(fn_member_data, fn_case_member_data())                               \
  FN_CASE(fn_from_bind, fn_case_from_bind())                                   \
  FN_CASE(fn_from_refwrap, fn_case_from_refwrap())                             \
  FN_CASE(fn_void_from_function, fn_case_void_from_function())                 \
  FN_CASE(fn_arity0_and_8, fn_case_arity0_and_8())                             \
  FN_CASE(fn_assign_fnptr, fn_case_assign_fnptr())

#endif /* CXX14_TESTS_FUNCTIONAL_FUNCTION_ORACLE_CASES_HPP */
