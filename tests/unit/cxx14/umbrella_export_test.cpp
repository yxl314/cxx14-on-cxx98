// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// cxx14 伞头单元测试（一）：聚合导出面。
//
// 契约来源：docs/test-contract/cxx14.md 的 §1 A/B 行
//   #1 伞头聚合导出 17 模块代表性公开名；
//   #9 伞头不依赖 detail（本 TU 只 include 伞头，不使用任何细头/detail 名）；
//   #10 顶层公开面是 cxx14 自己的公开名（以 cxx14::allocator 形态驱动容器为正向证据）；
//   #17 平台边界正向路径：纯 C++98 公开面在各平台可编译、可运行（不含平台探测）。
//
// 只包含公开伞头 <cxx14/cxx14.hpp>；无平台/编译器/语言标准分支。

#include <gtest/gtest.h>

#include <cxx14/cxx14.hpp>

#include <cstddef>
#include <typeinfo>

// CONTRACT: cxx14:1 —— 只 include 伞头即可使用 17 个模块的代表性公开名
// CONTRACT: cxx14:9 —— 本 TU 的 include 面只有伞头（公开面纯净，无 detail 依赖）
TEST(UmbrellaExport, ExportsRepresentativeNamesOfSeventeenModules)
{
  // type_traits
  EXPECT_TRUE((bool)(cxx14::is_same<int, int>::value));
  EXPECT_FALSE((bool)(cxx14::is_same<int, long>::value));
  EXPECT_TRUE((bool)(cxx14::is_same<cxx14::remove_const<const int>::type, int>::value));
  EXPECT_TRUE((bool)(cxx14::is_same<cxx14::decay<int[3]>::type, int *>::value));

  // move
  int moved_source = 5;
  const int moved_copy = cxx14::move(moved_source);
  EXPECT_EQ(5, moved_copy);
  cxx14::tag<int> tagged(moved_source);
  tagged.get() = 6;
  EXPECT_EQ(6, moved_source);

  // variadic
  typedef CXX14_TYPELIST_2(int, char) two_types;
  EXPECT_EQ(2u, (unsigned)(cxx14::tuple_size<two_types>::value));
  EXPECT_TRUE((bool)(cxx14::contains<two_types, char>::value));

  // atomic
  cxx14::atomic<int> counter(1);
  counter.fetch_add(2);
  EXPECT_EQ(3, counter.load());

  // error
  cxx14::error_code error;
  EXPECT_FALSE(error);
  cxx14::exception_ptr empty_exception;
  EXPECT_FALSE(empty_exception);

  // chrono
  const cxx14::chrono::milliseconds span(1500);
  EXPECT_EQ(1, cxx14::chrono::duration_cast<cxx14::chrono::seconds>(span).count());
  EXPECT_EQ(1000, (int)(cxx14::ratio<1, 1000>::den));

  // tuple
  cxx14::tuple<int, char> tuple_value(1, 'a');
  EXPECT_EQ(1, cxx14::get<0>(tuple_value));
  EXPECT_EQ('a', cxx14::get<1>(tuple_value));
  EXPECT_EQ(2u, (unsigned)(cxx14::tuple_size<cxx14::tuple<int, char> >::value));

  // utility
  cxx14::pair<int, long> pair_value = cxx14::make_pair(3, 4L);
  EXPECT_EQ(3, pair_value.first);
  EXPECT_EQ(4L, pair_value.second);
  EXPECT_EQ(3, cxx14::get<0>(pair_value));

  // functional
  EXPECT_TRUE(cxx14::less<int>()(1, 2));
  EXPECT_EQ(5, cxx14::plus<int>()(2, 3));
  int hash_target = 0;
  EXPECT_EQ(cxx14::hash<int *>()(&hash_target),
            cxx14::hash<int *>()(&hash_target));

  // bitset
  cxx14::bitset<8> bits(3);
  EXPECT_EQ(2, (int)bits.count());
  EXPECT_TRUE(bits.test(0));

  // typeindex
  const cxx14::type_index integer_type(typeid(int));
  const cxx14::type_index integer_type_again(typeid(int));
  EXPECT_TRUE(integer_type == integer_type_again);
  EXPECT_TRUE(integer_type.name() != 0);

  // concurrency
  cxx14::mutex mutual_exclusion;
  {
    cxx14::lock_guard<cxx14::mutex> guard(mutual_exclusion);
  }
  const cxx14::thread::id no_thread_id;
  EXPECT_TRUE(no_thread_id == cxx14::thread::id());

  // iterator
  int numbers[3] = { 1, 2, 3 };
  EXPECT_EQ(3, (int)cxx14::distance(numbers, numbers + 3));
  EXPECT_EQ(2, *cxx14::next(numbers, 1));

  // container
  cxx14::vector<int> values;
  values.push_back(1);
  values.push_back(2);
  ASSERT_EQ(2u, values.size());
  EXPECT_EQ(1, values[0]);
  cxx14::map<int, int> lookup;
  lookup.insert(cxx14::make_pair(1, 10));
  EXPECT_EQ(10, lookup.find(1)->second);

  // smart_ptr
  cxx14::shared_ptr<int> shared = cxx14::make_shared<int>(2);
  EXPECT_EQ(2, *shared);
  cxx14::unique_ptr<int> owner(new int(3));
  EXPECT_EQ(3, *owner);

  // memory
  int addressable = 7;
  EXPECT_EQ(&addressable, cxx14::addressof(addressable));
  cxx14::allocator<int> allocator;
  int *allocated = allocator.allocate(1);
  allocator.construct(allocated, 5);
  EXPECT_EQ(5, *allocated);
  allocator.destroy(allocated);
  allocator.deallocate(allocated, 1);

  // algorithm
  int unsorted[3] = { 3, 1, 2 };
  cxx14::sort(unsorted, unsorted + 3);
  EXPECT_EQ(1, unsorted[0]);
  EXPECT_EQ(3, unsorted[2]);
  EXPECT_EQ(1, (int)cxx14::count(unsorted, unsorted + 3, 2));
}

// CONTRACT: cxx14:10 —— 公开分配器是 cxx14::allocator（C++11 形态），
// 可直接作为容器/智能指针的分配器支撑；不依赖 GCC 专有分配器名。
TEST(UmbrellaExport, PublicAllocatorBacksContainers)
{
  cxx14::allocator<int> allocator;
  EXPECT_TRUE((bool)(cxx14::is_same<cxx14::allocator<int>::value_type, int>::value));
  EXPECT_TRUE(((bool)(cxx14::is_same<cxx14::allocator<int>::rebind<long>::other,
                              cxx14::allocator<long> >::value)));

  cxx14::vector<int, cxx14::allocator<int> > values;
  for (int i = 0; i < 20; ++i)
    values.push_back(i);
  ASSERT_EQ(20u, values.size());
  EXPECT_EQ(0, values.front());
  EXPECT_EQ(19, values.back());

  cxx14::shared_ptr<int> shared =
    cxx14::allocate_shared<int>(cxx14::allocator<int>(), 42);
  ASSERT_TRUE(shared.get() != 0);
  EXPECT_EQ(42, *shared);
  EXPECT_EQ(1L, shared.use_count());
}

// CONTRACT: cxx14:17 —— 平台边界正向路径：平台后端支撑的模块（atomic /
// concurrency / chrono / bitset）在伞头下只用纯 C++98 公开面即可编译运行；
// 测试不含平台/编译器探测，MSVC 平台边界退化为同一正向路径。
TEST(UmbrellaExport, PlatformBackedModulesUsableWithoutPlatformBranches)
{
  cxx14::atomic<long> counter(0L);
  counter.fetch_add(2L);
  counter.fetch_sub(1L);
  EXPECT_EQ(1L, counter.load());

  cxx14::thread::id current = cxx14::this_thread::get_id();
  EXPECT_TRUE(current == cxx14::this_thread::get_id());
  EXPECT_FALSE(current == cxx14::thread::id());

  const cxx14::chrono::system_clock::time_point epoch =
    cxx14::chrono::system_clock::time_point();
  EXPECT_EQ(0, epoch.time_since_epoch().count());
  const cxx14::chrono::system_clock::time_point now =
    cxx14::chrono::system_clock::now();
  EXPECT_TRUE(now.time_since_epoch().count() != 0);

  cxx14::bitset<65> wide(0);
  wide.set(64);
  EXPECT_TRUE(wide.test(64));
  EXPECT_EQ(1u, wide.count());
}

// CONTRACT: cxx14:1 —— 伞头聚合 B13 公开面：定宽整型 / 尺寸·对齐类型
// （`<cxx14/cstdint.hpp>` 与 `<cxx14/cstddef.hpp>` 是公开头，伞头必须导出其名字）
TEST(UmbrellaExport, ExportsPublicFixedWidthAndSizeTypes)
{
  // 定宽整型：只 include 伞头即可使用（exact/least/fast/ptr/max 宽度）。
  cxx14::int8_t exact8 = 0;
  cxx14::uint8_t uexact8 = 0;
  cxx14::int16_t exact16 = 0;
  cxx14::uint16_t uexact16 = 0;
  cxx14::int32_t exact32 = 0;
  cxx14::uint32_t uexact32 = 0;
  cxx14::int64_t exact64 = 0;
  cxx14::uint64_t uexact64 = 0;
  cxx14::int_least8_t least8 = 0;
  cxx14::uint_least64_t uleast64 = 0;
  cxx14::int_fast8_t fast8 = 0;
  cxx14::uint_fast64_t ufast64 = 0;
  cxx14::intptr_t intptr_value = 0;
  cxx14::uintptr_t uintptr_value = 0;
  cxx14::intmax_t intmax_value = 0;
  cxx14::uintmax_t uintmax_value = 0;
  EXPECT_EQ(1u, (unsigned)sizeof(exact8));
  EXPECT_EQ(1u, (unsigned)sizeof(uexact8));
  EXPECT_EQ(2u, (unsigned)sizeof(exact16));
  EXPECT_EQ(2u, (unsigned)sizeof(uexact16));
  EXPECT_EQ(4u, (unsigned)sizeof(exact32));
  EXPECT_EQ(4u, (unsigned)sizeof(uexact32));
  EXPECT_EQ(8u, (unsigned)sizeof(exact64));
  EXPECT_EQ(8u, (unsigned)sizeof(uexact64));
  EXPECT_TRUE((unsigned)sizeof(least8) >= 1u);
  EXPECT_TRUE((unsigned)sizeof(uleast64) >= 8u);
  EXPECT_TRUE((unsigned)sizeof(fast8) >= 1u);
  EXPECT_TRUE((unsigned)sizeof(ufast64) >= 8u);
  EXPECT_EQ(sizeof(void *), sizeof(intptr_value));
  EXPECT_EQ(sizeof(void *), sizeof(uintptr_value));
  EXPECT_EQ(sizeof(cxx14::intmax_t), sizeof(intmax_value));
  EXPECT_EQ(sizeof(cxx14::uintmax_t), sizeof(uintmax_value));

  // 尺寸/对齐类型。
  cxx14::size_t size_value = 0;
  cxx14::ptrdiff_t diff_value = 0;
  cxx14::max_align_t aligned_value;
  (void)aligned_value;
  EXPECT_EQ(sizeof(std::size_t), sizeof(size_value));
  EXPECT_EQ(sizeof(std::ptrdiff_t), sizeof(diff_value));
  EXPECT_GE(sizeof(cxx14::max_align_t), sizeof(long double));

  // MIN/MAX 宏（伞头 include 后可用）。
  EXPECT_EQ(127, INT8_MAX);
  EXPECT_EQ(-128, INT8_MIN);
  EXPECT_EQ(4294967295u, (unsigned)UINT32_MAX);
  EXPECT_EQ(static_cast<cxx14::size_t>(-1),
            static_cast<cxx14::size_t>(SIZE_MAX));
}
