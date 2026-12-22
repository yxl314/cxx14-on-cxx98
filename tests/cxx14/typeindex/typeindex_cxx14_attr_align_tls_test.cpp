// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。
//
// 1.1.8 属性审查（标准属性 / 对齐 / TLS）· typeindex · C++14 标准模式测试
//
// 审计结论（证据化；详见 docs/验证/1.1.8/typeindex.md）：
//   1. 标准属性（B5）：typeindex 公开头与测试对 [[noreturn]] / [[deprecated]] /
//      [[carries_dependency]] / CXX14_NORETURN / CXX14_ALIGNAS / CXX14_ALIGNOF
//      均 0 使用；无 noreturn 声明点、无废弃接口、无依赖顺序消费点，不伪造
//      可选设施。T0（attributes.hpp）在 C++14 将 CXX14_NORETURN / CXX14_ALIGNAS /
//      CXX14_ALIGNOF 映射为标准 [[noreturn]] / alignas / alignof（本 TU 不引用
//      内部宏，只消费公开头）；本 TU 以 -Werror 编译并完整调用公开面，若未来
//      给公开 API 加 [[deprecated]] 或误加 [[noreturn]]，默认开启的 deprecated
//      告警 / noreturn 诊断会直接令编译失败（B5 的编译期哨兵）。
//   2. 对齐（B6）：type_index 为单指针薄封装（const std::type_info* _M_target），
//      自然对齐 == 指针对齐 == 宿主 std::type_index 对齐（本机 8），
//      <= alignof(std::max_align_t)（本机 16），非 over-aligned；sizeof == 指针
//      大小；hash<type_index> 空类仿函数对齐 1。alignas(type_index) 缓冲、
//      std::aligned_storage<sizeof, alignof> 与普通 operator new 均满足对齐；
//      alignas(32/64) 容器的栈/静态存储对齐由编译器保证（C++14 无 aligned new，
//      over-aligned 堆分配不由库保证，见 B6 与报告 §2）。
//   3. TLS（B4）：公开 API 无 thread_local 声明、模块内无 TLS 载体；C++11+ 用户
//      可自建 thread_local cxx14::type_index（本 TU 锁定每线程独立实例、值与
//      名称正确、线程间互不串扰）；C++98 无 thread_local（见负向
//      neg_typeindex_thread_local_no_default_ctor.cpp 与报告 §3 探针）。
//
// 本文件只 include 公开聚合头与标准库/gtest；不引用 CXX14_DETAIL_* 宏或
// cxx14::detail:: 命名空间（测试纯度 R14）。
// CONTRACT: typeindex:B4
// CONTRACT: typeindex:B5
// CONTRACT: typeindex:B6

#include <cxx14/typeindex/typeindex.hpp>
#include <gtest/gtest.h>

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <functional>
#include <new>
#include <thread>
#include <type_traits>
#include <typeindex>
#include <typeinfo>

namespace {

namespace cxx14_std_mode_selfcheck {
constexpr int sum_to_six() { return 1 + 2 + 3; }
static_assert(sum_to_six() == 6, "必须以 C++14 标准模式编译");
} // namespace cxx14_std_mode_selfcheck

typedef ::cxx14::type_index cxx14_ti;
typedef ::cxx14::hash<cxx14_ti> cxx14_ti_hash;
typedef ::std::type_index std_ti;

// 对齐容器：type_index 无默认构造，故用聚合初始化 + 放置 new 构造。
struct alignas(32) aligned_holder32 {
  cxx14_ti value;
};

struct alignas(64) aligned_holder64 {
  cxx14_ti value;
  char pad[3];
};

static_assert(alignof(cxx14_ti) == alignof(const ::std::type_info *),
              "type_index 自然对齐 == 指针对齐");
static_assert(alignof(cxx14_ti) == alignof(std_ti),
              "type_index 对齐 == 宿主 std::type_index 对齐");
static_assert(alignof(cxx14_ti) <= alignof(::std::max_align_t),
              "type_index 非 over-aligned（<= max_align_t）");
static_assert(alignof(cxx14_ti) == ::std::alignment_of<cxx14_ti>::value,
              "alignment_of 与 alignof 一致");
static_assert(alignof(cxx14_ti) == alignof(const cxx14_ti),
              "cv 限定不改变对齐");
static_assert(sizeof(cxx14_ti) == sizeof(const ::std::type_info *),
              "type_index 大小 == 指针大小（无 vptr/额外成员）");
static_assert(::std::is_standard_layout<cxx14_ti>::value,
              "type_index 标准布局（offsetof 合法）");
static_assert(alignof(cxx14_ti_hash) == alignof(::std::hash<std_ti>),
              "hash<type_index> 对齐 == 宿主 std::hash 对齐");
static_assert(alignof(cxx14_ti_hash) == 1, "空类仿函数对齐为 1");
static_assert(alignof(aligned_holder32) == 32, "alignas(32) 容器对齐 32");
static_assert(alignof(aligned_holder64) == 64, "alignas(64) 容器对齐 64");
static_assert(alignof(::std::aligned_storage<sizeof(cxx14_ti),
                                             alignof(cxx14_ti)>::type) >=
                  alignof(cxx14_ti),
              "aligned_storage 至少与 type_index 同对齐");

inline bool is_aligned_to(const void *pointer, ::std::size_t alignment) {
  return reinterpret_cast<::std::uintptr_t>(pointer) % alignment == 0;
}

// 每线程独立 TLS 实例：C++11+ 用户侧自建载体（库不提供 TLS 公开 API，B4）。
inline cxx14_ti &thread_local_type_index() {
  thread_local cxx14_ti value(typeid(int));
  return value;
}

inline int &thread_local_counter() {
  thread_local int value = 0;
  return value;
}

} // namespace

TEST(TypeIndexCxx14AttrAlignTls,
     NaturalAlignmentMatchesPointerHostAndIsNotOveraligned) {
  // B6：自然对齐 = 指针 = 宿主 std::type_index，且 <= max_align_t。
  EXPECT_EQ(alignof(const ::std::type_info *), alignof(cxx14_ti));
  EXPECT_EQ(alignof(std_ti), alignof(cxx14_ti));
  EXPECT_LE(alignof(cxx14_ti), alignof(::std::max_align_t));
  EXPECT_EQ(sizeof(const ::std::type_info *), sizeof(cxx14_ti));
  EXPECT_EQ(sizeof(std_ti), sizeof(cxx14_ti));
  EXPECT_EQ(alignof(cxx14_ti), ::std::alignment_of<cxx14_ti>::value);
  EXPECT_EQ(alignof(cxx14_ti), alignof(const cxx14_ti));
  EXPECT_EQ(alignof(::std::hash<std_ti>), alignof(cxx14_ti_hash));
  EXPECT_EQ(::std::size_t(1), alignof(cxx14_ti_hash));
  EXPECT_EQ(::std::size_t(0),
            offsetof(aligned_holder32, value) % alignof(cxx14_ti));
  EXPECT_EQ(::std::size_t(0),
            offsetof(aligned_holder64, value) % alignof(cxx14_ti));
}

TEST(TypeIndexCxx14AttrAlignTls,
     AlignedStorageAlignasAndOperatorNewRespectAlignment) {
  const ::std::size_t alignment = alignof(cxx14_ti);

  // alignas(type_index) 缓冲 + 放置 new。
  alignas(cxx14_ti) unsigned char alignas_buffer[sizeof(cxx14_ti)];
  cxx14_ti *alignas_object = new (alignas_buffer) cxx14_ti(typeid(int));
  EXPECT_TRUE(is_aligned_to(alignas_object, alignment));
  EXPECT_TRUE(*alignas_object == cxx14_ti(typeid(int)));
  EXPECT_STREQ(typeid(int).name(), alignas_object->name());
  alignas_object->~type_index();

  // std::aligned_storage<sizeof, alignof> + 放置 new。
  ::std::aligned_storage<sizeof(cxx14_ti), alignof(cxx14_ti)>::type storage;
  cxx14_ti *storage_object = new (&storage) cxx14_ti(typeid(double));
  EXPECT_TRUE(is_aligned_to(storage_object, alignment));
  EXPECT_TRUE(*storage_object == cxx14_ti(typeid(double)));
  EXPECT_STREQ(typeid(double).name(), storage_object->name());
  storage_object->~type_index();

  // 普通 operator new：type_index 非 over-aligned，分配必满足自然对齐。
  cxx14_ti *heap_object = new cxx14_ti(typeid(char));
  EXPECT_TRUE(is_aligned_to(heap_object, alignment));
  EXPECT_TRUE(*heap_object == cxx14_ti(typeid(char)));
  EXPECT_STREQ(typeid(char).name(), heap_object->name());
  delete heap_object;
}

TEST(TypeIndexCxx14AttrAlignTls,
     OverAlignedContainerPreservesAlignmentOnStackAndStaticStorage) {
  const ::std::size_t alignment = alignof(cxx14_ti);

  // 栈上 over-aligned 容器：alignas(32) 缓冲 + 聚合放置 new。
  alignas(aligned_holder32)
      unsigned char holder32_buffer[sizeof(aligned_holder32)];
  aligned_holder32 *holder32 =
      new (holder32_buffer) aligned_holder32{cxx14_ti(typeid(long))};
  EXPECT_TRUE(is_aligned_to(holder32, 32));
  EXPECT_TRUE(is_aligned_to(&holder32->value, alignment));
  EXPECT_TRUE(holder32->value == cxx14_ti(typeid(long)));
  EXPECT_STREQ(typeid(long).name(), holder32->value.name());
  holder32->~aligned_holder32();

  // 静态存储 over-aligned 容器：alignas(64) 缓冲 + 聚合放置 new。
  alignas(aligned_holder64) static unsigned char
      holder64_buffer[sizeof(aligned_holder64)];
  aligned_holder64 *holder64 = new (holder64_buffer) aligned_holder64{
      cxx14_ti(typeid(short)), {'x', 'y', 'z'}};
  EXPECT_TRUE(is_aligned_to(holder64, 64));
  EXPECT_TRUE(is_aligned_to(&holder64->value, alignment));
  EXPECT_TRUE(holder64->value == cxx14_ti(typeid(short)));
  EXPECT_STREQ(typeid(short).name(), holder64->value.name());
  holder64->~aligned_holder64();
}

TEST(TypeIndexCxx14AttrAlignTls,
     ThreadLocalStorageCarriesIndependentTypeIndexPerThread) {
  // B4：库不提供 TLS 公开 API；用户可用 C++11 thread_local 自建每线程载体。
  thread_local_counter() = 7;
  const cxx14_ti *main_object = &thread_local_type_index();
  const cxx14_ti *worker_object = 0;
  int worker_counter = -1;
  bool worker_equal = false;
  bool worker_name_matches = false;
  ::std::thread worker([&]() {
    worker_counter = thread_local_counter();
    worker_object = &thread_local_type_index();
    worker_equal = thread_local_type_index() == cxx14_ti(typeid(int));
    worker_name_matches =
        ::std::strcmp(thread_local_type_index().name(), typeid(int).name()) ==
        0;
  });
  worker.join();

  EXPECT_EQ(7, thread_local_counter());
  EXPECT_EQ(0, worker_counter);
  EXPECT_NE(main_object, worker_object);
  EXPECT_TRUE(worker_equal);
  EXPECT_TRUE(worker_name_matches);
  EXPECT_TRUE(*main_object == cxx14_ti(typeid(int)));
  EXPECT_STREQ(typeid(int).name(), main_object->name());
  EXPECT_TRUE(is_aligned_to(main_object, alignof(cxx14_ti)));
  EXPECT_TRUE(is_aligned_to(worker_object, alignof(cxx14_ti)));
}

TEST(TypeIndexCxx14AttrAlignTls,
     PublicSurfaceIsUsableWithoutStandardAttributeConsumption) {
  // B5：公开面 0 处 [[deprecated]] / [[carries_dependency]] / [[noreturn]]。
  // 本 TU 以 -Werror 编译并完整调用公开面：若未来给公开 API 加 [[deprecated]]
  // 或误加 [[noreturn]]，默认开启的 deprecated 告警 / noreturn 诊断会令编译
  // 失败（编译期哨兵）；运行期与宿主 std::type_index 对拍六比较语义。
  cxx14_ti first(typeid(int));
  cxx14_ti same(typeid(int));
  cxx14_ti second(typeid(double));
  cxx14_ti_hash hasher;
  const std_ti host_first(typeid(int));
  const std_ti host_second(typeid(double));

  EXPECT_EQ(host_first == host_second, first == second);
  EXPECT_EQ(host_first != host_second, first != second);
  EXPECT_EQ(host_first < host_second, first < second);
  EXPECT_EQ(host_first <= host_second, first <= second);
  EXPECT_EQ(host_first > host_second, first > second);
  EXPECT_EQ(host_first >= host_second, first >= second);
  EXPECT_TRUE(first == same);
  EXPECT_TRUE(first != second);
  EXPECT_TRUE(hasher(first) == first.hash_code());
  EXPECT_TRUE(hasher(first) == hasher(same));
  EXPECT_TRUE(first.hash_code() == same.hash_code());
  EXPECT_STREQ(typeid(int).name(), first.name());
}
