// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// memory 单元测试：allocator / pointer_traits 的左值右值调用与 ref 返回/绑定
// （1.1.2 ref 限定轮次）。
//
// 覆盖维度（对齐 docs/验证/1.1.2/memory.md）：
//   * pointer_traits 对 cv void 指针的类实例化（1.1.2 P0 回归：修前
//     `__make_not_void<const void>` 形成 `const void&` 形参引用 → 类实例化即
//     「forming reference to void」硬错误；C++14 std 可正常实例化并查询类型）；
//   * pointer_traits<T*>::pointer_to 的左值引用绑定：对象/const 对象/数组引用/
//     函数引用/花式指针静态 pointer_to；返回 T* 值（不返回引用）；
//   * pointer_traits 的 cv 指针（const/volatile/const volatile T*）pointer_to
//     左值绑定与地址恒等；
//   * allocator_traits 左值/右值调用：allocate/deallocate/construct（0~1 元，
//     左值/右值实参）/destroy 用左值分配器；max_size / select_on_container_copy_construction
//     用 const 分配器与右值分配器（const Alloc& 绑定）；
//   * align 的 ref 语义：通过 `void*&` 更新指针、通过 `size_t&` 扣减 space；
//     失败路径不改写实参；
//   * addressof 的 ref 返回：对象/const/volatile/cv 对象、数组引用、函数引用。
//
// 契约行：memory #11/#19/#22/#23（allocator_traits 类型与调用）、#26/#27
// （pointer_traits / T* 偏特化）、#30（align）、#31（addressof）。
// 仅使用公开聚合头 <cxx14/memory/memory.hpp>、<cxx14/type_traits/type_traits.hpp>
// 与宿主 C++98 标准库；无平台/编译器/标准分支。

#include <gtest/gtest.h>

#include <cxx14/memory/memory.hpp>
#include <cxx14/type_traits/type_traits.hpp>

#include <cstddef>

namespace
{

// 花式指针：供 pointer_traits 主模板的「静态 pointer_to(element_type&)」与
// rebind 走查；element_type = int。
struct ref_boundary_fancy
{
  typedef int element_type;
  typedef ref_boundary_fancy pointer;
  typedef ::std::ptrdiff_t difference_type;

  template <typename U>
  struct rebind
  {
    typedef ref_boundary_fancy other;
  };

  static pointer pointer_to(element_type &r)
  {
    ref_boundary_fancy result;
    result.address = &r;
    return result;
  }

  int *address;
};

// 花式指针：element_type = const void（1.1.2 P0 的另一种触发形态）。
struct cv_void_element_fancy
{
  typedef const void element_type;
  typedef cv_void_element_fancy pointer;
  typedef ::std::ptrdiff_t difference_type;

  template <typename U>
  struct rebind
  {
    typedef cv_void_element_fancy other;
  };
};

// allocator_traits 构造用例的元素类型（C++98 不允许局部类型作模板实参）。
struct ref_boundary_item
{
  ref_boundary_item() : value(0) {}
  ref_boundary_item(int value_) : value(value_) {}
  int value;
};

// 数组引用 / 函数引用边界。
typedef int ref_boundary_row[3];
void ref_boundary_function() {}

} // namespace

// CONTRACT: memory:26
// CONTRACT: memory:27
TEST(MemoryRefBoundary, PointerTraitsCvVoidInstantiation)
{
  // 1.1.2 P0 回归：cv void 指针的 pointer_traits 必须在类实例化阶段可用
  // （修前 `__make_not_void<const void>` → `const void&` → "forming reference
  // to void"）。与 GCC 6.4 std 的 `is_void` 覆盖 cv void 语义一致。
  EXPECT_TRUE(sizeof(cxx14::pointer_traits<const void *>) >= 1);
  EXPECT_TRUE(sizeof(cxx14::pointer_traits<volatile void *>) >= 1);
  EXPECT_TRUE(sizeof(cxx14::pointer_traits<const volatile void *>) >= 1);

  // 类型查询：pointer / element_type / difference_type / rebind 全部可用。
  EXPECT_TRUE((cxx14::is_same<cxx14::pointer_traits<const void *>::pointer,
                              const void *>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::pointer_traits<const void *>::element_type,
                              const void>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::pointer_traits<volatile void *>::
                                element_type,
                              volatile void>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::pointer_traits<const volatile void *>::
                                element_type,
                              const volatile void>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::pointer_traits<const void *>::
                                difference_type,
                              ::std::ptrdiff_t>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::pointer_traits<const void *>::
                                rebind<int>::other,
                              int *>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::pointer_traits<
                                const volatile void *>::rebind<long>::other,
                              long *>::value));

  // 花式指针 element_type = const void：主模板同样可实例化并给出 element_type。
  EXPECT_TRUE(sizeof(cxx14::pointer_traits<cv_void_element_fancy>) >= 1);
  EXPECT_TRUE((cxx14::is_same<
                cxx14::pointer_traits<cv_void_element_fancy>::element_type,
                const void>::value));

  // void* 既有行为不变（__make_not_void<void> 仍映射内部占位类型）。
  EXPECT_TRUE((cxx14::is_same<cxx14::pointer_traits<void *>::element_type,
                              void>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::pointer_traits<void *>::
                                rebind<int>::other,
                              int *>::value));
}

// CONTRACT: memory:26
// CONTRACT: memory:27
TEST(MemoryRefBoundary, PointerTraitsLvalueRefBinding)
{
  int value = 1;
  const int const_value = 2;

  // 非 const 左值绑定 T* 形态；const 左值绑定 const T* 形态。
  EXPECT_EQ(&value, cxx14::pointer_traits<int *>::pointer_to(value));
  EXPECT_EQ(&const_value,
            cxx14::pointer_traits<const int *>::pointer_to(const_value));
  // 非 const 左值也可绑定 const T* 的 pointer_to（只读视角）。
  EXPECT_EQ(static_cast<const int *>(&value),
            cxx14::pointer_traits<const int *>::pointer_to(value));

  // 数组引用：pointer_traits<row*>::pointer_to(row&) 返回 row*（数组指针）。
  ref_boundary_row row = {1, 2, 3};
  EXPECT_TRUE(cxx14::pointer_traits<ref_boundary_row *>::pointer_to(row) == &row);
  EXPECT_EQ(1, (*cxx14::pointer_traits<ref_boundary_row *>::pointer_to(row))[0]);

  // 函数引用：返回函数指针值（C++14 [pointer.traits] 对函数类型同样成立）。
  EXPECT_TRUE(cxx14::pointer_traits<void (*)()>::pointer_to(
                ref_boundary_function) == &ref_boundary_function);

  // 花式指针主模板：静态 pointer_to(element_type&) 经左值绑定转发。
  ref_boundary_fancy fancy =
    cxx14::pointer_traits<ref_boundary_fancy>::pointer_to(value);
  EXPECT_EQ(&value, fancy.address);
}

// CONTRACT: memory:27
TEST(MemoryRefBoundary, PointerTraitsCvQualifiedLvalueBinding)
{
  int value = 1;
  const int const_value = 2;
  volatile int volatile_value = 3;
  const volatile int cv_value = 4;

  // const / volatile / const volatile T* 的 pointer_to 左值绑定与地址恒等。
  EXPECT_EQ(&const_value,
            cxx14::pointer_traits<const int *>::pointer_to(const_value));
  // gtest 1.8 的指针打印对 volatile 限定会触发 cast-away 诊断，用 bool 比较。
  EXPECT_TRUE(cxx14::pointer_traits<const volatile int *>::pointer_to(cv_value) ==
              &cv_value);
  volatile int *volatile_pointer =
    cxx14::pointer_traits<volatile int *>::pointer_to(volatile_value);
  EXPECT_TRUE(volatile_pointer == &volatile_value);

  // 返回类型是 T* 值（不是引用）：可直接与取址结果比较并传给函数。
  int *plain_pointer = cxx14::pointer_traits<int *>::pointer_to(value);
  EXPECT_EQ(&value, plain_pointer);
  EXPECT_EQ(*plain_pointer, value);
}

// CONTRACT: memory:11
// CONTRACT: memory:19
// CONTRACT: memory:22
// CONTRACT: memory:23
TEST(MemoryRefBoundary, AllocatorTraitsLvalueRvalueCalls)
{
  typedef cxx14::allocator<ref_boundary_item> item_allocator;
  typedef cxx14::allocator_traits<item_allocator> item_traits;

  item_allocator allocator;
  ref_boundary_item *storage = item_traits::allocate(allocator, 3);
  ASSERT_TRUE(storage != 0);

  // 0 元 / 左值实参 / 右值实参（C++98 载体按 const& 拷贝路径，B 类）三种构造。
  item_traits::construct(allocator, storage);
  int lvalue = 7;
  item_traits::construct(allocator, storage + 1, lvalue);
  item_traits::construct(allocator, storage + 2, 9);
  EXPECT_EQ(0, storage[0].value);
  EXPECT_EQ(7, storage[1].value);
  EXPECT_EQ(9, storage[2].value);

  item_traits::destroy(allocator, storage);
  item_traits::destroy(allocator, storage + 1);
  item_traits::destroy(allocator, storage + 2);
  item_traits::deallocate(allocator, storage, 3);

  // const 分配器视角：max_size / select_on_container_copy_construction 取
  // const Alloc&，左值/右值分配器都可绑定（C++14 同）。
  typedef cxx14::allocator_traits<cxx14::allocator<int> > int_traits;
  const cxx14::allocator<int> const_allocator;
  EXPECT_EQ(const_allocator.max_size(),
            int_traits::max_size(const_allocator));
  cxx14::allocator<int> selected =
    int_traits::select_on_container_copy_construction(const_allocator);
  EXPECT_EQ(const_allocator.max_size(), selected.max_size());

  EXPECT_EQ((std::size_t)-1 / sizeof(int),
            int_traits::max_size(cxx14::allocator<int>()));
  cxx14::allocator<int> selected_from_rvalue =
    int_traits::select_on_container_copy_construction(cxx14::allocator<int>());
  EXPECT_EQ((std::size_t)-1 / sizeof(int),
            selected_from_rvalue.max_size());
}

// CONTRACT: memory:30
TEST(MemoryRefBoundary, AlignRefBoundary)
{
  char buffer[64];
  void *pointer = buffer;
  std::size_t space = sizeof(buffer);

  // align 通过 `void*&` / `size_t&` 更新实参：ptr 前移到对齐地址，space 扣减
  // 对齐开销（不扣 size，[ptr.align]）。
  void *aligned = cxx14::align(16, 8, pointer, space);
  ASSERT_TRUE(aligned != 0);
  EXPECT_EQ(aligned, pointer);
  EXPECT_EQ(0u, reinterpret_cast<std::size_t>(aligned) % 16u);
  const std::size_t aligned_offset =
    static_cast<std::size_t>(static_cast<char *>(aligned) - buffer);
  EXPECT_EQ(sizeof(buffer) - aligned_offset, space);

  // 失败路径不改写实参（引用保持原值）。
  void *failed_pointer = buffer;
  std::size_t failed_space = 4;
  EXPECT_TRUE(cxx14::align(64, 8, failed_pointer, failed_space) == 0);
  EXPECT_EQ(static_cast<void *>(buffer), failed_pointer);
  EXPECT_EQ(static_cast<std::size_t>(4), failed_space);
}

// CONTRACT: memory:31
TEST(MemoryRefBoundary, AddressofRefBoundary)
{
  int value = 1;
  const int const_value = 2;
  volatile int volatile_value = 3;
  const volatile int cv_value = 4;

  // 对象引用的 cv 保留（返回 T* 值，不返回引用）。
  EXPECT_EQ(&value, cxx14::addressof(value));
  EXPECT_EQ(&const_value, cxx14::addressof(const_value));
  EXPECT_TRUE(cxx14::addressof(volatile_value) == &volatile_value);
  EXPECT_TRUE(cxx14::addressof(cv_value) == &cv_value);

  // 数组引用 / 函数引用：addressof 对非对象类型同样返回真实地址。
  ref_boundary_row row = {1, 2, 3};
  EXPECT_TRUE(cxx14::addressof(row) == &row);
  EXPECT_TRUE(cxx14::addressof(ref_boundary_function) ==
              &ref_boundary_function);
}
