// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// bitset · C++14 标准模式测试（1.1.7 virtual/override/final 属性审查）：
//   1) bitset 公开面（bitset<N>、bitset<N>::reference、hash<bitset<N>>）非多态、
//      无虚析构、非抽象、非 final；与 std::bitset/std::hash 的可观察多态 trait
//      对拍（std 仅作共同可观察值对照，不作实现定义基准）；
//   2) reference 代理的访问控制（私有构造、只能由 bitset 创建）与多态隔离；
//   3) 公开类型保持可派生（非 final 证据）且公开成员可访问；
//   4) bitset 异常路径仍为 std 标准异常层次（out_of_range→logic_error、
//      overflow_error→runtime_error）；用户 override/final/constexpr/noexcept
//      在 include 本库头之后保持完整。
// 编译标准：-std=c++14；只经公开聚合头。

#include <cxx14/bitset/bitset.hpp>

#include <gtest/gtest.h>

#include <bitset>
#include <cstddef>
#include <stdexcept>
#include <type_traits>
#include <utility>

namespace
{

typedef cxx14::bitset<8> bits8;
typedef cxx14::bitset<0> bits0;
typedef cxx14::bitset<100> bits100;
typedef cxx14::bitset<8>::reference ref8;
typedef cxx14::hash<bits8> hash8;
typedef ::std::bitset<8> std_bits8;

// 用户多态/属性类型（在 include cxx14 头之后声明）：若 T0 属性宏误清空/破坏
// 关键字，此处的 override/final/constexpr/noexcept 将无法编译。
struct user_poly_base
{
  virtual ~user_poly_base() { }
  virtual int value() const { return 0; }
};

struct user_poly_derived final : user_poly_base
{
  ~user_poly_derived() override { }
  int value() const override { return 9; }
};

struct user_plain_final final
{
  int data;
};

constexpr int user_constexpr_value()
{
  return 42;
}

void user_noexcept_fn() noexcept { }

// 非 final 证据：用户类型可派生自 bitset 公开类型（GCC 6.4 与 N4140 均未将
// bitset 及其嵌套 reference 标为 final）。
struct derived_bitset : bits8
{
  derived_bitset() : bits8(0x5AUL) { }
};

struct final_bitset final : bits8
{
  final_bitset() : bits8(0x01UL) { }
};

struct derived_hash : hash8
{
};

struct final_derived_hash final : hash8
{
};

// 宏窗口之后 C++14 属性关键字仍为关键字（编译期证据）。
static_assert(std::is_final<user_poly_derived>::value,
              "user final must stay effective after including cxx14 headers");
static_assert(std::is_final<user_plain_final>::value,
              "user final must stay effective after including cxx14 headers");
static_assert(user_constexpr_value() == 42,
              "user constexpr must stay usable after including cxx14 headers");

// 本库公开面：非多态、无虚析构、非抽象、非 final、析构公开且 noexcept。
static_assert(!std::is_polymorphic<bits8>::value,
              "bitset<8> must be non-polymorphic");
static_assert(!std::is_polymorphic<bits0>::value,
              "bitset<0> must be non-polymorphic");
static_assert(!std::is_polymorphic<bits100>::value,
              "bitset<100> must be non-polymorphic");
static_assert(!std::is_polymorphic<ref8>::value,
              "bitset<N>::reference must be non-polymorphic");
static_assert(!std::is_polymorphic<hash8>::value,
              "hash<bitset<8>> must be non-polymorphic");

static_assert(!std::has_virtual_destructor<bits8>::value,
              "bitset must not have a virtual destructor");
static_assert(!std::has_virtual_destructor<bits0>::value,
              "bitset<0> must not have a virtual destructor");
static_assert(!std::has_virtual_destructor<bits100>::value,
              "bitset<100> must not have a virtual destructor");
static_assert(!std::has_virtual_destructor<ref8>::value,
              "reference must not have a virtual destructor");
static_assert(!std::has_virtual_destructor<hash8>::value,
              "hash must not have a virtual destructor");

static_assert(!std::is_abstract<bits8>::value, "bitset must be concrete");
static_assert(!std::is_abstract<bits0>::value, "bitset<0> must be concrete");
static_assert(!std::is_abstract<ref8>::value, "reference must be concrete");
static_assert(!std::is_abstract<hash8>::value, "hash must be concrete");

static_assert(!std::is_final<bits8>::value,
              "bitset must not be final (GCC 6.4 baseline)");
static_assert(!std::is_final<bits0>::value,
              "bitset<0> must not be final (GCC 6.4 baseline)");
static_assert(!std::is_final<ref8>::value,
              "reference must not be final (GCC 6.4 baseline)");
static_assert(!std::is_final<hash8>::value,
              "hash must not be final (GCC 6.4 baseline)");

static_assert(std::is_nothrow_destructible<bits8>::value,
              "bitset destructor must be public + noexcept");
static_assert(std::is_nothrow_destructible<bits0>::value,
              "bitset<0> destructor must be public + noexcept");
static_assert(std::is_nothrow_destructible<ref8>::value,
              "reference destructor must be public + noexcept");
static_assert(std::is_nothrow_destructible<hash8>::value,
              "hash destructor must be public + noexcept");

// 可派生性（非 final 证据）与用户 final 派生可用。
static_assert(std::is_base_of<bits8, derived_bitset>::value,
              "public bitset must stay derivable");
static_assert(std::is_base_of<bits8, final_bitset>::value,
              "final derived bitset must be constructible");
static_assert(std::is_final<final_bitset>::value,
              "user final on derived bitset must stay effective");
static_assert(std::is_base_of<hash8, derived_hash>::value,
              "public hash must stay derivable");
static_assert(std::is_base_of<hash8, final_derived_hash>::value,
              "final derived hash must be constructible");
static_assert(std::is_final<final_derived_hash>::value,
              "user final on derived hash must stay effective");

// 访问控制：reference 只能由 bitset 创建（私有构造），但可拷贝/赋值与转换；
// const bitset 的下标直接返回 bool（不返回代理）。
static_assert(!std::is_default_constructible<ref8>::value,
              "reference default constructor must stay private");
static_assert(!(std::is_constructible<ref8, bits8&, std::size_t>::value),
              "reference bitset+position constructor must stay private");
static_assert(!(std::is_constructible<ref8, const bits8&, std::size_t>::value),
              "const bitset must not construct reference");
static_assert(std::is_copy_constructible<ref8>::value,
              "reference must stay copy-constructible");
static_assert(std::is_copy_assignable<ref8>::value,
              "reference must stay copy-assignable");
static_assert((std::is_same<decltype(std::declval<bits8&>()[0]), ref8>::value),
              "non-const operator[] must return reference");
static_assert((std::is_same<decltype(std::declval<const bits8&>()[0]), bool>::value),
              "const operator[] must return bool");
static_assert((std::is_same<decltype(std::declval<bits8&>().test(0)), bool>::value),
              "test() must return bool");
static_assert((std::is_same<decltype(std::declval<bits8&>().count()), std::size_t>::value),
              "count() must return size_t");
static_assert((std::is_same<decltype(std::declval<bits8&>().size()), std::size_t>::value),
              "size() must return size_t");

// CONTRACT: bitset:1 —— bitset<N> 公开类型面（N=0/8/100）的属性证据
TEST(BitsetVirtualFinalCxx14, PublicTypesAreNonPolymorphicLikeStdOracle)
{
  // 本库侧：非多态/无虚析构/非抽象（编译期已 static_assert，运行期再断言一次
  // 以保留可执行证据；两侧都真实求值）。
  EXPECT_FALSE(std::is_polymorphic<bits8>::value);
  EXPECT_FALSE(std::is_polymorphic<bits0>::value);
  EXPECT_FALSE(std::is_polymorphic<bits100>::value);
  EXPECT_FALSE(std::is_polymorphic<ref8>::value);
  EXPECT_FALSE(std::is_polymorphic<hash8>::value);

  // 宿主 std 对拍（补充对照，不把实现定义项当基准）：标准未要求 bitset 及其
  // hash 携带虚函数；常用实现均为非多态/无虚析构，与本库一致。
  EXPECT_EQ(std::is_polymorphic<bits8>::value,
            std::is_polymorphic<std_bits8>::value);
  EXPECT_EQ(std::is_polymorphic<bits0>::value,
            std::is_polymorphic< ::std::bitset<0> >::value);
  EXPECT_EQ(std::is_polymorphic<bits100>::value,
            std::is_polymorphic< ::std::bitset<100> >::value);
  EXPECT_EQ(std::has_virtual_destructor<bits8>::value,
            std::has_virtual_destructor<std_bits8>::value);
  EXPECT_EQ(std::has_virtual_destructor<bits0>::value,
            std::has_virtual_destructor< ::std::bitset<0> >::value);
  EXPECT_EQ(std::is_abstract<bits8>::value,
            std::is_abstract<std_bits8>::value);
  EXPECT_EQ(std::is_polymorphic<hash8>::value,
            std::is_polymorphic< ::std::hash<std_bits8> >::value);
  EXPECT_EQ(std::has_virtual_destructor<hash8>::value,
            std::has_virtual_destructor< ::std::hash<std_bits8> >::value);
  EXPECT_EQ(std::is_abstract<hash8>::value,
            std::is_abstract< ::std::hash<std_bits8> >::value);

  // std 侧自身也应非多态（若宿主实现异常，本断言显式暴露差异）。
  EXPECT_FALSE(std::is_polymorphic<std_bits8>::value);
  EXPECT_FALSE(std::has_virtual_destructor<std_bits8>::value);
  EXPECT_FALSE(std::is_polymorphic< ::std::hash<std_bits8> >::value);
  EXPECT_FALSE(std::is_final<bits8>::value);
  EXPECT_FALSE(std::is_final<hash8>::value);
  EXPECT_FALSE(std::is_final<ref8>::value);
}

// CONTRACT: bitset:14 —— 非 const operator[] 返回 reference 代理
// CONTRACT: bitset:19 —— reference::operator bool 的代理读语义
TEST(BitsetVirtualFinalCxx14, ReferencesKeepAccessControlAndNonPolymorphism)
{
  bits8 b(0x5AUL);
  EXPECT_EQ(b.count(), std::size_t(4));

  // 代理读写穿透原 bitset；跨字位置（32/64 边界）由既有 cxx14 测试覆盖。
  b[2] = true;
  EXPECT_EQ(b.to_ulong(), 0x5EUL);
  EXPECT_EQ(b.count(), std::size_t(5));
  EXPECT_TRUE(b[2]);
  EXPECT_TRUE(static_cast<bool>(b[2]));

  ref8 r = b[2];
  EXPECT_TRUE(static_cast<bool>(r));
  r = false;
  EXPECT_FALSE(b[2]);
  EXPECT_FALSE(static_cast<bool>(b[2]));

  // const bitset 的下标返回 bool，而非代理（reference 构造私有，不可由用户
  // 直接创建）。
  const bits8& cb = b;
  EXPECT_FALSE(cb[0]);
  EXPECT_TRUE(cb[1]);
  EXPECT_FALSE(cb[2]);
  EXPECT_TRUE(cb[3]);

  // 越界/溢出异常仍为 std 标准异常（防止异常类型被替换成非标准类型）。
  EXPECT_THROW(b.test(8), std::out_of_range);
  EXPECT_THROW(b.set(8), std::out_of_range);
  EXPECT_THROW(b.reset(8), std::out_of_range);
  EXPECT_THROW(b.flip(8), std::out_of_range);

  bits100 big;
  big.set();
  EXPECT_THROW(big.to_ulong(), std::overflow_error);
  EXPECT_THROW(big.to_ullong(), std::overflow_error);

  bits0 zero;
  EXPECT_EQ(zero.count(), std::size_t(0));
  EXPECT_FALSE(zero.any());
  EXPECT_TRUE(zero.none());
  EXPECT_THROW(zero.test(0), std::out_of_range);
}

// CONTRACT: bitset:52 —— hash<bitset<N>> 的公开可哈希证据
TEST(BitsetVirtualFinalCxx14, PublicTypesRemainDerivableAndHashable)
{
  // 非 final 证据：用户派生类型可实例化并继承公开语义。
  derived_bitset db;
  EXPECT_EQ(db.size(), std::size_t(8));
  EXPECT_EQ(db.to_ulong(), 0x5AUL);
  EXPECT_EQ(db.count(), std::size_t(4));
  EXPECT_TRUE(db[1]);
  EXPECT_FALSE(db[0]);
  EXPECT_EQ(db._Find_first(), std::size_t(1));
  EXPECT_EQ(db._Find_next(1), std::size_t(3));

  final_bitset fb;
  EXPECT_EQ(fb.count(), std::size_t(1));
  EXPECT_TRUE(fb[0]);
  EXPECT_FALSE(fb[1]);

  // 访问控制证据：hash 可派生并可调用；相等对象 hash 同值，bitset<0> 恒 0
  // （行 #52）。
  derived_hash dh;
  final_derived_hash fdh;
  hash8 h;
  EXPECT_EQ(h(db), dh(db));
  EXPECT_EQ(h(db), fdh(db));
  EXPECT_EQ(h(db), cxx14::hash<bits8>()(bits8(0x5AUL)));

  bits8 h1(0x5AUL);
  bits8 h2;
  for (std::size_t i = 0; i < 8; ++i)
  {
    if (((0x5AUL >> i) & 1UL) != 0)
      h2.set(i);
  }
  EXPECT_EQ(h(h1), h(h2));
  bits0 z;
  EXPECT_EQ(cxx14::hash<bits0>()(z), std::size_t(0));

  // 公开成员可访问。
  bits8 s;
  s.set(0);
  s.set(7);
  s.flip(3);
  EXPECT_TRUE(s[0]);
  EXPECT_TRUE(s[3]);
  EXPECT_TRUE(s[7]);
  s.reset(0);
  EXPECT_FALSE(s[0]);
  EXPECT_EQ(s.to_ullong(), 0x88UL);
  EXPECT_TRUE(s.any());
  EXPECT_FALSE(s.none());
}

TEST(BitsetVirtualFinalCxx14, UserOverrideFinalAndExceptionSemanticsStayIntact)
{
  // 用户 override/final 在 include 本库头之后仍真实生效。
  user_poly_derived derived;
  user_poly_base *base = &derived;
  EXPECT_EQ(base->value(), 9);
  EXPECT_TRUE(std::is_final<user_poly_derived>::value);
  EXPECT_TRUE(std::is_final<user_plain_final>::value);
  EXPECT_TRUE(std::is_polymorphic<user_poly_base>::value);
  EXPECT_TRUE(std::has_virtual_destructor<user_poly_base>::value);

  user_plain_final plain;
  plain.data = 13;
  EXPECT_EQ(plain.data, 13);

  user_noexcept_fn();
  EXPECT_EQ(user_constexpr_value(), 42);

  // bitset 抛出的标准异常可被其标准基类捕获（真实层次）。
  bits8 b;
  bool caught_logic = false;
  try
  {
    b.test(8);
  }
  catch (const std::logic_error&)
  {
    caught_logic = true;
  }
  catch (...)
  {
  }
  EXPECT_TRUE(caught_logic);

  bool caught_range = false;
  try
  {
    b.set(8);
  }
  catch (const std::out_of_range&)
  {
    caught_range = true;
  }
  catch (...)
  {
  }
  EXPECT_TRUE(caught_range);

  bits100 big;
  big.set();
  bool caught_runtime = false;
  try
  {
    big.to_ulong();
  }
  catch (const std::runtime_error&)
  {
    caught_runtime = true;
  }
  catch (...)
  {
  }
  EXPECT_TRUE(caught_runtime);

  bool caught_overflow = false;
  try
  {
    big.to_ullong();
  }
  catch (const std::overflow_error&)
  {
    caught_overflow = true;
  }
  catch (...)
  {
  }
  EXPECT_TRUE(caught_overflow);
}

} // namespace
