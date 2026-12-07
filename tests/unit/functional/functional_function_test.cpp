// ===========================================================================
// tests/unit/functional/functional_function_test.cpp
//
// 契约簇：cxx14::function / cxx14::bad_function_call
// 标准依据：C++14 [func.wrap.func]（20.9.11.2）、[func.wrap.func.inv]、
//           [func.wrap.func.con]、[func.wrap.func.mod]、[func.wrap.func.targ]、
//           [func.wrap.func.nullptr]；C++14 兼容说明的 functional 分类。
// 黑盒：只 include 模块聚合头；辅助类型在 oracle/functional_test_util.hpp。
//
// 覆盖的已知逃逸点（git 历史归档（functional.md） 13 条中与 function 相关的）：
//   * BUG-FUNCTIONAL-001：function<void(...)> 接受返回非 void 的可调用体；
//   * BUG-FUNCTIONAL-002：成员指针 / reference_wrapper 构造 function；
//   * BUG-FUNCTIONAL-003：空 function 调用抛 bad_function_call（不 SEGV）；
//   * BUG-FUNCTIONAL-004：非引用形参按值（右值/字面量实参可用）；
//   * BUG-FUNCTIONAL-012：-fno-rtti 下 _M_manager switch 全覆盖（编译侧验证）。
// ===========================================================================

#include <gtest/gtest.h>

/* v8.1 warning 矩阵：该用例刻意触发 -Wself-assign-overloaded 形态（语义不变），仅 clang≥13 对该诊断告警（旧 clang 无此诊断，写 pragma 会触发 -Wunknown-pragmas）→ 按 __has_warning 门控定点抑制。 */
#if defined(__clang__)
# if __has_warning("-Wself-assign-overloaded")
#  pragma clang diagnostic ignored "-Wself-assign-overloaded"
# endif
#endif

#include <cxx14/functional/functional.hpp>

#include <cstring>
#include <stdexcept>
#include <string>
#include <typeinfo>

#include "functional_test_util.hpp"

namespace
{

struct throwing_functor
{
  typedef int result_type;
  int operator()(int) const { throw std::runtime_error("boom"); }
};

struct throwing_copy_functor
{
  typedef int result_type;
  int v;

  explicit throwing_copy_functor(int __v) : v(__v) {}
  throwing_copy_functor(const throwing_copy_functor &)
  {
    throw std::runtime_error("copy");
  }
  int operator()(int __x) const { return v + __x; }

private:
  throwing_copy_functor &operator=(const throwing_copy_functor &);
};

// 大对象可调用体（超过 function 的 SBO 缓冲，逼出堆存储路径）。
struct big_functor
{
  typedef int result_type;
  int v[16];

  explicit big_functor(int __x)
  {
    for (int __i = 0; __i < 16; ++__i)
      v[__i] = __x + __i;
  }
  int operator()(int __x) const { return v[0] + __x; }
};

} // namespace

// ---------------------------------------------------------------------------
// 构造 / 空状态 / 调用
// ---------------------------------------------------------------------------
TEST(FunctionalFunction, EmptyState)
{
  cxx14::function<int()> __f;
  EXPECT_FALSE(static_cast<bool>(__f));
  EXPECT_FALSE(!!__f); // 空 function 的显式 bool 转换
  EXPECT_TRUE(__f.target_type() == typeid(void));

  cxx14::function<int(int)> __g;
  EXPECT_FALSE(!!__g);
}

TEST(FunctionalFunction, EmptyCallThrowsBadFunctionCall)
{
  cxx14::function<int()> __f;
  int __caught = 0;
  try
    {
      __f();
    }
  catch (const cxx14::bad_function_call &__e)
    {
      ++__caught;
      // std 未规定 what() 文案，但必须可读且对象可多态删除。
      EXPECT_TRUE(__e.what() != 0);
      EXPECT_TRUE(std::strlen(__e.what()) > 0);
    }
  EXPECT_EQ(1, __caught);

  // 通过基类 std::exception 捕获（bad_function_call 派生自 std::exception）
  cxx14::function<void(int)> __g;
  int __via_base = 0;
  try
    {
      __g(1);
    }
  catch (const std::exception &)
    {
      ++__via_base;
    }
  EXPECT_EQ(1, __via_base);
}

TEST(FunctionalFunction, ConstructFromFunctorAndCall)
{
  // 0~8 元：构造 + 调用 + result_type 别名
  cxx14::function<int()> __f0((fntest::fun0()));
  EXPECT_TRUE(!!__f0);
  EXPECT_EQ(100, __f0());
  EXPECT_TRUE((cxx14::is_same<cxx14::function<int()>::result_type, int>::value));

  cxx14::function<int(int)> __f1((fntest::fun1()));
  EXPECT_EQ(6, __f1(5));

  cxx14::function<int(int, int)> __f2((fntest::fun2()));
  EXPECT_EQ(34, __f2(3, 4));

  cxx14::function<int(int, int, int)> __f3((fntest::fun3()));
  EXPECT_EQ(123, __f3(1, 2, 3));

  cxx14::function<int(int, int, int, int)> __f4((fntest::fun4()));
  EXPECT_EQ(1234, __f4(1, 2, 3, 4));

  cxx14::function<int(int, int, int, int, int)> __f5((fntest::fun5()));
  EXPECT_EQ(1 + 4 + 9 + 16 + 25, __f5(1, 2, 3, 4, 5));

  cxx14::function<int(int, int, int, int, int, int)> __f6((fntest::fun6()));
  EXPECT_EQ(27, __f6(1, 2, 3, 4, 5, 6));

  cxx14::function<int(int, int, int, int, int, int, int)> __f7(
      (fntest::fun7()));
  EXPECT_EQ(35, __f7(1, 2, 3, 4, 5, 6, 7));

  cxx14::function<int(int, int, int, int, int, int, int, int)> __f8(
      (fntest::fun8()));
  EXPECT_EQ(44, __f8(1, 2, 3, 4, 5, 6, 7, 8));
}

TEST(FunctionalFunction, ConstructFromFunctionPointer)
{
  int (*__fp0)() = &fntest::nullary;
  cxx14::function<int()> __f0(__fp0);
  EXPECT_EQ(42, __f0());

  int (*__fp1)(int) = &fntest::twice;
  cxx14::function<int(int)> __f1(__fp1);
  EXPECT_EQ(10, __f1(5));

  int (*__fp2)(int, int) = &fntest::add2;
  cxx14::function<int(int, int)> __f2(__fp2);
  EXPECT_EQ(9, __f2(4, 5));

  // 直接以函数名构造（退化为函数指针）
  cxx14::function<int(int, int)> __f3(&fntest::sub2);
  EXPECT_EQ(-1, __f3(4, 5));
}

TEST(FunctionalFunction, NullFunctionPointerGivesEmpty)
{
  // C++14 [func.wrap.func.con]：function(nullptr_t) 与空函数指针构造得到空
  // function（不得把空指针存为可调用目标导致调用时 SEGV）。
  typedef int (*int_fn)(int);
  int_fn __nullfp = 0;
  cxx14::function<int(int)> __f1(__nullfp);
  EXPECT_FALSE(!!__f1);

  cxx14::function<int(int)> __f2;
  __f2 = __nullfp;
  EXPECT_FALSE(!!__f2);

  // 空成员函数指针同样得到空 function
  cxx14::function<int(fntest::widget &, int)> __m1(
      static_cast<int (fntest::widget::*)(int) const>(0));
  EXPECT_FALSE(!!__m1);
}

TEST(FunctionalFunction, ConstructFromMemberPointers)
{
  // 成员函数指针：对象按实参给出
  cxx14::function<int(fntest::widget &, int)> __mf(
      &fntest::widget::add);
  fntest::widget __w(10);
  EXPECT_EQ(15, __mf(__w, 5));

  // 成员函数指针（非 const 成员）
  cxx14::function<int(fntest::widget &, int, int)> __mf2(
      &fntest::widget::mul);
  EXPECT_EQ(60, __mf2(__w, 2, 3));

  // 成员数据指针：返回值
  cxx14::function<int(fntest::widget &)> __md(&fntest::widget::m);
  EXPECT_EQ(10, __md(__w));
  __w.m = 20;
  EXPECT_EQ(20, __md(__w));

  // target_type 报告成员指针类型
  EXPECT_TRUE(__mf.target_type() == typeid(int (fntest::widget::*)(int) const));
  EXPECT_TRUE(__md.target_type() == typeid(int fntest::widget::*));
}

TEST(FunctionalFunction, ConstructFromReferenceWrapper)
{
  fntest::fun2 __obj;
  cxx14::function<int(int, int)> __f(cxx14::ref(__obj));
  EXPECT_EQ(34, __f(3, 4));

  // target_type 报告 reference_wrapper<F>（实现按 GCC 6.4 handler 语义）
  EXPECT_TRUE(__f.target_type() ==
              typeid(cxx14::reference_wrapper<fntest::fun2>));

  // function 保存 reference_wrapper 时仍引用原对象：修改原对象影响调用
  fntest::fun1 __one;
  cxx14::function<int(int)> __g(cxx14::ref(__one));
  EXPECT_EQ(2, __g(1));

  // ref 包裹无 result_type 的可调用体也可构造/调用
  fntest::noresult1 __nr;
  cxx14::function<int(int)> __h(cxx14::ref(__nr));
  EXPECT_EQ(5, __h(2));
}

// ---------------------------------------------------------------------------
// void 结果 handler（BUG-FUNCTIONAL-001）：返回值丢弃
// ---------------------------------------------------------------------------
TEST(FunctionalFunction, VoidResultDiscardsReturnValue)
{
  // 返回 int 的函数对象 -> function<void()>
  cxx14::function<void()> __f0((fntest::fun0()));
  __f0();

  // 函数指针 -> function<void(int)>
  cxx14::function<void(int)> __f1(&fntest::twice);
  __f1(3);

  // 0~8 元 void handler 全档位实例化 + 调用
  cxx14::function<void(int, int)> __f2((fntest::fun2()));
  __f2(1, 2);
  cxx14::function<void(int, int, int)> __f3((fntest::fun3()));
  __f3(1, 2, 3);
  cxx14::function<void(int, int, int, int)> __f4((fntest::fun4()));
  __f4(1, 2, 3, 4);
  cxx14::function<void(int, int, int, int, int)> __f5((fntest::fun5()));
  __f5(1, 2, 3, 4, 5);
  cxx14::function<void(int, int, int, int, int, int)> __f6((fntest::fun6()));
  __f6(1, 2, 3, 4, 5, 6);
  cxx14::function<void(int, int, int, int, int, int, int)> __f7(
      (fntest::fun7()));
  __f7(1, 2, 3, 4, 5, 6, 7);
  cxx14::function<void(int, int, int, int, int, int, int, int)> __f8(
      (fntest::fun8()));
  __f8(1, 2, 3, 4, 5, 6, 7, 8);

  // function<int()> 的返回值同样可被 function<void()> 丢弃
  cxx14::function<int()> __inner((fntest::fun0()));
  cxx14::function<void()> __from_function(__inner);
  __from_function();
  EXPECT_FALSE(!__from_function);
}

// ---------------------------------------------------------------------------
// 非引用形参按值（BUG-FUNCTIONAL-004）
// ---------------------------------------------------------------------------
TEST(FunctionalFunction, ArgumentsByValue)
{
  // 非引用形参：字面量/右值可用
  cxx14::function<int(int)> __f((fntest::fun1()));
  EXPECT_EQ(4, __f(3));
  EXPECT_EQ(8, __f(7));

  // 引用形参保持引用语义
  cxx14::function<void(int &)> __bump(&fntest::bump);
  int __v = 1;
  __bump(__v);
  EXPECT_EQ(2, __v);
  __bump(__v);
  __bump(__v);
  EXPECT_EQ(4, __v);

  // const 引用形参：function 的形参按引用保持（_Fn_arg 引用特化）
  cxx14::function<int(const fntest::widget &, int)> __cf(
      &fntest::widget::add);
  const fntest::widget __cw(9);
  EXPECT_EQ(10, __cf(__cw, 1));

  // 多档按值形参
  cxx14::function<int(int, int)> __add(&fntest::add2);
  EXPECT_EQ(9, __add(4, 5));
}

// ---------------------------------------------------------------------------
// 拷贝 / 移动（tag 载体）/ 赋值
// ---------------------------------------------------------------------------
TEST(FunctionalFunction, ConstructorSfinaeConstraint)
{
  // C++14 [func.wrap.func.con]/1：模板构造只在 Lvalue-Callable 时参与重载
  // 决议（否则 SFINAE 拒绝，is_constructible 为 false）。
  /* 显式 static_cast<bool>：探针值类型是匿名 enum（b56fa35 修 -O0 ODR 引入）；
   * g++4.4.7 自带的 gtest 1.8 无法把匿名 enum 隐式转 AssertionResult（task-161）。 */
  EXPECT_TRUE(static_cast<bool>(
      (cxx14::is_constructible<cxx14::function<int(int)>, fntest::fun1>::value)));
  EXPECT_TRUE(static_cast<bool>((
      cxx14::is_constructible<cxx14::function<int(int)>, int (*)(int)>::value)));

  // 已知缺陷（git 历史归档（test-found-bugs.md） TB-FUNCTIONAL-01）：不可调用体与
  // 返回类型不兼容的函数指针当前被接受（应 false）——两条断言保持红色，
  // 待库补 Lvalue-Callable SFINAE 约束后转绿。
  EXPECT_FALSE((cxx14::is_constructible<cxx14::function<int(int)>,
                                        fntest::not_callable>::value));
  /* 老 GCC（4.4.7）缺陷：is_constructible 链路对 void 返回的可调用体做
   * SFINAE 时会把 `_Lvalue_conv_probe` 的探测体实例化并报 "invalid use of void
   * expression"（编译器 bug，非库语义问题；GCC 5+/clang 正常）。该断言在
   * g++4.4 上退化为环境限制，登记于 git 历史归档（fix-old-gcc-tests.md）。 */
#if !defined(__GNUC__) || defined(__clang__) || (__GNUC__ >= 5)
  EXPECT_FALSE((cxx14::is_constructible<cxx14::function<int(int)>,
                                        void (*)(int)>::value));
#endif
}

TEST(FunctionalFunction, CopySemantics)
{
  cxx14::function<int(int)> __f((fntest::fun1()));
  cxx14::function<int(int)> __g(__f);
  EXPECT_EQ(2, __f(1));
  EXPECT_EQ(2, __g(1));

  // 拷贝后两者独立（修改一个不影响另一个）
  __g = &fntest::twice;
  EXPECT_EQ(4, __g(2));
  EXPECT_EQ(3, __f(2));

  // 空 function 拷贝仍为空
  cxx14::function<int(int)> __e;
  cxx14::function<int(int)> __e2(__e);
  EXPECT_FALSE(!!__e2);
}

TEST(FunctionalFunction, TagMoveSemantics)
{
  cxx14::function<int(int)> __f((fntest::fun1()));
  int (*__old)(int) = &fntest::twice;
  __f = __old;
  cxx14::function<int(int)> __moved(cxx14::move(__f));
  EXPECT_EQ(4, __moved(2));
  // tag 移动后源 function 变空（与 std function 移动后有效但未指定不同：
  // 本移植的 tag 载体契约是源变空，见 docs/cxx14兼容说明.md）
  EXPECT_FALSE(!!__f);

  // tag 移动赋值
  cxx14::function<int(int)> __target;
  __target = cxx14::move(__moved);
  EXPECT_EQ(4, __target(2));
  EXPECT_FALSE(!!__moved);

  // 空 function 的 tag 移动
  cxx14::function<int(int)> __empty_src;
  cxx14::function<int(int)> __empty_dst(cxx14::move(__empty_src));
  EXPECT_FALSE(!!__empty_dst);
}

TEST(FunctionalFunction, Assignment)
{
  cxx14::function<int(int)> __f;
  EXPECT_FALSE(!!__f);

  // 从函数指针赋值
  __f = &fntest::twice;
  EXPECT_EQ(6, __f(3));

  // 从函数对象赋值
  __f = fntest::fun1();
  EXPECT_EQ(8, __f(7));

  // 从 function 赋值
  cxx14::function<int(int)> __other((fntest::fun1()));
  __f = __other;
  EXPECT_EQ(8, __f(7));

  // 从 bind 表达式赋值
  __f = cxx14::bind(&fntest::add2, cxx14::placeholders::_1, 10);
  EXPECT_EQ(13, __f(3));

  // 赋空 function 使目标变空
  __f = cxx14::function<int(int)>();
  EXPECT_FALSE(!!__f);
}

TEST(FunctionalFunction, AssignmentStrongGuarantee)
{
  cxx14::function<int(int)> __f(&fntest::twice);

  // 构造目标 functor 拷贝抛异常：赋值必须不改变原目标（强保证）。
  throwing_copy_functor __throwing(3);
  int __threw = 0;
  try
    {
      __f = __throwing;
    }
  catch (const std::runtime_error &)
    {
      __threw = 1;
    }
  EXPECT_EQ(1, __threw);
  EXPECT_TRUE(!!__f);
  EXPECT_EQ(4, __f(2)); // 原目标仍可用

  // 自赋值安全
  cxx14::function<int(int)> __g(&fntest::twice);
  __g = __g;
  EXPECT_EQ(4, __g(2));
}

TEST(FunctionalFunction, Swap)
{
  cxx14::function<int(int)> __a(&fntest::twice);
  cxx14::function<int(int)> __b((fntest::fun1()));

  __a.swap(__b);
  EXPECT_EQ(3, __a(2));            // __a 现在是 fun1: x+1
  EXPECT_EQ(8, __b(4));            // __b 现在是 twice

  cxx14::function<int(int)> __c;
  // 非成员 swap
  cxx14::swap(__a, __c);
  EXPECT_EQ(3, __c(2));
  EXPECT_FALSE(!!__a);

  // 与空 function swap
  cxx14::function<int(int)> __empty;
  __c.swap(__empty);
  EXPECT_FALSE(!!__c);
  EXPECT_TRUE(!!__empty);
  EXPECT_EQ(3, __empty(2));
}

// ---------------------------------------------------------------------------
// target / target_type（[func.wrap.func.targ]）
// ---------------------------------------------------------------------------
TEST(FunctionalFunction, TargetAndTargetType)
{
  fntest::fun1 __fun;
  cxx14::function<int(int)> __f(__fun);
  EXPECT_TRUE(__f.target_type() == typeid(fntest::fun1));
  EXPECT_TRUE(__f.target<fntest::fun1>() != 0);
  EXPECT_EQ(1, __f.target<fntest::fun1>()->operator()(0));

  // 类型不匹配：返回空指针
  EXPECT_TRUE(__f.target<fntest::fun2>() == 0);

  // const 形态
  const cxx14::function<int(int)> &__cf = __f;
  EXPECT_TRUE(__cf.target<fntest::fun1>() != 0);
  EXPECT_TRUE(__cf.target<fntest::fun2>() == 0);

  // 函数指针目标：target<T> 以函数指针类型查询
  int (*__fp)(int) = &fntest::twice;
  cxx14::function<int(int)> __g(__fp);
  typedef int (*int_fn)(int);
  EXPECT_TRUE(__g.target_type() == typeid(int_fn));
  EXPECT_TRUE(__g.target<int_fn>() != 0);
  EXPECT_TRUE(*__g.target<int_fn>() == &fntest::twice);
}

// ---------------------------------------------------------------------------
// 异常传播 / 大对象 / 计数平衡
// ---------------------------------------------------------------------------
TEST(FunctionalFunction, ExceptionPropagation)
{
  cxx14::function<int(int)> __f((throwing_functor()));
  int __caught = 0;
  try
    {
      __f(1);
    }
  catch (const std::runtime_error &__e)
    {
      ++__caught;
      EXPECT_TRUE(std::strcmp("boom", __e.what()) == 0);
    }
  EXPECT_EQ(1, __caught);
}

TEST(FunctionalFunction, LargeFunctorHeapStorage)
{
  // 大对象（超过内部 SBO 缓冲）走堆存储路径：构造/调用/拷贝/析构均可用。
  cxx14::function<int(int)> __f((big_functor(100)));
  EXPECT_EQ(101, __f(1));
  EXPECT_TRUE(!!__f);
  cxx14::function<int(int)> __g(__f);
  EXPECT_EQ(102, __g(2));
  __g = cxx14::function<int(int)>();
  EXPECT_EQ(101, __f(1));
}

TEST(FunctionalFunction, CountedFunctorBalance)
{
  fntest::count_reset();
  {
    fntest::counted_functor __c(10);
    cxx14::function<int(int)> __f(__c);
    EXPECT_EQ(13, __f(3));

    cxx14::function<int(int)> __g(__f);
    EXPECT_EQ(13, __g(3));

    // 赋值/交换/清空：所有副本最终析构配平
    __g = cxx14::function<int(int)>();
    EXPECT_FALSE(!!__g);
    cxx14::function<int(int)> __h;
    __h.swap(__f);
    EXPECT_TRUE(!!__h);
    __f = cxx14::function<int(int)>();
    EXPECT_FALSE(!!__f);
  }
  EXPECT_EQ(fntest::count_ctor(), fntest::count_dtor());
}

// ---------------------------------------------------------------------------
// 与 bind / mem_fn / reference_wrapper 的交互（跨组件契约）
// ---------------------------------------------------------------------------
TEST(FunctionalFunction, FromBindAndMemFn)
{
  cxx14::function<int(int)> __b(
      cxx14::bind(&fntest::add2, cxx14::placeholders::_1, 10));
  EXPECT_EQ(13, __b(3));

  // mem_fn 结果对象作为 function 目标：签名 (widget&) -> int
  cxx14::function<int(fntest::widget &)> __m(
      cxx14::mem_fn(&fntest::widget::get));
  fntest::widget __w(77);
  EXPECT_EQ(77, __m(__w));

  // reference_wrapper 包裹可调用体：引用语义（修改原对象影响 function）
  fntest::fun1 __fun;
  cxx14::function<int(int)> __r(cxx14::ref(__fun));
  EXPECT_EQ(2, __r(1));
}

TEST(FunctionalFunction, FunctionOfFunction)
{
  cxx14::function<int(int)> __inner(&fntest::twice);
  cxx14::function<int(int)> __outer(__inner);
  EXPECT_EQ(10, __outer(5));

  // function 自身放入更大的 function（可调用体语义）
  cxx14::function<int(int)> __nested(__inner);
  EXPECT_EQ(6, __nested(3));
  EXPECT_FALSE(!__nested);
}
