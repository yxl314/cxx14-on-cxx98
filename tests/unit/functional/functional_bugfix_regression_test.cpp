// ===========================================================================
// tests/unit/functional/functional_bugfix_regression_test.cpp
//
// 历史逃逸缺陷回归矩阵（git 历史归档（functional.md） 13 条 + 复合复跑 R2），
// 每条一个 TEST，作为 docs/test-contract/functional.md 的"已知逃逸点"证据：
//   BUG-FUNCTIONAL-001 P1 function<void(...)> 返回值丢弃
//   BUG-FUNCTIONAL-002 P1 成员指针 / reference_wrapper handler
//   BUG-FUNCTIONAL-003 P1 空 function 调用抛 bad_function_call（非 SEGV）
//   BUG-FUNCTIONAL-004 P1 function 非引用形参按值
//   BUG-FUNCTIONAL-005 P2 临时 reference_wrapper 作 mem_fn/invoke 对象
//   BUG-FUNCTIONAL-006 P2 const 对象/指针取成员数据返回 const R&
//   BUG-FUNCTIONAL-007 P2 变参成员函数 invoke/mem_fn
//   BUG-FUNCTIONAL-008 P2 bind 绑定实参 decay（数组/函数名）
//   BUG-FUNCTIONAL-009 P2 bind(&C::m,_1) 弱结果类型 R&
//   BUG-FUNCTIONAL-010 P2 bind 结果的 const operator()（81 特化 × 9 档）
//   BUG-FUNCTIONAL-011 P2 bind<R> 显式结果类型重载
//   BUG-FUNCTIONAL-012 P2 -fno-rtti 下 _M_manager switch 全覆盖
//   BUG-COMPOSITE-002 P1 mem_fn/bind 对 shared_ptr/unique_ptr 对象的 INVOKE 回退
//   R2（task-101）     mem_fn 右值/临时量实参与临时对象
// ===========================================================================

#include <gtest/gtest.h>

#include <cxx14/functional/functional.hpp>
#include <cxx14/smart_ptr/smart_ptr.hpp>

#include <cstdarg>
#include <cstring>
#include <typeinfo>

#include "functional_test_util.hpp"

namespace ph = cxx14::placeholders;

namespace
{

struct ret0
{
  typedef int result_type;
  int operator()() const { return 7; }
};

struct ret8
{
  typedef int result_type;
  int operator()(int, int, int, int, int, int, int, int) const { return 8; }
};

struct noresult_functor
{
  int operator()(int __x) const { return __x + 1; }
};

void assign_through(int &__dst, int __v) { __dst = __v; }

template <typename _B>
int call_const0(const _B &__b)
{
  return __b();
}

template <typename _B, typename _A1>
int call_const1(const _B &__b, _A1 &__a1)
{
  return __b(__a1);
}

} // namespace

// BUG-FUNCTIONAL-001：void 结果 handler（返回值可丢弃）
TEST(FunctionalBugfixRegression, VoidResultHandler)
{
  // 返回 int 的 0/8 元可调用体 -> function<void(...)>
  ret0 __r0;
  cxx14::function<void()> __f0(__r0);
  EXPECT_TRUE(!!__f0);
  __f0();

  ret8 __r8;
  cxx14::function<void(int, int, int, int, int, int, int, int)> __f8(__r8);
  int __a = 1;
  __f8(__a, __a, __a, __a, __a, __a, __a, __a);

  // function<int()> -> function<void()>（返回值丢弃）
  ret0 __r00;
  cxx14::function<int()> __inner(__r00);
  cxx14::function<void()> __discard(__inner);
  EXPECT_TRUE(!!__discard);
  __discard();
}

// BUG-FUNCTIONAL-002：成员指针 / reference_wrapper handler
TEST(FunctionalBugfixRegression, MemberPointerAndRefwrapHandlers)
{
  fntest::widget __w(10);

  cxx14::function<int(fntest::widget &, int)> __mf(
      &fntest::widget::add);
  EXPECT_EQ(13, __mf(__w, 3));
  EXPECT_TRUE(__mf.target_type() == typeid(int (fntest::widget::*)(int) const));

  cxx14::function<int(fntest::widget &)> __md(&fntest::widget::m);
  EXPECT_EQ(10, __md(__w));

  fntest::fun1 __obj;
  cxx14::function<int(int)> __rf(cxx14::ref(__obj));
  EXPECT_EQ(2, __rf(1));
  EXPECT_TRUE(__rf.target_type() ==
              typeid(cxx14::reference_wrapper<fntest::fun1>));
}

// BUG-FUNCTIONAL-003：空 function 调用抛 bad_function_call（不是 SEGV）
TEST(FunctionalBugfixRegression, EmptyFunctionThrowsBadFunctionCall)
{
  // 默认构造
  cxx14::function<int(int)> __empty;
  int __caught = 0;
  try
    {
      __empty(1);
    }
  catch (const cxx14::bad_function_call &)
    {
      ++__caught;
    }
  EXPECT_EQ(1, __caught);

  // 空函数指针构造 -> 空
  typedef int (*int_fn)(int);
  cxx14::function<int(int)> __from_null((int_fn)0);
  EXPECT_FALSE(!!__from_null);

  // 空成员指针构造 -> 空
  cxx14::function<int(fntest::widget &)> __from_null_pm(
      static_cast<int fntest::widget::*>(0));
  EXPECT_FALSE(!!__from_null_pm);

  // 赋值空函数指针清空
  cxx14::function<int(int)> __f(&fntest::twice);
  EXPECT_TRUE(!!__f);
  __f = (int_fn)0;
  EXPECT_FALSE(!!__f);
}

// BUG-FUNCTIONAL-004：function 非引用形参按值（字面量/右值实参可用）
TEST(FunctionalBugfixRegression, ArgumentsByValue)
{
  cxx14::function<int(int)> __f(&fntest::twice);
  EXPECT_EQ(6, __f(3));
  EXPECT_EQ(10, __f(5));

  // 引用形参保持引用
  cxx14::function<void(int &)> __b(&fntest::bump);
  int __v = 1;
  __b(__v);
  EXPECT_EQ(2, __v);
}

// BUG-FUNCTIONAL-005：临时 reference_wrapper 对象
TEST(FunctionalBugfixRegression, TemporaryReferenceWrapperObject)
{
  // mem_fn/invoke 的对象参数为**临时** reference_wrapper（prvalue）
  fntest::widget __w(7);
  EXPECT_EQ(7, cxx14::mem_fn(&fntest::widget::get)(cxx14::ref(__w)));
  EXPECT_EQ(9, cxx14::mem_fn(&fntest::widget::add)(cxx14::ref(__w), 2));
  EXPECT_EQ(7, cxx14::invoke(&fntest::widget::get, cxx14::ref(__w)));

  // 临时 wrapper 的成员数据访问
  int &__mr = cxx14::mem_fn(&fntest::widget::m)(cxx14::ref(__w));
  __mr = 8;
  EXPECT_EQ(8, __w.m);
}

// BUG-FUNCTIONAL-006：const 对象/指针访问成员数据返回 const R&
TEST(FunctionalBugfixRegression, ConstMemberDataReturnsConstRef)
{
  const fntest::widget __cw(30);
  /* 返回 const int&（不是按值）：对调用结果取址要求 lvalue，同时避免
     GCC 15 -Wdangling-reference 对「const 引用绑定成员子对象」的误报。 */
  const int *__pcr = &cxx14::invoke(&fntest::widget::m, __cw);
  EXPECT_EQ(30, *__pcr);
  const int *__pcr2 = &cxx14::mem_fn(&fntest::widget::m)(__cw);
  EXPECT_EQ(30, *__pcr2);
}

// BUG-FUNCTIONAL-007：变参成员函数
TEST(FunctionalBugfixRegression, VarargMemberFunctions)
{
  fntest::vararg_holder __h(100);
  int __a1 = 1, __a2 = 2, __a3 = 3, __an = 3;
  EXPECT_EQ(106, cxx14::invoke(&fntest::vararg_holder::vsum, __h, __an, __a1,
                               __a2, __a3));
  EXPECT_EQ(106, cxx14::mem_fn(&fntest::vararg_holder::vsum)(__h, __an, __a1,
                                                             __a2, __a3));

  fntest::widget __w(10);
  EXPECT_EQ(17, cxx14::mem_fn(&fntest::widget::sum)(__w, 2, 3, 4));
}

// BUG-FUNCTIONAL-008：bind 绑定实参 decay
TEST(FunctionalBugfixRegression, BindDecay)
{
  // 字符串字面量：const char[N] -> const char*（不 decay 无法拷贝保存）
  EXPECT_EQ(5, cxx14::bind(&fntest::char_len, "hello")());

  // 数组实参 -> 元素指针（decay）
  int __arr[3] = {7, 8, 9};
  EXPECT_EQ(7, cxx14::bind(&fntest::first_of, __arr)());

  // 函数名作为绑定实参（decay 成函数指针保存后参与调用）
  int (*__fp_add)(int, int) = &fntest::add2;
  int __three = 3;
  EXPECT_EQ(6, cxx14::bind(__fp_add, ph::_1, __three)(__three));
}

// BUG-FUNCTIONAL-009：bind(&C::m, _1) 弱结果类型为 R&
TEST(FunctionalBugfixRegression, BindMemberDataResultType)
{
  fntest::widget __w(1);
  int &__r = cxx14::bind(&fntest::widget::m, ph::_1)(__w);
  __r = 7;
  EXPECT_EQ(7, __w.m);

  // 返回引用可参与算术（按值使用）
  EXPECT_EQ(9, cxx14::bind(&fntest::add2,
                           cxx14::bind(&fntest::widget::m, ph::_1), 2)(__w));
}

// BUG-FUNCTIONAL-010：bind 结果的 const operator()
TEST(FunctionalBugfixRegression, BindConstOperator)
{
  int __a = 2;
  EXPECT_EQ(100, call_const0(cxx14::bind((fntest::fun0()))));
  EXPECT_EQ(3, call_const1(cxx14::bind((fntest::fun1()), ph::_1), __a));
}

// BUG-FUNCTIONAL-011：bind<R> 显式结果类型重载
TEST(FunctionalBugfixRegression, BindExplicitResultType)
{
  int __a = 2;
  long __r = cxx14::bind<long>(&fntest::twice, ph::_1)(__a);
  EXPECT_EQ(4L, __r);

  long __r0 = cxx14::bind<long>((fntest::fun0()))();
  EXPECT_EQ(100L, __r0);
}

// BUG-FUNCTIONAL-012：-fno-rtti 下 _M_manager switch 全覆盖（编译侧证据见
// git 历史归档（test-rewrite-functional.md）；运行时验证 RTTI 开启路径的 target_type）
TEST(FunctionalBugfixRegression, RttiTargetTypePath)
{
  fntest::fun1 __obj;
  cxx14::function<int(int)> __f(__obj);
  EXPECT_TRUE(__f.target_type() == typeid(fntest::fun1));
  EXPECT_TRUE(__f.target_type() != typeid(void));

  cxx14::function<int(int)> __empty;
  EXPECT_TRUE(__empty.target_type() == typeid(void));
}

// BUG-COMPOSITE-002：mem_fn/bind 对 shared_ptr/unique_ptr 对象的 INVOKE 回退
TEST(FunctionalBugfixRegression, SmartPointerInvoke)
{
  cxx14::shared_ptr<fntest::widget> __sp =
      cxx14::make_shared<fntest::widget>(5);
  EXPECT_EQ(5, cxx14::mem_fn(&fntest::widget::get)(__sp));
  EXPECT_EQ(5, cxx14::invoke(&fntest::widget::get, __sp));

  // bind 组合：成员函数 + shared_ptr 对象
  cxx14::function<int(int)> __f(
      cxx14::bind(&fntest::widget::add, __sp, ph::_1));
  EXPECT_EQ(8, __f(3));

  cxx14::unique_ptr<fntest::widget> __up(new fntest::widget(9));
  EXPECT_EQ(9, cxx14::mem_fn(&fntest::widget::get)(__up));
  int __ten = 10;
  cxx14::invoke(&fntest::widget::set, __up, __ten);
  EXPECT_EQ(10, __up->m);
  (void)&assign_through;  /* C4551：函数名不能直接转 void，取地址保持引用 */
}

// R2（task-101）：mem_fn 右值/临时量实参与临时对象
TEST(FunctionalBugfixRegression, MemFnRvalueArguments)
{
  // 临时对象 + 右值实参
  EXPECT_EQ(7, cxx14::mem_fn(&fntest::widget::add)(fntest::widget(5), 2));
  // 临时对象 + 成员数据
  EXPECT_EQ(9, cxx14::mem_fn(&fntest::widget::m)(fntest::widget(9)));
  // 非 const 对象 + 右值实参
  {
    fntest::widget __w(1);
    cxx14::mem_fn(&fntest::widget::set)(__w, 5);
    EXPECT_EQ(5, __w.m);
  }
  // 临时对象 + function 包装
  {
    cxx14::function<int()> __f =
        cxx14::bind(cxx14::mem_fn(&fntest::widget::get), fntest::widget(8));
    EXPECT_EQ(8, __f());
  }
}
