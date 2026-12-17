// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// tests/regression/functional/hunt_ex_a5_mem_fn_sfinae_test.cpp
//
// REGRESSION: HUNT-EX-A5 —— cxx14::mem_fn / _Mem_fn 非 SFINAE 友好（example 移植
// 缺陷 A5：cpp-sort `sorter_facade` 把成员指针比较器误判为投影器）。
//
// 缺陷：实参不匹配时 std::mem_fn 的 operator() 在重载决议阶段被剔除，而本库原
// 实现返回 _Traits::__result_type（与实参无关）→ detection idiom
// （decltype(declval<Fn&>()(declval<Args>()...))）得到 false positive，污染
// 消费方的检测式重载选择。
// 修复：operator() 返回类型加 enable_if 门禁（对象形态 + 元数 + 调用表达式
// 探针），非法调用是干净的替换失败（SFINAE），不再是硬错误或误判可用。
//
// 回归锁：
//   1) 检测面与 std::mem_fn 一致：错误元数/实参类型/对象类型/cv 不匹配都是
//      干净的替换失败；
//   2) 检测驱动的分类重载对（sorter_facade 形态）不再二义；
//   3) 合法调用面（0~7 元、四种 cv、成员数据指针、指针/refwrap/派生/临时对象、
//      右值实参、引用返回）语义不变。

#include <gtest/gtest.h>

#include <cxx14/functional/functional.hpp>
#include <cxx14/smart_ptr/smart_ptr.hpp>

namespace mem_fn_a5_regression
{

// ---------------------------------------------------------------------------
// 宿主类型：0~7 元成员函数 + 四种 cv + 成员数据 + 引用返回/引用形参 + 派生。
// ---------------------------------------------------------------------------
struct Base
{
  int base_value;

  Base() : base_value(0) {}

  int base_read() const { return base_value; }
};

struct Widget : Base
{
  int value;
  mutable int touches;

  Widget() : value(0), touches(0) {}
  explicit Widget(int __value) : value(__value), touches(0) {}

  int f0() { return value; }
  int f0c() const { return value; }
  long f0v() volatile { return value; }
  int f0cv() const volatile { return value; }
  int f1(int __a1) { return value + __a1; }
  int f1c(int __a1) const { return value + __a1; }
  int f2(int __a1, int __a2) const { return __a1 + __a2; }
  int f3(int __a1, int __a2, int __a3) const
  {
    return __a1 + __a2 + __a3;
  }
  int f4(int __a1, int __a2, int __a3, int __a4) const
  {
    return __a1 + __a2 + __a3 + __a4;
  }
  int f5(int __a1, int __a2, int __a3, int __a4, int __a5) const
  {
    return __a1 + __a2 + __a3 + __a4 + __a5;
  }
  int f6(int __a1, int __a2, int __a3, int __a4, int __a5, int __a6) const
  {
    return __a1 + __a2 + __a3 + __a4 + __a5 + __a6;
  }
  int f7(int __a1, int __a2, int __a3, int __a4, int __a5, int __a6,
         int __a7) const
  {
    return __a1 + __a2 + __a3 + __a4 + __a5 + __a6 + __a7;
  }
  // 8 参成员函数 = 对象 + 8 实参 = 9 元，超出 8 元定长上限（文档化边界）。
  int f8(int __a1, int __a2, int __a3, int __a4, int __a5, int __a6,
         int __a7, int __a8) const
  {
    return __a1 + __a2 + __a3 + __a4 + __a5 + __a6 + __a7 + __a8;
  }
  int& refret() { return value; }
  int& refarg(int& __a1) const { return __a1; }
  void voidf(int) const {}
};

// sorter_facade 形态的元素类型：成员函数比较器（比较器一侧）与成员数据指针
// （投影器一侧）。
struct Element
{
  int key;

  Element() : key(0) {}

  bool less_than(const Element& __other) const
  {
    return key < __other.key;
  }
};

struct Unrelated
{
  int value;
};

struct NoConv
{
  int x;

  NoConv() : x(0) {}
};

// ---------------------------------------------------------------------------
// C++98 detection idiom：调用表达式放进 sizeof 未求值上下文。call_N 的 N 是
// 调用实参总数（含对象实参），非法调用应是替换失败。
// ---------------------------------------------------------------------------
#define CXX14_A5_PROBE_PARAMS_0
#define CXX14_A5_PROBE_PARAMS_1 , typename _A1
#define CXX14_A5_PROBE_PARAMS_2 , typename _A1, typename _A2
#define CXX14_A5_PROBE_PARAMS_3 , typename _A1, typename _A2, typename _A3
#define CXX14_A5_PROBE_PARAMS_4 , typename _A1, typename _A2, typename _A3, typename _A4
#define CXX14_A5_PROBE_PARAMS_5 , typename _A1, typename _A2, typename _A3, typename _A4, typename _A5
#define CXX14_A5_PROBE_PARAMS_6 , typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6
#define CXX14_A5_PROBE_PARAMS_7 , typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7
#define CXX14_A5_PROBE_PARAMS_8 , typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8

#define CXX14_A5_PROBE_ARGS_0
#define CXX14_A5_PROBE_ARGS_1 cxx14::declval<_A1>()
#define CXX14_A5_PROBE_ARGS_2 cxx14::declval<_A1>(), cxx14::declval<_A2>()
#define CXX14_A5_PROBE_ARGS_3 cxx14::declval<_A1>(), cxx14::declval<_A2>(), cxx14::declval<_A3>()
#define CXX14_A5_PROBE_ARGS_4 cxx14::declval<_A1>(), cxx14::declval<_A2>(), cxx14::declval<_A3>(), cxx14::declval<_A4>()
#define CXX14_A5_PROBE_ARGS_5 cxx14::declval<_A1>(), cxx14::declval<_A2>(), cxx14::declval<_A3>(), cxx14::declval<_A4>(), cxx14::declval<_A5>()
#define CXX14_A5_PROBE_ARGS_6 cxx14::declval<_A1>(), cxx14::declval<_A2>(), cxx14::declval<_A3>(), cxx14::declval<_A4>(), cxx14::declval<_A5>(), cxx14::declval<_A6>()
#define CXX14_A5_PROBE_ARGS_7 cxx14::declval<_A1>(), cxx14::declval<_A2>(), cxx14::declval<_A3>(), cxx14::declval<_A4>(), cxx14::declval<_A5>(), cxx14::declval<_A6>(), cxx14::declval<_A7>()
#define CXX14_A5_PROBE_ARGS_8 cxx14::declval<_A1>(), cxx14::declval<_A2>(), cxx14::declval<_A3>(), cxx14::declval<_A4>(), cxx14::declval<_A5>(), cxx14::declval<_A6>(), cxx14::declval<_A7>(), cxx14::declval<_A8>()

#define CXX14_A5_DEFINE_CALL_PROBE(n)                                          \
  template <typename _Fn CXX14_A5_PROBE_PARAMS_##n>                            \
  struct call_##n                                                              \
  {                                                                            \
    template <typename _U>                                                     \
    static char _S_test(char (*)[sizeof(                                       \
        (cxx14::declval<_U&>()(CXX14_A5_PROBE_ARGS_##n), 0))]);                \
                                                                               \
    template <typename _U>                                                     \
    static char (&_S_test(...))[2];                                            \
                                                                               \
    enum value_type                                                            \
    {                                                                          \
      value = sizeof(_S_test<_Fn>(0)) == 1                                     \
    };                                                                         \
  };

CXX14_A5_DEFINE_CALL_PROBE(0)
CXX14_A5_DEFINE_CALL_PROBE(1)
CXX14_A5_DEFINE_CALL_PROBE(2)
CXX14_A5_DEFINE_CALL_PROBE(3)
CXX14_A5_DEFINE_CALL_PROBE(4)
CXX14_A5_DEFINE_CALL_PROBE(5)
CXX14_A5_DEFINE_CALL_PROBE(6)
CXX14_A5_DEFINE_CALL_PROBE(7)
CXX14_A5_DEFINE_CALL_PROBE(8)

#undef CXX14_A5_DEFINE_CALL_PROBE
#undef CXX14_A5_PROBE_ARGS_8
#undef CXX14_A5_PROBE_ARGS_7
#undef CXX14_A5_PROBE_ARGS_6
#undef CXX14_A5_PROBE_ARGS_5
#undef CXX14_A5_PROBE_ARGS_4
#undef CXX14_A5_PROBE_ARGS_3
#undef CXX14_A5_PROBE_ARGS_2
#undef CXX14_A5_PROBE_ARGS_1
#undef CXX14_A5_PROBE_ARGS_0
#undef CXX14_A5_PROBE_PARAMS_8
#undef CXX14_A5_PROBE_PARAMS_7
#undef CXX14_A5_PROBE_PARAMS_6
#undef CXX14_A5_PROBE_PARAMS_5
#undef CXX14_A5_PROBE_PARAMS_4
#undef CXX14_A5_PROBE_PARAMS_3
#undef CXX14_A5_PROBE_PARAMS_2
#undef CXX14_A5_PROBE_PARAMS_1
#undef CXX14_A5_PROBE_PARAMS_0

typedef int (Widget::*nullary_pmf)() const;
typedef int (Widget::*unary_pmf)(int) const;
typedef int (Widget::*binary_pmf)(int, int) const;
typedef int (Widget::*nonconst_pmf)(int);
typedef int Widget::*data_pmf;
typedef long (Widget::*volatile_pmf)() volatile;
typedef int (Widget::*cv_pmf)() const volatile;
typedef int (Widget::*arity8_pmf)(int, int, int, int, int, int, int, int) const;

typedef cxx14::_Mem_fn<nullary_pmf> nullary_fn;
typedef cxx14::_Mem_fn<unary_pmf> unary_fn;
typedef cxx14::_Mem_fn<binary_pmf> binary_fn;
typedef cxx14::_Mem_fn<nonconst_pmf> nonconst_fn;
typedef cxx14::_Mem_fn<data_pmf> data_fn;
typedef cxx14::_Mem_fn<volatile_pmf> volatile_fn;
typedef cxx14::_Mem_fn<cv_pmf> cv_fn;
typedef cxx14::_Mem_fn<arity8_pmf> arity8_fn;

// sorter_facade 形态的分类重载对：投影器一侧要求「元素单实参可调用」，比较器
// 一侧要求「元素双实参可调用」。成员指针比较器被误判为投影器时两侧同时可用
// → 二义（修复前编译失败），修复后只剩比较器一侧。
template <typename _Fn>
typename cxx14::enable_if<call_1<_Fn, const Element&>::value,
                          const char*>::type
classify(_Fn)
{
  return "projection";
}

template <typename _Fn>
typename cxx14::enable_if<call_2<_Fn, Element&, const Element&>::value,
                          const char*>::type
classify(_Fn)
{
  return "comparison";
}

} // namespace mem_fn_a5_regression

// REGRESSION: HUNT-EX-A5
TEST(MemFnSfinaeA5, WrongArityIsSubstitutionFailure)
{
  using namespace mem_fn_a5_regression;

  // 2 元成员函数：只有「对象 + 2 实参」= 3 个调用实参可用。
  EXPECT_FALSE((call_0<binary_fn>::value));
  EXPECT_FALSE((call_1<binary_fn, Widget&>::value));
  EXPECT_FALSE((call_2<binary_fn, Widget&, int&>::value));
  EXPECT_TRUE((call_3<binary_fn, Widget&, int&, int&>::value));
  EXPECT_FALSE((call_4<binary_fn, Widget&, int&, int&, int&>::value));
  EXPECT_FALSE((call_5<binary_fn, Widget&, int&, int&, int&, int&>::value));
  EXPECT_FALSE(
      (call_6<binary_fn, Widget&, int&, int&, int&, int&, int&>::value));
  EXPECT_FALSE((call_7<binary_fn, Widget&, int&, int&, int&, int&, int&,
                       int&>::value));
  EXPECT_FALSE((call_8<binary_fn, Widget&, int&, int&, int&, int&, int&,
                       int&, int&>::value));

  // 0 元/1 元成员函数：对象实参必须恰好 1 个。
  EXPECT_FALSE((call_0<nullary_fn>::value));
  EXPECT_TRUE((call_1<nullary_fn, Widget&>::value));
  EXPECT_FALSE((call_2<nullary_fn, Widget&, int&>::value));
  EXPECT_FALSE((call_1<unary_fn, Widget&>::value));
  EXPECT_TRUE((call_2<unary_fn, Widget&, int&>::value));
  EXPECT_FALSE((call_3<unary_fn, Widget&, int&, int&>::value));

  // 8 参成员函数需 9 元（对象 + 8 实参），超过 8 元定长上限：检测为不可用
  //（std 的变参 operator() 可接受，属 C++98 定长载体的文档化 B 类边界）。
  EXPECT_FALSE((call_8<arity8_fn, Widget&, int&, int&, int&, int&, int&,
                       int&, int&>::value));
  EXPECT_FALSE((call_7<arity8_fn, Widget&, int&, int&, int&, int&, int&,
                       int&>::value));
}

// REGRESSION: HUNT-EX-A5
TEST(MemFnSfinaeA5, WrongTypeOrObjectIsSubstitutionFailure)
{
  using namespace mem_fn_a5_regression;

  // 实参类型不可转换。
  EXPECT_FALSE((call_2<unary_fn, Widget&, NoConv&>::value));
  // 对象类型错误。
  EXPECT_FALSE((call_2<unary_fn, Unrelated&, int&>::value));
  EXPECT_FALSE((call_2<unary_fn, int&, int&>::value));
  // cv 不匹配：非 const 成员函数不能作用于 const 对象。
  EXPECT_FALSE((call_2<nonconst_fn, const Widget&, int&>::value));
  // const/volatile 档：cv 更强的成员函数可作用于 cv 更弱的对象，反向拒绝。
  EXPECT_TRUE((call_1<volatile_fn, Widget&>::value));
  EXPECT_FALSE((call_1<volatile_fn, const Widget&>::value));
  EXPECT_TRUE((call_1<cv_fn, const Widget&>::value));
  EXPECT_TRUE((call_1<cv_fn, Widget&>::value));
  // 成员数据指针：仅对象 1 个实参；错误对象/多余实参是替换失败。
  EXPECT_FALSE((call_0<data_fn>::value));
  EXPECT_TRUE((call_1<data_fn, Widget&>::value));
  EXPECT_TRUE((call_1<data_fn, const Widget&>::value));
  EXPECT_FALSE((call_1<data_fn, Unrelated&>::value));
  EXPECT_FALSE((call_1<data_fn, int&>::value));
  EXPECT_FALSE((call_2<data_fn, Widget&, int&>::value));
  // 合法面：派生对象经基类成员指针可用。
  typedef cxx14::_Mem_fn<int (Base::*)() const> base_fn;
  EXPECT_TRUE((call_1<base_fn, Widget&>::value));
  EXPECT_FALSE((call_1<base_fn, Unrelated&>::value));
  // 指针 / reference_wrapper / 智能指针对象形态。
  EXPECT_TRUE((call_2<unary_fn, Widget*, int&>::value));
  EXPECT_TRUE((call_2<unary_fn, cxx14::reference_wrapper<Widget>, int&>::value));
  EXPECT_TRUE((call_2<unary_fn, cxx14::shared_ptr<Widget>&, int&>::value));
}

// REGRESSION: HUNT-EX-A5
TEST(MemFnSfinaeA5, SorterFacadeShapeOverloadSelection)
{
  using namespace mem_fn_a5_regression;

  // 成员指针比较器（2 元）：修复前投影器检测（单实参调用）也命中 → classify
  // 二义；修复后只有比较器一侧可用。
  EXPECT_STREQ("comparison", classify(cxx14::mem_fn(&Element::less_than)));
  // 成员数据指针投影器：单实参可调用、双实参不可 → 投影器一侧。
  EXPECT_STREQ("projection", classify(cxx14::mem_fn(&Element::key)));
  // 0 元成员函数：单实参（对象）可调用，双实参不可。
  EXPECT_TRUE((call_1<nullary_fn, const Widget&>::value));
  EXPECT_FALSE((call_2<nullary_fn, Widget&, const Widget&>::value));
}

// REGRESSION: HUNT-EX-A5
TEST(MemFnSfinaeA5, LegalCallFacePreserved)
{
  using namespace mem_fn_a5_regression;

  int a1 = 1;
  int a2 = 2;
  int a3 = 3;
  int a4 = 4;
  int a5 = 5;
  int a6 = 6;
  int a7 = 7;
  Widget widget(10);
  const Widget const_widget(20);
  volatile Widget volatile_widget;
  volatile_widget.value = 30;
  Widget cv_storage(40);
  const volatile Widget& cv_widget = cv_storage;
  Widget derived_storage;
  derived_storage.base_value = 50;

  // 0~7 元成员函数（对象 + 7 实参 = 8 元上限档）。
  EXPECT_EQ(10, cxx14::mem_fn(&Widget::f0)(widget));
  EXPECT_EQ(20, cxx14::mem_fn(&Widget::f0c)(const_widget));
  EXPECT_EQ(30, static_cast<int>(cxx14::mem_fn(&Widget::f0v)(
                    volatile_widget)));
  EXPECT_EQ(40, cxx14::mem_fn(&Widget::f0cv)(cv_widget));
  EXPECT_EQ(11, cxx14::mem_fn(&Widget::f1)(widget, a1));
  EXPECT_EQ(21, cxx14::mem_fn(&Widget::f1c)(const_widget, a1));
  EXPECT_EQ(3, cxx14::mem_fn(&Widget::f2)(widget, a1, a2));
  EXPECT_EQ(6, cxx14::mem_fn(&Widget::f3)(widget, a1, a2, a3));
  EXPECT_EQ(10, cxx14::mem_fn(&Widget::f4)(widget, a1, a2, a3, a4));
  EXPECT_EQ(15, cxx14::mem_fn(&Widget::f5)(widget, a1, a2, a3, a4, a5));
  EXPECT_EQ(21, cxx14::mem_fn(&Widget::f6)(widget, a1, a2, a3, a4, a5, a6));
  EXPECT_EQ(28,
            cxx14::mem_fn(&Widget::f7)(widget, a1, a2, a3, a4, a5, a6, a7));

  // 右值实参（R2 const 引用族）与临时对象上的 const 成员函数。
  EXPECT_EQ(21, cxx14::mem_fn(&Widget::f1c)(const_widget, 1));
  EXPECT_EQ(15, cxx14::mem_fn(&Widget::f0c)(Widget(15)));
  EXPECT_EQ(3, cxx14::mem_fn(&Widget::f2)(widget, 1, 2));

  // 对象形态：指针 / reference_wrapper / 派生 / 智能指针。
  EXPECT_EQ(20, cxx14::mem_fn(&Widget::f0c)(&const_widget));
  EXPECT_EQ(20, cxx14::mem_fn(&Widget::f0c)(cxx14::ref(const_widget)));
  EXPECT_EQ(50, cxx14::mem_fn(&Base::base_read)(derived_storage));
  cxx14::shared_ptr<Widget> shared(new Widget(60));
  EXPECT_EQ(60, cxx14::mem_fn(&Widget::f0c)(shared));
  EXPECT_EQ(60, cxx14::mem_fn(&Widget::value)(shared));

  // 成员数据指针：对象 cv 合并后的引用身份与可写性。
  int& plain = cxx14::mem_fn(&Widget::value)(widget);
  plain = 70;
  EXPECT_EQ(70, widget.value);
  // 取地址可证结果是「指向成员的真实引用」（GCC 13+ 对绑定函数结果的 const
  // 引用有误报悬垂，按既有测试口径用地址比较）。
  EXPECT_TRUE(&cxx14::mem_fn(&Widget::value)(const_widget) ==
              &const_widget.value);
  volatile int& from_volatile =
      cxx14::mem_fn(&Widget::value)(volatile_widget);
  EXPECT_EQ(30, from_volatile);
  int& through_derived = cxx14::mem_fn(&Widget::value)(derived_storage);
  through_derived = 80;
  EXPECT_EQ(80, derived_storage.value);

  // 引用返回 / 引用形参 / void 返回。
  int& returned = cxx14::mem_fn(&Widget::refret)(widget);
  returned = 90;
  EXPECT_EQ(90, widget.value);
  int arg = 5;
  EXPECT_EQ(5, cxx14::mem_fn(&Widget::refarg)(widget, arg));
  cxx14::mem_fn(&Widget::voidf)(widget, a1);

  // 空成员指针：类型层面与有效成员指针一致，检测面不区分（解引用才是 UB，
  // 与 std 一致，不在本用例求值）。
  nullary_pmf null_pmf = 0;
  data_pmf null_data = 0;
  (void)null_pmf;
  (void)null_data;
  EXPECT_TRUE((call_1<cxx14::_Mem_fn<nullary_pmf>, Widget&>::value));
  EXPECT_TRUE((call_1<cxx14::_Mem_fn<data_pmf>, Widget&>::value));
  EXPECT_FALSE((call_0<cxx14::_Mem_fn<nullary_pmf> >::value));
}
