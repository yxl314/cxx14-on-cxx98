// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// functional 模块 const 属性 1.1.1 回归测试：const 可调用对象可用性、
// const 成员函数、const/non-const 边界、const 返回类型，以及 const 绑定对象
// 的 const 调用路径（不再 const_cast 转发到非 const 版本）。
//
// 契约行：docs/test-contract/functional.md #15 / #16 / #17 / #20 / #21 / #23 /
// #30 / #33 / #43 / #44 / #46 / #47。
// 只包含模块聚合头 <cxx14/functional/functional.hpp>。

#include <gtest/gtest.h>

#include <cxx14/functional/functional.hpp>

#include <typeinfo>

namespace
{

template <typename _A, typename _B>
struct same_type
{
  enum result
  {
    value = 0
  };
};

template <typename _A>
struct same_type<_A, _A>
{
  enum result
  {
    value = 1
  };
};

// 引用 const 性探测（C++98 无 decltype）：`ref_probe(x)` 的返回类型
// `is_const_ref<T&>` 在实参上是 const 左值时特化为 true。
template <typename _T>
struct is_const_ref
{
  enum result
  {
    value = 0
  };
};

template <typename _T>
struct is_const_ref<const _T&>
{
  enum result
  {
    value = 1
  };
};

template <typename _T>
is_const_ref<_T&>
ref_probe(_T&)
{
  return is_const_ref<_T&>();
}

// 0~8 元 const 可调用体（结果类型便于断言）。
struct Nullary
{
  typedef int result_type;
  int operator()() const { return 5; }
};

struct Unary
{
  typedef int result_type;
  int operator()(int a) const { return a + 1; }
};

struct Binary
{
  typedef int result_type;
  int operator()(int a, int b) const { return a + b; }
};

struct Ternary
{
  typedef int result_type;
  int operator()(int a, int b, int c) const { return a + b + c; }
};

struct Quaternary
{
  typedef int result_type;
  int operator()(int a, int b, int c, int d) const
  {
    return a + b + c + d;
  }
};

struct Quinary
{
  typedef int result_type;
  int operator()(int a, int b, int c, int d, int e) const
  {
    return a + b + c + d + e;
  }
};

struct Senary
{
  typedef int result_type;
  int operator()(int a, int b, int c, int d, int e, int f) const
  {
    return a + b + c + d + e + f;
  }
};

struct Septenary
{
  typedef int result_type;
  int operator()(int a, int b, int c, int d, int e, int f, int g) const
  {
    return a + b + c + d + e + f + g;
  }
};

struct Octonary
{
  typedef int result_type;
  int operator()(int a, int b, int c, int d, int e, int f, int g,
                 int h) const
  {
    return a + b + c + d + e + f + g + h;
  }
};

// 非 const 可调用体：const function 对象经 libstdc++ 语义仍可调用（function
// 的 const 是包装器 const，不要求目标 const 可调用）；用于锁定 const function
// 的调用路径。
struct MutableTarget
{
  int count;
  MutableTarget() : count(0) { }
  int operator()() { return ++count; }
};

// 同时提供 const / 非 const operator()：const 绑定对象必须选中 const 版本
// （修复前 const_cast 转发会选非 const 版本，见 docs/验证/1.1.1/functional.md）。
struct BothOps
{
  typedef int result_type;
  int operator()() { return 1; }
  int operator()() const { return 2; }
};

// reference_wrapper 绑定实参：const 绑定对象仍按 T& 持有并写回。
struct Increment
{
  typedef int result_type;
  int operator()(int& value) const { return ++value; }
};

// 嵌套 bind 外层（const 调用路径把内层结果按值接收）。
struct Identity
{
  typedef int result_type;
  int operator()(int value) const { return value; }
};

struct Widget
{
  int value;
  Widget() : value(10) { }
  int get() const { return value; }
  int add(int x) const { return value + x; }
  int mutate() { return ++value; }
};

// 0~8 元 const 绑定对象调用辅助（以 const 引用接收 binder，强制走 const 档）。
template <typename _Binder>
int call_const(const _Binder &b)
{
  return b();
}

template <typename _Binder, typename _A1>
int call_const1(const _Binder &b, _A1 &a1)
{
  return b(a1);
}

template <typename _Binder, typename _A1, typename _A2>
int call_const2(const _Binder &b, _A1 &a1, _A2 &a2)
{
  return b(a1, a2);
}

template <typename _Binder, typename _A1, typename _A2, typename _A3>
int call_const3(const _Binder &b, _A1 &a1, _A2 &a2, _A3 &a3)
{
  return b(a1, a2, a3);
}

template <typename _Binder, typename _A1, typename _A2, typename _A3,
          typename _A4>
int call_const4(const _Binder &b, _A1 &a1, _A2 &a2, _A3 &a3, _A4 &a4)
{
  return b(a1, a2, a3, a4);
}

template <typename _Binder, typename _A1, typename _A2, typename _A3,
          typename _A4, typename _A5>
int call_const5(const _Binder &b, _A1 &a1, _A2 &a2, _A3 &a3, _A4 &a4,
                _A5 &a5)
{
  return b(a1, a2, a3, a4, a5);
}

template <typename _Binder, typename _A1, typename _A2, typename _A3,
          typename _A4, typename _A5, typename _A6>
int call_const6(const _Binder &b, _A1 &a1, _A2 &a2, _A3 &a3, _A4 &a4,
                _A5 &a5, _A6 &a6)
{
  return b(a1, a2, a3, a4, a5, a6);
}

template <typename _Binder, typename _A1, typename _A2, typename _A3,
          typename _A4, typename _A5, typename _A6, typename _A7>
int call_const7(const _Binder &b, _A1 &a1, _A2 &a2, _A3 &a3, _A4 &a4,
                _A5 &a5, _A6 &a6, _A7 &a7)
{
  return b(a1, a2, a3, a4, a5, a6, a7);
}

template <typename _Binder, typename _A1, typename _A2, typename _A3,
          typename _A4, typename _A5, typename _A6, typename _A7,
          typename _A8>
int call_const8(const _Binder &b, _A1 &a1, _A2 &a2, _A3 &a3, _A4 &a4,
                _A5 &a5, _A6 &a6, _A7 &a7, _A8 &a8)
{
  return b(a1, a2, a3, a4, a5, a6, a7, a8);
}

int free_nullary() { return 6; }
int free_unary(int a) { return a + 2; }
int free_binary(int a, int b) { return a + b; }
int free_ternary(int a, int b, int c) { return a + b + c; }
int free_quaternary(int a, int b, int c, int d) { return a + b + c + d; }
int free_quinary(int a, int b, int c, int d, int e)
{
  return a + b + c + d + e;
}
int free_senary(int a, int b, int c, int d, int e, int f)
{
  return a + b + c + d + e + f;
}
int free_septenary(int a, int b, int c, int d, int e, int f, int g)
{
  return a + b + c + d + e + f + g;
}
int free_octonary(int a, int b, int c, int d, int e, int f, int g, int h)
{
  return a + b + c + d + e + f + g + h;
}

} // namespace

// CONTRACT: functional:43
// CONTRACT: functional:44
TEST(ConstFunctional, ConstFunctionCallOperator)
{
  const cxx14::function<int()> f0 = Nullary();
  const cxx14::function<int(int)> f1 = Unary();
  const cxx14::function<int(int, int)> f2 = Binary();
  const cxx14::function<int(int, int, int)> f3 = Ternary();
  const cxx14::function<int(int, int, int, int)> f4 = Quaternary();
  const cxx14::function<int(int, int, int, int, int)> f5 = Quinary();
  const cxx14::function<int(int, int, int, int, int, int)> f6 = Senary();
  const cxx14::function<int(int, int, int, int, int, int, int)> f7 =
      Septenary();
  const cxx14::function<int(int, int, int, int, int, int, int, int)> f8 =
      Octonary();

  int a1 = 1;
  int a2 = 2;
  int a3 = 3;
  int a4 = 4;
  int a5 = 5;
  int a6 = 6;
  int a7 = 7;
  int a8 = 8;

  EXPECT_EQ(5, f0());
  EXPECT_EQ(2, f1(a1));
  EXPECT_EQ(3, f2(a1, a2));
  EXPECT_EQ(6, f3(a1, a2, a3));
  EXPECT_EQ(10, f4(a1, a2, a3, a4));
  EXPECT_EQ(15, f5(a1, a2, a3, a4, a5));
  EXPECT_EQ(21, f6(a1, a2, a3, a4, a5, a6));
  EXPECT_EQ(28, f7(a1, a2, a3, a4, a5, a6, a7));
  EXPECT_EQ(36, f8(a1, a2, a3, a4, a5, a6, a7, a8));

  // const function 引用接收并调用。
  const cxx14::function<int(int)> &const_ref = f1;
  EXPECT_EQ(2, const_ref(a1));

  // libstdc++ 语义：const function 的 const 是包装器 const，非 const 目标仍可调用
  //（目标对象本身非 const，内部以非 const 方式访问；与 C++14 std::function 一致）。
  const cxx14::function<int()> mutable_target = MutableTarget();
  EXPECT_EQ(1, mutable_target());
  EXPECT_EQ(2, mutable_target());

  // const 空的 function：调用抛 bad_function_call，判空 API 可用。
  const cxx14::function<int()> empty;
  EXPECT_THROW(empty(), cxx14::bad_function_call);
  EXPECT_FALSE(empty);
  EXPECT_TRUE(!empty);
}

// CONTRACT: functional:33
// CONTRACT: functional:46
// CONTRACT: functional:47
TEST(ConstFunctional, ConstFunctionTargetQuery)
{
  cxx14::function<int(int)> full = Unary();
  const cxx14::function<int(int)> &const_full = full;

  // const 目标的 target/target_type：返回 const T*、typeid 可比较。
  const Unary *target = const_full.target<Unary>();
  EXPECT_TRUE(target != 0);
  EXPECT_TRUE(const_full.target<Binary>() == 0);
  EXPECT_TRUE(const_full.target_type() == typeid(Unary));

  // 非 const function 的 target 返回可写指针（C++14 T* vs const T* 的重载对）。
  Unary *writable = full.target<Unary>();
  EXPECT_TRUE(writable == target);

  // 空 function 的 const target 查询：返回 0 / typeid(void)。
  const cxx14::function<int(int)> empty;
  EXPECT_TRUE(empty.target<Unary>() == 0);
  EXPECT_TRUE(empty.target_type() == typeid(void));

  // const function 的 result_type 公开别名。
  EXPECT_TRUE((same_type<cxx14::function<int(int)>::result_type,
                         int>::value));

  // const function 引用/指针均可查询与调用。
  const cxx14::function<int(int)> *ptr = &full;
  int a = 1;
  EXPECT_EQ(2, (*ptr)(a));
}

// CONTRACT: functional:15
// CONTRACT: functional:16
TEST(ConstFunctional, ConstReferenceWrapper)
{
  int value = 5;
  const cxx14::reference_wrapper<int> wrapper(value);

  // get()/转换函数均为 const：返回 T&（不因 wrapper const 而降为 const T&）。
  EXPECT_EQ(5, wrapper.get());
  int &ref = wrapper;
  EXPECT_TRUE(&wrapper.get() == &value);
  EXPECT_TRUE(&ref == &value);
  EXPECT_TRUE((same_type<cxx14::reference_wrapper<int>::type, int>::value));

  // const wrapper 可调用（operator() const）；非 const 目标仍按 T& 调用。
  Nullary nullary;
  const cxx14::reference_wrapper<Nullary> callable = cxx14::ref(nullary);
  EXPECT_EQ(5, callable());

  // cref 的 const wrapper：const T& 语义、const operator()。
  const int const_value = 9;
  const cxx14::reference_wrapper<const int> const_wrapper =
      cxx14::cref(const_value);
  EXPECT_EQ(9, const_wrapper.get());
  const int &const_ref = const_wrapper;
  EXPECT_EQ(9, const_ref);
  EXPECT_TRUE(&const_wrapper.get() == &const_value);
  EXPECT_TRUE(ref_probe(const_wrapper.get()).value == 1);
  EXPECT_TRUE(ref_probe(wrapper.get()).value == 0);

  // const wrapper 的拷贝/赋值（C++14 拷贝赋值非 const；const 对象上只读）。
  cxx14::reference_wrapper<int> copy(value);
  cxx14::reference_wrapper<int> assigned(value);
  assigned = copy;
  EXPECT_TRUE(&assigned.get() == &value);
}

// CONTRACT: functional:20
// CONTRACT: functional:21
// CONTRACT: functional:23
TEST(ConstFunctional, ConstMemFnCall)
{
  Widget widget;
  int (Widget::*pmf)() const = &Widget::get;
  int (Widget::*pmut)() = &Widget::mutate;
  int (Widget::*parg)(int) const = &Widget::add;
  int Widget::*pmd = &Widget::value;

  const cxx14::_Mem_fn<int (Widget::*)() const> mem_const(pmf);
  const cxx14::_Mem_fn<int (Widget::*)()> mem_mutable(pmut);
  const cxx14::_Mem_fn<int (Widget::*)(int) const> mem_arg(parg);
  const cxx14::_Mem_fn<int Widget::*> mem_data(pmd);

  const Widget const_widget = widget;

  // const _Mem_fn 的 operator() const：const 成员函数可作用于 const/非 const 对象。
  EXPECT_EQ(10, mem_const(widget));
  EXPECT_EQ(10, mem_const(const_widget));
  EXPECT_EQ(10, mem_const(&widget));
  EXPECT_EQ(10, mem_const(cxx14::ref(widget)));
  EXPECT_EQ(11, mem_arg(const_widget, 1)); // Widget::add(1) = 10 + 1

  // 非 const 成员函数作用于非 const 对象。
  EXPECT_EQ(11, mem_mutable(widget));
  EXPECT_EQ(11, widget.value);

  // 成员数据指针：非 const 对象返回可写 int&；const 对象返回 const int&。
  int &mutable_ref = mem_data(widget);
  mutable_ref = 20;
  EXPECT_EQ(20, widget.value);
  EXPECT_TRUE(ref_probe(mem_data(const_widget)).value == 1);
  const int &const_mem_ref = mem_data(const_widget);
  EXPECT_EQ(10, const_mem_ref);

  // mem_fn 返回对象本身为 const 时同样可调用（operator() const）。
  // const function 承接 _Mem_fn 目标并可调用（类型擦除后仍保持 const 调用）。
  const cxx14::function<int(const Widget &)> erased = cxx14::mem_fn(pmf);
  EXPECT_EQ(10, erased(const_widget));
}

// CONTRACT: functional:30
TEST(ConstFunctional, ConstBindConstCallOperator)
{
  int a1 = 1;
  int a2 = 2;
  int a3 = 3;
  int a4 = 4;
  int a5 = 5;
  int a6 = 6;
  int a7 = 7;
  int a8 = 8;

  // 0~8 元 const 绑定对象：函数指针目标 + 占位符。
  EXPECT_EQ(6, call_const(cxx14::bind(&free_nullary)));
  EXPECT_EQ(3, call_const1(cxx14::bind(&free_unary,
                                       cxx14::placeholders::_1), a1));
  EXPECT_EQ(3, call_const2(cxx14::bind(&free_binary,
                                       cxx14::placeholders::_1,
                                       cxx14::placeholders::_2), a1, a2));
  EXPECT_EQ(6, call_const3(cxx14::bind(&free_ternary,
                                       cxx14::placeholders::_1,
                                       cxx14::placeholders::_2,
                                       cxx14::placeholders::_3),
                           a1, a2, a3));
  EXPECT_EQ(10, call_const4(cxx14::bind(&free_quaternary,
                                        cxx14::placeholders::_1,
                                        cxx14::placeholders::_2,
                                        cxx14::placeholders::_3,
                                        cxx14::placeholders::_4),
                            a1, a2, a3, a4));
  EXPECT_EQ(15, call_const5(cxx14::bind(&free_quinary,
                                        cxx14::placeholders::_1,
                                        cxx14::placeholders::_2,
                                        cxx14::placeholders::_3,
                                        cxx14::placeholders::_4,
                                        cxx14::placeholders::_5),
                            a1, a2, a3, a4, a5));
  EXPECT_EQ(21, call_const6(cxx14::bind(&free_senary,
                                        cxx14::placeholders::_1,
                                        cxx14::placeholders::_2,
                                        cxx14::placeholders::_3,
                                        cxx14::placeholders::_4,
                                        cxx14::placeholders::_5,
                                        cxx14::placeholders::_6),
                            a1, a2, a3, a4, a5, a6));
  EXPECT_EQ(28, call_const7(cxx14::bind(&free_septenary,
                                        cxx14::placeholders::_1,
                                        cxx14::placeholders::_2,
                                        cxx14::placeholders::_3,
                                        cxx14::placeholders::_4,
                                        cxx14::placeholders::_5,
                                        cxx14::placeholders::_6,
                                        cxx14::placeholders::_7),
                            a1, a2, a3, a4, a5, a6, a7));
  EXPECT_EQ(36, call_const8(cxx14::bind(&free_octonary,
                                        cxx14::placeholders::_1,
                                        cxx14::placeholders::_2,
                                        cxx14::placeholders::_3,
                                        cxx14::placeholders::_4,
                                        cxx14::placeholders::_5,
                                        cxx14::placeholders::_6,
                                        cxx14::placeholders::_7,
                                        cxx14::placeholders::_8),
                            a1, a2, a3, a4, a5, a6, a7, a8));

  // 类可调用体（const operator()）作为绑定目标：const 档按 const 调用。
  EXPECT_EQ(5, call_const(cxx14::bind(Nullary())));
  EXPECT_EQ(2, call_const1(cxx14::bind(Unary(), cxx14::placeholders::_1),
                           a1));

  // 同时提供 const/非 const operator() 的目标：const 档必须选 const 版本
  // （1.1.1 修复前 const_cast 转发会选中非 const 版本 → 1；现在 → 2）。
  EXPECT_EQ(2, call_const(cxx14::bind(BothOps())));

  // reference_wrapper 绑定实参：const 档仍按 T& 写回原对象。
  int value = 3;
  EXPECT_EQ(4, call_const(cxx14::bind(Increment(), cxx14::ref(value))));
  EXPECT_EQ(4, value);

  // 成员函数指针自动包装：const 档以 reference_wrapper 对象调用 const 成员函数。
  Widget widget;
  EXPECT_EQ(10, call_const1(cxx14::bind(&Widget::get, cxx14::ref(widget)),
                            a1));
  EXPECT_EQ(11, call_const2(cxx14::bind(&Widget::add, cxx14::ref(widget),
                                        cxx14::placeholders::_1), a1, a1));

  // 嵌套 bind 表达式：const 外层 + const 内层。
  EXPECT_EQ(5, call_const(cxx14::bind(Identity(),
                                      cxx14::bind(Nullary()))));

  // bind<R> 结果（_Bind_result）的 const 调用与 result_type。
  const cxx14::_Bind_result<long, Nullary()> result_binder =
      cxx14::bind<long>(Nullary());
  EXPECT_EQ(5L, result_binder());
  EXPECT_TRUE((same_type<
               cxx14::_Bind_result<long, Nullary()>::result_type,
               long>::value));
}

// CONTRACT: functional:2
// CONTRACT: functional:3
// CONTRACT: functional:4
TEST(ConstFunctional, ConstFunctionObjects)
{
  const cxx14::less<int> less_int = cxx14::less<int>();
  const cxx14::less<void> less_void = cxx14::less<void>();
  const cxx14::greater<void> greater_void = cxx14::greater<void>();
  const cxx14::equal_to<void> equal_void = cxx14::equal_to<void>();
  const cxx14::logical_and<void> logical_and_void = cxx14::logical_and<void>();
  const cxx14::plus<int> plus_int = cxx14::plus<int>();
  const cxx14::hash<int> hash_int = cxx14::hash<int>();

  EXPECT_TRUE(less_int(1, 2));
  EXPECT_TRUE(less_void(1, 2.5));
  EXPECT_TRUE(greater_void(2.5, 1));
  EXPECT_TRUE(equal_void(3, 3));
  EXPECT_TRUE(logical_and_void(true, true));
  EXPECT_EQ(3, plus_int(1, 2));
  EXPECT_EQ(0u, hash_int(0));
}

// CONTRACT: functional:9
// CONTRACT: functional:10
// CONTRACT: functional:12
TEST(ConstFunctional, ConstInvoke)
{
  const Nullary nullary = Nullary();
  EXPECT_EQ(5, cxx14::invoke(nullary));

  Widget widget;
  const Widget const_widget = widget;
  int (Widget::*pmf_const)() const = &Widget::get;
  int (Widget::*pmf)() = &Widget::mutate;

  EXPECT_EQ(10, cxx14::invoke(pmf_const, const_widget));
  EXPECT_EQ(10, cxx14::invoke(pmf_const, widget));
  EXPECT_EQ(11, cxx14::invoke(pmf, widget));

  // 成员数据指针：const 对象返回 const int&，非 const 对象返回可写 int&。
  int Widget::*pmd = &Widget::value;
  EXPECT_TRUE(ref_probe(cxx14::invoke(pmd, const_widget)).value == 1);
  int &value_ref = cxx14::invoke(pmd, widget);
  value_ref = 30;
  EXPECT_EQ(30, widget.value);
}
