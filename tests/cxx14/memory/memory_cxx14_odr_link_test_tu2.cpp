// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// 1.1.9 声明与链接 ODR 跨 TU 辅助 TU：链接进
// tests/cxx14/memory/memory_cxx14_odr_link_test.cpp 目标，不单独注册 CTest。
//
// C++14 标准模式公开面：只经 `<cxx14/memory/memory.hpp>` 与标准头使用
// allocator/new_allocator/allocator_traits/pointer_traits/align/addressof/
// destroy/uninitialized_*/pointer_safety 公开名字（契约 #46）；不引用任何实现
// 细节名（铁面测试规范 R14），不做条件编译分支。
//
// include 顺序与主 TU 相反：本 TU 先标准头后 `<cxx14/memory/memory.hpp>`，与主 TU
// （库头在前）混链，验证跨 TU 不同 include 顺序的一致性。

#include <cstddef>
#include <new>
#include <type_traits>

#include <cxx14/memory/memory.hpp>

namespace memory_odr14
{

// 跨 TU ODR 等价类型（两 TU 定义相同）；std 语义下 allocator<int> 自身无
// allocator_type 嵌套类型，uses_allocator 为 true 需借助带 allocator_type 的类型。
struct alloc_aware
{
  typedef cxx14::allocator<int> allocator_type;
};

// —— 公开内联实体 / 模板实例的地址读取（与主 TU 逐项比较相等）——
void (*construct_rvalue_tu2())(cxx14::allocator<int> &, int *, int &&)
{
  return &cxx14::allocator_traits<cxx14::allocator<int> >::construct<int, int>;
}

void (*destroy_int_tu2())(cxx14::allocator<int> &, int *)
{
  return &cxx14::allocator_traits<cxx14::allocator<int> >::destroy<int>;
}

int *(*allocate_tu2())(cxx14::allocator<int> &, ::std::size_t)
{
  typedef int *(*fn_type)(cxx14::allocator<int> &, ::std::size_t);
  return static_cast<fn_type>(
      &cxx14::allocator_traits<cxx14::allocator<int> >::allocate);
}

void (*deallocate_tu2())(cxx14::allocator<int> &, int *, ::std::size_t)
{
  return &cxx14::allocator_traits<cxx14::allocator<int> >::deallocate;
}

::std::size_t (*max_size_tu2())(const cxx14::allocator<int> &)
{
  return &cxx14::allocator_traits<cxx14::allocator<int> >::max_size;
}

cxx14::allocator<int> (*select_tu2())(const cxx14::allocator<int> &)
{
  return &cxx14::allocator_traits<
      cxx14::allocator<int> >::select_on_container_copy_construction;
}

int *(*pointer_to_tu2())(int &)
{
  return &cxx14::pointer_traits<int *>::pointer_to;
}

void *(*align_tu2())(::std::size_t, ::std::size_t, void *&, ::std::size_t &)
{
  return &cxx14::align;
}

int *(*addressof_tu2())(int &) { return &cxx14::addressof<int>; }

void (*destroy_range_tu2())(int *, int *) { return &cxx14::destroy<int *>; }

int *(*destroy_n_tu2())(int *, ::std::size_t)
{
  return &cxx14::destroy_n<int *, ::std::size_t>;
}

int *(*uninit_copy_tu2())(int *, int *, int *)
{
  return &cxx14::uninitialized_copy<int *, int *>;
}

int *(*uninit_copy_n_tu2())(int *, ::std::size_t, int *)
{
  return &cxx14::uninitialized_copy_n<int *, ::std::size_t, int *>;
}

void (*uninit_fill_tu2())(int *, int *, const int &)
{
  return &cxx14::uninitialized_fill<int *, int>;
}

int *(*uninit_fill_n_tu2())(int *, ::std::size_t, const int &)
{
  return &cxx14::uninitialized_fill_n<int *, ::std::size_t, int>;
}

int *(*uninit_default_n_tu2())(int *, ::std::size_t)
{
  return &cxx14::uninitialized_default_n<int *, ::std::size_t>;
}

typedef cxx14::pointer_safety (*get_ps_fn)();
get_ps_fn get_pointer_safety_tu2() { return &cxx14::get_pointer_safety; }

void (*declare_reachable_tu2())(void *) { return &cxx14::declare_reachable; }

int *(*undeclare_reachable_tu2())(int *)
{
  return &cxx14::undeclare_reachable<int>;
}

void (*declare_no_pointers_tu2())(char *, ::std::size_t)
{
  return &cxx14::declare_no_pointers;
}

void (*undeclare_no_pointers_tu2())(char *, ::std::size_t)
{
  return &cxx14::undeclare_no_pointers;
}

// —— allocator_arg（内部链接对象，每 TU 一份；GCC 6.4 同语义）——
const cxx14::allocator_arg_t *allocator_arg_addr_tu2()
{
  return &cxx14::allocator_arg;
}

bool allocator_arg_type_tu2()
{
  return ::std::is_same<decltype(cxx14::allocator_arg),
                        const cxx14::allocator_arg_t>::value;
}

// —— traits / 别名面跨 TU 一致 ——
bool rebind_value_type_tu2()
{
  typedef cxx14::allocator_traits<
      cxx14::allocator<int> >::rebind_traits<long> rebind_type;
  return ::std::is_same<rebind_type::value_type, long>::value;
}

bool is_always_equal_tu2()
{
  return cxx14::allocator_traits<cxx14::allocator<int> >::is_always_equal::value;
}

bool pocma_tu2()
{
  return cxx14::allocator_traits<
      cxx14::allocator<int> >::propagate_on_container_move_assignment::value;
}

bool uses_allocator_true_tu2()
{
  return cxx14::uses_allocator<alloc_aware, cxx14::allocator<int> >::value;
}

bool uses_allocator_false_tu2()
{
  return cxx14::uses_allocator<int, cxx14::allocator<int> >::value;
}

bool allocator_void_rebind_tu2()
{
  return ::std::is_same<cxx14::allocator<void>::rebind<int>::other,
                        cxx14::allocator<int> >::value;
}

bool pointer_traits_rebind_tu2()
{
  return ::std::is_same<cxx14::pointer_traits<int *>::rebind<long>::other,
                        long *>::value;
}

::std::size_t sizeof_allocator_tu2() { return sizeof(cxx14::allocator<int>); }

// —— 运行期跨 TU 实例化：同一模板在两 TU 各自 odr-use 后结果一致 ——
int construct_destroy_runtime_tu2()
{
  cxx14::allocator<int> a;
  int *p = a.allocate(2);
  cxx14::allocator_traits<cxx14::allocator<int> >::construct(a, p, 7);
  cxx14::allocator_traits<cxx14::allocator<int> >::construct(a, p + 1);
  const int sum = p[0] + p[1];
  cxx14::allocator_traits<cxx14::allocator<int> >::destroy(a, p);
  cxx14::allocator_traits<cxx14::allocator<int> >::destroy(a, p + 1);
  a.deallocate(p, 2);
  return sum;
}

int uninitialized_copy_runtime_tu2()
{
  int src[3] = {1, 2, 3};
  int dst[3] = {-1, -1, -1};
  int *end = cxx14::uninitialized_copy(src, src + 3, dst);
  int sum = dst[0] + dst[1] + dst[2];
  cxx14::destroy(dst, end);
  return sum;
}

bool align_runtime_tu2()
{
  unsigned char buffer[64];
  void *ptr = buffer;
  ::std::size_t space = sizeof(buffer);
  void *aligned = cxx14::align(16, 8, ptr, space);
  return aligned != 0 && (reinterpret_cast<::std::size_t>(aligned) % 16) == 0 &&
         space >= 8;
}

bool default_hint_allocate_tu2()
{
  cxx14::allocator<int> a;
  int *p0 = a.allocate(2);
  int *p1 = a.allocate(2, static_cast<const void *>(0));
  const bool ok = p0 != 0 && p1 != 0 && p0 != p1;
  a.deallocate(p0, 2);
  a.deallocate(p1, 2);
  return ok;
}

} // namespace memory_odr14
