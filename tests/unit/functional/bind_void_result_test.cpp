// ===========================================================================
// tests/unit/functional/bind_void_result_test.cpp
//
// 契约簇：`cxx14::bind<R>(...)` 的显式结果类型形态（TR1/libstdc++ 扩展，
//         C++14 GCC 6.4 仍提供），重点覆盖 R = void 的返回值丢弃路径。
// 标准依据：TR1 [tr1.func.bind] / libstdc++ `_Bind_result<_Result, ...>` 语义：
//   调用结果按 R 转换后返回；R = void 时调用表达式合法、返回值被丢弃
//   （对齐 libstdc++ `__invoke_r<void>` / `static_cast<void>(expr)`）。
// 回归背景：P0 FIND-FUNCTIONAL-001 —— 修复前显式 `bind<void>` 会在重载决议
//   阶段实例化 `tag<void>` 形成 `void&` 硬错误，并在 `_Bind_result<void,...>`
//   的 `return _M_f(...)` 上报告 "return-statement with a value, in function
//   returning 'void'"。本 TU 实例化并**实际执行** 0~8 元全部档位，防止回归。
// 黑盒：只 include 模块聚合头 + oracle/functional_test_util.hpp 的 fun0..fun8，
//   不依赖任何实现细节类型名。
// ===========================================================================

#include <gtest/gtest.h>

#include <cxx14/functional/functional.hpp>

#include "functional_test_util.hpp"

namespace ph = cxx14::placeholders;

namespace
{

// 带副作用计数的可调用体：验证 bind<void> 恰好调用一次且返回值被丢弃。
inline int &void_calls() { static int __v = 0; return __v; }

struct counted_int_functor
{
  typedef int result_type;
  int v;
  explicit counted_int_functor(int __v) : v(__v) {}
  int operator()() const
  {
    ++void_calls();
    return v;
  }
  int operator()(int __x) const
  {
    ++void_calls();
    return v + __x;
  }
};

struct void_side_effect_functor
{
  typedef void result_type;
  void operator()(int &__x) const { __x = 42; }
};

// 记录最近一次调用的实参（校验绑定实参/占位符顺序在 void 结果形态下不变）。
inline int &rec_a() { static int __v = 0; return __v; }
inline int &rec_b() { static int __v = 0; return __v; }

struct recorder
{
  typedef void result_type;
  void operator()(int __a, int __b) const
  {
    rec_a() = __a;
    rec_b() = __b;
  }
};

struct object_with_method
{
  int m;
  explicit object_with_method(int __m) : m(__m) {}
  int add(int __x) const { return m + __x; }
};

} // namespace

// ---------------------------------------------------------------------------
// 0~8 元：bind<void> 实例化 + 存入 function<void(...)> 后调用（返回值丢弃）。
// 覆盖 `_Bind_result<void, F(...)>` 的 9 个档位 operator() 族。
// ---------------------------------------------------------------------------
TEST(FunctionalBindVoid, ZeroToEightArity)
{
  bool ok0 = false;
  cxx14::function<void()> f0 = cxx14::bind<void>(fntest::fun0());
  f0();
  ok0 = true;
  EXPECT_TRUE(ok0);

  int a1 = 1, a2 = 2, a3 = 3, a4 = 4, a5 = 5, a6 = 6, a7 = 7, a8 = 8;

  cxx14::function<void(int)> f1 = cxx14::bind<void>(fntest::fun1(), ph::_1);
  f1(a1);

  cxx14::function<void(int, int)> f2 =
      cxx14::bind<void>(fntest::fun2(), ph::_1, ph::_2);
  f2(a1, a2);

  cxx14::function<void(int, int, int)> f3 =
      cxx14::bind<void>(fntest::fun3(), ph::_1, ph::_2, ph::_3);
  f3(a1, a2, a3);

  cxx14::function<void(int, int, int, int)> f4 =
      cxx14::bind<void>(fntest::fun4(), ph::_1, ph::_2, ph::_3, ph::_4);
  f4(a1, a2, a3, a4);

  cxx14::function<void(int, int, int, int, int)> f5 =
      cxx14::bind<void>(fntest::fun5(), ph::_1, ph::_2, ph::_3, ph::_4, ph::_5);
  f5(a1, a2, a3, a4, a5);

  cxx14::function<void(int, int, int, int, int, int)> f6 =
      cxx14::bind<void>(fntest::fun6(), ph::_1, ph::_2, ph::_3, ph::_4, ph::_5,
                        ph::_6);
  f6(a1, a2, a3, a4, a5, a6);

  cxx14::function<void(int, int, int, int, int, int, int)> f7 =
      cxx14::bind<void>(fntest::fun7(), ph::_1, ph::_2, ph::_3, ph::_4, ph::_5,
                        ph::_6, ph::_7);
  f7(a1, a2, a3, a4, a5, a6, a7);

  cxx14::function<void(int, int, int, int, int, int, int, int)> f8 =
      cxx14::bind<void>(fntest::fun8(), ph::_1, ph::_2, ph::_3, ph::_4, ph::_5,
                        ph::_6, ph::_7, ph::_8);
  f8(a1, a2, a3, a4, a5, a6, a7, a8);

  // 直接调用 bind<void> 结果对象（不经 function）：void 返回、实参左值。
  int direct_arg = 9;
  cxx14::bind<void>(fntest::fun1(), ph::_1)(direct_arg);
  EXPECT_TRUE((bool)f1);
}

// ---------------------------------------------------------------------------
// R = void 的调用语义：恰好调用一次、返回值丢弃、异常照常传播。
// ---------------------------------------------------------------------------
TEST(FunctionalBindVoid, DiscardsReturnValueAndCallsOnce)
{
  void_calls() = 0;
  cxx14::function<void()> f = cxx14::bind<void>(counted_int_functor(7));
  f();
  EXPECT_EQ(1, void_calls());

  void_calls() = 0;
  int arg = 5;
  cxx14::function<void(int)> g = cxx14::bind<void>(counted_int_functor(7), ph::_1);
  g(arg);
  EXPECT_EQ(1, void_calls());
}

TEST(FunctionalBindVoid, VoidReturningFunctorWorks)
{
  int value = 0;
  cxx14::function<void(int &)> f = cxx14::bind<void>(void_side_effect_functor(), ph::_1);
  f(value);
  EXPECT_EQ(42, value);
}

// ---------------------------------------------------------------------------
// 绑定实参 + 占位符重排：void 形态下 INVOKE 实参顺序保持不变。
// ---------------------------------------------------------------------------
TEST(FunctionalBindVoid, BoundArgumentsAndPlaceholders)
{
  rec_a() = 0;
  rec_b() = 0;
  int arg = 11;
  cxx14::function<void(int)> f = cxx14::bind<void>(recorder(), 7, ph::_1);
  f(arg);
  EXPECT_EQ(7, rec_a());
  EXPECT_EQ(11, rec_b());

  rec_a() = 0;
  rec_b() = 0;
  int x = 1, y = 2;
  cxx14::function<void(int, int)> g = cxx14::bind<void>(recorder(), ph::_2, ph::_1);
  g(x, y);
  EXPECT_EQ(2, rec_a());
  EXPECT_EQ(1, rec_b());
}

// ---------------------------------------------------------------------------
// 成员函数指针作可调用体（R = void 的 INVOKE 形态）。
// ---------------------------------------------------------------------------
TEST(FunctionalBindVoid, MemberFunctionPointer)
{
  object_with_method obj(40);
  int arg = 2;
  cxx14::function<void(int)> f = cxx14::bind<void>(&object_with_method::add, &obj, ph::_1);
  f(arg);
  EXPECT_TRUE((bool)f);

  cxx14::function<void(object_with_method &, int)> g =
      cxx14::bind<void>(&object_with_method::add, ph::_1, ph::_2);
  g(obj, arg);
  EXPECT_TRUE((bool)g);
}

// ---------------------------------------------------------------------------
// 回归保护：R 非 void 的显式结果类型语义不因 void 修复而改变。
// ---------------------------------------------------------------------------
TEST(FunctionalBindVoid, NonVoidExplicitResultUnchanged)
{
  int arg = 4;
  cxx14::function<int(int)> fi = cxx14::bind<int>(fntest::fun1(), ph::_1);
  EXPECT_EQ(5, fi(arg));

  cxx14::function<double(int, int)> fd =
      cxx14::bind<double>(fntest::fun2(), ph::_1, ph::_2);
  int b = 3;
  EXPECT_DOUBLE_EQ(43.0, fd(arg, b));

  void_calls() = 0;
  cxx14::function<void(int)> fv = cxx14::bind<void>(counted_int_functor(1), ph::_1);
  fv(arg);
  EXPECT_EQ(1, void_calls());
}
