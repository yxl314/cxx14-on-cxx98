// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// functional 模块 explicit / safe-bool / 隐式转换 / move-only 1.1.4 回归测试。
//
// 对照 C++14：
//   * `function::operator bool`：C++14 `explicit operator bool`；本库用安全 bool
//     （成员函数指针）近似 —— `if (f)`/`!f`/`static_cast<bool>(f)`/`f == 0`/
//     `f == nullptr`（C++14 模式）可用；`int i = f`/`f + 1`/`f == 1`/`f == true`
//     被拒绝；`bool b = f` 仍可编译（C++98 不可表达 explicit 转换函数，B 边界）。
//   * `_Bind` / `_Bind_result` / `_Mem_fn` 构造 `explicit`（对齐 C++14 std 实现）：
//     可调用体/成员指针到 binder/_Mem_fn 的隐式转换被禁止；`bind()`/`mem_fn()`
//     内部 direct-init、拷贝与 `tag` 移动载体（非 explicit）不变。
//   * `reference_wrapper` 包装到包装隐式转换：`reference_wrapper<const T> r =
//     ref(x)`、`reference_wrapper<Base> r = ref(derived)` 等经 `operator T&()` 的
//     C++14 合法转换（1.1.4 补转换构造）。
//   * move-only：`function` 仍要求可调用体可拷贝（与 C++14 一致）；move-only
//     可调用体经 `bind(tag<F>)` 载体入口进入 binder（C++98 无移动构造的 B 路径）。
//
// 契约行：docs/test-contract/functional.md #15 / #16 / #20 / #23 / #28 / #29 /
//         #37 / #40 / #43。
// 只包含公开聚合头与公开测试辅助头。

#include <gtest/gtest.h>

#include <cxx14/functional/functional.hpp>
#include <cxx14/move/move.hpp>
#include <cxx14/type_traits/type_traits.hpp>

#include <cstddef>

#include "unit/functional/support_functional_fixtures.hpp"

namespace
{

typedef cxx14::function<int()> nullary_function;
typedef cxx14::function<int(int)> unary_function;
typedef cxx14::_Bind<functional_test::Nullary()> nullary_bind;
typedef cxx14::_Bind<functional_test::Unary(int)> unary_bind;
typedef cxx14::_Bind_result<long, functional_test::Nullary()> nullary_bind_result;
typedef cxx14::_Mem_fn<int (functional_test::Widget::*)() const> const_read_mem_fn;
typedef cxx14::_Mem_fn<int functional_test::Widget::*> data_mem_fn;

struct DerivedWidget : functional_test::Widget
{
  DerivedWidget() : functional_test::Widget(5) {}
};

// move-only 可调用体（C++98 形态：私有拷贝 + `tag` 移动构造；无默认构造）。
struct MoveOnlyCallable
{
  typedef int result_type;

  int value;

  explicit MoveOnlyCallable(int __v) : value(__v) {}

  explicit MoveOnlyCallable(const cxx14::tag<MoveOnlyCallable> &__o)
      : value(__o.get().value)
  {
    __o.get().value = -1;
  }

  int operator()() const { return value; }

 private:
  MoveOnlyCallable(const MoveOnlyCallable &);
  MoveOnlyCallable &operator=(const MoveOnlyCallable &);
};

} // namespace

// CONTRACT: functional:43
// function 的安全 bool：bool 上下文（if / ! / static_cast<bool> / 与空指针比较 /
// 条件表达式 / 逻辑与）全部可用且语义正确；`bool b = f;` 仍可编译（B 边界）。
TEST(FunctionalExplicitSafeBool, FunctionSafeBoolContexts)
{
  nullary_function empty;
  nullary_function full = functional_test::Nullary();

  EXPECT_FALSE(static_cast<bool>(empty));
  EXPECT_TRUE(static_cast<bool>(full));

  if (empty)
    FAIL() << "空 function 的 if 判空应为假";
  if (!full)
    FAIL() << "非空 function 的 !f 应为假";

  EXPECT_TRUE(empty == 0);
  EXPECT_TRUE(0 == empty);
  EXPECT_FALSE(empty != 0);
  EXPECT_FALSE(full == 0);
  EXPECT_TRUE(full != 0);
  EXPECT_TRUE(empty == NULL);
  EXPECT_TRUE(NULL == empty);
  EXPECT_FALSE(full == NULL);
  EXPECT_TRUE(full != NULL);

  // 条件表达式 / 逻辑运算走上下文转换。
  EXPECT_EQ(0, empty ? 1 : 0);
  EXPECT_EQ(1, full ? 1 : 0);
  const bool flag = true;
  EXPECT_FALSE(empty && flag);
  EXPECT_TRUE(full && flag);
  EXPECT_TRUE(empty || flag);
  const bool false_flag = false;
  EXPECT_FALSE(empty || false_flag);
  EXPECT_TRUE(full || false_flag);

  // B 边界（C++98 无 explicit 转换函数）：bool 初始化仍可编译且语义正确。
  bool b_empty = empty;
  bool b_full = full;
  EXPECT_FALSE(b_empty);
  EXPECT_TRUE(b_full);

  // 调用仍正常（非空目标返回 7）。
  EXPECT_EQ(7, full());
}

// CONTRACT: functional:43
// 安全 bool 的可转换性边界：到 bool 可转换（B 载体语义），到 int/char/void*
// 等非 bool 目标不可转换（C++14 explicit operator bool 的 C++98 可表达近似）。
TEST(FunctionalExplicitSafeBool, FunctionSafeBoolTraitBoundaries)
{
  EXPECT_TRUE((cxx14::is_convertible<nullary_function, bool>::value));
  EXPECT_FALSE((cxx14::is_convertible<nullary_function, int>::value));
  EXPECT_FALSE((cxx14::is_convertible<nullary_function, char>::value));
  EXPECT_FALSE((cxx14::is_convertible<nullary_function, double>::value));
  EXPECT_FALSE((cxx14::is_convertible<nullary_function, void *>::value));
  EXPECT_FALSE((cxx14::is_convertible<unary_function, int>::value));
}

// CONTRACT: functional:28
// CONTRACT: functional:29
// _Bind / _Bind_result 构造 explicit：可调用体/绑定实参/tag 可调用体到 binder 的
// 隐式转换被禁止，但 direct-init 与拷贝/移动（tag<__self_type> 载体，非 explicit）
// 仍可用。
TEST(FunctionalExplicitSafeBool, BindConstructorExplicit)
{
  EXPECT_FALSE((cxx14::is_convertible<functional_test::Nullary,
                                      nullary_bind>::value));
  nullary_bind direct((functional_test::Nullary()));
  EXPECT_EQ(7, direct());

  // tag<_Functor> 形参族（移动入口）同为 explicit。
  EXPECT_FALSE((cxx14::is_convertible<cxx14::tag<functional_test::Nullary>,
                                      nullary_bind>::value));
  functional_test::Nullary moved_source;
  nullary_bind tag_moved((cxx14::tag<functional_test::Nullary>(moved_source)));
  EXPECT_EQ(7, tag_moved());

  // 拷贝构造与 tag<__self_type> 移动载体（C++14 非 explicit move ctor）保持可转换。
  EXPECT_TRUE((cxx14::is_convertible<nullary_bind, nullary_bind>::value));
  EXPECT_TRUE((cxx14::is_convertible<cxx14::tag<nullary_bind>,
                                     nullary_bind>::value));

  // _Bind_result：取值构造 explicit；tag<__self_type> 移动载体非 explicit。
  EXPECT_FALSE((cxx14::is_convertible<functional_test::Nullary,
                                      nullary_bind_result>::value));
  nullary_bind_result result_direct((functional_test::Nullary()));
  EXPECT_EQ(7L, result_direct());
  EXPECT_TRUE((cxx14::is_convertible<cxx14::tag<nullary_bind_result>,
                                     nullary_bind_result>::value));

  // 元数 1 的 binder 同口径（含绑定实参）。
  EXPECT_FALSE((cxx14::is_convertible<functional_test::Unary,
                                      unary_bind>::value));
  unary_bind unary_direct(functional_test::Unary(), 4);
  EXPECT_EQ(5, unary_direct());
}

// CONTRACT: functional:28
// CONTRACT: functional:29
// explicit 修复后 bind()/bind<R>() 返回值的拷贝初始化、tag 移动与调用仍正常。
TEST(FunctionalExplicitSafeBool, BindCopyInitAndMoveStillWork)
{
  nullary_bind b = cxx14::bind(functional_test::Nullary());
  EXPECT_EQ(7, b());

  nullary_bind moved = cxx14::tag<nullary_bind>(b);
  EXPECT_EQ(7, moved());

  unary_bind u = cxx14::bind(functional_test::Unary(), 4);
  EXPECT_EQ(5, u());

  nullary_bind_result r = cxx14::bind<long>(functional_test::Nullary());
  EXPECT_EQ(7L, r());
}

// CONTRACT: functional:20
// CONTRACT: functional:23
// _Mem_fn 构造 explicit：成员函数指针 / 成员数据指针到 _Mem_fn 的隐式转换被
// 禁止；mem_fn() 返回值、拷贝与调用不变。
TEST(FunctionalExplicitSafeBool, MemFnConstructorExplicit)
{
  typedef int (functional_test::Widget::*const_pmf)() const;
  typedef int functional_test::Widget::*pmd;

  EXPECT_FALSE((cxx14::is_convertible<const_pmf, const_read_mem_fn>::value));
  const_read_mem_fn direct_fn(&functional_test::Widget::read_const);
  EXPECT_EQ(5, direct_fn(functional_test::Widget(5)));
  EXPECT_FALSE((cxx14::is_convertible<pmd, data_mem_fn>::value));
  data_mem_fn direct_data(&functional_test::Widget::value);
  functional_test::Widget direct_object(8);
  EXPECT_EQ(8, direct_data(direct_object));

  // mem_fn() 返回类型可拷贝初始化（同型拷贝，非 explicit 路径）。
  const_read_mem_fn m = cxx14::mem_fn(&functional_test::Widget::read_const);
  const_read_mem_fn copy(m);
  EXPECT_EQ(3, copy(functional_test::Widget(3)));

  data_mem_fn dm = cxx14::mem_fn(&functional_test::Widget::value);
  functional_test::Widget w(9);
  EXPECT_EQ(9, dm(w));
  dm(w) = 11;
  EXPECT_EQ(11, w.value);
}

// CONTRACT: functional:15
// CONTRACT: functional:16
// reference_wrapper 包装到包装隐式转换：`reference_wrapper<const T> r = ref(x)`、
// `reference_wrapper<Base> r = ref(derived)`、`reference_wrapper<const Base> r =
// ref(derived)` 等 C++14 经 operator T&() 成立的转换（1.1.4 修复）。
TEST(FunctionalExplicitSafeBool, ReferenceWrapperConvertingConstructor)
{
  int x = 1;
  cxx14::reference_wrapper<const int> rc = cxx14::ref(x);
  EXPECT_TRUE(&rc.get() == &x);
  x = 9;
  EXPECT_EQ(9, rc.get());

  DerivedWidget d;
  cxx14::reference_wrapper<functional_test::Widget> rb = cxx14::ref(d);
  cxx14::reference_wrapper<const functional_test::Widget> rcb =
      cxx14::ref(d);
  EXPECT_TRUE(&rb.get() == &d);
  EXPECT_TRUE(&rcb.get() == &d);
  rb.get().value = 12;
  EXPECT_EQ(12, d.value);
  EXPECT_EQ(12, rcb.get().value);

  // 赋值：可经转换构造 + 拷贝赋值，或直接由左值/包装赋值。
  int y = 2;
  rc = cxx14::ref(y);
  EXPECT_TRUE(&rc.get() == &y);
  rc = x;
  EXPECT_TRUE(&rc.get() == &x);

  // 可转换性 trait 矩阵（与 C++14 一致）。
  EXPECT_TRUE((cxx14::is_convertible<
               cxx14::reference_wrapper<int>,
               cxx14::reference_wrapper<const int> >::value));
  EXPECT_FALSE((cxx14::is_convertible<
                cxx14::reference_wrapper<const int>,
                cxx14::reference_wrapper<int> >::value));
  EXPECT_TRUE((cxx14::is_convertible<
               cxx14::reference_wrapper<DerivedWidget>,
               cxx14::reference_wrapper<functional_test::Widget> >::value));
  EXPECT_FALSE((cxx14::is_convertible<
                cxx14::reference_wrapper<functional_test::Widget>,
                cxx14::reference_wrapper<DerivedWidget> >::value));
  EXPECT_TRUE((cxx14::is_convertible<
               cxx14::reference_wrapper<volatile int>,
               cxx14::reference_wrapper<const volatile int> >::value));
  EXPECT_FALSE((cxx14::is_convertible<
                cxx14::reference_wrapper<volatile int>,
                cxx14::reference_wrapper<const int> >::value));
  EXPECT_TRUE((cxx14::is_convertible<
               cxx14::reference_wrapper<int>,
               cxx14::reference_wrapper<int> >::value));
}

// CONTRACT: functional:37
// CONTRACT: functional:40
// function 模板构造/赋值保持非 explicit（C++14 隐式转换）：可调用体、bind 结果、
// mem_fn 结果、reference_wrapper 均可隐式转成 function；不兼容类型不可转换。
TEST(FunctionalExplicitSafeBool, FunctionImplicitConversions)
{
  unary_function from_functor = functional_test::Unary();
  EXPECT_EQ(5, from_functor(4));

  unary_function from_bind = cxx14::bind(functional_test::Unary(),
                                         cxx14::placeholders::_1);
  EXPECT_EQ(6, from_bind(5));

  unary_function from_ref = cxx14::ref(from_functor);
  EXPECT_EQ(6, from_ref(5));

  cxx14::function<int(functional_test::Widget *, int)> from_memfn =
      cxx14::mem_fn(&functional_test::Widget::add_const);
  functional_test::Widget w(10);
  EXPECT_EQ(13, from_memfn(&w, 3));

  // 模板赋值同口径。
  unary_function assigned;
  assigned = functional_test::Unary();
  EXPECT_EQ(4, assigned(3));
  assigned = cxx14::bind(functional_test::Unary(),
                         cxx14::placeholders::_1);
  EXPECT_EQ(4, assigned(3));

  // 不兼容实参不参与重载（is_constructible / is_convertible 与 std 一致为假）。
  EXPECT_TRUE((cxx14::is_convertible<functional_test::Unary,
                                     unary_function>::value));
  EXPECT_FALSE((cxx14::is_convertible<int, unary_function>::value));
  EXPECT_FALSE((cxx14::is_constructible<unary_function, int>::value));
  EXPECT_FALSE((cxx14::is_convertible<functional_test::Nullary,
                                      unary_function>::value));
}

// CONTRACT: functional:28
// move-only 边界：move-only 可调用体经 bind(tag<F>) 载体入口进入 binder（C++98
// 无移动构造的 B 路径；源码为私有拷贝 + tag 移动构造），调用后源被搬空；
// reference_wrapper 不复制被引用对象，move-only 对象可直接包装。
TEST(FunctionalExplicitSafeBool, MoveOnlyCarrierBoundaries)
{
  MoveOnlyCallable source(7);
  cxx14::_Bind<MoveOnlyCallable()> moved(
      cxx14::bind(cxx14::tag<MoveOnlyCallable>(source)));
  EXPECT_EQ(-1, source.value); // 源被搬空
  EXPECT_EQ(7, moved());
  EXPECT_EQ(7, moved()); // 已搬入的载体可重复调用

  // move-only 对象可被 reference_wrapper 包装（不复制对象）。
  MoveOnlyCallable target(8);
  cxx14::reference_wrapper<MoveOnlyCallable> rw = cxx14::ref(target);
  cxx14::reference_wrapper<const MoveOnlyCallable> crw = cxx14::cref(target);
  EXPECT_TRUE(&rw.get() == &target);
  EXPECT_TRUE(&crw.get() == &target);
  EXPECT_EQ(8, crw.get().value);
  EXPECT_EQ(8, target.value);

  // 普通可调用体到 function 的隐式转换可用（非 explicit 模板构造）。
  EXPECT_TRUE((cxx14::is_convertible<functional_test::Nullary,
                                     nullary_function>::value));
  // move-only 可调用体：is_convertible 只看 Lvalue-Callable SFINAE（std 亦为真），
  // 实际构造在拷贝处失败——负向编译探针与 std 对拍矩阵锁定
  // （见 docs/验证/1.1.4/functional.md；建议后续补负向用例）。
}
