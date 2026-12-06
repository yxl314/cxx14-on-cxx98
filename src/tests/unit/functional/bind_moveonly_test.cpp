// ===========================================================================
// src/tests/unit/functional/bind_moveonly_test.cpp
//
// 契约簇：cxx14::bind 的 `tag<_Func>` 形参族（move-only / 可移动可调用体）。
// 标准依据：C++14 [func.bind] p1-3——`bind(F&& f, BoundArgs&&... args)`
//   decay-copy 保存可调用体；`_Bind` 结果对象仅在可调用体可拷贝时可拷贝，
//   move-only 可调用体产生 move-only binder（std::bind(std::move(f), ...)）。
// 缺陷背景：A-R4-COMPOSITE-001（P2）——bind 的 9 个 `const _Func&` 重载之外
//   没有 tag 形参入口，`cxx14::bind(cxx14::move(move_only_functor), ...)` 把
//   `_Func` 推成 `tag<...>` 存进 `_Bind`（类型错误）→ move-only 可调用体无法
//   bind。修复：新增 9 个 `bind(const tag<_Func>&, ...)` 重载 + `_Bind` 的
//   `tag<_Functor>` 构造（就地移动），返回 `rvalue<_Bind>` 载体（C++98 无移动
//   构造，move-only 返回值的既有约定，同 make_unique：调用点用 direct-init
//   `_Bind b(cxx14::bind(cxx14::move(f), ...))` 消费）。
// 边界：绑定**实参**仍按值存储、无 tag 入口（§7 文档化 B 边界）；
//   调用实参仍是左值引用（§7-4）。binder 不可拷贝由负向用例
//   tests/negative/functional/neg_functional_bind_moveonly_copy.cpp 固化。
// ===========================================================================

#include <gtest/gtest.h>

#include <cxx14/functional/functional.hpp>

#include <cstring>

#include "functional_test_util.hpp"

namespace ph = cxx14::placeholders;

namespace
{

// 带堆资源的 move-only 可调用体：tag 移动后源指针置空（可观察的“被移动”）。
struct heap_move_only_functor
{
  typedef int result_type;
  int *p;

  explicit heap_move_only_functor(int __v) : p(new int(__v)) {}
  ~heap_move_only_functor() { delete p; }

  heap_move_only_functor(const cxx14::tag<heap_move_only_functor> &__o)
      : p(__o.get().p)
  {
    __o.get().p = 0;
  }

  int operator()() const { return *p; }
  int operator()(int __x) const { return *p + __x; }
  int operator()(int __x, int __y) const { return *p + __x * 10 + __y; }

private:
  heap_move_only_functor(const heap_move_only_functor &);
  heap_move_only_functor &operator=(const heap_move_only_functor &);
};

// 可拷贝的普通可调用体（tag 形参应退化为拷贝，不引入回归）
struct copyable_functor
{
  typedef int result_type;
  int v;

  explicit copyable_functor(int __x) : v(__x) {}
  int operator()(int __x) const { return v + __x; }
};

} // namespace

// ---------------------------------------------------------------------------
// 0 元可调用体 + 0 个绑定实参
// ---------------------------------------------------------------------------
TEST(FunctionalBindMoveOnly, ZeroArityFunctor)
{
  typedef cxx14::_Bind<heap_move_only_functor()> __binder;
  heap_move_only_functor __f(7);
  EXPECT_EQ(7, *__f.p);

  // bind 返回 rvalue 载体，direct-init 消费（C++98 move-only 返回值的约定）
  __binder __b(cxx14::bind(cxx14::move(__f)));
  EXPECT_EQ(0, __f.p); // 源可调用体已被移走
  EXPECT_EQ(7, __b());
  EXPECT_EQ(7, __b()); // 可重复调用
}

// ---------------------------------------------------------------------------
// 1 元可调用体 + 1 个绑定实参/占位符
// ---------------------------------------------------------------------------
TEST(FunctionalBindMoveOnly, OneArityFunctorWithPlaceholder)
{
  typedef cxx14::_Bind<heap_move_only_functor(cxx14::_Placeholder<1>)>
      __binder;
  heap_move_only_functor __f(3);
  __binder __b(cxx14::bind(cxx14::move(__f), ph::_1));
  int __a = 4;
  EXPECT_EQ(7, __b(__a));
  EXPECT_EQ(7, __b(__a));
}

TEST(FunctionalBindMoveOnly, OneArityFunctorWithBoundValue)
{
  // 绑定实参按值存储（本轮不新增实参 tag 入口；文档化 B 边界）
  /* 变量名不得用 __bound：双下划线标识符是实现保留标识符，MSVC 19.52
   * 前端把 __bound 当上下文关键字解析，直接报 C2513/C2059（win11 MSVC
   * 全档 8 组实测），与 _Bind 模板解析无关。 */
  int boundv = 5;
  heap_move_only_functor __f(3);
  cxx14::_Bind<heap_move_only_functor(int)> __b(
      cxx14::bind(cxx14::move(__f), boundv));
  EXPECT_EQ(8, __b(boundv));

  // const 调用（const operator() 族不回归）
  const cxx14::_Bind<heap_move_only_functor(int)> &__cb = __b;
  EXPECT_EQ(8, __cb(boundv));
}

// ---------------------------------------------------------------------------
// 2 元可调用体 + 占位符重排
// ---------------------------------------------------------------------------
TEST(FunctionalBindMoveOnly, TwoArityFunctorPlaceholderReorder)
{
  typedef cxx14::_Bind<heap_move_only_functor(cxx14::_Placeholder<2>,
                                              cxx14::_Placeholder<1>)>
      __binder;
  heap_move_only_functor __f(1);
  __binder __b(cxx14::bind(cxx14::move(__f), ph::_2, ph::_1));
  int __x = 2;
  int __y = 3;
  // f(*_2, *_1) = 1 + 30 + 2 = 33
  EXPECT_EQ(33, __b(__x, __y));
}

// ---------------------------------------------------------------------------
// tag 形参对**可拷贝**可调用体退化为拷贝（与 thread/future 的 _Bind_tag_init
// 分派同口径），不要求可调用体提供 tag 移动构造。
// ---------------------------------------------------------------------------
TEST(FunctionalBindMoveOnly, CopyableFunctorTagFallsBackToCopy)
{
  typedef cxx14::_Bind<copyable_functor(cxx14::_Placeholder<1>)> __binder;
  copyable_functor __f(10);
  __binder __b(cxx14::bind(cxx14::move(__f), ph::_1));
  int __a = 5;
  EXPECT_EQ(15, __b(__a));
  EXPECT_EQ(10, __f.v); // 纯拷贝回退：源不变（与 move 语义的可观察差异，§7 边界）
}

// ---------------------------------------------------------------------------
// 既有 const& 入口 / traits 不回归
// ---------------------------------------------------------------------------
TEST(FunctionalBindMoveOnly, ExistingEntryPointsNoRegression)
{
  // 左值可调用体入口照旧
  copyable_functor __f(10);
  cxx14::_Bind<copyable_functor(cxx14::_Placeholder<1>)> __b(
      cxx14::bind(__f, ph::_1));
  int __a = 5;
  EXPECT_EQ(15, __b(__a));

  // 函数指针入口照旧
  typedef int (*__free_fn)(int, int);
  cxx14::_Bind<__free_fn(cxx14::_Placeholder<1>, int)> __b2(
      cxx14::bind(&fntest::add2, ph::_1, 2));
  int __v = 5;
  EXPECT_EQ(7, __b2(__v));

  // traits：各类 bind 结果仍被识别为绑定表达式（const 引用实参推导的静态类型）
  const cxx14::_Bind<copyable_functor(cxx14::_Placeholder<1>)> &__cb = __b;
  EXPECT_EQ(1, (int)cxx14::is_bind_expression<
                   cxx14::_Bind<copyable_functor(cxx14::_Placeholder<1>)> >::value);
  EXPECT_EQ(1, (int)cxx14::is_placeholder<cxx14::_Placeholder<1> >::value);
  (void)__cb;
}

// ---------------------------------------------------------------------------
// move-only binder 自身不可拷贝（std 语义）：运行时无法正断言（见下），编译期
// 负向用例 neg_functional_bind_moveonly_copy.cpp 固化"拷贝 binder 必须编译失败"。
// 这里验证可拷贝可调用体的 binder 仍**可**拷贝（不回归）。
// ---------------------------------------------------------------------------
TEST(FunctionalBindMoveOnly, CopyableBinderStillCopyable)
{
  cxx14::_Bind<copyable_functor(cxx14::_Placeholder<1>)> __b(
      cxx14::bind(copyable_functor(20), ph::_1));
  cxx14::_Bind<copyable_functor(cxx14::_Placeholder<1>)> __b2(__b);
  int __a = 1;
  EXPECT_EQ(21, __b(__a));
  EXPECT_EQ(21, __b2(__a));
}
