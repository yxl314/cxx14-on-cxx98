// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// move · C++14 标准模式 noexcept 对拍（1.1.5 异常规范审计）
//
// 对拍口径（C++14 标准 / GCC 6.4 参考实现）：
//   * 无条件 noexcept：`std::move`（[utility.arg.requirements] / [forward]）、
//     `std::forward` 两载、`std::move_if_noexcept` 均声明无条件 `noexcept`；
//     GCC 6.4 `bits/move.h` :76/:87/:101/:121 一致。cxx14 侧以 C++98 `throw()`
//     对齐，`noexcept(expr)` 应恒为 true。
//   * 条件 noexcept：`std::swap` 类重载 `noexcept(is_nothrow_move_constructible<T>
//     && is_nothrow_move_assignable<T>)`、数组重载 `noexcept(noexcept(swap(*a,*b)))`
//     （[utility.swap]；GCC 6.4 :179-180/:184/:202-206）。C++98 无
//     `noexcept(expr)`/`is_nothrow_*`，按审查范围 §3.1 默认策略**省略并登记 B**：
//     cxx14::swap 永不声明规范，`noexcept(cxx14::swap(...))` 恒 false；对 nothrow
//     可移动/可拷贝类型（`NothrowCopy`）与 std 侧 true 形成可观察差异，本用例
//     显式断言该 B 边界（不得当 A）。
//   * tag 载体构造（X-1 同源）：`tag<T>(T&)` 值构造、`tag<Base>(tag<Derived>)` 转换构造、
//     内部存储构造只取址不抛，标 `throw()`；`tag` 为扩展面但被 `move()` 函数体调用，
//     且 `noexcept(tag<T>(x))` / `is_nothrow_constructible<tag<T>, T&>` 可观察，
//     C++14 档应自修复前的 false 转为 true；`tag<void>` 私有构造不可构造，不加规范。
//   * 无规范：`std::exchange` 在 C++14 [utility.exchange] 未声明 `noexcept`，GCC 6.4
//     `utility:252-255` 同；cxx14::exchange 两入口因此恒可抛（`noexcept == false`）。
//     注意宿主 libstdc++ 13 在 -std=c++14 下已为 `std::exchange` 追加条件 noexcept
//     （P2 记录的 oracle 漂移），故 exchange 不以 std 侧作为对拍基准。
//
// 另含运行时抛异常路径（ThrowingCopy/ThrowTag）：swap 拷贝回退、exchange 拷贝/标签
// 赋值等可抛路径必须原样传播、不 terminate（与 C++98 档 propagation 测试互证）。
//
// 编译标准：-std=c++14（tests/CMakeLists.txt 源文件级 COMPILE_FLAGS）；只经公开
// 聚合头 <cxx14/move/move.hpp>。

#include <cxx14/move/move.hpp>

#include <gtest/gtest.h>

#include <cstddef>
#include <type_traits>
#include <utility>

namespace cxx14_std_mode_selfcheck
{
// 纯语言设施自检：循环体 constexpr 为 C++14 新增（C++11 不允许），
// 不依赖任何配置宏；旧标准模式编译即失败。
constexpr int sum_to_six()
{
  int total = 0;
  for (int i = 1; i <= 3; ++i)
    total += i;
  return total;
}
static_assert(sum_to_six() == 6, "必须以 C++14 标准模式编译");
} // namespace cxx14_std_mode_selfcheck

namespace
{

struct boom
{
};

// 三件套 + tag 移动入口（契约 #4/#20/#22/#23 的完整可移动类型）。
// std 侧看不到 tag 入口，且拷贝构造非 noexcept，故 std::swap 对它是 false；
// cxx14::swap 走 tag 三交换但省略规范 -> false（两侧同为 false）。
struct Tagged
{
  int value;

  Tagged() : value(0) {}
  explicit Tagged(int v) : value(v) {}
  Tagged(const Tagged& other) : value(other.value) {}
  Tagged(const cxx14::tag<Tagged>& other) : value(other.get().value)
  {
    other.get().value = -1;
  }
  Tagged& operator=(const Tagged& other)
  {
    value = other.value;
    return *this;
  }
  Tagged& operator=(const cxx14::tag<Tagged>& other)
  {
    value = other.get().value;
    other.get().value = -1;
    return *this;
  }
};

// tag 转换构造（派生 → 基类）与 X-1 最小载体：载体模拟 functional::function 的
// tag 构造/赋值（均 throw()），拷贝构造非 noexcept。用于验证 move 的 tag 载体链
// （move + 载体 tag ctor/assign）C++14 档 `noexcept(载体(move(x)))` 为 true；
// C++98 载体形态下 is_nothrow_move_* 的边界（functional 报告 B-2）另见断言。
struct TagBase
{
  int value;

  TagBase() : value(0) {}
  explicit TagBase(int v) : value(v) {}
};

struct TagDerived : TagBase
{
  TagDerived() : TagBase() {}
  explicit TagDerived(int v) : TagBase(v) {}
};

struct CarrierLike
{
  int value;

  CarrierLike() : value(0) {}
  explicit CarrierLike(int v) : value(v) {}
  CarrierLike(const CarrierLike& other) : value(other.value) {}
  CarrierLike(const cxx14::tag<CarrierLike>& other) throw()
      : value(other.get().value)
  {
    other.get().value = -1;
  }
  CarrierLike& operator=(const CarrierLike& other)
  {
    value = other.value;
    return *this;
  }
  CarrierLike& operator=(const cxx14::tag<CarrierLike>& other) throw()
  {
    value = other.get().value;
    other.get().value = -1;
    return *this;
  }
};

// 拷贝构造/赋值均 noexcept 的可拷贝类：std::is_nothrow_move_constructible /
// is_nothrow_move_assignable 为 true，用于揭示 swap 条件 noexcept 省略（B）。
struct NothrowCopy
{
  int value;

  NothrowCopy() : value(0) {}
  explicit NothrowCopy(int v) : value(v) {}
  NothrowCopy(const NothrowCopy& other) noexcept : value(other.value) {}
  NothrowCopy& operator=(const NothrowCopy& other) noexcept
  {
    value = other.value;
    return *this;
  }
};

// 拷贝构造/赋值均可能抛（非 noexcept）：std::swap 对它为 false；cxx14::swap
// 省略规范同为 false。
struct ThrowingCopy
{
  int value;

  ThrowingCopy() : value(0) {}
  explicit ThrowingCopy(int v) : value(v) {}
  ThrowingCopy(const ThrowingCopy&) { throw boom(); }
  ThrowingCopy& operator=(const ThrowingCopy&)
  {
    throw boom();
  }
};

// tag 构造/赋值均 noexcept 的完整可移动类型：std::swap 看到 noexcept 拷贝 ->
// true；cxx14::swap 走 tag 三交换但无规范 -> false（B 边界，tag 路径同样覆盖）。
struct NothrowTagged
{
  int value;

  NothrowTagged() : value(0) {}
  explicit NothrowTagged(int v) : value(v) {}
  NothrowTagged(const NothrowTagged& other) noexcept : value(other.value) {}
  NothrowTagged(const cxx14::tag<NothrowTagged>& other) noexcept
      : value(other.get().value)
  {
    other.get().value = -1;
  }
  NothrowTagged& operator=(const NothrowTagged& other) noexcept
  {
    value = other.value;
    return *this;
  }
  NothrowTagged& operator=(const cxx14::tag<NothrowTagged>& other) noexcept
  {
    value = other.get().value;
    other.get().value = -1;
    return *this;
  }
};

// 默认 nothrow_move 探测为真（有 tag 构造），但显式申报为假：move_if_noexcept
// 应走 const T& 拷贝回退分支；函数自身仍无条件 throw()。
struct DeclaredFallback
{
  int value;

  DeclaredFallback() : value(0) {}
  explicit DeclaredFallback(int v) : value(v) {}
  DeclaredFallback(const DeclaredFallback& other) : value(other.value) {}
  DeclaredFallback(const cxx14::tag<DeclaredFallback>& other)
      : value(other.get().value)
  {
    other.get().value = -1;
  }
  DeclaredFallback& operator=(const DeclaredFallback& other)
  {
    value = other.value;
    return *this;
  }
  DeclaredFallback& operator=(const cxx14::tag<DeclaredFallback>& other)
  {
    value = other.get().value;
    other.get().value = -1;
    return *this;
  }
};

// tag 构造即抛：swap/exchange 可抛路径的传播探针；不参与 noexcept 期望 true 的项。
struct ThrowTag
{
  int value;

  ThrowTag() : value(0) {}
  explicit ThrowTag(int v) : value(v) {}
  ThrowTag(const cxx14::tag<ThrowTag>&) { throw boom(); }
  ThrowTag& operator=(const cxx14::tag<ThrowTag>&)
  {
    throw boom();
  }
};

int free_function(int v) { return v + 1; }

}  // namespace

namespace cxx14
{

template<>
struct move_traits<DeclaredFallback> : move_traits_base<DeclaredFallback>
{
  enum { nothrow_move = 0 };
};

}  // namespace cxx14

namespace
{

// 断言 cxx14 侧与 std 侧 noexcept 结果一致（无条件 noexcept 家族）。
#define CHECK_NOEXCEPT_EQ(cxx_expr, std_expr) \
  EXPECT_EQ(noexcept(cxx_expr), noexcept(std_expr)) << #cxx_expr

}  // namespace

TEST(MoveCxx14Noexcept, MoveUnconditionalNoexcept)
{
  int i = 1;
  const int ci = 2;
  volatile int vi = 3;
  const volatile int cvi = 4;
  int* pi = &i;
  int arr[2] = {1, 2};
  const int carr[2] = {3, 4};
  volatile int varr[2] = {5, 6};
  const volatile int cvarr[2] = {7, 8};
  Tagged tagged(1);
  const Tagged ctagged(2);
  volatile Tagged vtagged(3);
  const volatile Tagged cvt(4);
  NothrowCopy nc(1);
  cxx14::tag<Tagged> tag_value(tagged);
  cxx14::rvalue<Tagged> carrier(tagged);

  CHECK_NOEXCEPT_EQ(cxx14::move(i), std::move(i));
  CHECK_NOEXCEPT_EQ(cxx14::move(ci), std::move(ci));
  CHECK_NOEXCEPT_EQ(cxx14::move(vi), std::move(vi));
  CHECK_NOEXCEPT_EQ(cxx14::move(cvi), std::move(cvi));
  CHECK_NOEXCEPT_EQ(cxx14::move(pi), std::move(pi));
  CHECK_NOEXCEPT_EQ(cxx14::move(arr), std::move(arr));
  CHECK_NOEXCEPT_EQ(cxx14::move(carr), std::move(carr));
  CHECK_NOEXCEPT_EQ(cxx14::move(varr), std::move(varr));
  CHECK_NOEXCEPT_EQ(cxx14::move(cvarr), std::move(cvarr));
  CHECK_NOEXCEPT_EQ(cxx14::move(tagged), std::move(tagged));
  CHECK_NOEXCEPT_EQ(cxx14::move(ctagged), std::move(ctagged));
  CHECK_NOEXCEPT_EQ(cxx14::move(vtagged), std::move(vtagged));
  CHECK_NOEXCEPT_EQ(cxx14::move(cvt), std::move(cvt));
  CHECK_NOEXCEPT_EQ(cxx14::move(nc), std::move(nc));
  CHECK_NOEXCEPT_EQ(cxx14::move(tag_value), std::move(tag_value));
  CHECK_NOEXCEPT_EQ(cxx14::move(carrier), std::move(carrier));
  CHECK_NOEXCEPT_EQ(cxx14::move(free_function), std::move(free_function));
  EXPECT_EQ(2, free_function(1));
}

TEST(MoveCxx14Noexcept, MoveIfNoexceptUnconditionalNoexcept)
{
  int i = 1;
  NothrowCopy nc(2);
  ThrowingCopy tc(3);
  Tagged tagged(4);
  DeclaredFallback df(5);

  static_assert(cxx14::move_traits<Tagged>::nothrow_move == 1,
                "tag 入口默认申报 nothrow_move=1");
  static_assert(cxx14::move_traits<DeclaredFallback>::nothrow_move == 0,
                "显式特化应覆盖默认申报");
  static_assert(cxx14::move_traits<int>::nothrow_move == 0,
                "标量无 tag 入口，默认申报为 0");

  CHECK_NOEXCEPT_EQ(cxx14::move_if_noexcept(i), std::move_if_noexcept(i));
  CHECK_NOEXCEPT_EQ(cxx14::move_if_noexcept(nc), std::move_if_noexcept(nc));
  CHECK_NOEXCEPT_EQ(cxx14::move_if_noexcept(tc), std::move_if_noexcept(tc));
  CHECK_NOEXCEPT_EQ(cxx14::move_if_noexcept(tagged),
                    std::move_if_noexcept(tagged));
  CHECK_NOEXCEPT_EQ(cxx14::move_if_noexcept(df), std::move_if_noexcept(df));
}

TEST(MoveCxx14Noexcept, ForwardUnconditionalNoexcept)
{
  Tagged tagged(1);
  const Tagged ctagged(2);
  cxx14::tag<Tagged> tag_value(tagged);
  cxx14::rvalue<Tagged> carrier(tagged);

  CHECK_NOEXCEPT_EQ(cxx14::forward(tag_value), std::forward<Tagged&>(tagged));
  CHECK_NOEXCEPT_EQ(cxx14::forward(carrier),
                    std::forward<Tagged>(std::move(tagged)));
  CHECK_NOEXCEPT_EQ(cxx14::forward(ctagged), std::forward<const Tagged&>(ctagged));

  // 扩展入口 fwd 与显式模板实参的 tag/rvalue 形态：均无条件 throw()。
  EXPECT_TRUE(noexcept(cxx14::fwd(tag_value))) << "fwd(tag)";
  EXPECT_TRUE(noexcept(cxx14::fwd(carrier))) << "fwd(rvalue)";
  EXPECT_TRUE(noexcept(cxx14::fwd(ctagged))) << "fwd(const&)";
  EXPECT_TRUE(noexcept(cxx14::forward<Tagged>(
      std::declval<const cxx14::tag<Tagged>&>()))) << "forward<T>(tag)";
  EXPECT_TRUE(noexcept(cxx14::forward<Tagged>(
      std::declval<const cxx14::rvalue<Tagged>&>()))) << "forward<T>(rvalue)";
}

TEST(MoveCxx14Noexcept, SwapConditionalNoexceptOmitted)
{
  NothrowCopy nc1(1), nc2(2);
  ThrowingCopy tc1(1), tc2(2);
  Tagged tg1(1), tg2(2);
  NothrowTagged nt1(1), nt2(2);
  int ia1[2] = {1, 2}, ia2[2] = {3, 4};
  NothrowCopy na1[2], na2[2];
  ThrowingCopy ta1[2], ta2[2];

  // 1) 类 swap：cxx14 省略条件 noexcept -> 恒 false。
  //    NothrowCopy：std 条件 noexcept 为 true -> 可观察差异（B 边界）。
  EXPECT_FALSE(noexcept(cxx14::swap(nc1, nc2)));
  EXPECT_TRUE(noexcept(std::swap(nc1, nc2)));
  //    ThrowingCopy：std 为 false，两侧一致。
  EXPECT_FALSE(noexcept(cxx14::swap(tc1, tc2)));
  EXPECT_FALSE(noexcept(std::swap(tc1, tc2)));
  //    Tagged：拷贝非 noexcept，std 为 false，两侧一致。
  EXPECT_FALSE(noexcept(cxx14::swap(tg1, tg2)));
  EXPECT_FALSE(noexcept(std::swap(tg1, tg2)));
  //    NothrowTagged：cxx14 走 tag 三交换仍无规范；std 看到 noexcept 拷贝为 true。
  EXPECT_FALSE(noexcept(cxx14::swap(nt1, nt2)));
  EXPECT_TRUE(noexcept(std::swap(nt1, nt2)));

  // 2) 数组 swap：递推元素，cxx14 无规范 -> 恒 false。
  EXPECT_FALSE(noexcept(cxx14::swap(ia1, ia2)));
  EXPECT_TRUE(noexcept(std::swap(ia1, ia2)));
  EXPECT_FALSE(noexcept(cxx14::swap(na1, na2)));
  EXPECT_TRUE(noexcept(std::swap(na1, na2)));
  EXPECT_FALSE(noexcept(cxx14::swap(ta1, ta2)));
  EXPECT_FALSE(noexcept(std::swap(ta1, ta2)));
}

TEST(MoveCxx14Noexcept, ExchangeNoNoexceptPerCxx14)
{
  int i = 1, j = 2;
  NothrowCopy nc1(1), nc2(2);
  Tagged tg1(1), tg2(2);
  NothrowTagged nt1(1), nt2(2);

  // C++14 [utility.exchange] 与 GCC 6.4 实现均无 noexcept：cxx14 两入口可抛。
  // 宿主 libstdc++ 13 已在 C++14 模式追加条件 noexcept（见文件头），不与其对拍。
  EXPECT_FALSE(noexcept(cxx14::exchange(i, j)));
  EXPECT_FALSE(noexcept(cxx14::exchange(nc1, nc2)));
  EXPECT_FALSE(noexcept(cxx14::exchange(tg1, tg2)));
  EXPECT_FALSE(noexcept(cxx14::exchange(nt1, nt2)));
  EXPECT_FALSE(noexcept(cxx14::exchange(tg1, cxx14::tag<Tagged>(tg2))));
  EXPECT_FALSE(
      noexcept(cxx14::exchange(nt1, cxx14::tag<NothrowTagged>(nt2))));
}

TEST(MoveCxx14Noexcept, ThrowingOperationsPropagate)
{
  ThrowingCopy a(1), b(2);
  ThrowingCopy arr1[2], arr2[2];
  ThrowTag t1(1), t2(2);

  // swap 的拷贝回退路径与 tag 三交换路径：异常原样传播，不 terminate。
  EXPECT_THROW(cxx14::swap(a, b), boom);
  EXPECT_THROW(cxx14::swap(arr1, arr2), boom);
  EXPECT_THROW(cxx14::swap(t1, t2), boom);

  // exchange 拷贝入口（旧值拷贝构造抛出）与 tag 入口（旧值搬运的 tag 构造抛出）。
  EXPECT_THROW(cxx14::exchange(a, b), boom);
  EXPECT_THROW(cxx14::exchange(t1, cxx14::tag<ThrowTag>(t2)), boom);
}

// tag 载体构造（X-1 同源）与 move → 载体链：构造只取址，全部 throw()。
// 说明：X-1 中 `noexcept(function(cxx14::move(f)))` 的两条表达式由 move 入口 throw()
// 直接决定（tag 构造发生在 move 函数体内）；tag 构造自身标 throw() 后，直接可观察的
// `noexcept(tag<T>(x))`、`is_nothrow_constructible<tag<T>, T&>` 与载体链才完全一致。
TEST(MoveCxx14Noexcept, TagCarrierConstructorsNoexcept)
{
  Tagged tagged(1);
  TagBase base;
  TagDerived derived;
  CarrierLike carrier(3), carrier2(4);

  // tag 值构造 / 转换构造 / 经 move 的 tag 构造：纯取址，均不抛。
  EXPECT_TRUE(noexcept(cxx14::tag<Tagged>(tagged)));
  EXPECT_TRUE(noexcept(cxx14::tag<TagBase>(base)));
  EXPECT_TRUE(noexcept(cxx14::tag<TagBase>(derived)));
  EXPECT_TRUE(noexcept(cxx14::tag<TagBase>(cxx14::tag<TagDerived>(derived))));
  EXPECT_TRUE(noexcept(cxx14::tag<Tagged>(cxx14::move(tagged))));

  // tag<void> 私有默认构造，历来不可构造：不标规范、不改变可构造性。
  EXPECT_FALSE((std::is_default_constructible<cxx14::tag<void>>::value));

  // X-1 载体链（move + 载体 tag 构造/赋值）：全链 throw() ⇒ 组合表达式不抛。
  EXPECT_TRUE(noexcept(cxx14::move(carrier)));
  EXPECT_TRUE(noexcept(CarrierLike(cxx14::move(carrier))));
  EXPECT_TRUE(noexcept(carrier = cxx14::move(carrier2)));
  EXPECT_TRUE(
      (std::is_nothrow_constructible<CarrierLike, cxx14::tag<CarrierLike>>::value));
  EXPECT_TRUE(
      (std::is_nothrow_assignable<CarrierLike&, cxx14::tag<CarrierLike>>::value));

  // tag 特征值：值构造/转换构造可 noexcept 构造；仍为 explicit（不可隐式转换）。
  EXPECT_TRUE((std::is_nothrow_constructible<cxx14::tag<Tagged>, Tagged&>::value));
  EXPECT_TRUE((std::is_constructible<cxx14::tag<Tagged>, Tagged&>::value));
  EXPECT_FALSE((std::is_convertible<Tagged&, cxx14::tag<Tagged>>::value));
  EXPECT_TRUE(
      (std::is_nothrow_constructible<cxx14::tag<TagBase>, cxx14::tag<TagDerived>>::value));

  // B-2（functional 报告登记，非 move 修复面）：C++98 载体没有真实 T&& 移动构造，
  // C++14 档 `CarrierLike&&` 绑定 `const CarrierLike&` 拷贝构造（非 noexcept），
  // 故 is_nothrow_move_constructible 仍为 false；tag 载体链 throw() 不改变它。
  EXPECT_FALSE((std::is_nothrow_move_constructible<CarrierLike>::value));
}
