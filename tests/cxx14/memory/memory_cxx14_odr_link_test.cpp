// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// memory 模块 · 1.1.9 声明与链接 ODR 回归（C++14 标准模式正向 2-TU 测试）。
//
// 契约行：`docs/test-contract/memory.md` §1 #46（1.1.9 声明/链接/ODR：inline 实体
// 与模板实例跨 TU 单一地址、无重复强符号、`allocator_arg` 内部链接每 TU 一份、
// 默认实参与公开面跨 TU 一致）、#6/#10/#21（构造/析构成员面与 traits 转发）、#39
// （allocator_arg）、#40（cxx14::memory:: 别名同一实体）。
//
// 1.1.9 声明与链接口径（本 TU 锁定，GCC 6.4 唯一基准）：
//   * 公开函数模板/内联函数（allocator_traits 静态操作、pointer_traits::pointer_to、
//     align/addressof、destroy/destroy_n、uninitialized_*、pointer_safety 钩子）
//     定义在头文件内，跨 TU 各自 odr-use 后必须是同一实体地址（ODR 弱符号合并），
//     不得出现重复强符号/未定义符号（2-TU 链接成功 + 地址逐项相等）；
//   * `cxx14::allocator_arg` 为命名空间级 `static constexpr` 对象（内部链接，每 TU
//     一份），GCC 6.4 `std::allocator_arg` 在 C++14 下同为内部链接常量对象；地址
//     跨 TU 不同属预期语义，本 TU 锁定该边界（同 TU 内 `memory::allocator_arg` 为
//     同一实体）；
//   * 类模板成员（allocator_traits::construct/destroy/allocate/deallocate/max_size/
//     select_on_container_copy_construction）与 `allocator<int>` 成员跨 TU 单一实体；
//   * 默认实参（`allocator::allocate(n, const void* = 0)`）跨 TU 语义一致。
//
// 2-TU 约定：本文件（主 TU）+ `memory_cxx14_odr_link_test_tu2.cpp`（辅助 TU，由
// tests/CMakeLists.txt 按 `<stem>_*.cpp` 自动链接，不改 CMake）。只使用公开聚合头与
// 标准头，不引用实现细节名（铁面测试规范 R14），不做条件编译分支。

#include <gtest/gtest.h>

#include <cxx14/memory/memory.hpp>

#include <cstddef>
#include <type_traits>

namespace memory_odr14
{

// 与辅助 TU 相同的 ODR 等价类型（跨 TU 唯一定义）。
struct alloc_aware
{
  typedef cxx14::allocator<int> allocator_type;
};

void (*construct_rvalue_tu2())(cxx14::allocator<int> &, int *, int &&);
void (*destroy_int_tu2())(cxx14::allocator<int> &, int *);
int *(*allocate_tu2())(cxx14::allocator<int> &, ::std::size_t);
void (*deallocate_tu2())(cxx14::allocator<int> &, int *, ::std::size_t);
::std::size_t (*max_size_tu2())(const cxx14::allocator<int> &);
cxx14::allocator<int> (*select_tu2())(const cxx14::allocator<int> &);
int *(*pointer_to_tu2())(int &);
void *(*align_tu2())(::std::size_t, ::std::size_t, void *&, ::std::size_t &);
int *(*addressof_tu2())(int &);
void (*destroy_range_tu2())(int *, int *);
int *(*destroy_n_tu2())(int *, ::std::size_t);
int *(*uninit_copy_tu2())(int *, int *, int *);
int *(*uninit_copy_n_tu2())(int *, ::std::size_t, int *);
void (*uninit_fill_tu2())(int *, int *, const int &);
int *(*uninit_fill_n_tu2())(int *, ::std::size_t, const int &);
int *(*uninit_default_n_tu2())(int *, ::std::size_t);
typedef cxx14::pointer_safety (*get_ps_fn)();
get_ps_fn get_pointer_safety_tu2();
void (*declare_reachable_tu2())(void *);
int *(*undeclare_reachable_tu2())(int *);
void (*declare_no_pointers_tu2())(char *, ::std::size_t);
void (*undeclare_no_pointers_tu2())(char *, ::std::size_t);
const cxx14::allocator_arg_t *allocator_arg_addr_tu2();
bool allocator_arg_type_tu2();
bool rebind_value_type_tu2();
bool is_always_equal_tu2();
bool pocma_tu2();
bool uses_allocator_true_tu2();
bool uses_allocator_false_tu2();
bool allocator_void_rebind_tu2();
bool pointer_traits_rebind_tu2();
::std::size_t sizeof_allocator_tu2();
int construct_destroy_runtime_tu2();
int uninitialized_copy_runtime_tu2();
bool align_runtime_tu2();
bool default_hint_allocate_tu2();

} // namespace memory_odr14

// 契约 #46：公开内联实体/模板实例跨 TU 单一地址（ODR 弱符号合并）；2-TU 链接成功
// 本身同时证明无重复强符号/无未定义符号。
// CONTRACT: memory:46
TEST(MemoryCxx14OdrLink, InlineTemplateEntitiesShareOneAddressAcrossTUs)
{
  typedef cxx14::allocator<int> alloc_int;
  typedef cxx14::allocator_traits<alloc_int> traits_int;

  void (*construct_addr)(alloc_int &, int *, int &&) =
      &traits_int::construct<int, int>;
  void (*destroy_addr)(alloc_int &, int *) = &traits_int::destroy<int>;
  int *(*allocate_addr)(alloc_int &, ::std::size_t) = &traits_int::allocate;
  void (*deallocate_addr)(alloc_int &, int *, ::std::size_t) =
      &traits_int::deallocate;
  ::std::size_t (*max_size_addr)(const alloc_int &) = &traits_int::max_size;
  alloc_int (*select_addr)(const alloc_int &) =
      &traits_int::select_on_container_copy_construction;
  int *(*pointer_to_addr)(int &) = &cxx14::pointer_traits<int *>::pointer_to;
  void *(*align_addr)(::std::size_t, ::std::size_t, void *&, ::std::size_t &) =
      &cxx14::align;
  int *(*addressof_addr)(int &) = &cxx14::addressof<int>;
  void (*destroy_range_addr)(int *, int *) = &cxx14::destroy<int *>;
  int *(*destroy_n_addr)(int *, ::std::size_t) =
      &cxx14::destroy_n<int *, ::std::size_t>;
  int *(*uninit_copy_addr)(int *, int *, int *) =
      &cxx14::uninitialized_copy<int *, int *>;
  int *(*uninit_copy_n_addr)(int *, ::std::size_t, int *) =
      &cxx14::uninitialized_copy_n<int *, ::std::size_t, int *>;
  void (*uninit_fill_addr)(int *, int *, const int &) =
      &cxx14::uninitialized_fill<int *, int>;
  int *(*uninit_fill_n_addr)(int *, ::std::size_t, const int &) =
      &cxx14::uninitialized_fill_n<int *, ::std::size_t, int>;
  int *(*uninit_default_n_addr)(int *, ::std::size_t) =
      &cxx14::uninitialized_default_n<int *, ::std::size_t>;
  cxx14::pointer_safety (*get_pointer_safety_addr)() =
      &cxx14::get_pointer_safety;
  void (*declare_reachable_addr)(void *) = &cxx14::declare_reachable;
  int *(*undeclare_reachable_addr)(int *) = &cxx14::undeclare_reachable<int>;
  void (*declare_no_pointers_addr)(char *, ::std::size_t) =
      &cxx14::declare_no_pointers;
  void (*undeclare_no_pointers_addr)(char *, ::std::size_t) =
      &cxx14::undeclare_no_pointers;

  EXPECT_EQ(construct_addr, memory_odr14::construct_rvalue_tu2());
  EXPECT_EQ(destroy_addr, memory_odr14::destroy_int_tu2());
  EXPECT_EQ(allocate_addr, memory_odr14::allocate_tu2());
  EXPECT_EQ(deallocate_addr, memory_odr14::deallocate_tu2());
  EXPECT_EQ(max_size_addr, memory_odr14::max_size_tu2());
  EXPECT_EQ(select_addr, memory_odr14::select_tu2());
  EXPECT_EQ(pointer_to_addr, memory_odr14::pointer_to_tu2());
  EXPECT_EQ(align_addr, memory_odr14::align_tu2());
  EXPECT_EQ(addressof_addr, memory_odr14::addressof_tu2());
  EXPECT_EQ(destroy_range_addr, memory_odr14::destroy_range_tu2());
  EXPECT_EQ(destroy_n_addr, memory_odr14::destroy_n_tu2());
  EXPECT_EQ(uninit_copy_addr, memory_odr14::uninit_copy_tu2());
  EXPECT_EQ(uninit_copy_n_addr, memory_odr14::uninit_copy_n_tu2());
  EXPECT_EQ(uninit_fill_addr, memory_odr14::uninit_fill_tu2());
  EXPECT_EQ(uninit_fill_n_addr, memory_odr14::uninit_fill_n_tu2());
  EXPECT_EQ(uninit_default_n_addr, memory_odr14::uninit_default_n_tu2());
  EXPECT_EQ(get_pointer_safety_addr, memory_odr14::get_pointer_safety_tu2());
  EXPECT_EQ(declare_reachable_addr, memory_odr14::declare_reachable_tu2());
  EXPECT_EQ(undeclare_reachable_addr, memory_odr14::undeclare_reachable_tu2());
  EXPECT_EQ(declare_no_pointers_addr, memory_odr14::declare_no_pointers_tu2());
  EXPECT_EQ(undeclare_no_pointers_addr, memory_odr14::undeclare_no_pointers_tu2());
}

// 契约 #46 / #39：allocator_arg 为内部链接的命名空间级常量对象（每 TU 一份；GCC 6.4
// `std::allocator_arg` 同语义）；同 TU 内 `cxx14::memory::allocator_arg` 为同一实体。
// CONTRACT: memory:46
// CONTRACT: memory:39
TEST(MemoryCxx14OdrLink, AllocatorArgIsInternalPerTuAndAliasedWithinTu)
{
  EXPECT_TRUE(memory_odr14::allocator_arg_type_tu2());
  EXPECT_TRUE((::std::is_same<decltype(cxx14::allocator_arg),
                              const cxx14::allocator_arg_t>::value));
  EXPECT_EQ(&cxx14::allocator_arg, &cxx14::memory::allocator_arg);
  // 内部链接：每个 TU 各持一份（与 GCC 6.4 命名空间级 constexpr 对象语义一致）。
  EXPECT_NE(&cxx14::allocator_arg, memory_odr14::allocator_arg_addr_tu2());
}

// 契约 #46：#40/#17：traits 别名面与类型身份跨 TU 一致（rebind_traits 嵌套类成员
// 等价、pocma/is_always_equal、allocator<void>::rebind、pointer_traits::rebind、
// cxx14::memory:: 别名同一实体）。
// CONTRACT: memory:46
// CONTRACT: memory:40
TEST(MemoryCxx14OdrLink, TraitsAndAliasSurfaceParityAcrossTUs)
{
  EXPECT_TRUE(memory_odr14::rebind_value_type_tu2());
  typedef cxx14::allocator_traits<
      cxx14::allocator<int> >::rebind_traits<long> rebind_type;
  EXPECT_TRUE((::std::is_same<rebind_type::value_type, long>::value));
  EXPECT_TRUE(memory_odr14::is_always_equal_tu2());
  EXPECT_TRUE((cxx14::allocator_traits<cxx14::allocator<int> >::is_always_equal::value));
  EXPECT_TRUE(memory_odr14::pocma_tu2());
  EXPECT_TRUE((cxx14::allocator_traits<
                  cxx14::allocator<int> >::propagate_on_container_move_assignment::value));
  EXPECT_TRUE(memory_odr14::uses_allocator_true_tu2());
  EXPECT_TRUE((cxx14::uses_allocator<memory_odr14::alloc_aware,
                                     cxx14::allocator<int> >::value));
  EXPECT_FALSE(memory_odr14::uses_allocator_false_tu2());
  EXPECT_FALSE((cxx14::uses_allocator<int, cxx14::allocator<int> >::value));
  EXPECT_TRUE(memory_odr14::allocator_void_rebind_tu2());
  EXPECT_TRUE((::std::is_same<cxx14::allocator<void>::rebind<int>::other,
                              cxx14::allocator<int> >::value));
  EXPECT_TRUE(memory_odr14::pointer_traits_rebind_tu2());
  EXPECT_TRUE((::std::is_same<cxx14::pointer_traits<int *>::rebind<long>::other,
                              long *>::value));
  EXPECT_TRUE((::std::is_same<cxx14::allocator<long>,
                              cxx14::memory::allocator<long> >::value));
  EXPECT_EQ(sizeof(cxx14::allocator<int>), memory_odr14::sizeof_allocator_tu2());
}

// 契约 #46 / #6 / #21：两 TU 各自实际调用同一模板实例（construct 0/1 元、destroy、
// uninitialized_copy、align、allocate 默认 hint 实参），运行结果一致且无重复强符号。
// CONTRACT: memory:46
// CONTRACT: memory:21
TEST(MemoryCxx14OdrLink, ConstructDestroyAndUninitializedWorkAcrossTUs)
{
  EXPECT_EQ(7, memory_odr14::construct_destroy_runtime_tu2());
  cxx14::allocator<int> a;
  int *p = a.allocate(2);
  cxx14::allocator_traits<cxx14::allocator<int> >::construct(a, p, 7);
  cxx14::allocator_traits<cxx14::allocator<int> >::construct(a, p + 1);
  EXPECT_EQ(7, p[0]);
  EXPECT_EQ(0, p[1]);
  EXPECT_EQ(7, p[0] + p[1]);
  cxx14::allocator_traits<cxx14::allocator<int> >::destroy(a, p);
  cxx14::allocator_traits<cxx14::allocator<int> >::destroy(a, p + 1);
  a.deallocate(p, 2);

  EXPECT_EQ(6, memory_odr14::uninitialized_copy_runtime_tu2());
  int src[3] = {1, 2, 3};
  int dst[3] = {-1, -1, -1};
  int *end = cxx14::uninitialized_copy(src, src + 3, dst);
  EXPECT_EQ(6, dst[0] + dst[1] + dst[2]);
  cxx14::destroy(dst, end);
}

// 契约 #46：对齐与默认实参跨 TU 语义一致——`align` 运行时两 TU 均给出 16 对齐；
// `allocator::allocate(n)`（默认 hint 实参）与显式 `allocate(n, 0)` 均可用且互异。
// CONTRACT: memory:46
TEST(MemoryCxx14OdrLink, AlignAndDefaultHintArgumentsAcrossTUs)
{
  EXPECT_TRUE(memory_odr14::align_runtime_tu2());
  unsigned char buffer[64];
  void *ptr = buffer;
  ::std::size_t space = sizeof(buffer);
  void *aligned = cxx14::align(16, 8, ptr, space);
  ASSERT_TRUE(aligned != 0);
  EXPECT_EQ(0u, reinterpret_cast<::std::size_t>(aligned) % 16);
  EXPECT_GE(space, 8u);

  EXPECT_TRUE(memory_odr14::default_hint_allocate_tu2());
  cxx14::allocator<int> a;
  int *p0 = a.allocate(2);
  int *p1 = a.allocate(2, static_cast<const void *>(0));
  EXPECT_TRUE(p0 != 0);
  EXPECT_TRUE(p1 != 0);
  EXPECT_NE(p0, p1);
  a.deallocate(p0, 2);
  a.deallocate(p1, 2);
}
