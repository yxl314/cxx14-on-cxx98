// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。
//
// 1.1.8 属性审查（标准属性 / 对齐 / TLS）· tuple · C++14 标准模式测试
//
// 审计结论（证据化；详见 docs/验证/1.1.8/tuple.md）：
//   1. 标准属性（K12）：tuple 公开头对 [[noreturn]] / [[deprecated]] /
//      [[carries_dependency]] / CXX14_NORETURN / CXX14_DEPRECATED 均 0 使用；
//      tuple 公开面（tuple 构造/赋值/swap/get/make_tuple/tie/forward_as_tuple/
//      tuple_cat/比较/ignore）全部为正常返回的平凡或值语义操作，无适用
//      [[noreturn]] 声明点；无 [[deprecated]] 公开名；变参展开与比较/转发
//      不涉及 memory_order_consume/kill_dependency 依赖顺序消费点；不伪造
//      可选设施。本 TU 以 -Werror 编译并完整消费公开面作哨兵：若未来给公开
//      API 误加 [[deprecated]] 或 [[noreturn]]，严格档告警/诊断会令编译失败。
//   2. 对齐（K11）：tuple 元素对齐由成员/递归基类自然传递并取最大值；over-
//      aligned 元素（alignas 16/32/64）保持其对齐与尺寸整除（std 对拍）；
//      非 final 空元素 EBO 保持（1.1.7 final 空元素不 EBO 不变）。C++14 无
//      aligned new：over-aligned tuple 的栈/数组/alignas 缓冲/placement new
//      由编译器保证对齐；普通 operator new（heap new）仅保证 max_align_t，
//      GCC 严格档报 -Waligned-new=（B/K11，不伪造 aligned new）；自然对齐
//      tuple 的堆分配满足其对齐。
//   3. cv 空元素（K10）：`tuple<const Empty,int>` / `tuple<volatile Empty,int>`
//      在本库按成员存储（不 EBO，尺寸 > sizeof(int)，不写具体字节数），可用
//      构造/get/比较；GCC 6.4 参考实现 `_Head_base<...,true> : public _Head`
//      对 cv 空类会硬错，宿主 std 4 字节仅作探针观测、不作测试断言基准。
//   4. TLS（K13）：tuple 无公开 TLS API（标准无此接口）、模块内 0 个
//      thread_local/__thread/TLS 载体；C++11+ 用户可自建
//      `thread_local cxx14::tuple<...>`（本 TU 锁定每线程独立状态与地址互异），
//      C++98 无 thread_local 不新增公开 API。
//
// 本文件只 include 公开聚合头与标准库/gtest；不引用 CXX14_DETAIL_* 宏或
// cxx14::detail:: 命名空间（测试纯度 R14）。
// CONTRACT: tuple:K10
// CONTRACT: tuple:K11
// CONTRACT: tuple:K12
// CONTRACT: tuple:K13

#include <cxx14/tuple/tuple.hpp>

#include <gtest/gtest.h>

#include <atomic>
#include <cstddef>
#include <cstdint>
#include <new>
#include <thread>
#include <tuple>
#include <type_traits>
#include <utility>

namespace tuple_attr_test
{

namespace cxx14_std_mode_selfcheck
{
constexpr int tuple_mode_sum() { return 1 + 2 + 3; }
static_assert(tuple_mode_sum() == 6, "必须以 C++14 标准模式编译");
} // namespace cxx14_std_mode_selfcheck

namespace cx = cxx14;

// ---- 测试类型 ----

struct empty_type
{
};

struct final_empty_type final
{
};

inline bool operator==(const empty_type &, const empty_type &) { return true; }
inline bool operator<(const empty_type &, const empty_type &) { return false; }
inline bool operator==(const final_empty_type &, const final_empty_type &)
{
  return true;
}
inline bool operator<(const final_empty_type &, const final_empty_type &)
{
  return false;
}

struct over16
{
  alignas(16) int value;
};

struct over32
{
  alignas(32) int value;
};

struct over64
{
  alignas(64) int value;
};

inline bool operator==(const over16 &a, const over16 &b)
{
  return a.value == b.value;
}
inline bool operator<(const over16 &a, const over16 &b)
{
  return a.value < b.value;
}
inline bool operator==(const over32 &a, const over32 &b)
{
  return a.value == b.value;
}
inline bool operator<(const over32 &a, const over32 &b)
{
  return a.value < b.value;
}
inline bool operator==(const over64 &a, const over64 &b)
{
  return a.value == b.value;
}
inline bool operator<(const over64 &a, const over64 &b)
{
  return a.value < b.value;
}

bool is_aligned_to(const void *pointer, std::size_t alignment)
{
  return (reinterpret_cast<std::uintptr_t>(pointer) % alignment) == 0;
}

// ---- 编译期：对齐 / 布局 / EBO / 类型特征（只断可移植形态与标准语义）----

static_assert(sizeof(cx::tuple<>) == 1, "空 tuple 尺寸 1（既有契约 row 22）");
static_assert(sizeof(cx::tuple<empty_type, int>) == sizeof(int),
              "非 final 空元素保持 EBO（1.1.7 语义不回退）");
static_assert(sizeof(cx::tuple<final_empty_type, int>) > sizeof(int),
              "final 空元素不参与 EBO（1.1.7 语义不回退）");
static_assert(sizeof(cx::tuple<over16, int>) % 16 == 0,
              "over16 元素 tuple 尺寸按 16 对齐取整");
static_assert(alignof(cx::tuple<over16, int>) == 16,
              "over16 元素对齐传递到 tuple");
static_assert(alignof(cx::tuple<over32, int>) == 32,
              "over32（alignas(32)）元素对齐传递到 tuple");
static_assert(sizeof(cx::tuple<over32, int>) % 32 == 0,
              "over32 tuple 尺寸为 32 的倍数");
static_assert(alignof(cx::tuple<over64, char>) == 64,
              "over64（alignas(64)）元素对齐传递到 tuple");
static_assert(sizeof(cx::tuple<over64, char>) % 64 == 0,
              "over64 tuple 尺寸为 64 的倍数");
static_assert(alignof(cx::tuple<over32, over64>) == 64,
              "多 over-aligned 元素取最大对齐");
static_assert(std::alignment_of<cx::tuple<over32, int> >::value == 32,
              "std::alignment_of 观察到同一对齐");
static_assert(alignof(cx::tuple_element<0, cx::tuple<over32, int> >::type) == 32,
              "tuple_element 保留 over-aligned 元素对齐");
static_assert(std::is_same<cx::tuple_element<1, cx::tuple<over32, int> >::type,
                           int>::value,
              "tuple_element 取第 2 元素类型");
static_assert(cx::tuple_size<cx::tuple<over32, int> >::value == 2,
              "tuple_size 元数正确");
static_assert(std::is_same<decltype(cx::make_tuple(over32{1}, 2)),
                           cx::tuple<over32, int> >::value,
              "make_tuple 保留 over-aligned 元素类型（decay 后类型不变）");
static_assert(alignof(decltype(cx::make_tuple(over32{1}, 2))) == 32,
              "make_tuple 结果的 over-aligned 对齐保留");

// K10：cv 空元素可用、按成员存储（非 EBO）；不写具体字节数、不拿宿主 std 当基准。
static_assert(sizeof(cx::tuple<const empty_type, int>) > sizeof(int),
              "B/K10：const 空元素不参与 EBO（本库按成员存储）");
static_assert(sizeof(cx::tuple<volatile empty_type, int>) > sizeof(int),
              "B/K10：volatile 空元素不参与 EBO（本库按成员存储）");
static_assert(std::is_same<cx::tuple_element<0, cx::tuple<const empty_type, int> >::type,
                           const empty_type>::value,
              "const 元素类型由 tuple_element 保留");
static_assert(std::is_same<cx::tuple_element<0, cx::tuple<volatile empty_type, int> >::type,
                           volatile empty_type>::value,
              "volatile 元素类型由 tuple_element 保留");

// ---- 编译期：标准可观察布局与 std::tuple 对拍（仅标准强制/实现定义对齐）----

static_assert(alignof(cx::tuple<int, double>) == alignof(std::tuple<int, double>),
              "自然对齐 tuple 对齐与 std 一致");
static_assert(sizeof(cx::tuple<int, double>) == sizeof(std::tuple<int, double>),
              "非空自然对齐 tuple 尺寸与 std 一致");
static_assert(alignof(cx::tuple<over32, int>) == alignof(std::tuple<over32, int>),
              "over-aligned 元素 tuple 对齐与 std 一致");
static_assert(sizeof(cx::tuple<over32, int>) == sizeof(std::tuple<over32, int>),
              "over-aligned 元素 tuple 尺寸与 std 一致");
static_assert(alignof(cx::tuple<> ) == alignof(std::tuple<>),
              "空 tuple 对齐与 std 一致");
static_assert(sizeof(cx::tuple<>) == sizeof(std::tuple<>),
              "空 tuple 尺寸与 std 一致");

// ---- 线程局部：tuple 作为用户 thread_local 值类型（无库内部 TLS 载体）----

cx::tuple<int, long long> &tls_slot()
{
  static thread_local cx::tuple<int, long long> slot(0, 0);
  return slot;
}

struct tls_snapshot
{
  const void *address;
  int first;
  long long second;
};

// 1.1.8 K12：标准属性零消费点哨兵——完整消费公开面且 -Werror 编译。
TEST(TupleCxx14AttrAlignTls, StandardAttributeSurfaceIsClean)
{
  // 构造函数族 + get / tuple_element / tuple_size
  cx::tuple<int, double> value(1, 2.5);
  ASSERT_EQ(cx::get<0>(value), 1);
  ASSERT_EQ(cx::get<1>(value), 2.5);
  ASSERT_EQ(cx::get<int>(value), 1);
  ASSERT_EQ((cx::tuple_size<cx::tuple<int, double> >::value), 2u);
  static_assert(std::is_same<cx::tuple_element<1, cx::tuple<int, double> >::type,
                             double>::value,
                "tuple_element 类型");
  static_assert(std::is_same<decltype(cx::get<0>(value)), int &>::value,
                "get<I>(lvalue) 返回元素左值引用");

  // 拷贝/移动（tag 载体）与赋值
  cx::tuple<int, double> copied(value);
  cx::tuple<int, double> moved(cx::move(copied));
  ASSERT_EQ(cx::get<0>(moved), 1);
  ASSERT_EQ(cx::get<1>(moved), 2.5);
  cx::tuple<int, double> assigned(0, 0.0);
  assigned = value;
  ASSERT_EQ(cx::get<0>(assigned), 1);

  // tie / ignore / make_tuple / forward_as_tuple / tuple_cat
  int tied_int = 0;
  double tied_double = 0.0;
  cx::tie(tied_int, tied_double) = value;
  ASSERT_EQ(tied_int, 1);
  ASSERT_EQ(tied_double, 2.5);
  cx::tie(tied_int, cx::ignore) = cx::make_tuple(7, 8.5);
  ASSERT_EQ(tied_int, 7);
  cx::ignore = value;

  cx::tuple<long, int> first(cx::make_tuple(3L, 4));
  cx::tuple<char, double> second(cx::make_tuple('x', 6.5));
  cx::tuple<long, int, char, double> joined = cx::tuple_cat(first, second);
  ASSERT_EQ(cx::get<0>(joined), 3L);
  ASSERT_EQ(cx::get<1>(joined), 4);
  ASSERT_EQ(cx::get<2>(joined), 'x');
  ASSERT_EQ(cx::get<3>(joined), 6.5);

  cx::tuple<int &, double &> forwarded = cx::forward_as_tuple(tied_int, tied_double);
  cx::get<0>(forwarded) = 11;
  ASSERT_EQ(tied_int, 11);
  ASSERT_EQ(&cx::get<1>(forwarded), &tied_double);

  // 比较六件套与 swap（成员/自由）
  cx::tuple<int, double> lower(1, 2.5), upper(2, 2.5), same(1, 2.5);
  ASSERT_TRUE(lower == same);
  ASSERT_TRUE(lower != upper);
  ASSERT_TRUE(lower < upper);
  ASSERT_TRUE(lower <= upper);
  ASSERT_TRUE(upper > lower);
  ASSERT_TRUE(upper >= lower);
  lower.swap(upper);
  ASSERT_EQ(cx::get<0>(lower), 2);
  ASSERT_EQ(cx::get<0>(upper), 1);
  cx::swap(lower, upper);
  ASSERT_EQ(cx::get<0>(lower), 1);
  ASSERT_EQ(cx::get<0>(upper), 2);
}

// 1.1.8 K11：over-aligned tuple 布局与正确对齐的存储路径（栈/数组/alignas 缓冲/自然堆）。
TEST(TupleCxx14AttrAlignTls, OverAlignedTupleLayoutAndPlacement)
{
  // 栈对象：编译器按 tuple 自身对齐分配。
  cx::tuple<over16, int> on_stack16(over16{16}, 1);
  cx::tuple<over32, int> on_stack32(over32{32}, 2);
  cx::tuple<over64, char> on_stack64(over64{64}, 'z');
  ASSERT_TRUE(is_aligned_to(&on_stack16, 16));
  ASSERT_TRUE(is_aligned_to(&on_stack32, 32));
  ASSERT_TRUE(is_aligned_to(&on_stack64, 64));
  ASSERT_EQ(cx::get<0>(on_stack32).value, 32);
  ASSERT_EQ(cx::get<1>(on_stack32), 2);

  // 数组：每个元素仍满足 tuples 的 over-aligned 对齐。
  cx::tuple<over32, int> array32[3] = {cx::tuple<over32, int>(over32{1}, 10),
                                       cx::tuple<over32, int>(over32{2}, 20),
                                       cx::tuple<over32, int>(over32{3}, 30)};
  for (std::size_t i = 0; i < 3; ++i)
  {
    ASSERT_TRUE(is_aligned_to(&array32[i], 32));
    ASSERT_EQ(cx::get<0>(array32[i]).value, static_cast<int>(i + 1));
  }

  // alignas 缓冲 + placement new（C++14 下为 over-aligned 对象提供正确对齐存储）。
  alignas(32) unsigned char storage32[sizeof(cx::tuple<over32, int>)];
  cx::tuple<over32, int> *placed32 =
      ::new (static_cast<void *>(storage32)) cx::tuple<over32, int>(over32{7}, 9);
  ASSERT_TRUE(is_aligned_to(placed32, 32));
  ASSERT_EQ(cx::get<0>(*placed32).value, 7);
  ASSERT_EQ(cx::get<1>(*placed32), 9);
  placed32->~tuple();

  alignas(64) unsigned char storage64[sizeof(cx::tuple<over64, char>)];
  cx::tuple<over64, char> *placed64 =
      ::new (static_cast<void *>(storage64)) cx::tuple<over64, char>(over64{8}, 'q');
  ASSERT_TRUE(is_aligned_to(placed64, 64));
  ASSERT_EQ(cx::get<0>(*placed64).value, 8);
  placed64->~tuple();

  // 自然对齐 tuple（对齐 <= max_align_t）：普通 operator new 已保证满足。
  cx::tuple<int, double> *heap_natural = new cx::tuple<int, double>(5, 6.5);
  ASSERT_TRUE(is_aligned_to(heap_natural, alignof(cx::tuple<int, double>)));
  ASSERT_EQ(cx::get<1>(*heap_natural), 6.5);
  delete heap_natural;

  cx::tuple<empty_type, int> *heap_ebo = new cx::tuple<empty_type, int>(empty_type(), 6);
  ASSERT_TRUE(is_aligned_to(heap_ebo, alignof(cx::tuple<empty_type, int>)));
  ASSERT_EQ(cx::get<1>(*heap_ebo), 6);
  delete heap_ebo;

  // 对齐不小于元素：over-aligned 元素的对齐不被 tuple 弱化。
  ASSERT_GE(alignof(cx::tuple<over32, int>), alignof(over32));
  ASSERT_GE(alignof(cx::tuple<over64, char>), alignof(over64));
}

// 1.1.8 K10：cv 空元素与 EBO/final 边界（可移植形态 + 可用性，不写具体字节数）。
TEST(TupleCxx14AttrAlignTls, EboAndCvEmptyBoundary)
{
  empty_type empty;
  cx::tuple<empty_type, int> ebo(empty, 41);
  ASSERT_EQ(cx::get<1>(ebo), 41);
  ASSERT_EQ(sizeof(cx::tuple<empty_type, int>), sizeof(int));

  final_empty_type final_empty;
  cx::tuple<final_empty_type, int> final_slot(final_empty, 42);
  ASSERT_EQ(cx::get<1>(final_slot), 42);
  ASSERT_GT(sizeof(cx::tuple<final_empty_type, int>), sizeof(int));

  // K10：cv 空元素在本库按成员存储（非 EBO），可构造/get/比较/转赋值。
  const empty_type const_empty = empty_type();
  cx::tuple<const empty_type, int> const_slot(const_empty, 43);
  ASSERT_EQ(cx::get<1>(const_slot), 43);
  ASSERT_EQ(cx::get<0>(const_slot), const_empty);
  ASSERT_GT(sizeof(cx::tuple<const empty_type, int>), sizeof(int));

  // volatile 空元素：类型/尺寸/tuple_element 可实例化；逐元素构造不参与测试——
  // C++14 [tuple.cnstr] 前置条件 is_copy_constructible<Ti> 对 volatile E 不成立，
  // 本库以 SFINAE 拒绝（不硬错），GCC 6.4 则因 cv 基类在实例化处硬错。
  static_assert(sizeof(cx::tuple<volatile empty_type, int>) > sizeof(int),
                "volatile 空元素按成员存储（B/K10）");
  static_assert(alignof(cx::tuple<volatile empty_type, int>) == alignof(int),
                "volatile 空元素 tuple 对齐由 int 主导");

  // 同类型空元素各自可寻址（GCC/Itanium 布局；跨平台只断可区分地址）。
  cx::tuple<empty_type, empty_type> two_empties(empty, empty);
  ASSERT_NE(&cx::get<0>(two_empties), &cx::get<1>(two_empties));
  ASSERT_GT(sizeof(cx::tuple<empty_type, empty_type>), 1u);
}

// 1.1.8 K13：TLS 公开 API 缺口下的用户 thread_local tuple —— 每线程独立状态。
TEST(TupleCxx14AttrAlignTls, TlsPerThreadTupleIndependence)
{
  // 主线程槽位与初始值（构造时已初始化）。
  cx::get<0>(tls_slot()) = 1;
  cx::get<1>(tls_slot()) = 10;
  const void *main_address = static_cast<const void *>(&tls_slot());
  ASSERT_TRUE(is_aligned_to(main_address, alignof(cx::tuple<int, long long>)));

  tls_snapshot snapshots[2] = {
      {static_cast<const void *>(0), 0, 0},
      {static_cast<const void *>(0), 0, 0}};

  // 两个工作线程必须同时存活后再比较 TLS 地址：OS 可能复用已结束线程的
  // 栈/TLS 槽位（macOS Homebrew GCC 14 实测会复用），顺序执行时地址相同
  // 并不表示 TLS 不独立；用就绪计数屏障保证地址快照处于并发存活期。
  std::atomic<int> ready(0);
  auto worker = [&snapshots, &ready](int idx, int first_value, int second_value) {
    cx::get<0>(tls_slot()) = first_value;
    cx::get<1>(tls_slot()) = second_value;
    snapshots[idx].address = static_cast<const void *>(&tls_slot());
    snapshots[idx].first = cx::get<0>(tls_slot());
    snapshots[idx].second = cx::get<1>(tls_slot());
    ready.fetch_add(1);
    while (ready.load() != 2)
    {
      std::this_thread::yield();
    }
  };
  std::thread first(worker, 0, 2, 20);
  std::thread second(worker, 1, 3, 30);
  first.join();
  second.join();

  // 每线程看到自己的值；地址互异（TLS 实例相互独立）。
  ASSERT_EQ(snapshots[0].first, 2);
  ASSERT_EQ(snapshots[0].second, 20);
  ASSERT_EQ(snapshots[1].first, 3);
  ASSERT_EQ(snapshots[1].second, 30);
  ASSERT_NE(snapshots[0].address, snapshots[1].address);
  ASSERT_NE(snapshots[0].address, main_address);
  ASSERT_NE(snapshots[1].address, main_address);
  ASSERT_TRUE(is_aligned_to(snapshots[0].address,
                            alignof(cx::tuple<int, long long>)));
  ASSERT_TRUE(is_aligned_to(snapshots[1].address,
                            alignof(cx::tuple<int, long long>)));

  // 线程结束后主线程槽位未被串扰。
  ASSERT_EQ(cx::get<0>(tls_slot()), 1);
  ASSERT_EQ(cx::get<1>(tls_slot()), 10);
}

// 1.1.8 对拍：over-aligned / EBO / 比较 / 工厂与宿主 std::tuple 的标准可观察行为。
TEST(TupleCxx14AttrAlignTls, StdOracleParityForOverAlignedAndEbo)
{
  cx::tuple<over32, int> c(over32{5}, 6);
  std::tuple<over32, int> s(over32{5}, 6);
  ASSERT_EQ(alignof(decltype(c)), alignof(decltype(s)));
  ASSERT_EQ(sizeof(decltype(c)), sizeof(decltype(s)));
  ASSERT_EQ(cx::get<0>(c).value, std::get<0>(s).value);
  ASSERT_EQ(cx::get<1>(c), std::get<1>(s));
  ASSERT_TRUE(cx::get<0>(c) == std::get<0>(s));
  ASSERT_TRUE(cx::get<1>(c) < 7);

  // 空元素 EBO 形态与 std 一致（tuple<Empty,int> == sizeof(int)）。
  cx::tuple<empty_type, int> c_ebo(empty_type(), 8);
  std::tuple<empty_type, int> s_ebo(empty_type(), 8);
  ASSERT_EQ(sizeof(decltype(c_ebo)), sizeof(int));
  ASSERT_EQ(sizeof(decltype(c_ebo)), sizeof(decltype(s_ebo)));
  ASSERT_EQ(cx::get<1>(c_ebo), std::get<1>(s_ebo));

  // make_tuple / tie / 比较：over-aligned 元素与 std 结果类型/对齐/值一致。
  cx::tuple<over64, long> c_made = cx::make_tuple(over64{9}, 10L);
  std::tuple<over64, long> s_made = std::make_tuple(over64{9}, 10L);
  ASSERT_EQ(alignof(decltype(c_made)), alignof(decltype(s_made)));
  ASSERT_EQ(sizeof(decltype(c_made)), sizeof(decltype(s_made)));
  ASSERT_EQ(cx::get<0>(c_made).value, std::get<0>(s_made).value);
  ASSERT_EQ(cx::get<1>(c_made), std::get<1>(s_made));
  ASSERT_TRUE(c_made == decltype(c_made)(over64{9}, 10L));

  over32 tied_value{11};
  cx::tie(tied_value, cx::ignore) = cx::make_tuple(over32{12}, 0);
  ASSERT_EQ(tied_value.value, 12);
  ASSERT_EQ(&cx::get<0>(cx::tie(tied_value, cx::ignore)), &tied_value);

  // tuple_cat 保留 over-aligned 元素类型与对齐（不 decay、不弱化）。
  cx::tuple<over32, char> c_cat =
      cx::tuple_cat(cx::make_tuple(over32{13}), cx::make_tuple('k'));
  ASSERT_EQ(alignof(decltype(c_cat)), alignof(over32));
  ASSERT_EQ(cx::get<0>(c_cat).value, 13);
  ASSERT_EQ(cx::get<1>(c_cat), 'k');
}

} // namespace tuple_attr_test
