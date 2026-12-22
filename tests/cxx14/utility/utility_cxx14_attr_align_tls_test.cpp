// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。
//
// 1.1.8 属性审查（标准属性 / 对齐 / TLS）· utility · C++14 标准模式测试
//
// 审计结论（证据化；详见 docs/验证/1.1.8/utility.md）：
//   1. 标准属性（B1）：utility 公开头（utility.hpp 319 行、index_sequence.hpp
//      201 行）与 pair 实体（detail/container/pair.hpp 818 行，只经公开入口
//      观察）对 [[noreturn]] / [[deprecated]] / [[carries_dependency]] /
//      CXX14_NORETURN / CXX14_ALIGNAS / CXX14_ALIGNOF / CXX14_ALIGNED 均
//      0 使用；不抛成员用 CXX14_DETAIL_NOEXCEPT（22 处，C++14 noexcept /
//      C++98 throw()），不是 noreturn 声明点（不抛 != 不返回）；无废弃接口、
//      无依赖顺序消费点，不伪造可选设施。T0（attributes.hpp）在 C++14 将
//      CXX14_NORETURN / CXX14_ALIGNAS / CXX14_ALIGNOF 映射为标准拼写（本 TU
//      不引用内部宏，只消费公开头）；本 TU 以 -Werror 编译并完整调用公开面，
//      若未来给公开 API 加 [[deprecated]] 或误加 [[noreturn]]，默认开启的
//      deprecated 告警 / noreturn 诊断会直接令编译失败（B1 的编译期哨兵）。
//   2. 对齐（B2）：pair<T1,T2> 仅两个数据成员 first/second（无基类、无 vptr、
//      无对齐指示符），自然对齐 == max(元素对齐) == 宿主 std::pair 对齐；
//      pair<int,int> 对齐 4、pair<double,int> 8、pair<alignas(32),int> 32、
//      pair<int,alignas(64)> 64、空元素对 1；piecewise_construct_t /
//      integer_sequence / index_sequence 等空载体对齐 1；alignas(pair) 缓冲、
//      std::aligned_storage<sizeof, alignof> 与普通 operator new 均满足对齐；
//      alignas(32/64) 元素的 pair 栈/静态存储对齐由编译器保证。C++14 无
//      aligned-new，over-aligned 堆分配不由库保证（B2，见报告 §2）。
//   3. TLS（B3）：公开 API 无 thread_local 声明、模块内无 TLS 载体
//      （piecewise_construct 为命名空间静态 const 对象，非 TLS）；C++11+ 用户
//      可自建 thread_local cxx14::pair（本 TU 锁定每线程独立实例、值正确、
//      线程间互不串扰）；TLS 不豁免元素默认构造（负向
//      neg_utility_thread_local_no_default_ctor.cpp 与报告 §3）；C++98 无
//      thread_local。
//
// 本文件只 include 公开聚合头与标准库/gtest；不引用 CXX14_DETAIL_* 宏或
// cxx14::detail:: 命名空间（测试纯度 R14）。
// CONTRACT: utility:B1
// CONTRACT: utility:B2
// CONTRACT: utility:B3

#include <cxx14/utility/utility.hpp>
#include <gtest/gtest.h>

#include <cstddef>
#include <cstdint>
#include <new>
#include <thread>
#include <type_traits>
#include <utility>

namespace {

namespace cxx14_std_mode_selfcheck {
constexpr int sum_to_six() { return 1 + 2 + 3; }
static_assert(sum_to_six() == 6, "必须以 C++14 标准模式编译");
} // namespace cxx14_std_mode_selfcheck

struct alignas(32) over_aligned_32 {
  int value;
};

struct alignas(64) over_aligned_64 {
  int value;
};

struct empty_element_a {};
struct empty_element_b {};

typedef ::cxx14::pair<int, int> pair_ii;
typedef ::cxx14::pair<double, int> pair_di;
typedef ::cxx14::pair<over_aligned_32, int> pair_oa32;
typedef ::cxx14::pair<int, over_aligned_64> pair_oa64;
typedef ::cxx14::pair<empty_element_a, empty_element_b> pair_empty;

// B2：pair 自然对齐 == 元素最大对齐；over-aligned 元素由 pair 自然携带。
static_assert(alignof(pair_ii) == alignof(int),
              "pair<int,int> 对齐 == int 对齐");
static_assert(alignof(pair_ii) == alignof(::std::pair<int, int>),
              "pair<int,int> 自然对齐 == 宿主 std::pair 对齐");
static_assert(alignof(pair_di) == alignof(double),
              "pair<double,int> 对齐 == double 对齐");
static_assert(alignof(pair_di) == alignof(::std::pair<double, int>),
              "pair<double,int> 自然对齐 == 宿主 std::pair 对齐");
static_assert(alignof(pair_oa32) == 32,
              "pair<alignas(32) 元素,int> 对齐 32（元素对齐由 pair 自然携带）");
static_assert(alignof(pair_oa64) == 64,
              "pair<int,alignas(64) 元素> 对齐 64");
static_assert(alignof(pair_empty) == 1,
              "空元素 pair 对齐 1（无过对齐包装）");
static_assert(alignof(::std::pair<empty_element_a, empty_element_b>) == 1,
              "宿主空元素 std::pair 对齐 1（对拍）");
static_assert(::std::is_standard_layout<pair_ii>::value,
              "pair<int,int> 标准布局");
static_assert(::std::is_standard_layout<pair_oa32>::value,
              "pair<over-aligned,int> 标准布局");
static_assert(alignof(::cxx14::piecewise_construct_t) == 1,
              "piecewise_construct_t 空载体对齐 1");
static_assert(alignof(::cxx14::make_integer_sequence<int, 3>::type) == 1,
              "make_integer_sequence<int,3> 空载体对齐 1");
static_assert(alignof(::cxx14::make_index_sequence<3>::type) == 1,
              "make_index_sequence<3> 空载体对齐 1");
static_assert(sizeof(pair_oa32) >= 32,
              "含 alignas(32) 元素的 pair 至少容纳一个对齐单位");
static_assert(sizeof(pair_oa64) >= 64,
              "含 alignas(64) 元素的 pair 至少容纳一个对齐单位");

inline ::std::uintptr_t address_value(const void *pointer) {
  return reinterpret_cast< ::std::uintptr_t>(pointer);
}

inline bool is_aligned_to(const void *pointer, ::std::size_t alignment) {
  return address_value(pointer) % alignment == 0;
}

// B3 用户侧 TLS 载体：每线程独立 pair 与计数器（库本身不提供公开 TLS API）。
inline ::cxx14::pair<int, long> &thread_local_pair() {
  thread_local ::cxx14::pair<int, long> value(3, 4L);
  return value;
}

inline int &thread_local_counter() {
  thread_local int value = 0;
  return value;
}

} // namespace

TEST(UtilityCxx14AttrAlignTls,
     PairNaturalAlignmentMatchesElementAndHostLayout) {
  // B2：自然布局（成员顺序/对齐/标准布局）与宿主 std::pair 对拍。
  EXPECT_EQ(alignof(pair_ii), alignof(::std::pair<int, int>));
  EXPECT_EQ(sizeof(pair_ii), sizeof(::std::pair<int, int>));
  EXPECT_EQ(static_cast< ::std::size_t>(0), offsetof(pair_ii, first));
  EXPECT_EQ(sizeof(int), offsetof(pair_ii, second));
  EXPECT_EQ(alignof(pair_oa32), alignof(::std::pair<over_aligned_32, int>));

  over_aligned_32 first_value = {7};
  pair_oa32 stack_pair(first_value, 9);
  EXPECT_TRUE(is_aligned_to(&stack_pair, 32));
  EXPECT_TRUE(is_aligned_to(&::cxx14::get<0>(stack_pair), 32));
  EXPECT_EQ(7, ::cxx14::get<0>(stack_pair).value);
  EXPECT_EQ(9, ::cxx14::get<1>(stack_pair));

  pair_empty empty_pair =
      ::cxx14::make_pair(empty_element_a(), empty_element_b());
  EXPECT_EQ(alignof(pair_empty),
            alignof(::std::pair<empty_element_a, empty_element_b>));
  EXPECT_TRUE(is_aligned_to(&empty_pair, alignof(pair_empty)));

  ::cxx14::piecewise_construct_t tag;
  (void)tag;
  EXPECT_EQ(1u, alignof(::cxx14::piecewise_construct_t));
  EXPECT_NE(static_cast<const void *>(0),
            static_cast<const void *>(&::cxx14::piecewise_construct));
  EXPECT_EQ(0u, address_value(&::cxx14::piecewise_construct) %
                    alignof(::cxx14::piecewise_construct_t));

  // 空序列载体对齐 1。
  EXPECT_EQ(1u, alignof(::cxx14::make_integer_sequence<int, 3>::type));
  EXPECT_EQ(1u, alignof(::cxx14::make_index_sequence<3>::type));
}

TEST(UtilityCxx14AttrAlignTls,
     AlignedStorageAlignasAndOperatorNewRespectAlignment) {
  // alignas(32) 缓冲 + 放置 new：over-aligned pair 在显式对齐存储上满足 32。
  alignas(32) unsigned char buffer32[sizeof(pair_oa32)];
  pair_oa32 *placed32 = new (buffer32) pair_oa32(over_aligned_32{11}, 13);
  EXPECT_TRUE(is_aligned_to(placed32, 32));
  EXPECT_TRUE(is_aligned_to(&::cxx14::get<0>(*placed32), 32));
  EXPECT_EQ(11, ::cxx14::get<0>(*placed32).value);
  EXPECT_EQ(13, ::cxx14::get<1>(*placed32));
  placed32->~pair_oa32();

  // std::aligned_storage<sizeof, alignof> 承载 over-aligned pair。
  typedef ::std::aligned_storage<sizeof(pair_oa32), alignof(pair_oa32)>::type
      storage_for_oa32;
  storage_for_oa32 storage;
  pair_oa32 *stored = new (&storage) pair_oa32(over_aligned_32{17}, 19);
  EXPECT_TRUE(is_aligned_to(stored, 32));
  EXPECT_TRUE(is_aligned_to(&::cxx14::get<0>(*stored), 32));
  EXPECT_EQ(17, ::cxx14::get<0>(*stored).value);
  EXPECT_EQ(19, ::cxx14::get<1>(*stored));
  stored->~pair_oa32();

  // 普通 operator new：自然对齐 pair 满足其基本对齐要求。
  pair_ii *heap_natural = new pair_ii(1, 2);
  EXPECT_TRUE(is_aligned_to(heap_natural, alignof(pair_ii)));
  EXPECT_EQ(1, heap_natural->first);
  EXPECT_EQ(2, heap_natural->second);
  delete heap_natural;

  pair_di *heap_double = new pair_di(3.5, 4);
  EXPECT_TRUE(is_aligned_to(heap_double, alignof(pair_di)));
  EXPECT_EQ(3.5, heap_double->first);
  EXPECT_EQ(4, heap_double->second);
  delete heap_double;

  // 自然对齐 pair 的 alignas(pair) 显式缓冲。
  alignas(pair_ii) unsigned char natural_buffer[sizeof(pair_ii)];
  pair_ii *natural_placed = new (natural_buffer) pair_ii(5, 6);
  EXPECT_TRUE(is_aligned_to(natural_placed, alignof(pair_ii)));
  EXPECT_EQ(5, natural_placed->first);
  EXPECT_EQ(6, natural_placed->second);
  natural_placed->~pair_ii();
}

TEST(UtilityCxx14AttrAlignTls,
     OverAlignedContainerPreservesAlignmentOnStackAndStaticStorage) {
  // 栈上直接构造 over-aligned 元素 pair。
  pair_oa32 stack_pair(over_aligned_32{7}, 9);
  EXPECT_TRUE(is_aligned_to(&stack_pair, 32));
  EXPECT_TRUE(is_aligned_to(&::cxx14::get<0>(stack_pair), 32));
  EXPECT_EQ(7, ::cxx14::get<0>(stack_pair).value);
  EXPECT_EQ(9, ::cxx14::get<1>(stack_pair));

  // 静态存储：函数局部静态 pair。
  static pair_oa32 static_pair(over_aligned_32{11}, 13);
  EXPECT_TRUE(is_aligned_to(&static_pair, 32));
  EXPECT_TRUE(is_aligned_to(&::cxx14::get<0>(static_pair), 32));
  EXPECT_EQ(11, ::cxx14::get<0>(static_pair).value);
  EXPECT_EQ(13, ::cxx14::get<1>(static_pair));

  // 栈上 alignas(64) 缓冲 + 放置 new：第二元素 alignas(64)。
  alignas(64) unsigned char stack_buffer64[sizeof(pair_oa64)];
  pair_oa64 *stack_oa64 = new (stack_buffer64) pair_oa64(3, over_aligned_64{4});
  EXPECT_TRUE(is_aligned_to(stack_oa64, 64));
  EXPECT_TRUE(is_aligned_to(&::cxx14::get<1>(*stack_oa64), 64));
  EXPECT_EQ(3, ::cxx14::get<0>(*stack_oa64));
  EXPECT_EQ(4, ::cxx14::get<1>(*stack_oa64).value);
  stack_oa64->~pair_oa64();

  // 静态存储 alignas(64) 缓冲 + 放置 new。
  alignas(64) static unsigned char static_buffer64[sizeof(pair_oa64)];
  pair_oa64 *static_oa64 =
      new (static_buffer64) pair_oa64(5, over_aligned_64{6});
  EXPECT_TRUE(is_aligned_to(static_oa64, 64));
  EXPECT_TRUE(is_aligned_to(&::cxx14::get<1>(*static_oa64), 64));
  EXPECT_EQ(5, ::cxx14::get<0>(*static_oa64));
  EXPECT_EQ(6, ::cxx14::get<1>(*static_oa64).value);
  static_oa64->~pair_oa64();

  // 边界（B2）：C++14 无 aligned-new；over-aligned 堆 new 不由库保证，故不写
  // `new pair_oa32` 的对齐断言（g++ 严格档 -Werror=aligned-new 拒绝；报告 §2）。
}

TEST(UtilityCxx14AttrAlignTls,
     ThreadLocalStorageCarriesIndependentPairPerThread) {
  // B3：库不提供 TLS 公开 API；用户以 C++11 thread_local 自建每线程载体。
  thread_local_counter() = 7;
  ::cxx14::pair<int, long> &main_pair = thread_local_pair();
  EXPECT_EQ(3, main_pair.first);
  EXPECT_EQ(4L, main_pair.second);
  const ::cxx14::pair<int, long> *main_address = &main_pair;
  const ::cxx14::piecewise_construct_t *main_tag =
      &::cxx14::piecewise_construct;

  bool worker_address_differs = false;
  int worker_counter_before = -1;
  int worker_counter_after = -1;
  int worker_first_before = -1;
  long worker_second_before = -1L;
  int worker_first_after = -1;
  long worker_second_after = -1L;
  bool worker_stable_tag = false;
  ::std::thread worker([&]() {
    worker_counter_before = thread_local_counter();
    thread_local_counter() = 5;
    worker_counter_after = thread_local_counter();
    ::cxx14::pair<int, long> &worker_pair = thread_local_pair();
    worker_address_differs = (&worker_pair != main_address);
    worker_first_before = worker_pair.first;
    worker_second_before = worker_pair.second;
    worker_pair.first = 11;
    worker_pair.second = 12L;
    worker_first_after = worker_pair.first;
    worker_second_after = worker_pair.second;
    worker_stable_tag = (&::cxx14::piecewise_construct == main_tag);
  });
  worker.join();

  // 主线程 TLS 实例与计数器不被 worker 影响。
  EXPECT_EQ(7, thread_local_counter());
  EXPECT_EQ(3, main_pair.first);
  EXPECT_EQ(4L, main_pair.second);
  // worker 线程内独立实例与独立计数器。
  EXPECT_EQ(0, worker_counter_before);
  EXPECT_EQ(5, worker_counter_after);
  EXPECT_TRUE(worker_address_differs);
  EXPECT_EQ(3, worker_first_before);
  EXPECT_EQ(4L, worker_second_before);
  EXPECT_EQ(11, worker_first_after);
  EXPECT_EQ(12L, worker_second_after);
  // piecewise_construct 是命名空间静态 const 对象（非 TLS），跨线程同一地址。
  EXPECT_TRUE(worker_stable_tag);
  EXPECT_TRUE(is_aligned_to(main_address, alignof(::cxx14::pair<int, long>)));
}

TEST(UtilityCxx14AttrAlignTls,
     PublicSurfaceIsUsableWithoutStandardAttributeConsumption) {
  // B1：utility 公开面 0 处 [[deprecated]] / [[carries_dependency]] /
  // [[noreturn]]。本 TU 以 -Werror 编译并完整调用公开面：若未来给公开 API 加
  // [[deprecated]] 或误加 [[noreturn]]，默认开启的 deprecated 告警 / noreturn
  // 诊断会令编译失败（编译期哨兵）；运行期锁定各公开操作的常规语义。
  ::cxx14::pair<int, long> first(1, 2L);
  ::cxx14::pair<int, long> second(3, 4L);
  ::cxx14::pair<int, long> copied(first);
  EXPECT_EQ(1, copied.first);
  EXPECT_EQ(2L, copied.second);

  // 六比较。
  EXPECT_TRUE(first == copied);
  EXPECT_TRUE(first != second);
  EXPECT_TRUE(first < second);
  EXPECT_TRUE(first <= second);
  EXPECT_TRUE(second > first);
  EXPECT_TRUE(second >= first);
  EXPECT_FALSE(first == second);

  // 移动（C++98 标签载体）与按索引/按类型 get。
  ::cxx14::pair<int, long> moved(::cxx14::move(second));
  EXPECT_EQ(3, moved.first);
  EXPECT_EQ(4L, moved.second);
  EXPECT_EQ(1, ::cxx14::get<0>(first));
  EXPECT_EQ(2L, ::cxx14::get<1>(first));
  EXPECT_EQ(1, ::cxx14::get<int>(first));
  EXPECT_EQ(2L, ::cxx14::get<long>(first));
  EXPECT_EQ(3, ::cxx14::get<0>(moved));
  EXPECT_EQ(4L, ::cxx14::get<long>(moved));
  const ::cxx14::pair<int, long> &const_first = first;
  EXPECT_EQ(1, ::cxx14::get<0>(const_first));
  EXPECT_EQ(2L, ::cxx14::get<long>(const_first));

  // make_pair 与 swap（成员/非成员）。
  ::cxx14::pair<int, long> made = ::cxx14::make_pair(5, 6L);
  EXPECT_EQ(5, made.first);
  EXPECT_EQ(6L, made.second);
  ::cxx14::swap(first, moved);
  EXPECT_EQ(3, first.first);
  EXPECT_EQ(4L, first.second);
  EXPECT_EQ(1, moved.first);
  EXPECT_EQ(2L, moved.second);
  first.swap(moved);
  EXPECT_EQ(1, first.first);
  EXPECT_EQ(2L, first.second);
  EXPECT_EQ(3, moved.first);
  EXPECT_EQ(4L, moved.second);

  // exchange。
  ::cxx14::pair<int, int> exchange_target(1, 2);
  ::cxx14::pair<int, int> old_value =
      ::cxx14::exchange(exchange_target, ::cxx14::pair<int, int>(7, 8));
  EXPECT_EQ(1, old_value.first);
  EXPECT_EQ(2, old_value.second);
  EXPECT_EQ(7, exchange_target.first);
  EXPECT_EQ(8, exchange_target.second);

  // 序列接口（integer_sequence / index_sequence / index_sequence_for / seq_at）。
  typedef ::cxx14::make_integer_sequence<int, 3>::type int_sequence3;
  typedef ::cxx14::make_index_sequence<3>::type index_sequence3;
  typedef ::cxx14::index_sequence_for<
    ::cxx14::typelist<int, ::cxx14::typelist<long, ::cxx14::typelist<char> > > >::type
    for_sequence3;
  static_assert(::cxx14::tuple_size<int_sequence3>::value == 3u,
                "make_integer_sequence<int,3> 长度 3");
  static_assert(::cxx14::tuple_size<index_sequence3>::value == 3u,
                "make_index_sequence<3> 长度 3");
  static_assert(::cxx14::tuple_size<for_sequence3>::value == 3u,
                "index_sequence_for<typelist<3>> 长度 3");
  EXPECT_EQ(3u, ::cxx14::tuple_size<int_sequence3>::value);
  EXPECT_EQ(2, (::cxx14::seq_at<int_sequence3, 2>::value));
  EXPECT_EQ(2u, (::cxx14::seq_at<index_sequence3, 2>::value));
  EXPECT_EQ(2u, (::cxx14::seq_at<for_sequence3, 2>::value));

  // piecewise_construct 标签与对象可用（非 TLS 静态 const 对象）。
  ::cxx14::piecewise_construct_t piecewise_tag;
  (void)piecewise_tag;
  EXPECT_EQ(1u, alignof(::cxx14::piecewise_construct_t));
  EXPECT_NE(static_cast<const void *>(0),
            static_cast<const void *>(&::cxx14::piecewise_construct));
}
