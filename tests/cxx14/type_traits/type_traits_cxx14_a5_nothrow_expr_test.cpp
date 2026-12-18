// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// type_traits · C++14 标准模式（标准版本分支）· A5：nothrow 族表达式探针与
// 异常规范精确对拍。
//
// 契约：`docs/验证/1.1.5/type_traits.md` §P0-1（1.1.5 异常规范审计）。
// 背景：GCC 5–12 的 C++11+ 模式没有 __is_nothrow_constructible /
// __is_nothrow_assignable 内建（GCC 10–12 有 is_* 内建、GCC 5–9 两者皆无），
// 1.1.4 及之前回退到 `__has_nothrow_*` 近似，导致：
//   * `is_nothrow_constructible<T, A1...>`（1 元非拷贝 / 2–8 元）恒假；
//   * `is_nothrow_assignable` 恒假；
//   * move-only 类型的 `is_nothrow_move_constructible` 受公开 `declval` 的
//     C++98 左值语义影响而假阴性。
// 1.1.5 起 GCC 5–12 C++11+ 走 `noexcept(...)` 表达式探针（`CXX14_TT_NOTHROW_EXPR_PROBE=1`，
// 口径同 libstdc++ GCC 6.4：0 元 `T()`、1 元 `static_cast<T>(A)`、2+ 元
// `T(A...)`；赋值 `declval<T>() = declval<U>()`），与 std 逐值一致。
//
// 能力分档（测试源码不写 #if 标准版本分支）：
//   * `a5_exact = CXX14_TEST_TT_A4_NOTHROW_EXACT || CXX14_TT_NOTHROW_EXPR_PROBE`：
//     内建精确档或表达式探针档 → nothrow 族与 std 逐值对拍；
//   * `a5_multi_exact = a5_exact && CXX14_TEST_TT_A4_MOVE_EXACT`：GCC 5–9
//     无 __is_constructible 内建，`is_constructible<T, A1...>`（2+ 元）本身按
//     B-2 契约近似（恒假），公开 nothrow 取交后同样保守假阴性；只有具备
//     is_constructible 精确路径（或内建 nothrow）的档才做 2–8 元 std 对拍，
//     其余档断言「不抛 ⇒ 可构造」关系与负向稳定值。
//
// C++98 档（`CXX14_TT_CXX11 == 0`）的动态异常规范语义由
// `tests/unit/type_traits/nothrow_exception_spec_test.cpp` 锁定。

#include <cxx14/type_traits/type_traits.hpp>

#include <gtest/gtest.h>

#include "support/cxx14_std14_checks.hpp"

namespace
{

struct a5_plain
{
};

struct a5_nothrow_default
{
  a5_nothrow_default() noexcept {}
};

struct a5_throw_default
{
  a5_throw_default() noexcept(false) {}
};

struct a5_nothrow_copy
{
  a5_nothrow_copy() noexcept {}
  a5_nothrow_copy(const a5_nothrow_copy&) noexcept {}
  a5_nothrow_copy& operator=(const a5_nothrow_copy&) noexcept
  {
    return *this;
  }
};

struct a5_throw_copy
{
  a5_throw_copy() noexcept {}
  a5_throw_copy(const a5_throw_copy&) noexcept(false) {}
  a5_throw_copy& operator=(const a5_throw_copy&) noexcept(false)
  {
    return *this;
  }
};

struct a5_noexcept_move_only
{
  a5_noexcept_move_only() noexcept {}
  a5_noexcept_move_only(a5_noexcept_move_only&&) noexcept {}
  a5_noexcept_move_only& operator=(a5_noexcept_move_only&&) noexcept
  {
    return *this;
  }
  a5_noexcept_move_only(const a5_noexcept_move_only&) = delete;
  a5_noexcept_move_only& operator=(const a5_noexcept_move_only&) = delete;
};

struct a5_throw_move_only
{
  a5_throw_move_only() noexcept {}
  a5_throw_move_only(a5_throw_move_only&&) noexcept(false) {}
  a5_throw_move_only& operator=(a5_throw_move_only&&) noexcept(false)
  {
    return *this;
  }
  a5_throw_move_only(const a5_throw_move_only&) = delete;
  a5_throw_move_only& operator=(const a5_throw_move_only&) = delete;
};

struct a5_explicit_noexcept
{
  explicit a5_explicit_noexcept(int) noexcept {}
};

struct a5_explicit_throw
{
  explicit a5_explicit_throw(int) noexcept(false) {}
};

struct a5_multi_noexcept
{
  a5_multi_noexcept(int, int, int, int, int, int, int, int) noexcept {}
};

struct a5_multi_throw
{
  a5_multi_throw(int, int) noexcept(false) {}
};

struct a5_throw_dtor
{
  ~a5_throw_dtor() noexcept(false) {}
};

struct a5_nothrow_dtor
{
  ~a5_nothrow_dtor() noexcept {}
};

struct a5_deleted_default
{
  a5_deleted_default() = delete;
};

class a5_private_copy
{
public:
  a5_private_copy() noexcept {}

private:
  a5_private_copy(const a5_private_copy&) noexcept {}
};

struct a5_abstract
{
  virtual ~a5_abstract() {}
  virtual void f() = 0;
};

struct a5_incomplete;

struct a5_agg
{
  int a;
  double b;
};

enum a5_enum
{
  a5_e0,
  a5_e1
};

enum class a5_scoped_enum
{
  x
};

} // namespace

enum
{
  a5_exact = (CXX14_TEST_TT_A4_NOTHROW_EXACT != 0)
             || (CXX14_TT_NOTHROW_EXPR_PROBE != 0)
};
enum
{
  a5_multi_exact = a5_exact && (CXX14_TEST_TT_A4_MOVE_EXACT != 0)
};

// ── 定义等价（跨档恒定，与 std 对拍成功与否无关）────────────────────────────
static_assert(cxx14::is_nothrow_default_constructible<a5_nothrow_default>::value
                  == cxx14::is_nothrow_constructible<a5_nothrow_default>::value,
              "is_nothrow_default_constructible 定义等价");
static_assert(cxx14::is_nothrow_copy_constructible<a5_nothrow_copy>::value
                  == cxx14::is_nothrow_constructible<a5_nothrow_copy,
                                                     const a5_nothrow_copy&>::value,
              "is_nothrow_copy_constructible 定义等价");
static_assert(
    cxx14::is_nothrow_move_constructible<a5_noexcept_move_only>::value
        == cxx14::is_nothrow_constructible<a5_noexcept_move_only,
                                           a5_noexcept_move_only&&>::value,
    "is_nothrow_move_constructible 定义等价");
static_assert(
    cxx14::is_nothrow_move_assignable<a5_noexcept_move_only>::value
        == cxx14::is_nothrow_assignable<a5_noexcept_move_only&,
                                        a5_noexcept_move_only&&>::value,
    "is_nothrow_move_assignable 定义等价");
static_assert(
    !cxx14::is_nothrow_constructible<a5_multi_throw, int, int>::value
        || cxx14::is_constructible<a5_multi_throw, int, int>::value,
    "不抛构造 ⇒ 可构造");
static_assert(
    !cxx14::is_nothrow_assignable<a5_throw_copy&, const a5_throw_copy&>::value
        || cxx14::is_assignable<a5_throw_copy&, const a5_throw_copy&>::value,
    "不抛赋值 ⇒ 可赋值");
static_assert(
    !cxx14::is_nothrow_destructible<a5_throw_dtor>::value
        || cxx14::is_destructible<a5_throw_dtor>::value,
    "不抛析构 ⇒ 可析构");

// ── 默认 / 一实参构造（含显式、异常规范、never-throw false）────────────────
CXX14_STD14_VALUE_EQ_IF(a5_exact, is_nothrow_default_constructible, int);
CXX14_STD14_VALUE_EQ_IF(a5_exact, is_nothrow_default_constructible, const int);
CXX14_STD14_VALUE_EQ_IF(a5_exact, is_nothrow_default_constructible, a5_plain);
CXX14_STD14_VALUE_EQ_IF(a5_exact, is_nothrow_default_constructible,
                        a5_nothrow_default);
CXX14_STD14_VALUE_EQ_IF(a5_exact, is_nothrow_default_constructible,
                        a5_throw_default);
CXX14_STD14_VALUE_EQ_IF(a5_exact, is_nothrow_constructible, a5_nothrow_default);
CXX14_STD14_VALUE_EQ_IF(a5_exact, is_nothrow_constructible, a5_throw_default);
CXX14_STD14_VALUE_EQ_IF(a5_exact, is_nothrow_constructible,
                        a5_explicit_noexcept, int);
CXX14_STD14_VALUE_EQ_IF(a5_exact, is_nothrow_constructible,
                        a5_explicit_throw, int);
CXX14_STD14_VALUE_EQ_IF(a5_exact, is_nothrow_constructible,
                        a5_deleted_default);
CXX14_STD14_VALUE_EQ_IF(a5_exact, is_nothrow_constructible, a5_agg);
CXX14_STD14_VALUE_EQ_IF(a5_exact, is_nothrow_default_constructible, a5_enum);
CXX14_STD14_VALUE_EQ_IF(a5_exact, is_nothrow_default_constructible,
                        a5_scoped_enum);

// ── 拷贝 / 移动构造与 move-only（P0 根因：rvalue declval 语义）────────────────
CXX14_STD14_VALUE_EQ_IF(a5_exact, is_nothrow_copy_constructible,
                        a5_nothrow_copy);
CXX14_STD14_VALUE_EQ_IF(a5_exact, is_nothrow_copy_constructible,
                        a5_throw_copy);
CXX14_STD14_VALUE_EQ_IF(a5_exact, is_nothrow_constructible, a5_nothrow_copy,
                        const a5_nothrow_copy&);
CXX14_STD14_VALUE_EQ_IF(a5_exact, is_nothrow_constructible, a5_throw_copy,
                        const a5_throw_copy&);
CXX14_STD14_VALUE_EQ_IF(a5_exact, is_nothrow_move_constructible,
                        a5_noexcept_move_only);
CXX14_STD14_VALUE_EQ_IF(a5_exact, is_nothrow_move_constructible,
                        a5_throw_move_only);
CXX14_STD14_VALUE_EQ_IF(a5_exact, is_nothrow_move_constructible,
                        a5_nothrow_copy);
CXX14_STD14_VALUE_EQ_IF(a5_exact, is_nothrow_move_constructible,
                        a5_throw_copy);
CXX14_STD14_VALUE_EQ_IF(a5_exact, is_nothrow_constructible,
                        a5_noexcept_move_only, a5_noexcept_move_only&&);
CXX14_STD14_VALUE_EQ_IF(a5_exact, is_nothrow_constructible,
                        a5_throw_move_only, a5_throw_move_only&&);

// ── 赋值族（含 move-only、成员指针、引用折叠）──────────────────────────────
CXX14_STD14_VALUE_EQ_IF(a5_exact, is_nothrow_copy_assignable, a5_nothrow_copy);
CXX14_STD14_VALUE_EQ_IF(a5_exact, is_nothrow_copy_assignable, a5_throw_copy);
CXX14_STD14_VALUE_EQ_IF(a5_exact, is_nothrow_assignable, a5_nothrow_copy&,
                        const a5_nothrow_copy&);
CXX14_STD14_VALUE_EQ_IF(a5_exact, is_nothrow_assignable, a5_throw_copy&,
                        const a5_throw_copy&);
CXX14_STD14_VALUE_EQ_IF(a5_exact, is_nothrow_move_assignable,
                        a5_noexcept_move_only);
CXX14_STD14_VALUE_EQ_IF(a5_exact, is_nothrow_move_assignable,
                        a5_throw_move_only);
CXX14_STD14_VALUE_EQ_IF(a5_exact, is_nothrow_assignable,
                        a5_noexcept_move_only&, a5_noexcept_move_only&&);
CXX14_STD14_VALUE_EQ_IF(a5_exact, is_nothrow_assignable, int&, int);
CXX14_STD14_VALUE_EQ_IF(a5_exact, is_nothrow_assignable, int&, int&&);
CXX14_STD14_VALUE_EQ_IF(a5_exact, is_nothrow_assignable, int&, const int&);
CXX14_STD14_VALUE_EQ_IF(a5_exact, is_nothrow_assignable, const int&, int);
CXX14_STD14_VALUE_EQ_IF(a5_exact, is_nothrow_assignable, int, int);
CXX14_STD14_VALUE_EQ_IF(a5_exact, is_nothrow_assignable, int&, void*);
CXX14_STD14_VALUE_EQ_IF(a5_exact, is_nothrow_assignable, int(&)[3], int);
CXX14_STD14_VALUE_EQ_IF(a5_exact, is_nothrow_assignable, const a5_plain&,
                        a5_plain);

// 2–8 元构造：std 对拍需 is_constructible 精确路径（见文件头 a5_multi_exact）。
CXX14_STD14_VALUE_EQ_IF(a5_multi_exact, is_nothrow_constructible,
                        a5_multi_noexcept, int, int);
CXX14_STD14_VALUE_EQ_IF(a5_multi_exact, is_nothrow_constructible,
                        a5_multi_noexcept, int, int, int, int, int, int, int,
                        int);
CXX14_STD14_VALUE_EQ_IF(a5_multi_exact, is_nothrow_constructible,
                        a5_multi_throw, int, int);
CXX14_STD14_VALUE_EQ_IF(a5_multi_exact, is_nothrow_constructible,
                        a5_multi_noexcept, int, int, int, int, int, int, int,
                        short);

// ── 析构族（noexcept(false) 析构、数组按元素、抽象/不完整）──────────────────
CXX14_STD14_VALUE_EQ_IF(a5_exact, is_nothrow_destructible, int);
CXX14_STD14_VALUE_EQ_IF(a5_exact, is_nothrow_destructible, int*);
CXX14_STD14_VALUE_EQ_IF(a5_exact, is_nothrow_destructible, int[3]);
CXX14_STD14_VALUE_EQ_IF(a5_exact, is_nothrow_destructible, const int&);
CXX14_STD14_VALUE_EQ_IF(a5_exact, is_destructible, a5_throw_dtor);
CXX14_STD14_VALUE_EQ_IF(a5_exact, is_nothrow_destructible, a5_throw_dtor);
CXX14_STD14_VALUE_EQ_IF(a5_exact, is_nothrow_destructible, a5_throw_dtor[2]);
CXX14_STD14_VALUE_EQ_IF(a5_exact, is_nothrow_destructible, a5_nothrow_dtor);
CXX14_STD14_VALUE_EQ_IF(a5_exact, is_nothrow_destructible, a5_abstract);
CXX14_STD14_VALUE_EQ_IF(a5_exact, is_nothrow_destructible, void);
CXX14_STD14_VALUE_EQ_IF(a5_exact, is_nothrow_destructible, void());
CXX14_STD14_VALUE_EQ_IF(a5_exact, is_nothrow_destructible, a5_private_copy);

// ── 成员指针 / 数组 / 特殊形态（不得硬错误，值须与 std 一致）────────────────
CXX14_STD14_VALUE_EQ_IF(a5_exact, is_nothrow_default_constructible,
                        int a5_agg::*);
CXX14_STD14_VALUE_EQ_IF(a5_exact, is_nothrow_copy_constructible,
                        int a5_agg::*);
CXX14_STD14_VALUE_EQ_IF(a5_exact, is_nothrow_assignable, int a5_agg::*&,
                        int a5_agg::*);
CXX14_STD14_VALUE_EQ_IF(a5_exact, is_nothrow_constructible, int a5_agg::*,
                        int a5_agg::*);
CXX14_STD14_VALUE_EQ_IF(a5_exact, is_nothrow_default_constructible, int[3]);
CXX14_STD14_VALUE_EQ_IF(a5_exact, is_nothrow_constructible, int[3]);
CXX14_STD14_VALUE_EQ_IF(a5_exact, is_nothrow_default_constructible,
                        a5_nothrow_default[2]);
CXX14_STD14_VALUE_EQ_IF(a5_exact, is_nothrow_default_constructible,
                        a5_throw_default[2]);
CXX14_STD14_VALUE_EQ_IF(a5_exact, is_nothrow_constructible, int[]);
CXX14_STD14_VALUE_EQ_IF(a5_exact, is_nothrow_constructible,
                        a5_nothrow_default[]);
CXX14_STD14_VALUE_EQ_IF(a5_exact, is_nothrow_constructible, void);
CXX14_STD14_VALUE_EQ_IF(a5_exact, is_nothrow_constructible, void());
CXX14_STD14_VALUE_EQ_IF(a5_exact, is_nothrow_constructible, int&);
CXX14_STD14_VALUE_EQ_IF(a5_exact, is_nothrow_constructible, int&&);
CXX14_STD14_VALUE_EQ_IF(a5_exact, is_nothrow_constructible,
                        a5_private_copy, const a5_private_copy&);

TEST(TypeTraitsCxx14A5, NoexceptSpecMatrix)
{
  // 实参档（内建精确 / 表达式探针 / 降级）下均成立的基本事实与不变量。
  EXPECT_TRUE((cxx14::is_nothrow_default_constructible<
                   a5_nothrow_default>::value));
  EXPECT_FALSE((cxx14::is_nothrow_default_constructible<
                a5_throw_default>::value));
  EXPECT_FALSE((cxx14::is_nothrow_destructible<a5_throw_dtor>::value));
  EXPECT_TRUE((cxx14::is_nothrow_destructible<int>::value));
  EXPECT_TRUE((cxx14::is_nothrow_move_constructible<
                   a5_noexcept_move_only>::value
               || a5_exact == 0));
  EXPECT_FALSE((cxx14::is_nothrow_move_constructible<
                    a5_throw_move_only>::value
                && a5_exact == 1));
  // 不抛 ⇒ 可用。
  EXPECT_TRUE((!cxx14::is_nothrow_copy_constructible<a5_nothrow_copy>::value
               || cxx14::is_copy_constructible<a5_nothrow_copy>::value));
  EXPECT_TRUE((!cxx14::is_nothrow_copy_assignable<a5_nothrow_copy>::value
               || cxx14::is_copy_assignable<a5_nothrow_copy>::value));
  EXPECT_TRUE((!cxx14::is_nothrow_constructible<a5_multi_noexcept, int, int,
                                                int, int, int, int, int, int>::value
               || cxx14::is_constructible<a5_multi_noexcept, int, int, int,
                                          int, int, int, int, int>::value));
}
