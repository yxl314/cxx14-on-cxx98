// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// tuple · C++14 标准模式测试（1.1.5 noexcept / throw 异常规范）。
//
// 对拍口径：C++14 标准模式下直接用 `noexcept(expr)` 与 `std::` 同名表达式
// 对拍（1.1.5 异常规范主题的核心证据形式）。
//   * P0 修复行（get / tie / forward_as_tuple / tuple<>::swap）：GCC 6.4 与
//     std 同为无条件 noexcept；cxx14 现为 true，且与 std 逐项相等；
//   * B 类边界行（GCC 6.4 为条件 noexcept 的构造/赋值/swap、隐式特殊成员与
//     用户提供构造）：cxx14 侧按 C++98 纪律不写 throw()（避免对可能抛出的
//     元素/比较器 terminate），故为 false；以 EXPECT_FALSE 锁定“不越界”。
//     其中 swap 族与 trait 族在 libstdc++ 13 下 std 为 true（条件表达式在
//     int/long 下成立），属已登记 B 边界；
//   * trait 对拍：is_nothrow_* 与容器实际操作一致性；tag 移动模型下
//     `is_nothrow_move_constructible<tuple<T>>` 的固有差异（TMNCC/TMNCS）单列。
//
// 编译标准：-std=c++14（tests/CMakeLists.txt 源文件级 COMPILE_FLAGS）；
// 只经公开聚合头。

#include <cxx14/tuple/tuple.hpp>

#include <gtest/gtest.h>

#include <tuple>
#include <utility>

namespace
{

namespace cx = cxx14;

// 元素可抛类型（与 GCC 6.4 / std 对拍 Throwing 行）。
struct Throwing
{
  Throwing() {}
  Throwing(const Throwing &) {}
  Throwing &operator=(const Throwing &) { return *this; }
  ~Throwing() {}
};

// 默认构造可抛类型（ThrowDef）。
struct ThrowDef
{
  ThrowDef() {}
  ThrowDef(const ThrowDef &) {}
  ThrowDef &operator=(const ThrowDef &) { return *this; }
};

// cxx14 侧「双 noexcept」元素：拷贝与 tag 移动均 throw()。
struct BothC
{
  BothC() {}
  BothC(const BothC &) throw() {}
  BothC(const cxx14::tag<BothC> &) throw() {}
  BothC &operator=(const BothC &) throw() { return *this; }
  BothC &operator=(const cxx14::tag<BothC> &) throw() { return *this; }
};

// std 侧对应：拷贝与移动均 noexcept。
struct BothS
{
  BothS() {}
  BothS(const BothS &) noexcept {}
  BothS(BothS &&) noexcept {}
  BothS &operator=(const BothS &) noexcept { return *this; }
  BothS &operator=(BothS &&) noexcept { return *this; }
};

// 全可抛元素：无 throw()/noexcept。
struct ThrowC
{
  ThrowC() {}
  ThrowC(const ThrowC &) {}
  ThrowC(const cxx14::tag<ThrowC> &) {}
  ThrowC &operator=(const ThrowC &) { return *this; }
  ThrowC &operator=(const cxx14::tag<ThrowC> &) { return *this; }
};

struct ThrowS
{
  ThrowS() {}
  ThrowS(const ThrowS &) {}
  ThrowS(ThrowS &&) {}
  ThrowS &operator=(const ThrowS &) { return *this; }
  ThrowS &operator=(ThrowS &&) { return *this; }
};

// tag 模型固有差异用：cxx14 侧拷贝 throw()、tag 移动可抛（TMNCC）；
// std 侧拷贝 noexcept、移动可抛（TMNCS）。
struct TMNCC
{
  TMNCC() {}
  TMNCC(const TMNCC &) throw() {}
  TMNCC(const cxx14::tag<TMNCC> &) {}
  TMNCC &operator=(const TMNCC &) throw() { return *this; }
  TMNCC &operator=(const cxx14::tag<TMNCC> &) { return *this; }
};

struct TMNCS
{
  TMNCS() {}
  TMNCS(const TMNCS &) noexcept {}
  TMNCS(TMNCS &&) {}
  TMNCS &operator=(const TMNCS &) noexcept { return *this; }
  TMNCS &operator=(TMNCS &&) { return *this; }
};

} // namespace

// ---------------------------------------------------------------------------
// P0：GCC 6.4 无条件 noexcept 的公开 API，cxx14 与 std 现均为 true
// ---------------------------------------------------------------------------

TEST(TupleNoexceptCxx14, GetTieForwardAsTupleAndEmptySwapAreNoexceptLikeStd)
{
  cx::tuple<int, long> ct(1, 2L), ct2(3, 4L);
  const cx::tuple<int, long> cct(1, 2L);
  std::tuple<int, long> st(1, 2L), st2(3, 4L);
  const std::tuple<int, long> cst(1, 2L);
  int a = 0, b = 0;
  long l = 0;
  cx::tuple<int &, long &> ctr(a, l);
  std::tuple<int &, long &> str(a, l);
  cx::tuple<> ct0a, ct0b;
  std::tuple<> st0a, st0b;

  // get：下标（左值 / const 左值 / tag 右值形态）与按类型（左值 / const 左值）。
  cx::tag<cx::tuple<int, long> > ct_tag(ct);
  EXPECT_TRUE(noexcept(cx::get<0>(ct)));
  EXPECT_EQ(noexcept(cx::get<0>(ct)), noexcept(std::get<0>(st)));
  EXPECT_TRUE(noexcept(cx::get<0>(cct)));
  EXPECT_EQ(noexcept(cx::get<0>(cct)), noexcept(std::get<0>(cst)));
  EXPECT_TRUE(noexcept(cx::get<0>(ct_tag)));
  EXPECT_EQ(noexcept(cx::get<0>(ct_tag)), noexcept(std::get<0>(std::move(st))));
  EXPECT_TRUE(noexcept(cx::get<int>(ct)));
  EXPECT_EQ(noexcept(cx::get<int>(ct)), noexcept(std::get<int>(st)));
  EXPECT_TRUE(noexcept(cx::get<int>(cct)));
  EXPECT_EQ(noexcept(cx::get<int>(cct)), noexcept(std::get<int>(cst)));
  EXPECT_TRUE(noexcept(cx::get<0>(ctr)));
  EXPECT_EQ(noexcept(cx::get<0>(ctr)), noexcept(std::get<0>(str)));

  // tie：0 / 1 / 2 / 8 元。
  EXPECT_TRUE(noexcept(cx::tie()));
  EXPECT_EQ(noexcept(cx::tie()), noexcept(std::tie()));
  EXPECT_TRUE(noexcept(cx::tie(a)));
  EXPECT_EQ(noexcept(cx::tie(a)), noexcept(std::tie(a)));
  EXPECT_TRUE(noexcept(cx::tie(a, b)));
  EXPECT_EQ(noexcept(cx::tie(a, b)), noexcept(std::tie(a, b)));
  EXPECT_TRUE(noexcept(cx::tie(a, b, l, a, b, l, a, b)));
  EXPECT_EQ(noexcept(cx::tie(a, b, l, a, b, l, a, b)),
            noexcept(std::tie(a, b, l, a, b, l, a, b)));

  // forward_as_tuple：0 / 1 / 2 / 8 元。
  EXPECT_TRUE(noexcept(cx::forward_as_tuple()));
  EXPECT_EQ(noexcept(cx::forward_as_tuple()), noexcept(std::forward_as_tuple()));
  EXPECT_TRUE(noexcept(cx::forward_as_tuple(a)));
  EXPECT_EQ(noexcept(cx::forward_as_tuple(a)), noexcept(std::forward_as_tuple(a)));
  EXPECT_TRUE(noexcept(cx::forward_as_tuple(a, b)));
  EXPECT_EQ(noexcept(cx::forward_as_tuple(a, b)), noexcept(std::forward_as_tuple(a, b)));
  EXPECT_TRUE(noexcept(cx::forward_as_tuple(a, b, l, a, b, l, a, b)));
  EXPECT_EQ(noexcept(cx::forward_as_tuple(a, b, l, a, b, l, a, b)),
            noexcept(std::forward_as_tuple(a, b, l, a, b, l, a, b)));

  // tuple<>::swap：GCC 6.4 与 std 同为无条件 noexcept。
  EXPECT_TRUE(noexcept(ct0a.swap(ct0b)));
  EXPECT_EQ(noexcept(ct0a.swap(ct0b)), noexcept(st0a.swap(st0b)));

  (void)ct2;
  (void)st2;
}

// ---------------------------------------------------------------------------
// B 类边界：GCC 6.4 为条件 noexcept / 隐式特殊成员，cxx14 侧不写 throw()
// ---------------------------------------------------------------------------

TEST(TupleNoexceptCxx14, ConditionalNoexceptBoundariesStayNonThrowingFalse)
{
  cx::tuple<int, long> ct(1, 2L), ct2(3, 4L);
  std::tuple<int, long> st(1, 2L), st2(3, 4L);
  int a = 0;
  long l = 0;
  cx::tuple<long, long> ctll(1, 2);
  cx::pair<int, long> cp(1, 2L);
  cx::tuple<int &, long &> ctr(a, l);
  cx::pair<int &, long &> cpr(a, l);
  cx::tuple<> ct0a, ct0b;

  // swap：GCC 6.4 条件 noexcept（std 在 int/long 下为 true）；本库不标 throw()，
  // 因为元素 swap 可抛（契约 #19「元素 swap 异常传播」）。
  EXPECT_FALSE(noexcept(ct.swap(ct2)));
  EXPECT_FALSE(noexcept(cx::swap(ct0a, ct0b)));
  EXPECT_FALSE(noexcept(cx::swap(ct, ct2)));

  // 构造：默认 / 逐元素 / tag 移动 / 转换 / pair 互操作，GCC 6.4 均条件 noexcept。
  // （隐式拷贝构造为 noexcept，由 TraitLayerConsistency 的 is_nothrow_copy_constructible
  // 与 std 对拍；此处不直接写拷贝构造表达式，避免触发 -Wdeprecated-copy 噪声。）
  EXPECT_FALSE(noexcept(cx::tuple<int, long>()));
  EXPECT_FALSE(noexcept(cx::tuple<int, long>(1, 2L)));
  EXPECT_FALSE(noexcept(cx::tuple<int, long>(a, l)));
  EXPECT_FALSE(noexcept(cx::tuple<int, long>(cx::move(ct))));
  EXPECT_FALSE(noexcept(cx::tuple<long, long>(ct)));
  EXPECT_FALSE(noexcept(cx::tuple<long, long>(cx::move(ct))));
  EXPECT_FALSE(noexcept(cx::tuple<int, long>(cp)));
  EXPECT_FALSE(noexcept(cx::tuple<int, long>(cx::move(cp))));
  EXPECT_FALSE(noexcept(cx::tuple<int &, long &>(cpr)));

  // 赋值：拷贝 / tag 移动 / 转换 / pair 互操作，GCC 6.4 均条件 noexcept。
  EXPECT_FALSE(noexcept(ct = ct2));
  EXPECT_FALSE(noexcept(ct = cx::move(ct2)));
  EXPECT_FALSE(noexcept(ct = cx::tuple<long, long>(1, 2)));
  EXPECT_FALSE(noexcept(ct = cx::move(ctll)));
  EXPECT_FALSE(noexcept(ct = cp));
  EXPECT_FALSE(noexcept(ct = cx::move(cp)));

  // 对照：std 侧（libstdc++ 13）int/long 下为 true，差异即 B 边界。
  EXPECT_TRUE(noexcept(st.swap(st2)));
  EXPECT_TRUE(noexcept(std::tuple<int, long>()));
  EXPECT_TRUE(noexcept(std::tuple<int, long>(std::move(st))));
  (void)st2;
  (void)ct0a;
  (void)ct0b;
  (void)ctr;
}

// 对拍行：make_tuple / tuple_cat / 比较 / ignore，两侧同为 false 或同为 true。
TEST(TupleNoexceptCxx14, NonP0FacilitiesMatchStd)
{
  cx::tuple<int, long> ct(1, 2L), ct2(3, 4L);
  std::tuple<int, long> st(1, 2L), st2(3, 4L);
  cx::tuple<> ct0a, ct0b;
  std::tuple<> st0a, st0b;
  int a = 0;
  long l = 0;

  EXPECT_EQ(noexcept(cx::make_tuple()), noexcept(std::make_tuple()));
  EXPECT_EQ(noexcept(cx::make_tuple(a, l)), noexcept(std::make_tuple(a, l)));
  EXPECT_EQ(noexcept(cx::tuple_cat()), noexcept(std::tuple_cat()));
  EXPECT_EQ(noexcept(cx::tuple_cat(ct, ct2)), noexcept(std::tuple_cat(st, st2)));
  EXPECT_EQ(noexcept(cx::tuple_cat(ct0a, ct0b)), noexcept(std::tuple_cat(st0a, st0b)));
  EXPECT_EQ(noexcept(ct == ct2), noexcept(st == st2));
  EXPECT_EQ(noexcept(ct < ct2), noexcept(st < st2));
  // 参考漂移登记：std::ignore 的赋值在 GCC 15+（libstdc++）为 noexcept，
  // 而 GCC 6.4 基线无 noexcept；cxx14 按 GCC 6.4 保持无异常规范、不随宿主漂移，
  // 故此处只锁 cxx14 侧 false，不把宿主漂移判成缺陷。
  EXPECT_FALSE(noexcept(cx::ignore = 1));
}

// 元素可抛：两侧必须同为 false（新增 throw() 不得越界到可抛元素操作）。
TEST(TupleNoexceptCxx14, ThrowingElementOperationsAreNotNoexcept)
{
  cx::tuple<Throwing> tc1, tc2;
  std::tuple<Throwing> ts1, ts2;
  EXPECT_FALSE(noexcept(cx::tuple<Throwing>(cx::move(tc1))));
  EXPECT_EQ(noexcept(cx::tuple<Throwing>(cx::move(tc1))),
            noexcept(std::tuple<Throwing>(std::move(ts1))));
  EXPECT_FALSE(noexcept(tc1.swap(tc2)));
  EXPECT_EQ(noexcept(tc1.swap(tc2)), noexcept(ts1.swap(ts2)));
  EXPECT_FALSE(noexcept(tc1 = tc2));
  EXPECT_EQ(noexcept(tc1 = tc2), noexcept(ts1 = ts2));
  EXPECT_FALSE(noexcept(tc1 = cx::move(tc2)));
  EXPECT_EQ(noexcept(tc1 = cx::move(tc2)), noexcept(ts1 = std::move(ts2)));
  EXPECT_FALSE(noexcept(cx::tuple<Throwing>()));
  EXPECT_EQ(noexcept(cx::tuple<Throwing>()), noexcept(std::tuple<Throwing>()));
}

// ---------------------------------------------------------------------------
// trait 层：is_nothrow_* 与操作一致性
// ---------------------------------------------------------------------------

TEST(TupleNoexceptCxx14, TraitLayerConsistency)
{
  // 与 std 同值行：隐式拷贝构造与空 tuple 特殊成员。
  EXPECT_EQ((cx::is_nothrow_copy_constructible<cx::tuple<int, long> >::value),
            (std::is_nothrow_copy_constructible<std::tuple<int, long> >::value));
  EXPECT_TRUE((cx::is_nothrow_copy_constructible<cx::tuple<int, long> >::value));
  EXPECT_EQ((cx::is_nothrow_move_constructible<cx::tuple<int, long> >::value),
            (std::is_nothrow_move_constructible<std::tuple<int, long> >::value));
  EXPECT_TRUE((cx::is_nothrow_move_constructible<cx::tuple<int, long> >::value));

  EXPECT_EQ((cx::is_nothrow_default_constructible<cx::tuple<> >::value),
            (std::is_nothrow_default_constructible<std::tuple<> >::value));
  EXPECT_EQ((cx::is_nothrow_copy_constructible<cx::tuple<> >::value),
            (std::is_nothrow_copy_constructible<std::tuple<> >::value));
  EXPECT_EQ((cx::is_nothrow_move_constructible<cx::tuple<> >::value),
            (std::is_nothrow_move_constructible<std::tuple<> >::value));
  EXPECT_EQ((cx::is_nothrow_copy_assignable<cx::tuple<> >::value),
            (std::is_nothrow_copy_assignable<std::tuple<> >::value));
  EXPECT_EQ((cx::is_nothrow_move_assignable<cx::tuple<> >::value),
            (std::is_nothrow_move_assignable<std::tuple<> >::value));
  EXPECT_TRUE((cx::is_nothrow_default_constructible<cx::tuple<> >::value));
  EXPECT_TRUE((cx::is_nothrow_copy_assignable<cx::tuple<> >::value));

  // 元素可抛行：与 std 同为 false。
  EXPECT_EQ((cx::is_nothrow_copy_constructible<cx::tuple<ThrowDef> >::value),
            (std::is_nothrow_copy_constructible<std::tuple<ThrowDef> >::value));
  EXPECT_FALSE((cx::is_nothrow_copy_constructible<cx::tuple<ThrowDef> >::value));
  EXPECT_EQ((cx::is_nothrow_move_constructible<cx::tuple<ThrowDef> >::value),
            (std::is_nothrow_move_constructible<std::tuple<ThrowDef> >::value));
  EXPECT_EQ((cx::is_nothrow_constructible<cx::tuple<ThrowC>, cx::tag<cx::tuple<ThrowC> > >::value),
            (std::is_nothrow_constructible<std::tuple<ThrowS>, std::tuple<ThrowS> &&>::value));
  EXPECT_FALSE((cx::is_nothrow_constructible<cx::tuple<ThrowC>, cx::tag<cx::tuple<ThrowC> > >::value));

  // B 类 trait 边界（GCC 6.4 条件 noexcept；cxx14 侧无 throw()，故为 false；
  // libstdc++ 13 下 std 为 true）。
  EXPECT_FALSE((cx::is_nothrow_default_constructible<cx::tuple<int, long> >::value));
  EXPECT_FALSE((cx::is_nothrow_copy_assignable<cx::tuple<int, long> >::value));
  EXPECT_FALSE((cx::is_nothrow_move_assignable<cx::tuple<int, long> >::value));
  EXPECT_FALSE((cx::is_nothrow_constructible<cx::tuple<int, long>, int, long>::value));
  EXPECT_FALSE((cx::is_nothrow_constructible<cx::tuple<long, long>,
                                             cx::tag<cx::tuple<long, long> > >::value));
  EXPECT_FALSE((cx::is_nothrow_constructible<cx::tuple<BothC>,
                                             cx::tag<cx::tuple<BothC> > >::value));
  EXPECT_EQ((cx::is_nothrow_move_constructible<cx::tuple<BothC> >::value),
            (std::is_nothrow_move_constructible<std::tuple<BothS> >::value));
  EXPECT_TRUE((cx::is_nothrow_move_constructible<cx::tuple<BothC> >::value));

  // tag 模型固有差异（B）：TMNCC 拷贝 throw()、tag 移动可抛；C++14 档
  // is_nothrow_move_constructible<T> 按 T&& 构造判定，rvalue 绑定隐式拷贝构造
  // ⇒ cxx14=1；std 按移动构造判定（可抛）⇒ 0。行为路径仍走 tag 移动
  // （move_if_noexcept 按 tag 入口分派），不承诺强保证。
  EXPECT_TRUE((cx::is_nothrow_move_constructible<cx::tuple<TMNCC> >::value));
  EXPECT_FALSE((std::is_nothrow_move_constructible<std::tuple<TMNCS> >::value));
}
