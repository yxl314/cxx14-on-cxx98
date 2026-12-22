// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// variadic · C++14 标准模式测试（1.1.8 标准属性 / 对齐 / TLS 审查）
//
// 1.1.8 审计结论（证据见 docs/验证/1.1.8/variadic.md）：
//   * 标准属性零消费点（B1）：`include/cxx14/variadic/` 两公开头对
//     `[[noreturn]]` / `[[deprecated]]` / `[[carries_dependency]]` 均 0 命中，
//     `CXX14_NORETURN` / `CXX14_ALIGNAS` / `CXX14_ALIGNOF` 亦 0 使用；公开面
//     （元查询、类型表变换、construct 0/1/8 元、tag 前向声明、宏族）不依赖任何
//     标准属性即可在严格档完整使用；本 TU 不定义 [[deprecated]]/[[noreturn]]
//     哨兵函数（依赖标准属性诊断的探针见报告 §2/§7）。
//   * 对齐（B2）：`null_type` / `typelist` / `tuple_size` / `tuple_element` /
//     `contains` / `index_of` / `push_front` / `push_back` / `concat` /
//     `construct` 载体都是仅含 typedef/enum/静态函数的空类型（自然对齐 1），
//     头内无 `alignas` / `alignof` / `aligned_storage` / `max_align_t` 包装；
//     `construct::in_place` 直接 `::new (storage) T(...)`，对 `alignas(32/64)`
//     目标按目标对齐落位；`construct::apply` 直接 `new T(...)`，对基本对齐目标
//     按自然对齐返回；over-aligned 目标的堆构造属 B2 边界（C++14 无 aligned
//     new；g++ 严格档 `-Werror=aligned-new=` 报错，见报告 §2/§7），不在本 TU
//     对 over-aligned 堆 apply 做对齐断言。
//   * TLS（B3）：库不提供公开 TLS API、头内无 `thread_local` / `__thread` 内部
//     载体；用户按 C++11+ 可自建 thread_local 载体，本例把 `construct::in_place`
//     用于 thread_local 对齐存储并对每线程独立值/构造计数做隔离验证；C++98 无
//     可用 TLS 载体（负向固化），TLS 不豁免默认构造约束（负向固化）。
//
// 本文件只 include 公开聚合头与标准库/gtest；不引用 CXX14_DETAIL_* 宏、
// 不按平台/编译器/标准宏做条件编译。
//
// 契约标记（docs/test-contract/variadic.md §1.4 B 类边界，task-205 登记）：
// CONTRACT: variadic:B1
// CONTRACT: variadic:B2
// CONTRACT: variadic:B3

#include <cxx14/variadic/variadic.hpp>

#include <cstddef>
#include <cstdint>
#include <new>
#include <thread>
#include <type_traits>

#include <gtest/gtest.h>

namespace {

namespace cxx14_std_mode_selfcheck {
constexpr int sum_to_six() { return 1 + 2 + 3; }
static_assert(sum_to_six() == 6, "必须以 C++14 标准模式编译");
} // namespace cxx14_std_mode_selfcheck

// 探针类型：over-aligned 目标（alignas 32/64）、自然基本对齐目标、8 元目标、
// TLS 目标。目标类型由调用方指定，construct 只做 new T(...) / placement new。
struct alignas(32) over_aligned_32 {
  int value;
  over_aligned_32() : value(0) {}
  explicit over_aligned_32(int value_) : value(value_) {}
};

struct alignas(64) over_aligned_64 {
  int value;
  over_aligned_64() : value(0) {}
  explicit over_aligned_64(int value_) : value(value_) {}
};

struct long_double_target {
  long double value;
  explicit long_double_target(long double value_) : value(value_) {}
};

struct eight_target {
  int a;
  long b;
  double c;
  char d;
  short e;
  long f;
  float g;
  int h;
  eight_target(int a_, long b_, double c_, char d_, short e_, long f_, float g_,
               int h_)
      : a(a_), b(b_), c(c_), d(d_), e(e_), f(f_), g(g_), h(h_) {}
};

struct tls_target {
  int value;
  long tag;
  tls_target(int value_, long tag_) : value(value_), tag(tag_) {
    ++tls_constructed_count();
  }
  ~tls_target() { ++tls_destroyed_count(); }
  static int &tls_constructed_count() {
    thread_local int count = 0;
    return count;
  }
  static int &tls_destroyed_count() {
    thread_local int count = 0;
    return count;
  }
};

// 公开类型表别名：1 / 2 / 3 / 8 元（固定元数宏与统一入口各验一次）。
typedef ::cxx14::typelist<int> tl1;
typedef CXX14_TYPELIST_2(int, long) tl2;
typedef CXX14_TYPELIST_3(int, long, char) tl3;
typedef CXX14_TYPELIST_8(int, long, double, char, short, long, float, int) tl8;
typedef CXX14_TYPELIST(int, long, char) unified_tl3;
typedef ::cxx14::typelist<long double, ::cxx14::null_type> ld_tl;
typedef ::cxx14::typelist<double, ::cxx14::null_type> d_tl;

inline bool is_aligned_to(const void *pointer, ::std::size_t alignment) {
  return reinterpret_cast<::std::uintptr_t>(pointer) % alignment == 0;
}

// TLS 每线程独立载体：对齐存储 + 构造/析构计数（函数内 thread_local，各线程
// 独立初始化；C++14 仅用户侧自建，库不提供公开 TLS API）。
inline unsigned char *tls_storage() {
  alignas(tls_target) thread_local unsigned char storage[sizeof(tls_target)];
  return storage;
}

// ---------------------------------------------------------------------------
// B1 标准属性零消费点：公开面完整可用。
// ---------------------------------------------------------------------------
static_assert((::cxx14::tuple_size<::cxx14::null_type>::value == 0u),
              "tuple_size<null_type> == 0");
static_assert((::cxx14::tuple_size<tl1>::value == 1u), "tuple_size<tl1> == 1");
static_assert((::cxx14::tuple_size<tl3>::value == 3u), "tuple_size<tl3> == 3");
static_assert((::cxx14::tuple_size<tl8>::value == 8u), "tuple_size<tl8> == 8");
static_assert((::cxx14::tuple_size<const tl8>::value == 8u),
              "tuple_size<const tl8> 转发 == 8");
static_assert((::cxx14::tuple_size<volatile tl3>::value == 3u),
              "tuple_size<volatile tl3> 转发 == 3");
static_assert((::cxx14::tuple_size<const volatile tl1>::value == 1u),
              "tuple_size<const volatile tl1> 转发 == 1");
static_assert((::cxx14::tuple_size<unified_tl3>::value == 3u),
              "CXX14_TYPELIST(...) 生成的类型表可查询");
static_assert(::std::is_same<unified_tl3, tl3>::value,
              "CXX14_TYPELIST(...) 与固定元数宏生成同一类型");

static_assert(::std::is_same<::cxx14::tuple_element<0, tl8>::type, int>::value,
              "tuple_element<0, tl8> == int");
static_assert(::std::is_same<::cxx14::tuple_element<4, tl8>::type, short>::value,
              "tuple_element<4, tl8> == short");
static_assert(::std::is_same<::cxx14::tuple_element<7, tl8>::type, int>::value,
              "tuple_element<7, tl8> == int");
static_assert(
    ::std::is_same<::cxx14::tuple_element<0, unified_tl3>::type, int>::value,
    "tuple_element<0, unified_tl3> == int");

static_assert((::cxx14::contains<tl8, short>::value), "contains<tl8, short>");
static_assert((::cxx14::contains<tl8, int>::value), "contains<tl8, int>");
static_assert((!::cxx14::contains<tl8, void>::value),
              "contains<tl8, void> 不命中");
static_assert((::cxx14::contains<const tl8, double>::value),
              "contains<const tl8, double> 转发命中");
static_assert((::cxx14::contains<volatile tl8, char>::value),
              "contains<volatile tl8, char> 转发命中");

static_assert((::cxx14::index_of<tl8, int>::value == 0u),
              "index_of<tl8, int> == 0（首次命中）");
static_assert((::cxx14::index_of<tl8, short>::value == 4u),
              "index_of<tl8, short> == 4");
static_assert((::cxx14::index_of<tl8, void>::value == 8u),
              "index_of<tl8, void> == 表长 8（未命中哨兵）");
static_assert((::cxx14::index_of<const tl8, short>::value == 4u),
              "index_of<const tl8, short> 转发 == 4");

typedef ::cxx14::push_front<tl2, char>::type pf_t;
typedef ::cxx14::push_back<tl2, char>::type pb_t;
typedef ::cxx14::concat<tl1, tl1>::type cat_t;
static_assert((::cxx14::tuple_size<pf_t>::value == 3u),
              "push_front 结果 3 元");
static_assert((::cxx14::tuple_size<pb_t>::value == 3u),
              "push_back 结果 3 元");
static_assert((::cxx14::tuple_size<cat_t>::value == 2u), "concat 结果 2 元");
static_assert(::std::is_same<::cxx14::tuple_element<0, pf_t>::type, char>::value,
              "push_front 首元为 char");
static_assert(::std::is_same<::cxx14::tuple_element<2, pb_t>::type, char>::value,
              "push_back 末元为 char");
static_assert(::std::is_same<::cxx14::tuple_element<1, cat_t>::type, int>::value,
              "concat 第二元为 int");
static_assert(
    ::std::is_same<::cxx14::push_front<::cxx14::null_type, int>::type,
                   tl1>::value,
    "push_front<null_type, int> == typelist<int>");
static_assert(
    ::std::is_same<::cxx14::push_back<::cxx14::null_type, int>::type,
                   tl1>::value,
    "push_back<null_type, int> == typelist<int>");

// construct 公开别名与元数（0 / 1 / 8 元）。
static_assert((::cxx14::variadic::construct<int, ::cxx14::null_type>::arity ==
               0),
              "construct 0 元 arity == 0");
static_assert((::cxx14::variadic::construct<int, tl1>::arity == 1),
              "construct 1 元 arity == 1");
static_assert((::cxx14::variadic::construct<eight_target, tl8>::arity == 8),
              "construct 8 元 arity == 8");
static_assert(
    ::std::is_same<
        ::cxx14::variadic::construct<int, ::cxx14::null_type>::value_type,
        int>::value,
    "0 元 value_type == int");
static_assert(
    ::std::is_same<::cxx14::variadic::construct<int, tl1>::typelist_type,
                   tl1>::value,
    "1 元 typelist_type == tl1");
static_assert(
    ::std::is_same<::cxx14::variadic::construct<eight_target, tl8>::typelist_type,
                   tl8>::value,
    "8 元 typelist_type == tl8");
static_assert(
    ::std::is_same<::cxx14::variadic::construct<int, tl1>::param1,
                   const int &>::value,
    "1 元 param1 == const int&");
static_assert(
    ::std::is_same<::cxx14::variadic::construct<eight_target, tl8>::param3,
                   const double &>::value,
    "8 元 param3 == const double&");
static_assert(
    ::std::is_same<::cxx14::variadic::construct<eight_target, tl8>::param8,
                   const int &>::value,
    "8 元 param8 == const int&");

// 宏族公开面：固定元数 1..3/8、统一入口、计数 1/3/8。
static_assert(
    ::std::is_same<CXX14_TYPELIST_1(int), tl1>::value,
    "CXX14_TYPELIST_1(int) == tl1");
static_assert(
    ::std::is_same<CXX14_TYPELIST_3(int, long, char), tl3>::value,
    "CXX14_TYPELIST_3 == tl3");
static_assert((CXX14_PP_NARG(int) == 1), "CXX14_PP_NARG(int) == 1");
static_assert((CXX14_PP_NARG(int, long, char) == 3),
              "CXX14_PP_NARG(int, long, char) == 3");
static_assert(
    (CXX14_PP_NARG(int, long, double, char, short, long, float, int) == 8),
    "CXX14_PP_NARG(8 个类型) == 8");

// ---------------------------------------------------------------------------
// B2 对齐：元载体为空类型（自然对齐 1），无 alignas/alignof 包装；目标侧
// over-aligned / 基本对齐各自按声明对齐落位。
// ---------------------------------------------------------------------------
static_assert((alignof(::cxx14::null_type) == 1u),
              "null_type 空类型自然对齐 1");
static_assert((alignof(tl1) == 1u), "typelist<int> 空类型自然对齐 1");
static_assert((alignof(tl8) == 1u), "typelist<8 元> 空类型自然对齐 1");
static_assert((alignof(::cxx14::tuple_size<tl8>) == 1u),
              "tuple_size 空类型自然对齐 1");
static_assert((alignof(::cxx14::tuple_element<0, tl8>) == 1u),
              "tuple_element 空类型自然对齐 1");
static_assert((alignof(::cxx14::contains<tl8, int>) == 1u),
              "contains 空类型自然对齐 1");
static_assert((alignof(::cxx14::index_of<tl8, int>) == 1u),
              "index_of 空类型自然对齐 1");
static_assert((alignof(pf_t) == 1u), "push_front 结果空类型自然对齐 1");
static_assert((alignof(pb_t) == 1u), "push_back 结果空类型自然对齐 1");
static_assert((alignof(cat_t) == 1u), "concat 结果空类型自然对齐 1");
static_assert(
    (alignof(::cxx14::variadic::construct<int, ::cxx14::null_type>) == 1u),
    "construct 0 元载体自然对齐 1");
static_assert((alignof(::cxx14::variadic::construct<int, tl1>) == 1u),
              "construct 1 元载体自然对齐 1");
static_assert((alignof(::cxx14::variadic::construct<eight_target, tl8>) == 1u),
              "construct 8 元载体自然对齐 1");

static_assert(::std::is_empty<::cxx14::null_type>::value, "null_type 空");
static_assert(::std::is_empty<tl8>::value, "typelist 空");
static_assert(::std::is_empty<::cxx14::tuple_size<tl8> >::value,
              "tuple_size 空");
static_assert(::std::is_empty<::cxx14::tuple_element<0, tl8> >::value,
              "tuple_element 空");
static_assert(::std::is_empty<::cxx14::contains<tl8, int> >::value,
              "contains 空");
static_assert(::std::is_empty<::cxx14::index_of<tl8, int> >::value,
              "index_of 空");
static_assert(::std::is_empty<::cxx14::variadic::construct<eight_target, tl8> >::value,
              "construct 8 元载体空");
static_assert(::std::is_empty<pf_t>::value, "push_front 结果空");
static_assert(::std::is_empty<pb_t>::value, "push_back 结果空");
static_assert(::std::is_empty<cat_t>::value, "concat 结果空");

static_assert((alignof(::std::max_align_t) >= alignof(long double)),
              "max_align_t 覆盖 long double 自然对齐");
static_assert((alignof(long_double_target) == alignof(long double)),
              "long_double_target 自然对齐 == alignof(long double)");
static_assert((alignof(long_double_target) <= alignof(::std::max_align_t)),
              "long_double_target 属基本对齐（<= max_align_t）");
static_assert((alignof(eight_target) <= alignof(::std::max_align_t)),
              "eight_target 属基本对齐（<= max_align_t）");
static_assert((alignof(over_aligned_32) == 32u),
              "over_aligned_32 目标对齐 32");
static_assert((alignof(over_aligned_64) == 64u),
              "over_aligned_64 目标对齐 64");
static_assert(
    (alignof(::std::aligned_storage<sizeof(over_aligned_32),
                                    alignof(over_aligned_32)>::type) >=
     alignof(over_aligned_32)),
    "aligned_storage 至少与 over_aligned_32 同对齐");
static_assert((alignof(tls_target) == alignof(long)),
              "tls_target 自然对齐 == alignof(long)");

// ---------------------------------------------------------------------------
// B3 TLS：无公开 TLS API；每线程独立 thread_local 存储 + 构造/析构计数。
// ---------------------------------------------------------------------------
typedef ::cxx14::variadic::construct<
    tls_target, ::cxx14::typelist<int, ::cxx14::typelist<long, ::cxx14::null_type> > >
    construct_tls_t;
static_assert((construct_tls_t::arity == 2), "construct_tls_t 为 2 元");

TEST(VariadicCxx14AttrAlignTls, MetaCarriersHaveNaturalAlignmentAndNoOverAlignment) {
  EXPECT_EQ(1u, alignof(::cxx14::null_type));
  EXPECT_EQ(1u, alignof(tl1));
  EXPECT_EQ(1u, alignof(tl8));
  EXPECT_EQ(1u, alignof(::cxx14::tuple_size<tl8>));
  EXPECT_EQ(1u, (alignof(::cxx14::tuple_element<0, tl8>)));
  EXPECT_EQ(1u, (alignof(::cxx14::contains<tl8, int>)));
  EXPECT_EQ(1u, (alignof(::cxx14::index_of<tl8, int>)));
  EXPECT_EQ(1u, alignof(pf_t));
  EXPECT_EQ(1u, alignof(pb_t));
  EXPECT_EQ(1u, alignof(cat_t));
  EXPECT_EQ(1u, (alignof(::cxx14::variadic::construct<int, ::cxx14::null_type>)));
  EXPECT_EQ(1u, (alignof(::cxx14::variadic::construct<int, tl1>)));
  EXPECT_EQ(1u, (alignof(::cxx14::variadic::construct<eight_target, tl8>)));
  EXPECT_TRUE((::std::is_empty<::cxx14::null_type>::value));
  EXPECT_TRUE((::std::is_empty<tl8>::value));
  EXPECT_TRUE((::std::is_empty<::cxx14::tuple_size<tl8> >::value));
  EXPECT_TRUE(
      (::std::is_empty<::cxx14::variadic::construct<eight_target, tl8> >::value));
  EXPECT_TRUE((::std::is_empty<pf_t>::value));
  EXPECT_TRUE((::std::is_empty<pb_t>::value));
  EXPECT_TRUE((::std::is_empty<cat_t>::value));
}

TEST(VariadicCxx14AttrAlignTls,
     InPlaceRespectsTargetAlignmentIncludingOverAlignedCarriers) {
  // 1 元：over_aligned_32 构造进 alignas(32) 原始缓冲，落位地址对齐 32。
  alignas(over_aligned_32) unsigned char buffer32[sizeof(over_aligned_32)];
  over_aligned_32 *placed32 =
      ::cxx14::variadic::construct<over_aligned_32, tl1>::in_place(buffer32, 7);
  EXPECT_EQ(static_cast<const void *>(buffer32),
            static_cast<const void *>(placed32));
  EXPECT_TRUE(is_aligned_to(placed32, alignof(over_aligned_32)));
  EXPECT_EQ(7, placed32->value);
  placed32->~over_aligned_32();

  // 0 元：over_aligned_64 构造进 alignas(64) 原始缓冲，默认构造值 0。
  alignas(over_aligned_64) unsigned char buffer64[sizeof(over_aligned_64)];
  over_aligned_64 *placed64 =
      ::cxx14::variadic::construct<over_aligned_64, ::cxx14::null_type>::in_place(
          buffer64);
  EXPECT_EQ(static_cast<const void *>(buffer64),
            static_cast<const void *>(placed64));
  EXPECT_TRUE(is_aligned_to(placed64, alignof(over_aligned_64)));
  EXPECT_EQ(0, placed64->value);
  placed64->~over_aligned_64();

  // std::aligned_storage<..., alignof(over_aligned_32)> 作为 in_place 存储。
  typedef ::std::aligned_storage<sizeof(over_aligned_32),
                                 alignof(over_aligned_32)>::type storage_32;
  storage_32 storage;
  over_aligned_32 *placed_storage =
      ::cxx14::variadic::construct<over_aligned_32, tl1>::in_place(&storage, 19);
  EXPECT_TRUE(is_aligned_to(placed_storage, alignof(over_aligned_32)));
  EXPECT_EQ(19, placed_storage->value);
  placed_storage->~over_aligned_32();

  // 8 元：eight_target 构造进 alignas(eight_target) 缓冲，按自然对齐落位。
  alignas(eight_target) unsigned char buffer8[sizeof(eight_target)];
  eight_target *placed8 =
      ::cxx14::variadic::construct<eight_target, tl8>::in_place(
          buffer8, 1, 2L, 3.5, 'e', static_cast<short>(5), 6L, 7.5f, 8);
  EXPECT_EQ(static_cast<const void *>(buffer8),
            static_cast<const void *>(placed8));
  EXPECT_TRUE(is_aligned_to(placed8, alignof(eight_target)));
  EXPECT_EQ(1, placed8->a);
  EXPECT_EQ(2L, placed8->b);
  EXPECT_EQ(3.5, placed8->c);
  EXPECT_EQ('e', placed8->d);
  EXPECT_EQ(static_cast<short>(5), placed8->e);
  EXPECT_EQ(6L, placed8->f);
  EXPECT_EQ(7.5f, placed8->g);
  EXPECT_EQ(8, placed8->h);
  placed8->~eight_target();

  // long double 目标：自然对齐由成员决定（>= alignof(long double)）。
  alignas(long_double_target) unsigned char buffer_ld[sizeof(long_double_target)];
  long_double_target *placed_ld =
      ::cxx14::variadic::construct<long_double_target, ld_tl>::in_place(
          buffer_ld, 2.5L);
  EXPECT_TRUE(is_aligned_to(placed_ld, alignof(long double)));
  EXPECT_EQ(2.5L, placed_ld->value);
  placed_ld->~long_double_target();
}

TEST(VariadicCxx14AttrAlignTls, ApplyUsesNaturalAlignmentForFundamentalTargets) {
  // 基本对齐目标：new T(...) 返回的地址满足自然对齐。
  int *int_pointer = ::cxx14::variadic::construct<int, tl1>::apply(42);
  EXPECT_TRUE(is_aligned_to(int_pointer, alignof(int)));
  EXPECT_EQ(42, *int_pointer);
  delete int_pointer;

  // 1 元左值族：非 const 左值走 A& 重载，目标按值接收。
  int source = 9;
  int *lvalue_pointer = ::cxx14::variadic::construct<int, tl1>::apply(source);
  EXPECT_TRUE(is_aligned_to(lvalue_pointer, alignof(int)));
  EXPECT_EQ(9, *lvalue_pointer);
  delete lvalue_pointer;

  double *double_pointer = ::cxx14::variadic::construct<double, d_tl>::apply(4.5);
  EXPECT_TRUE(is_aligned_to(double_pointer, alignof(double)));
  EXPECT_EQ(4.5, *double_pointer);
  delete double_pointer;

  long_double_target *ld_pointer =
      ::cxx14::variadic::construct<long_double_target, ld_tl>::apply(2.5L);
  EXPECT_TRUE(is_aligned_to(ld_pointer, alignof(long_double_target)));
  EXPECT_EQ(2.5L, ld_pointer->value);
  delete ld_pointer;

  // 8 元：new eight_target(8 实参) 按自然对齐返回。
  eight_target *eight_pointer =
      ::cxx14::variadic::construct<eight_target, tl8>::apply(
          1, 2L, 3.5, 'e', static_cast<short>(5), 6L, 7.5f, 8);
  EXPECT_TRUE(is_aligned_to(eight_pointer, alignof(eight_target)));
  EXPECT_EQ(8, eight_pointer->h);
  delete eight_pointer;

  // 注：over-aligned 目标的堆 apply 不在此断言（B2 边界；C++14 无 aligned new，
  // g++ 严格档对 over-aligned new 报 -Werror=aligned-new=，见报告 §2/§7）。
}

TEST(VariadicCxx14AttrAlignTls,
     ThreadLocalStorageCarriesIndependentConstructedTargets) {
  unsigned char *main_storage = tls_storage();
  EXPECT_TRUE(is_aligned_to(main_storage, alignof(tls_target)));
  // 计数为函数内 thread_local：--gtest_repeat 同线程重复运行时以基线偏移断言
  // （首轮基线为 0/0；工作线程为新线程，其 TLS 计数必从 0/0 起步）。
  const int base_constructed = tls_target::tls_constructed_count();
  const int base_destroyed = tls_target::tls_destroyed_count();

  tls_target *main_target = construct_tls_t::in_place(main_storage, 7, 11L);
  EXPECT_EQ(static_cast<const void *>(main_storage),
            static_cast<const void *>(main_target));
  EXPECT_EQ(7, main_target->value);
  EXPECT_EQ(11L, main_target->tag);
  EXPECT_EQ(base_constructed + 1, tls_target::tls_constructed_count());
  EXPECT_EQ(base_destroyed, tls_target::tls_destroyed_count());

  bool worker_ok = false;
  const unsigned char *main_address = main_storage;
  std::thread worker([main_address, &worker_ok]() {
    unsigned char *worker_storage = tls_storage();
    const bool aligned =
        is_aligned_to(worker_storage, alignof(tls_target));
    const bool distinct = static_cast<const void *>(worker_storage) !=
                          static_cast<const void *>(main_address);
    const bool fresh = (tls_target::tls_constructed_count() == 0) &&
                       (tls_target::tls_destroyed_count() == 0);
    tls_target *worker_target =
        construct_tls_t::in_place(worker_storage, 21, 31L);
    const bool constructed =
        (static_cast<const void *>(worker_target) ==
         static_cast<const void *>(worker_storage)) &&
        (worker_target->value == 21) && (worker_target->tag == 31L) &&
        (tls_target::tls_constructed_count() == 1) &&
        (tls_target::tls_destroyed_count() == 0);
    worker_target->value = 121;
    const bool mutated = (worker_target->value == 121);
    worker_target->~tls_target();
    const bool destroyed = (tls_target::tls_constructed_count() == 1) &&
                           (tls_target::tls_destroyed_count() == 1);
    worker_ok = aligned && distinct && fresh && constructed && mutated &&
                destroyed;
  });
  worker.join();
  EXPECT_TRUE(worker_ok);

  // 主线程 TLS 实例不受工作线程构造/改写/析构影响。
  EXPECT_EQ(7, main_target->value);
  EXPECT_EQ(11L, main_target->tag);
  EXPECT_EQ(base_constructed + 1, tls_target::tls_constructed_count());
  EXPECT_EQ(base_destroyed, tls_target::tls_destroyed_count());
  main_target->~tls_target();
  EXPECT_EQ(base_destroyed + 1, tls_target::tls_destroyed_count());
}

TEST(VariadicCxx14AttrAlignTls,
     PublicSurfaceIsUsableWithoutStandardAttributeConsumption) {
  // 元查询公开面。
  EXPECT_EQ(0u, (::cxx14::tuple_size<::cxx14::null_type>::value));
  EXPECT_EQ(1u, (::cxx14::tuple_size<tl1>::value));
  EXPECT_EQ(3u, (::cxx14::tuple_size<tl3>::value));
  EXPECT_EQ(8u, (::cxx14::tuple_size<tl8>::value));
  EXPECT_EQ(8u, (::cxx14::tuple_size<const tl8>::value));
  EXPECT_EQ(3u, (::cxx14::tuple_size<volatile tl3>::value));
  EXPECT_TRUE((::cxx14::contains<tl8, short>::value));
  EXPECT_TRUE((::cxx14::contains<tl8, int>::value));
  EXPECT_FALSE((::cxx14::contains<tl8, void>::value));
  EXPECT_TRUE((::cxx14::contains<const tl8, double>::value));
  EXPECT_EQ(0u, (::cxx14::index_of<tl8, int>::value));
  EXPECT_EQ(4u, (::cxx14::index_of<tl8, short>::value));
  EXPECT_EQ(8u, (::cxx14::index_of<tl8, void>::value));
  EXPECT_EQ(8u, (::cxx14::index_of<tl8, void>::npos));
  EXPECT_EQ(2u, (::cxx14::index_of<const tl3, char>::value));
  EXPECT_EQ(3u, (::cxx14::index_of<const tl3, char>::npos));

  // 类型表变换公开面。
  EXPECT_EQ(3u, (::cxx14::tuple_size<pf_t>::value));
  EXPECT_EQ(3u, (::cxx14::tuple_size<pb_t>::value));
  EXPECT_EQ(2u, (::cxx14::tuple_size<cat_t>::value));

  // tag 仅前向声明（不完整类型）：公开面可持有指针，不解引用。
  ::cxx14::tag<over_aligned_32> *tag_pointer = 0;
  EXPECT_TRUE(tag_pointer == 0);

  // construct 0 元：apply / in_place。
  int *zero = ::cxx14::variadic::construct<int, ::cxx14::null_type>::apply();
  EXPECT_TRUE(is_aligned_to(zero, alignof(int)));
  EXPECT_EQ(0, *zero);
  delete zero;
  alignas(int) unsigned char zero_storage[sizeof(int)];
  int *zero_placed =
      ::cxx14::variadic::construct<int, ::cxx14::null_type>::in_place(
          zero_storage);
  EXPECT_TRUE(is_aligned_to(zero_placed, alignof(int)));
  EXPECT_EQ(0, *zero_placed);

  // construct 1 元：apply / in_place。
  int *one = ::cxx14::variadic::construct<int, tl1>::apply(31);
  EXPECT_TRUE(is_aligned_to(one, alignof(int)));
  EXPECT_EQ(31, *one);
  delete one;
  alignas(int) unsigned char one_storage[sizeof(int)];
  int *one_placed = ::cxx14::variadic::construct<int, tl1>::in_place(one_storage,
                                                                     17);
  EXPECT_TRUE(is_aligned_to(one_placed, alignof(int)));
  EXPECT_EQ(17, *one_placed);

  // construct 8 元：apply 全参透传。
  eight_target *eight = ::cxx14::variadic::construct<eight_target, tl8>::apply(
      1, 2L, 3.5, 'e', static_cast<short>(5), 6L, 7.5f, 8);
  EXPECT_TRUE(is_aligned_to(eight, alignof(eight_target)));
  EXPECT_EQ(1, eight->a);
  EXPECT_EQ(8, eight->h);
  delete eight;
}

} // namespace
