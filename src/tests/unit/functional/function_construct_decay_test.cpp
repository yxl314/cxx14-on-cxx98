// ===========================================================================
// src/tests/unit/functional/function_construct_decay_test.cpp
//
// 契约簇：cxx14::function 的模板构造/赋值对**函数左值**的 decay 行为。
// 标准依据：C++14 [func.wrap.func.con] p2（`template<class F> function(F f)`，
//   形参按值接收 → 函数左值自动退化为函数指针）；[func.require]（Lvalue-
//   Callable 约束：INVOKE(declval<F&>(), Args...) 良构且结果可隐式转 R）。
// 缺陷背景：A-R4-FUNCTIONAL-001（P2）——C++98 的 `function(const _Functor&)`
//   对函数左值推导出**函数类型**（如 `int(int)`），未 decay 就交给
//   `_Function_handler`，`_Base_manager` 对函数类型做 new/delete/const_cast
//   非法；返回类型与目标签名不精确匹配（int→void 丢弃 / int→long 转换）时
//   直接硬编译错误。修复：`_M_init_functor` 以 `decay<_Functor>::type` 落
//   handler（见 function.hpp 的 A-R4-FUNCTIONAL-001 注释）。
// 黑盒：只 include 模块聚合头；局部类型不依赖 detail。
// ===========================================================================

#include <gtest/gtest.h>

#include <cxx14/functional/functional.hpp>

#include <string>
#include <typeinfo>

namespace
{

// —— 自由函数左值：返回类型与目标签名不精确匹配的各种形态 ——
int handler(int __a) { return __a + 5; }
long long_handler(int __a) { return __a + 5; }
int zero() { return 7; }
long long_zero() { return 7; }
void vhandler(int) {}
int add2(int __a, int __b) { return __a + __b; }

struct widget
{
  int v;
  int m;

  explicit widget(int __x) : v(__x), m(0) {}
  int add(int __x) const { return v + __x; }
  int data() const { return m; }
};

struct fun1
{
  typedef int result_type;
  int operator()(int __a) const { return __a + 1; }
};

struct not_callable
{
};

} // namespace

// ---------------------------------------------------------------------------
// 函数左值 + 返回类型转换/丢弃
// ---------------------------------------------------------------------------
TEST(FunctionalFunctionConstructDecay, FunctionLvalueConvertsReturnType)
{
  // int(int) 左值 -> function<long(int)>：返回类型 int 隐式转 long
  cxx14::function<long(int)> __fl(handler);
  EXPECT_TRUE(!!__fl);
  EXPECT_EQ(6, (long)__fl(1));

  // int() 左值 -> function<long()>
  cxx14::function<long()> __fz(long_zero);
  EXPECT_EQ(7, (long)__fz());

  // long(int) 左值 -> function<int(int)>：返回类型 long 隐式转 int
  cxx14::function<int(int)> __fi(long_handler);
  EXPECT_EQ(6, __fi(1));

  // int(int,int) 左值 -> 2 元目标
  cxx14::function<long(int, int)> __f2(add2);
  EXPECT_EQ(9, (long)__f2(4, 5));
}

TEST(FunctionalFunctionConstructDecay, FunctionLvalueVoidDiscardsReturn)
{
  // R=void：返回值丢弃（[func.require]/1 的 _Callable 分支）
  cxx14::function<void(int)> __fv(handler);
  EXPECT_TRUE(!!__fv);
  __fv(1); // 不崩溃即可

  cxx14::function<void()> __fv0(zero);
  __fv0();

  cxx14::function<void(int)> __fvv(vhandler);
  __fvv(2);

  cxx14::function<void(int, int)> __fv2(add2);
  __fv2(1, 2);
}

TEST(FunctionalFunctionConstructDecay, AssignmentFromFunctionLvalue)
{
  // 模板赋值 `operator=(const _Functor&)` 内部走同一 decay 路径
  cxx14::function<long(int)> __f;
  __f = handler; // int(int) 左值 -> function<long(int)>
  EXPECT_TRUE(!!__f);
  EXPECT_EQ(6, (long)__f(1));

  cxx14::function<void(int)> __g;
  __g = handler;
  __g(3);

  // 函数指针赋值的既有入口不回归
  int (*__p)(int) = &handler;
  cxx14::function<long(int)> __h;
  __h = __p;
  EXPECT_EQ(6, (long)__h(1));
}

// ---------------------------------------------------------------------------
// 函数左值退化后，target_type/target 报告函数指针类型（与 std 一致：模板
// 构造按值接收 F，函数类型 decay 为 R(*)(Args...)，target 命中的是原函数）。
// ---------------------------------------------------------------------------
TEST(FunctionalFunctionConstructDecay, TargetTypeIsDecayedFunctionPointer)
{
  cxx14::function<long(int)> __f(handler);
  EXPECT_TRUE(__f.target_type() == typeid(int (*)(int)));
  EXPECT_TRUE(__f.target<int (*)(int)>() != 0);
  EXPECT_TRUE(__f.target<int(int)>() == 0); // 函数类型不是存储类型
  if (__f.target<int (*)(int)>() != 0)
    {
      EXPECT_EQ(6, (*(__f.target<int (*)(int)>()))(1));
    }

  // 非 const target 版本（target<T>() 返回 T*，T 为函数指针类型）
  int (**__stored)(int) = __f.target<int (*)(int)>();
  EXPECT_TRUE(__stored != 0);
  if (__stored != 0)
    {
      EXPECT_EQ(6, (*__stored)(1));
    }

  // 空 function 的 target_type 仍是 typeid(void)
  cxx14::function<long(int)> __e;
  EXPECT_TRUE(__e.target_type() == typeid(void));
  EXPECT_TRUE(__e.target<int (*)(int)>() == 0);
}

// ---------------------------------------------------------------------------
// is_constructible 矩阵：逐项与 std C++14 实测值一致（A-004/TB-FUNCTIONAL-01
// 回归不能坏；std 侧数值由 -std=c++14 探针实测，见修复报告）。
// ---------------------------------------------------------------------------
TEST(FunctionalFunctionConstructDecay, IsConstructibleMatrixMatchesStd)
{
  // 函数类型实参：std 的按值形参 decay 后接受
  EXPECT_TRUE(static_cast<bool>(
      (cxx14::is_constructible<cxx14::function<void(int)>, int(int)>::value)));
  EXPECT_TRUE(static_cast<bool>(
      (cxx14::is_constructible<cxx14::function<long(int)>, int(int)>::value)));
  EXPECT_TRUE(static_cast<bool>(
      (cxx14::is_constructible<cxx14::function<int(int)>, long(int)>::value)));
  EXPECT_TRUE(static_cast<bool>(
      (cxx14::is_constructible<cxx14::function<int()>, int()>::value)));
  EXPECT_TRUE(static_cast<bool>(
      (cxx14::is_constructible<cxx14::function<void()>, int()>::value)));

  // 函数指针实参
  EXPECT_TRUE(static_cast<bool>(
      (cxx14::is_constructible<cxx14::function<void(int)>,
                               int (*)(int)>::value)));
  EXPECT_TRUE(static_cast<bool>(
      (cxx14::is_constructible<cxx14::function<long(int)>,
                               int (*)(int)>::value)));
  /* 老 GCC（4.4.7）缺陷：is_constructible 链路对 void 返回的可调用体做
   * SFINAE 时会实例化探测体并报 "invalid use of void expression"（编译器
   * bug，非库语义；与 functional_function_test.cpp 同款守卫）。 */
#if !defined(__GNUC__) || defined(__clang__) || (__GNUC__ >= 5)
  EXPECT_FALSE(static_cast<bool>(
      (cxx14::is_constructible<cxx14::function<int(int)>, void (*)(int)>::value)));
#endif
  EXPECT_TRUE(static_cast<bool>(
      (cxx14::is_constructible<cxx14::function<int()>, int (*)()>::value)));

  // 普通可调用体 / 不可调用体
  EXPECT_TRUE(static_cast<bool>(
      (cxx14::is_constructible<cxx14::function<int(int)>, fun1>::value)));
  EXPECT_FALSE(static_cast<bool>(
      (cxx14::is_constructible<cxx14::function<int(int)>,
                               not_callable>::value)));

  // 成员指针（A-004 回归）：PMF 需对象实参、PMD 单对象实参
  EXPECT_TRUE(static_cast<bool>(
      (cxx14::is_constructible<cxx14::function<int(widget &, int)>,
                               int (widget::*)(int) const>::value)));
  EXPECT_TRUE(static_cast<bool>(
      (cxx14::is_constructible<cxx14::function<int(widget &)>,
                               int widget::*>::value)));
}

// ---------------------------------------------------------------------------
// 成员指针 / reference_wrapper / 普通函数对象：不回归
// ---------------------------------------------------------------------------
TEST(FunctionalFunctionConstructDecay, MemberPointerAndRefwrapNoRegression)
{
  widget __w(10);

  // 成员函数指针经 handler（mem_fn 存储）调用
  int (widget::*__pmf)(int) const = &widget::add;
  cxx14::function<int(widget &, int)> __f(__pmf);
  EXPECT_TRUE(__f.target_type() == typeid(int (widget::*)(int) const));
  EXPECT_EQ(15, __f(__w, 5));
  EXPECT_EQ(15, cxx14::function<int(widget *, int)>(__pmf)(&__w, 5));

  // 成员数据指针返回 R&（BUG-FUNCTIONAL-006/009 回归）
  int widget::*__pmd = &widget::m;
  cxx14::function<int(widget &)> __g(__pmd);
  __w.m = 3;
  EXPECT_EQ(3, __g(__w)); // function 按值返回 _Res（不返回 R&，与 std 一致）

  // reference_wrapper 构造/调用不回归
  fun1 __fn;
  cxx14::function<int(int)> __r(cxx14::ref(__fn));
  EXPECT_EQ(4, __r(3));
  EXPECT_TRUE(__r.target_type() == typeid(cxx14::reference_wrapper<fun1>));

  // 普通函数对象构造/调用不回归（多一对括号避免 vexing parse）
  cxx14::function<int(int)> __c((fun1()));
  EXPECT_EQ(4, __c(3));
}
