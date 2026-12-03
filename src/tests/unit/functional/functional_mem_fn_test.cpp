// ===========================================================================
// src/tests/unit/functional/functional_mem_fn_test.cpp
//
// 契约簇：cxx14::mem_fn（[func.memfn] 20.9.10 / GCC 6.4 functional 662-676）
// 标准依据：C++14 [func.memfn]：mem_fn(pm) 返回一个包装 pm 的可调用对象，
//           operator() 按 INVOKE(pm, args...) 语义调用；成员数据返回引用。
// 覆盖已知逃逸点：
//   * BUG-FUNCTIONAL-005：临时 reference_wrapper 作对象；
//   * BUG-FUNCTIONAL-006：const 对象/const 指针访问成员数据返回 const R&；
//   * BUG-FUNCTIONAL-007：变参成员函数；
//   * 复合残留 R2（task-101）：右值/临时量实参与临时对象（C++98 用 const 引用
//     族承接；临时对象 + 非 const 成员函数仍为文档化边界）。
// ===========================================================================

#include <gtest/gtest.h>

#include <cxx14/functional/functional.hpp>
#include <cxx14/smart_ptr/smart_ptr.hpp>

#include "functional_test_util.hpp"

namespace
{

int pick_ref(int &) { return 0; }
int pick_ref(const int &) { return 1; }

// 判定期：mem_fn 结果对象是否有 result_type（弱结果类型，BUG-FUNCTIONAL-009）
template <typename _Tp>
struct has_result_type
{
  template <typename _U>
  static char __test(typename _U::result_type *);

  template <typename _U>
  static char (&__test(...))[2];

  enum
  {
    value = sizeof(__test<_Tp>(0)) == 1
  };
};

template <typename _Tp>
int mem_fn_has_result_type(const _Tp &)
{
  return has_result_type<_Tp>::value;
}

} // namespace

// ---------------------------------------------------------------------------
// 成员函数：0~4 元 + 对象形态（左值/指针/const/refwrap/智能指针）
// ---------------------------------------------------------------------------
TEST(FunctionalMemFn, MemberFunctionBasic)
{
  fntest::widget __w(10);

  // 0 元 const 成员函数
  EXPECT_EQ(10, cxx14::mem_fn(&fntest::widget::get)(__w));
  EXPECT_EQ(10, cxx14::mem_fn(&fntest::widget::get)(&__w));
  const fntest::widget __cw(11);
  EXPECT_EQ(11, cxx14::mem_fn(&fntest::widget::get)(__cw));

  // 1 元成员函数
  int __d = 5;
  EXPECT_EQ(15, cxx14::mem_fn(&fntest::widget::add)(__w, __d));

  // 2 元非 const 成员函数
  int __x = 2, __y = 3;
  EXPECT_EQ(60, cxx14::mem_fn(&fntest::widget::mul)(__w, __x, __y));

  // void 成员函数
  cxx14::mem_fn(&fntest::widget::set)(__w, 99);
  EXPECT_EQ(99, __w.m);

  // reference_wrapper 对象（具名 + 临时，BUG-FUNCTIONAL-005）
  EXPECT_EQ(99, cxx14::mem_fn(&fntest::widget::get)(cxx14::ref(__w)));
  EXPECT_EQ(100, cxx14::mem_fn(&fntest::widget::add)(cxx14::ref(__w), 1));

  // 派生类对象（成员属于基类）
  fntest::widget_derived __dw(7);
  EXPECT_EQ(7, cxx14::mem_fn(&fntest::widget::get)(__dw));

  // 智能指针对象（COMPOSITE-002）
  cxx14::shared_ptr<fntest::widget> __sp =
      cxx14::make_shared<fntest::widget>(3);
  EXPECT_EQ(3, cxx14::mem_fn(&fntest::widget::get)(__sp));
  EXPECT_EQ(8, cxx14::mem_fn(&fntest::widget::add)(__sp, 5));
  cxx14::unique_ptr<fntest::widget> __up(new fntest::widget(4));
  EXPECT_EQ(4, cxx14::mem_fn(&fntest::widget::get)(__up));
}

// ---------------------------------------------------------------------------
// 成员数据：返回引用（const 语义）
// ---------------------------------------------------------------------------
TEST(FunctionalMemFn, MemberData)
{
  fntest::widget __w(10);

  // 非 const 对象：返回 int&，可写
  int &__r = cxx14::mem_fn(&fntest::widget::m)(__w);
  __r = 20;
  EXPECT_EQ(20, __w.m);
  EXPECT_EQ(0, pick_ref(cxx14::mem_fn(&fntest::widget::m)(__w)));
  EXPECT_EQ(0, pick_ref(cxx14::mem_fn(&fntest::widget::m)(&__w)));

  // const 对象 / const 指针：返回 const int&（BUG-FUNCTIONAL-006）
  const fntest::widget __cw(30);
  EXPECT_EQ(1, pick_ref(cxx14::mem_fn(&fntest::widget::m)(__cw)));
  EXPECT_EQ(1, pick_ref(cxx14::mem_fn(&fntest::widget::m)(&__cw)));
  EXPECT_EQ(30, cxx14::mem_fn(&fntest::widget::m)(__cw));

  // reference_wrapper 对象
  EXPECT_EQ(0, pick_ref(cxx14::mem_fn(&fntest::widget::m)(cxx14::ref(__w))));
  EXPECT_EQ(30, cxx14::mem_fn(&fntest::widget::m)(__cw));

  // 智能指针对象：引用底层对象成员
  cxx14::shared_ptr<fntest::widget> __sp =
      cxx14::make_shared<fntest::widget>(1);
  cxx14::mem_fn(&fntest::widget::m)(__sp) = 2;
  EXPECT_EQ(2, __sp->m);
  cxx14::unique_ptr<fntest::widget> __up(new fntest::widget(3));
  EXPECT_EQ(3, cxx14::mem_fn(&fntest::widget::m)(__up));
}

// ---------------------------------------------------------------------------
// R2：右值/临时量实参与临时对象
// ---------------------------------------------------------------------------
TEST(FunctionalMemFn, RvalueArgumentsAndTemporaryObject)
{
  // 1) 临时对象 + 右值实参（const 成员函数）
  EXPECT_EQ(7, cxx14::mem_fn(&fntest::widget::add)(fntest::widget(5), 2));

  // 2) 临时对象 + 左值实参
  {
    int __d = 3;
    EXPECT_EQ(8, cxx14::mem_fn(&fntest::widget::add)(fntest::widget(5), __d));
  }

  // 3) 临时对象 + 成员数据
  EXPECT_EQ(9, cxx14::mem_fn(&fntest::widget::m)(fntest::widget(9)));

  // 4) 非 const 对象 + 右值实参（非 const 成员函数）
  {
    fntest::widget __w(1);
    cxx14::mem_fn(&fntest::widget::set)(__w, 5);
    EXPECT_EQ(5, __w.m);
  }

  // 5) 非 const 左值实参保持引用语义（老路径，不受 R2 干扰）
  {
    fntest::widget __w(1);
    int __d = 5;
    cxx14::mem_fn(&fntest::widget::set)(__w, __d);
    EXPECT_EQ(5, __w.m);
  }

  // 6) 成员函数形参为非 const 左值引用 + 实参为左值
  {
    fntest::widget __w(1);
    int __r = 2;
    cxx14::mem_fn(&fntest::widget::incr)(__w, __r);
    EXPECT_EQ(3, __w.m);
    EXPECT_EQ(3, __r);
  }

  // 7) 指针对象 + 右值实参
  {
    fntest::widget __w(4);
    EXPECT_EQ(6, cxx14::mem_fn(&fntest::widget::add)(&__w, 2));
  }

  // 8) reference_wrapper + 右值实参（含临时 ref）
  {
    fntest::widget __w(4);
    EXPECT_EQ(6, cxx14::mem_fn(&fntest::widget::add)(cxx14::ref(__w), 2));
  }

  // 9) const 左值实参（const 引用形参）
  {
    const fntest::widget __w(10);
    const int __d = 2;
    EXPECT_EQ(12, cxx14::mem_fn(&fntest::widget::add)(__w, __d));
  }

  // 10) 变参成员函数 + 右值实参
  {
    fntest::widget __w(10);
    EXPECT_EQ(17, cxx14::mem_fn(&fntest::widget::sum)(__w, 2, 3, 4));
  }

  // 11) 智能指针对象 + 右值实参
  {
    cxx14::shared_ptr<fntest::widget> __sp =
        cxx14::make_shared<fntest::widget>(1);
    cxx14::mem_fn(&fntest::widget::set)(__sp, 5);
    EXPECT_EQ(5, __sp->m);
  }

  // 12) 临时对象 + 右值实参 -> function / bind 包装
  {
    cxx14::function<int()> __f =
        cxx14::bind(cxx14::mem_fn(&fntest::widget::get), fntest::widget(8));
    EXPECT_EQ(8, __f());
  }
}

// ---------------------------------------------------------------------------
// cv 成员函数与变参/8 元档位（BUG-FUNCTIONAL-007）
// ---------------------------------------------------------------------------
TEST(FunctionalMemFn, CvVarargAndArity8)
{
  fntest::cv_holder __h(7);
  const fntest::cv_holder __ch(8);
  volatile fntest::cv_holder __vh(9);
  const volatile fntest::cv_holder __cvh(10);

  EXPECT_EQ(7, cxx14::mem_fn(&fntest::cv_holder::get)(__h));
  EXPECT_EQ(8, cxx14::mem_fn(&fntest::cv_holder::get)(__ch));
  EXPECT_EQ(7, cxx14::mem_fn(&fntest::cv_holder::get_nc)(__h));
  EXPECT_EQ(9, cxx14::mem_fn(&fntest::cv_holder::get_v)(__vh));
  EXPECT_EQ(10, cxx14::mem_fn(&fntest::cv_holder::get_cv)(__cvh));

  fntest::vararg_holder __vh2(100);
  int __vn = 3, __v1 = 1, __v2 = 2, __v3 = 3;
  EXPECT_EQ(106, cxx14::mem_fn(&fntest::vararg_holder::vsum)(
                     __vh2, __vn, __v1, __v2, __v3));

  fntest::arity7_holder __h7(0);
  int __a[7] = {1, 2, 3, 4, 5, 6, 7};
  EXPECT_EQ(28, cxx14::mem_fn(&fntest::arity7_holder::call7)(
                     __h7, __a[0], __a[1], __a[2], __a[3], __a[4], __a[5],
                     __a[6]));
}

// ---------------------------------------------------------------------------
// _Mem_fn 的弱结果类型：成员函数提供 result_type；成员数据没有（C++14
// std::mem_fn 同样不给 result_type；BUG-FUNCTIONAL-009 的 R& 由 bind 的成员
// 指针包装路径提供）。
// ---------------------------------------------------------------------------
TEST(FunctionalMemFn, ResultTypeTraits)
{
  EXPECT_EQ(1, mem_fn_has_result_type(cxx14::mem_fn(&fntest::widget::get)));
  EXPECT_EQ(1, mem_fn_has_result_type(cxx14::mem_fn(&fntest::widget::add)));
  EXPECT_EQ(0, mem_fn_has_result_type(cxx14::mem_fn(&fntest::widget::m)));
  EXPECT_EQ(1, mem_fn_has_result_type(
                   cxx14::mem_fn(&fntest::vararg_holder::vsum)));
}

// ---------------------------------------------------------------------------
// mem_fn 结果对象可拷贝/可作 function 目标
// ---------------------------------------------------------------------------
TEST(FunctionalMemFn, CopyAndFunctionInterop)
{
  int (fntest::widget::*__pmf)(int) const = &fntest::widget::add;
  cxx14::function<int(fntest::widget &, int)> __f(
      cxx14::mem_fn(__pmf));
  fntest::widget __w(10);
  EXPECT_EQ(15, __f(__w, 5));

  // mem_fn 返回值可拷贝（_Mem_fn 持有成员指针，可拷贝）
  (void)__f;
}
