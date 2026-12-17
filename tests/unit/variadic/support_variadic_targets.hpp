// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#ifndef CXX14_TESTS_UNIT_VARIADIC_SUPPORT_VARIADIC_TARGETS_HPP
#define CXX14_TESTS_UNIT_VARIADIC_SUPPORT_VARIADIC_TARGETS_HPP 1

// variadic::construct 单元测试的共享目标类型与回调函数。
//
// 全部是测试脚手架：用公开类型表驱动 construct，观察“等价于 new T(args...)”
// 的可观察结果（构造元数、实参顺序、拷贝次数、写穿、绑定类别等）。
// 包含方式："unit/variadic/support_variadic_targets.hpp"。

#include <cxx14/variadic/variadic.hpp>

namespace vtest
{

// 0~8 元目标：不同元数的构造函数把实参按位权求和。
// 位权（1/10/100/...）使“实参顺序”成为可断言的可观察量，而不只是元数。
struct Recorder
{
  int arity;
  int sum;

  Recorder() : arity(0), sum(0) {}
  Recorder(int a1) : arity(1), sum(a1) {}
  Recorder(int a1, int a2) : arity(2), sum(a1 + a2 * 10) {}
  Recorder(int a1, int a2, int a3) : arity(3), sum(a1 + a2 * 10 + a3 * 100) {}
  Recorder(int a1, int a2, int a3, int a4)
    : arity(4), sum(a1 + a2 * 10 + a3 * 100 + a4 * 1000)
  {
  }
  Recorder(int a1, int a2, int a3, int a4, int a5)
    : arity(5), sum(a1 + a2 * 10 + a3 * 100 + a4 * 1000 + a5 * 10000)
  {
  }
  Recorder(int a1, int a2, int a3, int a4, int a5, int a6)
    : arity(6),
      sum(a1 + a2 * 10 + a3 * 100 + a4 * 1000 + a5 * 10000 + a6 * 100000)
  {
  }
  Recorder(int a1, int a2, int a3, int a4, int a5, int a6, int a7)
    : arity(7),
      sum(a1 + a2 * 10 + a3 * 100 + a4 * 1000 + a5 * 10000 + a6 * 100000 +
          a7 * 1000000)
  {
  }
  Recorder(int a1, int a2, int a3, int a4, int a5, int a6, int a7, int a8)
    : arity(8),
      sum(a1 + a2 * 10 + a3 * 100 + a4 * 1000 + a5 * 10000 + a6 * 100000 +
          a7 * 1000000 + a8 * 10000000)
  {
  }
};

// 混合类型 4 元目标：实参类型与类型表逐位一致时按位保存。
struct Mixed4
{
  Mixed4(int an_int, double a_double, const char* a_text, char a_char)
    : i(an_int), d(a_double), text(a_text), c(a_char)
  {
  }

  int i;
  double d;
  const char* text;
  char c;
};

// 构造函数抛异常的目标（0~8 元各抛自己的元数编号，仅用于验证异常原样透传）。
struct Thrower
{
  Thrower() { throw 0; }
  Thrower(int) { throw 1; }
  Thrower(int, int) { throw 2; }
  Thrower(int, int, int) { throw 3; }
  Thrower(int, int, int, int) { throw 4; }
  Thrower(int, int, int, int, int) { throw 5; }
  Thrower(int, int, int, int, int, int) { throw 6; }
  Thrower(int, int, int, int, int, int, int) { throw 7; }
  Thrower(int, int, int, int, int, int, int, int) { throw 8; }
};

// 拷贝计数：进程内共享（inline 函数里的局部静态量对全程序唯一）。
inline int& copy_ctor_count()
{
  static int count = 0;
  return count;
}

inline void reset_copy_ctor_count() { copy_ctor_count() = 0; }

struct CopyCounter
{
  explicit CopyCounter(int initial = 0) : value(initial) {}

  CopyCounter(const CopyCounter& other) : value(other.value)
  {
    ++copy_ctor_count();
  }

  int value;
};

// 目标按值形参：构造期间恰好发生一次拷贝（无额外拷贝）时 copies == 1。
struct CopySink1
{
  explicit CopySink1(CopyCounter c) : copies(copy_ctor_count()), value(c.value)
  {
  }

  int copies;
  int value;
};

struct CopySink2
{
  CopySink2(CopyCounter, CopyCounter) : copies(copy_ctor_count()) {}

  int copies;
};

// 两个构造函数分别绑定 int& / const int&：用重载选择结果证明值元素按 const A&
// 转发（若实现按 A& 转发，非 const 重载会胜出）。
struct ConstPicky
{
  explicit ConstPicky(int&) : bound_to_const_reference(false) {}
  explicit ConstPicky(const int&) : bound_to_const_reference(true) {}

  bool bound_to_const_reference;
};

// 引用元素目标：写穿原对象。
struct RefTarget
{
  explicit RefTarget(int& r) : pointer(&r) { ++r; }

  int* pointer;
};

// 函数类型元素 0~8 形参矩阵：目标按函数指针保存并当场调用一次。
struct FnCall
{
  explicit FnCall(int (*f)()) : result(f()) {}
  explicit FnCall(int (*f)(int)) : result(f(1)) {}
  explicit FnCall(int (*f)(int, int)) : result(f(1, 2)) {}
  explicit FnCall(int (*f)(int, int, int)) : result(f(1, 2, 3)) {}
  explicit FnCall(int (*f)(int, int, int, int)) : result(f(1, 2, 3, 4)) {}
  explicit FnCall(int (*f)(int, int, int, int, int)) : result(f(1, 2, 3, 4, 5)) {}
  explicit FnCall(int (*f)(int, int, int, int, int, int))
    : result(f(1, 2, 3, 4, 5, 6))
  {
  }
  explicit FnCall(int (*f)(int, int, int, int, int, int, int))
    : result(f(1, 2, 3, 4, 5, 6, 7))
  {
  }
  explicit FnCall(int (*f)(int, int, int, int, int, int, int, int))
    : result(f(1, 2, 3, 4, 5, 6, 7, 8))
  {
  }

  int result;
};

inline int fn0() { return 100; }
inline int fn1(int a1) { return 100 + a1; }
inline int fn2(int a1, int a2) { return 100 + a1 + a2; }
inline int fn3(int a1, int a2, int a3) { return 100 + a1 + a2 + a3; }
inline int fn4(int a1, int a2, int a3, int a4)
{
  return 100 + a1 + a2 + a3 + a4;
}
inline int fn5(int a1, int a2, int a3, int a4, int a5)
{
  return 100 + a1 + a2 + a3 + a4 + a5;
}
inline int fn6(int a1, int a2, int a3, int a4, int a5, int a6)
{
  return 100 + a1 + a2 + a3 + a4 + a5 + a6;
}
inline int fn7(int a1, int a2, int a3, int a4, int a5, int a6, int a7)
{
  return 100 + a1 + a2 + a3 + a4 + a5 + a6 + a7;
}
inline int fn8(int a1, int a2, int a3, int a4, int a5, int a6, int a7, int a8)
{
  return 100 + a1 + a2 + a3 + a4 + a5 + a6 + a7 + a8;
}

// 数组元素目标：以 const int(&)[4] 绑定，记录首元素地址与和。
struct ArrayTarget
{
  explicit ArrayTarget(const int (&a)[4])
    : first(&a[0]), sum(a[0] + a[1] + a[2] + a[3])
  {
  }

  const int* first;
  int sum;
};

// volatile 元素目标：只读访问 volatile 原对象。
struct VolatileTarget
{
  explicit VolatileTarget(const volatile int& v) : read_value(v) {}

  int read_value;
};

// 成员指针元素目标。
struct MemberHolder
{
  int member;
};

struct MemberPointerTarget
{
  explicit MemberPointerTarget(int MemberHolder::* const& pm) : pointer(pm) {}

  int MemberHolder::* pointer;
};

// 含裸逗号类型实参的正向对照类型（先 typedef 中转再喂宏；宏实参里没有逗号）。
template <typename A, typename B>
struct pair_like
{
  typedef A first;
  typedef B second;
};

} // namespace vtest

#endif // CXX14_TESTS_UNIT_VARIADIC_SUPPORT_VARIADIC_TARGETS_HPP
