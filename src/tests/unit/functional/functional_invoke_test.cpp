// ===========================================================================
// src/tests/unit/functional/functional_invoke_test.cpp
//
// 契约簇：cxx14::invoke / cxx14::__invoke（C++14 INVOKE 语义的公开等价物）
// 标准依据：C++14 [func.invoke]（20.9.5 INVOKE 定义）、GCC 6.4 functional 的
//           __invoke 行为；参考 cppreference std::invoke 的 C++14 页面。
//
// INVOKE 的 4 种可调用形态（标准原文）：
//   (1) 普通可调用体：f(args...)
//   (2) 成员函数指针 (obj.*f)(args...) / ((*ptr).*f)(args...)
//   (3) 成员数据指针 obj.*f / (*ptr).*f（返回引用）
//   (4) reference_wrapper / 智能指针对象：INVOKE 解引用回退（COMPOSITE-002）
//
// 覆盖已知逃逸点：
//   * BUG-FUNCTIONAL-005：临时 reference_wrapper 作为对象；
//   * BUG-FUNCTIONAL-006：const 对象/const 指针访问成员数据返回 const R&；
//   * BUG-FUNCTIONAL-007：变参成员函数 R (C::*)(A..., ...)；
//   * BUG-COMPOSITE-002：shared_ptr/unique_ptr 对象的 INVOKE 回退。
// ===========================================================================

#include <gtest/gtest.h>

#include <cxx14/functional/functional.hpp>
#include <cxx14/smart_ptr/smart_ptr.hpp>

#include "functional_test_util.hpp"

namespace
{

// 判别 invoke(&C::m, obj) 返回的引用 const 性：重载决议在静态期完成。
int pick_ref(int &) { return 0; }
int pick_ref(const int &) { return 1; }

// 成员数据为数组：invoke 返回数组引用（i09 探针）。
struct array_holder
{
  int arr[3];
};

} // namespace

// ---------------------------------------------------------------------------
// 形态 (1)：普通可调用体 / 函数指针，0~8 元
// ---------------------------------------------------------------------------
TEST(FunctionalInvoke, CallableObjectsAndFunctionPointers)
{
  fntest::fun0 __f0;
  EXPECT_EQ(100, cxx14::invoke(__f0));

  fntest::fun1 __f1;
  int __a1 = 5;
  EXPECT_EQ(6, cxx14::invoke(__f1, __a1));

  fntest::fun8 __f8;
  int __v[8] = {1, 2, 3, 4, 5, 6, 7, 8};
  EXPECT_EQ(44, cxx14::invoke(__f8, __v[0], __v[1], __v[2], __v[3], __v[4],
                              __v[5], __v[6], __v[7]));

  // 函数指针
  int (*__fp)(int, int) = &fntest::add2;
  int __x = 3, __y = 4;
  EXPECT_EQ(7, cxx14::invoke(__fp, __x, __y));

  // 函数引用
  int (&__fr)(int) = fntest::twice;
  EXPECT_EQ(8, cxx14::invoke(__fr, __y));

  // const 可调用体对象
  const fntest::fun1 __cf1 = fntest::fun1();
  int __two = 2;
  EXPECT_EQ(3, cxx14::invoke(__cf1, __two));
}

// ---------------------------------------------------------------------------
// 形态 (2)：成员函数指针 × 对象形态
// ---------------------------------------------------------------------------
TEST(FunctionalInvoke, MemberFunctionObjectForms)
{
  fntest::widget __w(10);
  int __d = 5;

  // 对象左值
  EXPECT_EQ(15, cxx14::invoke(&fntest::widget::add, __w, __d));
  // 对象指针
  EXPECT_EQ(15, cxx14::invoke(&fntest::widget::add, &__w, __d));
  // const 对象左值
  const fntest::widget __cw(20);
  EXPECT_EQ(25, cxx14::invoke(&fntest::widget::add, __cw, __d));
  // const 对象指针
  const fntest::widget *__cwp = &__cw;
  EXPECT_EQ(25, cxx14::invoke(&fntest::widget::add, __cwp, __d));

  // reference_wrapper 对象（具名左值）
  cxx14::reference_wrapper<fntest::widget> __rw(__w);
  EXPECT_EQ(15, cxx14::invoke(&fntest::widget::add, __rw, __d));
  // 临时 reference_wrapper 作为对象（BUG-FUNCTIONAL-005）
  EXPECT_EQ(15, cxx14::invoke(&fntest::widget::add, cxx14::ref(__w), __d));

  // 派生类对象（成员函数属于基类）
  fntest::widget_derived __dw(30);
  EXPECT_EQ(35, cxx14::invoke(&fntest::widget::add, __dw, __d));

  // 非 const 成员函数 / 2 元成员函数
  int __x = 2, __y = 3;
  EXPECT_EQ(60, cxx14::invoke(&fntest::widget::mul, __w, __x, __y));
  EXPECT_EQ(60, cxx14::invoke(&fntest::widget::mul, &__w, __x, __y));
}

// ---------------------------------------------------------------------------
// 形态 (3)：成员数据指针（返回值引用；const 语义 BUG-FUNCTIONAL-006）
// ---------------------------------------------------------------------------
TEST(FunctionalInvoke, MemberDataPointer)
{
  fntest::widget __w(10);

  // 对象左值：返回 int&，可写
  int &__r = cxx14::invoke(&fntest::widget::m, __w);
  __r = 42;
  EXPECT_EQ(42, __w.m);
  // 对象指针
  cxx14::invoke(&fntest::widget::m, &__w) = 7;
  EXPECT_EQ(7, __w.m);

  // const 对象：返回 const int&（静态期用重载选择验证）
  const fntest::widget __cw(9);
  EXPECT_EQ(1, pick_ref(cxx14::invoke(&fntest::widget::m, __cw)));
  EXPECT_EQ(1, pick_ref(cxx14::invoke(&fntest::widget::m, &__cw)));

  // 非 const 对象：返回 int&
  EXPECT_EQ(0, pick_ref(cxx14::invoke(&fntest::widget::m, __w)));
  EXPECT_EQ(0, pick_ref(cxx14::invoke(&fntest::widget::m, &__w)));

  // reference_wrapper 对象（含临时 wrapper）
  EXPECT_EQ(0, pick_ref(cxx14::invoke(&fntest::widget::m, cxx14::ref(__w))));
  cxx14::invoke(&fntest::widget::m, cxx14::ref(__w)) = 11;
  EXPECT_EQ(11, __w.m);

  // 成员数据为数组：返回数组引用
  array_holder __ah;
  __ah.arr[0] = 1;
  __ah.arr[1] = 2;
  __ah.arr[2] = 3;
  int (&__arr_ref)[3] = cxx14::invoke(&array_holder::arr, __ah);
  EXPECT_EQ(3, __arr_ref[2]);
  __arr_ref[2] = 30;
  EXPECT_EQ(30, __ah.arr[2]);
}

// ---------------------------------------------------------------------------
// 形态 (4)：智能指针对象的 INVOKE 解引用回退（COMPOSITE-002）
// ---------------------------------------------------------------------------
TEST(FunctionalInvoke, SmartPointerObjects)
{
  cxx14::shared_ptr<fntest::widget> __sp =
      cxx14::make_shared<fntest::widget>(5);
  EXPECT_EQ(5, cxx14::invoke(&fntest::widget::get, __sp));
  // 数据成员：返回底层对象成员引用
  int &__mr = cxx14::invoke(&fntest::widget::m, __sp);
  __mr = 50;
  EXPECT_EQ(50, __sp->m);

  cxx14::unique_ptr<fntest::widget> __up(new fntest::widget(60));
  EXPECT_EQ(60, cxx14::invoke(&fntest::widget::get, __up));
  cxx14::invoke(&fntest::widget::m, __up) = 61;
  EXPECT_EQ(61, __up->m);

  // 智能指针 + 带实参成员函数（__sp->m 上一步已被写成 50）
  int __d = 4;
  EXPECT_EQ(54, cxx14::invoke(&fntest::widget::add, __sp, __d));
}

// ---------------------------------------------------------------------------
// cv 成员函数（4 种 cv 形态）
// ---------------------------------------------------------------------------
TEST(FunctionalInvoke, CvMemberFunctions)
{
  fntest::cv_holder __h(7);
  const fntest::cv_holder __ch(8);
  volatile fntest::cv_holder __vh(9);
  const volatile fntest::cv_holder __cvh(10);

  EXPECT_EQ(7, cxx14::invoke(&fntest::cv_holder::get, __h));
  EXPECT_EQ(8, cxx14::invoke(&fntest::cv_holder::get, __ch));
  EXPECT_EQ(7, cxx14::invoke(&fntest::cv_holder::get, &__h));
  EXPECT_EQ(8, cxx14::invoke(&fntest::cv_holder::get, &__ch));

  EXPECT_EQ(7, cxx14::invoke(&fntest::cv_holder::get_nc, __h));
  EXPECT_EQ(9, cxx14::invoke(&fntest::cv_holder::get_v, __vh));
  EXPECT_EQ(10, cxx14::invoke(&fntest::cv_holder::get_cv, __cvh));
}

// ---------------------------------------------------------------------------
// 变参成员函数（BUG-FUNCTIONAL-007）与 8 元成员函数
// ---------------------------------------------------------------------------
TEST(FunctionalInvoke, VarargAndArity8MemberFunctions)
{
  fntest::vararg_holder __vh(100);
  int __v1 = 1, __v2 = 2, __v3 = 3, __vn = 3;
  EXPECT_EQ(106, cxx14::invoke(&fntest::vararg_holder::vsum, __vh, __vn, __v1,
                               __v2, __v3));

  fntest::widget __w(0);
  // widget::sum(int n, ...) 需要 n 与变参；invoke 转发可变实参（左值）
  EXPECT_EQ(6, cxx14::invoke(&fntest::widget::sum, __w, __vn, __v1, __v2,
                             __v3));

  fntest::arity7_holder __h(0);
  int __a[7] = {1, 2, 3, 4, 5, 6, 7};
  EXPECT_EQ(28, cxx14::invoke(&fntest::arity7_holder::call7, __h, __a[0],
                              __a[1], __a[2], __a[3], __a[4], __a[5],
                              __a[6]));
}

// ---------------------------------------------------------------------------
// 引用形参语义：invoke 转发左值引用（INVOKE 要求实参保持引用）
// ---------------------------------------------------------------------------
TEST(FunctionalInvoke, ReferenceArguments)
{
  cxx14::function<void(int &)> __dummy; // 触发 function 与 invoke 组合
  (void)__dummy;

  int __x = 1;
  EXPECT_EQ(1, cxx14::invoke(&fntest::take_const_ref, __x));
  cxx14::invoke(&fntest::inc_ref, __x);
  EXPECT_EQ(2, __x);

  fntest::widget __w(10);
  int __r = 5;
  cxx14::invoke(&fntest::widget::incr, __w, __r);
  EXPECT_EQ(15, __w.m);
  EXPECT_EQ(6, __r);

  EXPECT_EQ(2, cxx14::invoke(&fntest::take_const_ref, __x));
}
