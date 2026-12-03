// ===========================================================================
// src/tests/unit/functional/oracle/functional_test_util.hpp
//
// functional 模块契约测试的共享辅助类型（纯 C++98；由各 *_test.cpp 在 include
// 公开聚合头之后 include）。放在 oracle/ 目录是因为 test_scope_matrix 只允许
// 模块目录顶层放 *_test.cpp，辅助资产统一进 oracle/ 路径白名单。
//
// 只定义"被测行为需要的输入对象"，不包含任何 cxx14:: 实现细节依赖。
// ===========================================================================
#ifndef CXX14_TESTS_FUNCTIONAL_TEST_UTIL_HPP
#define CXX14_TESTS_FUNCTIONAL_TEST_UTIL_HPP 1

#include <cstdarg>
#include <cstddef>
#include <cstring>

namespace fntest
{

// ---------------------------------------------------------------------------
// 计数设施：function 拷贝/析构平衡、拷贝计数断言
// ---------------------------------------------------------------------------
// 计数设施：C++98 头文件里不能放需要定义的静态成员（多 TU 会重复定义），
// 用函数内静态变量承载。
inline int &count_ctor() { static int __v = 0; return __v; }
inline int &count_dtor() { static int __v = 0; return __v; }
inline int &count_copy() { static int __v = 0; return __v; }
inline int &count_assign() { static int __v = 0; return __v; }
inline void count_reset()
{
  count_ctor() = 0;
  count_dtor() = 0;
  count_copy() = 0;
  count_assign() = 0;
}

struct counted_functor
{
  typedef int result_type;
  int v;

  counted_functor() : v(0) { ++count_ctor(); }
  explicit counted_functor(int __v) : v(__v) { ++count_ctor(); }
  counted_functor(const counted_functor &__o) : v(__o.v)
  {
    ++count_ctor();
    ++count_copy();
  }
  counted_functor &operator=(const counted_functor &__o)
  {
    v = __o.v;
    ++count_assign();
    return *this;
  }
  ~counted_functor() { ++count_dtor(); }

  int operator()(int __x) const { return v + __x; }
};

// 只可移动（tag 载体）、不可拷贝的可调用体：验证 function 的 tag 移动构造。
struct move_only_functor
{
  typedef int result_type;
  int v;

  explicit move_only_functor(int __v) : v(__v) {}
  move_only_functor(const cxx14::tag<move_only_functor> &__o)
      : v(__o.get().v)
  {
    __o.get().v = -1;
  }
  move_only_functor &operator=(const cxx14::tag<move_only_functor> &__o)
  {
    v = __o.get().v;
    __o.get().v = -1;
    return *this;
  }
  int operator()(int __x) const { return v + __x; }

private:
  move_only_functor(const move_only_functor &);
  move_only_functor &operator=(const move_only_functor &);
};

// ---------------------------------------------------------------------------
// 0~8 元普通可调用体（带 result_type；sum 值 = 各实参加权和，便于校验实参顺序）
// ---------------------------------------------------------------------------
struct fun0
{
  typedef int result_type;
  int operator()() const { return 100; }
};

struct fun1
{
  typedef int result_type;
  int operator()(int __a1) const { return __a1 + 1; }
};

struct fun2
{
  typedef int result_type;
  int operator()(int __a1, int __a2) const { return __a1 * 10 + __a2; }
};

struct fun3
{
  typedef int result_type;
  int operator()(int __a1, int __a2, int __a3) const
  {
    return __a1 * 100 + __a2 * 10 + __a3;
  }
};

struct fun4
{
  typedef int result_type;
  int operator()(int __a1, int __a2, int __a3, int __a4) const
  {
    return __a1 * 1000 + __a2 * 100 + __a3 * 10 + __a4;
  }
};

struct fun5
{
  typedef int result_type;
  int operator()(int __a1, int __a2, int __a3, int __a4, int __a5) const
  {
    return __a1 + __a2 * 2 + __a3 * 3 + __a4 * 4 + __a5 * 5;
  }
};

struct fun6
{
  typedef int result_type;
  int operator()(int __a1, int __a2, int __a3, int __a4, int __a5,
                 int __a6) const
  {
    return __a1 + __a2 + __a3 + __a4 + __a5 + __a6 + 6;
  }
};

struct fun7
{
  typedef int result_type;
  int operator()(int __a1, int __a2, int __a3, int __a4, int __a5, int __a6,
                 int __a7) const
  {
    return __a1 + __a2 + __a3 + __a4 + __a5 + __a6 + __a7 + 7;
  }
};

struct fun8
{
  typedef int result_type;
  int operator()(int __a1, int __a2, int __a3, int __a4, int __a5, int __a6,
                 int __a7, int __a8) const
  {
    return __a1 + __a2 + __a3 + __a4 + __a5 + __a6 + __a7 + __a8 + 8;
  }
};

// 完全不可调用的类型（用于 function 构造的 Lvalue-Callable 约束验证）。
struct not_callable
{
  int v;
  explicit not_callable(int __x) : v(__x) {}
};

// 无 result_type 的可调用体（C++98 弱结果类型边界；function 直接调用仍可用）。
struct noresult1
{
  int operator()(int __x) const { return __x + 3; }
};

// 不带 result_type 的 2 元函子。
struct noresult2
{
  int operator()(int __x, int __y) const { return __x * __y; }
};

// ---------------------------------------------------------------------------
// 自由函数
// ---------------------------------------------------------------------------
inline int add2(int __a, int __b) { return __a + __b; }
inline int sub2(int __a, int __b) { return __a - __b; }
inline int twice(int __x) { return 2 * __x; }
inline int square(int __x) { return __x * __x; }
inline void bump(int &__x) { ++__x; }
inline void inc_ref(int &__x) { ++__x; }
inline int take_const_ref(const int &__x) { return __x; }
inline int sum8(int __a1, int __a2, int __a3, int __a4, int __a5, int __a6,
                int __a7, int __a8)
{
  return __a1 + __a2 + __a3 + __a4 + __a5 + __a6 + __a7 + __a8;
}
inline int nullary() { return 42; }
inline const char *identity_cstr(const char *__s) { return __s; }
inline int char_len(const char *__s) { return (int)std::strlen(__s); }
inline int first_of(const int *__p) { return __p[0]; }

// 0~8 元自由函数（function/void handler/函数指针 handler 逐档实例化用）。
inline int free0() { return 10; }
inline int free1(int __a1) { return 10 + __a1; }
inline int free2(int __a1, int __a2) { return 10 + __a1 + __a2; }
inline int free3(int __a1, int __a2, int __a3)
{
  return 10 + __a1 + __a2 + __a3;
}
inline int free4(int __a1, int __a2, int __a3, int __a4)
{
  return 10 + __a1 + __a2 + __a3 + __a4;
}
inline int free5(int __a1, int __a2, int __a3, int __a4, int __a5)
{
  return 10 + __a1 + __a2 + __a3 + __a4 + __a5;
}
inline int free6(int __a1, int __a2, int __a3, int __a4, int __a5, int __a6)
{
  return 10 + __a1 + __a2 + __a3 + __a4 + __a5 + __a6;
}
inline int free7(int __a1, int __a2, int __a3, int __a4, int __a5, int __a6,
                 int __a7)
{
  return 10 + __a1 + __a2 + __a3 + __a4 + __a5 + __a6 + __a7;
}
inline int free8(int __a1, int __a2, int __a3, int __a4, int __a5, int __a6,
                 int __a7, int __a8)
{
  return 10 + __a1 + __a2 + __a3 + __a4 + __a5 + __a6 + __a7 + __a8;
}

inline void vfree0() {}
inline void vfree1(int) {}
inline void vfree2(int, int) {}
inline void vfree3(int, int, int) {}
inline void vfree4(int, int, int, int) {}
inline void vfree5(int, int, int, int, int) {}
inline void vfree6(int, int, int, int, int, int) {}
inline void vfree7(int, int, int, int, int, int, int) {}
inline void vfree8(int, int, int, int, int, int, int, int) {}

// ---------------------------------------------------------------------------
// 成员函数 / 成员数据对象
// ---------------------------------------------------------------------------
struct widget
{
  int m;

  widget() : m(0) {}
  explicit widget(int __v) : m(__v) {}

  int get() const { return m; }
  int add(int __d) const { return m + __d; }
  int mul(int __x, int __y) { return m * __x * __y; }
  void set(int __v) { m = __v; }
  int sum(int __n, ...)
  {
    va_list __ap;
    va_start(__ap, __n);
    int __s = 0;
    for (int __i = 0; __i < __n; ++__i)
      __s += va_arg(__ap, int);
    va_end(__ap);
    return __s + m;
  }
  int &data_ref() { return m; }
  void incr(int &__r)
  {
    m += __r;
    ++__r;
  }
  void reset() { m = 0; }

  int arr[3];
};

// const / volatile / const volatile 成员函数（invoke/mem_fn 的 cv 分派）。
struct cv_holder
{
  int v;
  explicit cv_holder(int __x) : v(__x) {}

  int get() const { return v; }
  int get_nc() { return v; }
  int get_v() volatile { return v; }
  int get_cv() const volatile { return v; }
  int data;
};

struct widget_derived : widget
{
  explicit widget_derived(int __v) : widget(__v) {}
  int extra() const { return m * 100; }
};

// 可变参数成员函数（用于 invoke/mem_fn 的变参档位）
struct vararg_holder
{
  int base;
  explicit vararg_holder(int __b) : base(__b) {}
  int vsum(int __n, ...)
  {
    va_list __ap;
    va_start(__ap, __n);
    int __s = 0;
    for (int __i = 0; __i < __n; ++__i)
      __s += va_arg(__ap, int);
    va_end(__ap);
    return base + __s;
  }
};

// const 成员数据 / const 成员函数
struct const_holder
{
  int v;
  explicit const_holder(int __x) : v(__x) {}
  int get() const { return v; }
  int ref_result() const { return v; }
};

// 0~8 元成员函数族：供 function 的成员函数指针 handler 逐档实例化
// （签名 = R(Class&, A...)，类实参上限 8 => 成员函数实参覆盖 0~7 元）。
struct arity_holder
{
  int base;
  explicit arity_holder(int __b) : base(__b) {}

  int call0() { return base; }
  int call1(int __a1) { return base + __a1; }
  int call2(int __a1, int __a2) { return base + __a1 + __a2; }
  int call3(int __a1, int __a2, int __a3)
  {
    return base + __a1 + __a2 + __a3;
  }
  int call4(int __a1, int __a2, int __a3, int __a4)
  {
    return base + __a1 + __a2 + __a3 + __a4;
  }
  int call5(int __a1, int __a2, int __a3, int __a4, int __a5)
  {
    return base + __a1 + __a2 + __a3 + __a4 + __a5;
  }
  int call6(int __a1, int __a2, int __a3, int __a4, int __a5, int __a6)
  {
    return base + __a1 + __a2 + __a3 + __a4 + __a5 + __a6;
  }
  int call7(int __a1, int __a2, int __a3, int __a4, int __a5, int __a6,
            int __a7)
  {
    return base + __a1 + __a2 + __a3 + __a4 + __a5 + __a6 + __a7;
  }
};

// 7 元成员函数（对象 + 7 实参 = mem_fn/invoke 的 8 元上限档位；C++98 定长
// 分派的 B 类边界：8 参成员函数需要 9 元 dump，超出公开上限）。
struct arity7_holder
{
  int base;
  explicit arity7_holder(int __b) : base(__b) {}
  int call7(int __a1, int __a2, int __a3, int __a4, int __a5, int __a6,
            int __a7)
  {
    return __a1 + __a2 + __a3 + __a4 + __a5 + __a6 + __a7 + base;
  }
};

} // namespace fntest

#endif // CXX14_TESTS_FUNCTIONAL_TEST_UTIL_HPP
