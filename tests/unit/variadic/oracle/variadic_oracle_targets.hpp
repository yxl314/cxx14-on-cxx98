// ===========================================================================
// oracle/variadic_oracle_targets.hpp —— oracle 与单测共享的目标类型
// （纯 C++98 语法、不引用 cxx14 命名空间，故 C++14 参考侧也可原样 include）。
// ===========================================================================
#ifndef CXX14_TESTS_VARIADIC_ORACLE_TARGETS_HPP
#define CXX14_TESTS_VARIADIC_ORACLE_TARGETS_HPP 1

#include <cstddef>
#include <new>

namespace vtest
{

struct variadic_target
{
  static int ctor_calls;

  int arity;
  int sum;

  variadic_target() : arity(0), sum(0) { ++ctor_calls; }
  explicit variadic_target(int a1) : arity(1), sum(a1) { ++ctor_calls; }
  variadic_target(int a1, int a2) : arity(2), sum(a1 + a2) { ++ctor_calls; }
  variadic_target(int a1, int a2, int a3) : arity(3), sum(a1 + a2 + a3)
  {
    ++ctor_calls;
  }
  variadic_target(int a1, int a2, int a3, int a4)
      : arity(4), sum(a1 + a2 + a3 + a4)
  {
    ++ctor_calls;
  }
  variadic_target(int a1, int a2, int a3, int a4, int a5)
      : arity(5), sum(a1 + a2 + a3 + a4 + a5)
  {
    ++ctor_calls;
  }
  variadic_target(int a1, int a2, int a3, int a4, int a5, int a6)
      : arity(6), sum(a1 + a2 + a3 + a4 + a5 + a6)
  {
    ++ctor_calls;
  }
  variadic_target(int a1, int a2, int a3, int a4, int a5, int a6, int a7)
      : arity(7), sum(a1 + a2 + a3 + a4 + a5 + a6 + a7)
  {
    ++ctor_calls;
  }
  variadic_target(int a1, int a2, int a3, int a4, int a5, int a6, int a7,
                  int a8)
      : arity(8), sum(a1 + a2 + a3 + a4 + a5 + a6 + a7 + a8)
  {
    ++ctor_calls;
  }
};

struct mixed_target
{
  int i;
  char c;
  const char *s;
  bool f;
  mixed_target(int i, char c, const char *s, bool f) : i(i), c(c), s(s), f(f) {}
};

struct ref_writer
{
  int &ref;
  explicit ref_writer(int &r) : ref(r) {}
  void bump() { ++ref; }
};

struct cref_holder
{
  int v;
  explicit cref_holder(const int &x) : v(x) {}
};

struct array_reader
{
  const int *addr;
  int first;
  explicit array_reader(const int (&a)[3]) : addr(&a[0]), first(a[0]) {}
  int sum() const { return addr[0] + addr[1] + addr[2]; }
};

struct fn_user
{
  int (*fn)(int, int);
  explicit fn_user(int (&f)(int, int)) : fn(&f) {}
  int call(int a, int b) const { return fn(a, b); }
};

struct vol_reader
{
  int v;
  explicit vol_reader(const volatile int &x) : v(x) {}
};

struct widget_for_mem
{
  int m;
  widget_for_mem() : m(0) {}
  explicit widget_for_mem(int v) : m(v) {}
};

struct mem_user
{
  int widget_for_mem::*pm;
  explicit mem_user(int widget_for_mem::*const &p) : pm(p) {}
};

struct counted
{
  static int copies;
  int v;
  counted() : v(0) {}
  explicit counted(int x) : v(x) {}
  counted(const counted &o) : v(o.v) { ++copies; }
  counted &operator=(const counted &o)
  {
    v = o.v;
    ++copies;
    return *this;
  }
};

struct counted_holder
{
  counted value;
  explicit counted_holder(counted c) : value(c) {}
  counted_holder(counted c, int extra) : value(c) { value.v += extra; }
};

struct tag_source
{
  int v;
  explicit tag_source(int x) : v(x) {}
};

// 0~8 元函数类型转发目标（construct_param 的函数类型特化矩阵）
struct fn0_user
{
  int (*fn)();
  explicit fn0_user(int (&f)()) : fn(&f) {}
  int call() const { return fn(); }
};
struct fn1_user
{
  int (*fn)(int);
  explicit fn1_user(int (&f)(int)) : fn(&f) {}
  int call(int a) const { return fn(a); }
};
struct fn2_user
{
  int (*fn)(int, int);
  explicit fn2_user(int (&f)(int, int)) : fn(&f) {}
  int call(int a, int b) const { return fn(a, b); }
};
struct fn3_user
{
  int (*fn)(int, int, int);
  explicit fn3_user(int (&f)(int, int, int)) : fn(&f) {}
  int call(int a, int b, int c) const { return fn(a, b, c); }
};
struct fn4_user
{
  int (*fn)(int, int, int, int);
  explicit fn4_user(int (&f)(int, int, int, int)) : fn(&f) {}
  int call(int a, int b, int c, int d) const { return fn(a, b, c, d); }
};
struct fn5_user
{
  int (*fn)(int, int, int, int, int);
  explicit fn5_user(int (&f)(int, int, int, int, int)) : fn(&f) {}
  int call(int a, int b, int c, int d, int e) const { return fn(a, b, c, d, e); }
};
struct fn6_user
{
  int (*fn)(int, int, int, int, int, int);
  explicit fn6_user(int (&f)(int, int, int, int, int, int)) : fn(&f) {}
  int call(int a, int b, int c, int d, int e, int f) const
  {
    return fn(a, b, c, d, e, f);
  }
};
struct fn7_user
{
  int (*fn)(int, int, int, int, int, int, int);
  explicit fn7_user(int (&f)(int, int, int, int, int, int, int)) : fn(&f) {}
  int call(int a, int b, int c, int d, int e, int f, int g) const
  {
    return fn(a, b, c, d, e, f, g);
  }
};
struct fn8_user
{
  int (*fn)(int, int, int, int, int, int, int, int);
  explicit fn8_user(int (&f)(int, int, int, int, int, int, int, int))
      : fn(&f)
  {
  }
  int call(int a, int b, int c, int d, int e, int f, int g, int h) const
  {
    return fn(a, b, c, d, e, f, g, h);
  }
};

typedef int (*fn2ptr)(int, int);
typedef int fn2sig(int, int);

struct ptr_holder
{
  int (*fn)(int, int);
  explicit ptr_holder(int (*f)(int, int)) : fn(f) {}
};

// 8 元混合转发目标（引用/数组/函数类型/值/const/volatile/成员指针/函数指针）
struct giant_mix
{
  int &r;
  const int *arr;
  int (*fn)(int, int);
  int v;
  int c;
  int vol;
  int widget_for_mem::*pm;
  int (*fp)(int, int);
  giant_mix(int &r_, const int (&a)[2], fn2sig &f, int v_, int c_,
            const volatile int &vol_, int widget_for_mem::*pm_,
            int (*fp_)(int, int))
      : r(r_), arr(&a[0]), fn(&f), v(v_), c(c_), vol(vol_), pm(pm_), fp(fp_)
  {
  }
};

// 各元数构造函数都按 should_throw 抛异常的目标（异常传播矩阵用）。
struct throwing_by_arity
{
  static bool should_throw;
  throwing_by_arity() { maybe_throw(); }
  explicit throwing_by_arity(int) { maybe_throw(); }
  throwing_by_arity(int, int) { maybe_throw(); }
  throwing_by_arity(int, int, int) { maybe_throw(); }
  throwing_by_arity(int, int, int, int) { maybe_throw(); }
  throwing_by_arity(int, int, int, int, int) { maybe_throw(); }
  throwing_by_arity(int, int, int, int, int, int) { maybe_throw(); }
  throwing_by_arity(int, int, int, int, int, int, int) { maybe_throw(); }
  throwing_by_arity(int, int, int, int, int, int, int, int) { maybe_throw(); }
  static void maybe_throw()
  {
    if (should_throw)
      throw 7;
  }
};

struct throwing_ctor
{
  static bool should_throw;
  throwing_ctor()
  {
    if (should_throw)
      throw 42;
  }
};

// in_place 对齐存储（V-02 修复）：union 对齐必须 >= alignof(T)。
// C++98 无 alignas/dependent alignof 属性，用成员类型覆盖常见对齐档：
// long double 在 x86-64 上 alignof=16（修复前最大成员 double=8 → 对
// long double 做 placement new 未对齐 UB）；16 以上超对齐类型属 C++17
// 前环境边界（与库本体 aligned_storage 桶说明同口径）。
template <typename T>
union storage
{
  char bytes[sizeof(T)];
  void *p;
  long l;
  double d;
  long double ld;
  bool b;
};

} // namespace vtest

#endif // CXX14_TESTS_VARIADIC_ORACLE_TARGETS_HPP
