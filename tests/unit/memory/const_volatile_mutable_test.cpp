// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// memory 单元测试：const / volatile / mutable 属性族、const allocator 操作、
// const 对象 API 与 const 重载（1.1.1 const-volatile-mutable 轮次）。
//
// 覆盖维度（对齐 docs/验证/1.1.1/memory.md）：
//   * const allocator / const new_allocator 对象操作：max_size、address（含
//     const 重载）、拷贝/跨 value_type 构造、相等比较；
//   * const 分配器上的 allocator_traits 操作：max_size(const Alloc&) /
//     select_on_container_copy_construction(const Alloc&)；
//   * const Alloc& 视角下的钩子探测：只有非 const max_size/soccc 时必须回退
//     （C++14 [allocator.traits.members]）；
//   * pointer_traits 的 cv 指针（const/volatile/const volatile T*）与静态成员经
//     const 对象调用；addressof 返回精确 cv 归属（const 对象 API）；
//   * uses_allocator 对 const/volatile/const volatile 类型与 const Alloc 的判定；
//   * const pointer_safety 对象（比较双向、拷贝、static_cast<int>、默认构造）；
//   * const allocator_arg_t / allocator_arg（explicit 标签的 const 使用）。
//
// 契约行：memory #1/#2/#3/#5（allocator 类型/构造/address/max_size）、#11
// （allocator_traits 类型）、#22/#23（max_size/soccc）、#26/#27（pointer_traits）、
// #31（addressof）、#38（uses_allocator）、#39（allocator_arg）、#45（pointer_safety）。
// 只使用公开聚合头 <cxx14/memory/memory.hpp> 与 <cxx14/type_traits/type_traits.hpp>；
// 无平台/编译器/语言标准分支。

#include <gtest/gtest.h>

#include <cxx14/memory/memory.hpp>
#include <cxx14/type_traits/type_traits.hpp>

#include <cstddef>
#include <limits>

namespace
{

// addressof 返回的精确 cv 归属：重载决议命中 exact 匹配（1=非 const，2=const，
// 3=volatile，4=const volatile）。C++98 无 decltype，用指针重载精确匹配。
int addressof_kind(int *) { return 1; }
int addressof_kind(const int *) { return 2; }
int addressof_kind(volatile int *) { return 3; }
int addressof_kind(const volatile int *) { return 4; }

// 只有 const 钩子的有状态分配器：C++14 const Alloc& 视角下可调用。
class const_hooks_alloc
{
public:
  typedef int value_type;

  explicit const_hooks_alloc(int max_size_value_ = 0)
    : _M_max_size(max_size_value_) {}

  const_hooks_alloc(const const_hooks_alloc &other)
    : _M_max_size(other._M_max_size) {}

  template <typename U>
  struct rebind
  {
    typedef const_hooks_alloc other;
  };

  int max_size() const { return _M_max_size; }

  const_hooks_alloc select_on_container_copy_construction() const
  {
    return const_hooks_alloc(_M_max_size + 1);
  }

private:
  int _M_max_size;
};

// 只有非 const 钩子的分配器：const Alloc& 上不可调用 → allocator_traits 必须
// 回退到标准默认行为（numeric_limits 回退 / 返回副本）。
class nonconst_hooks_alloc
{
public:
  typedef int value_type;

  nonconst_hooks_alloc() : _M_max_size(7) {}

  template <typename U>
  struct rebind
  {
    typedef nonconst_hooks_alloc other;
  };

  int max_size() { return _M_max_size; }

  nonconst_hooks_alloc select_on_container_copy_construction()
  {
    return nonconst_hooks_alloc();
  }

private:
  int _M_max_size;
};

// uses_allocator 探针类型。
class uses_alloc_type
{
public:
  typedef cxx14::allocator<int> allocator_type;
};

class plain_type
{
};

} // namespace

// CONTRACT: memory:2
// CONTRACT: memory:3
// CONTRACT: memory:5
TEST(MemoryConst, ConstAllocatorOperations)
{
  // const allocator 对象：max_size / address（含 const 重载）都是 const 成员。
  const cxx14::allocator<int> const_alloc;
  EXPECT_EQ((std::size_t)-1 / sizeof(int), const_alloc.max_size());

  int value = 1;
  EXPECT_EQ(&value, const_alloc.address(value));
  const int const_value = 2;
  EXPECT_EQ(&const_value, const_alloc.address(const_value));

  // 从 const 分配器拷贝构造 / 跨 value_type 构造 / 相等比较。
  cxx14::allocator<int> copied_from_const(const_alloc);
  EXPECT_TRUE(const_alloc == copied_from_const);
  EXPECT_FALSE(const_alloc != copied_from_const);

  const cxx14::allocator<long> const_long_alloc;
  cxx14::allocator<int> cross_type(const_long_alloc);
  EXPECT_TRUE(const_alloc == cross_type);

  // const new_allocator 对象同样提供 const max_size/address。
  const cxx14::new_allocator<int> const_new_alloc;
  EXPECT_EQ((std::size_t)-1 / sizeof(int), const_new_alloc.max_size());
  EXPECT_EQ(&value, const_new_alloc.address(value));
  EXPECT_EQ(&const_value, const_new_alloc.address(const_value));
}

// CONTRACT: memory:11
// CONTRACT: memory:22
// CONTRACT: memory:23
TEST(MemoryConst, ConstAllocatorTraitsOperations)
{
  // const Alloc& 视角：有 const 钩子时 max_size / soccc 正常透传。
  typedef cxx14::allocator_traits<const_hooks_alloc> const_traits;
  const const_hooks_alloc const_alloc(9);
  EXPECT_EQ(static_cast<std::size_t>(9), const_traits::max_size(const_alloc));

  const_hooks_alloc selected =
    const_traits::select_on_container_copy_construction(const_alloc);
  EXPECT_EQ(10, selected.max_size());

  // allocator_traits 全静态：const 对象上也能调用（无 this 依赖）。
  const const_traits const_traits_object = const_traits();
  EXPECT_EQ(static_cast<std::size_t>(9),
            const_traits_object.max_size(const_alloc));

  // 非 const 钩子在 const Alloc& 上不可调用 → 标准回退：
  // max_size = numeric_limits<size_type>::max()/sizeof(value_type)；
  // soccc = 分配器副本。
  typedef cxx14::allocator_traits<nonconst_hooks_alloc> fallback_traits;
  const nonconst_hooks_alloc nonconst_alloc;
  typedef fallback_traits::size_type fallback_size_type;
  EXPECT_EQ(
    static_cast<fallback_size_type>((std::numeric_limits<fallback_size_type>::max)()
                                    / sizeof(int)),
    fallback_traits::max_size(nonconst_alloc));

  nonconst_hooks_alloc fallback_selected =
    fallback_traits::select_on_container_copy_construction(nonconst_alloc);
  EXPECT_EQ(7, fallback_selected.max_size());
}

// CONTRACT: memory:26
// CONTRACT: memory:27
// CONTRACT: memory:31
TEST(MemoryConst, ConstPointerTraitsAndAddressofCv)
{
  // const T*：element_type 保留 const、rebind 剥 cv、pointer_to 返回 const T*。
  typedef cxx14::pointer_traits<const int *> const_pointer_traits;
  EXPECT_TRUE(
    (cxx14::is_same<const_pointer_traits::pointer, const int *>::value));
  EXPECT_TRUE(
    (cxx14::is_same<const_pointer_traits::element_type, const int>::value));
  EXPECT_TRUE(
    (cxx14::is_same<const_pointer_traits::difference_type,
                    std::ptrdiff_t>::value));
  EXPECT_TRUE(
    (cxx14::is_same<const_pointer_traits::rebind<long>::other, long *>::value));

  const int const_value = 5;
  EXPECT_EQ(&const_value, const_pointer_traits::pointer_to(const_value));

  // 全静态：const pointer_traits 对象上调用 pointer_to 可用。
  const const_pointer_traits const_pointer_traits_object = const_pointer_traits();
  EXPECT_EQ(&const_value,
            const_pointer_traits_object.pointer_to(const_value));

  // volatile / const volatile 指针同样保留 cv。
  typedef cxx14::pointer_traits<volatile int *> volatile_pointer_traits;
  EXPECT_TRUE((cxx14::is_same<volatile_pointer_traits::element_type,
                              volatile int>::value));
  typedef cxx14::pointer_traits<const volatile int *> cv_pointer_traits;
  EXPECT_TRUE((cxx14::is_same<cv_pointer_traits::element_type,
                              const volatile int>::value));
  EXPECT_TRUE(
    (cxx14::is_same<cv_pointer_traits::rebind<long>::other, long *>::value));

  // addressof：const / volatile / const volatile 对象的精确 cv 归属（const 对象
  // API：只读对象必须拿得到对应 cv 的指针，不得退化为非 const）。
  int plain_value = 1;
  const int const_object = 2;
  volatile int volatile_object = 3;
  const volatile int cv_object = 4;
  EXPECT_EQ(1, addressof_kind(cxx14::addressof(plain_value)));
  EXPECT_EQ(2, addressof_kind(cxx14::addressof(const_object)));
  EXPECT_EQ(3, addressof_kind(cxx14::addressof(volatile_object)));
  EXPECT_EQ(4, addressof_kind(cxx14::addressof(cv_object)));
}

// CONTRACT: memory:38
TEST(MemoryConst, CvQualifiedUsesAllocator)
{
  // uses_allocator 对 cv 限定类型与 const Alloc 的判定（C++14 [allocator.uses.trait]）。
  EXPECT_TRUE((cxx14::uses_allocator<uses_alloc_type,
                                     cxx14::allocator<int> >::value));
  EXPECT_TRUE((cxx14::uses_allocator<const uses_alloc_type,
                                     cxx14::allocator<int> >::value));
  EXPECT_TRUE((cxx14::uses_allocator<volatile uses_alloc_type,
                                     cxx14::allocator<int> >::value));
  EXPECT_TRUE((cxx14::uses_allocator<const volatile uses_alloc_type,
                                     cxx14::allocator<int> >::value));
  EXPECT_TRUE((cxx14::uses_allocator<uses_alloc_type,
                                     const cxx14::allocator<int> >::value));

  // 无 allocator_type 的类型恒 false（cv 形态同样 false）。
  EXPECT_FALSE((cxx14::uses_allocator<plain_type,
                                      cxx14::allocator<int> >::value));
  EXPECT_FALSE((cxx14::uses_allocator<const plain_type,
                                      cxx14::allocator<int> >::value));
  EXPECT_FALSE((cxx14::uses_allocator<volatile plain_type,
                                      cxx14::allocator<int> >::value));
}

// CONTRACT: memory:45
TEST(MemoryConst, ConstPointerSafetyObject)
{
  // const pointer_safety 对象：比较（双向）、拷贝、static_cast<int> 全部可用。
  const cxx14::pointer_safety from_getter = cxx14::get_pointer_safety();
  const cxx14::pointer_safety relaxed_constant =
    cxx14::pointer_safety::relaxed;

  EXPECT_TRUE(from_getter == relaxed_constant);
  EXPECT_TRUE(relaxed_constant == from_getter);
  EXPECT_TRUE(relaxed_constant == cxx14::pointer_safety::relaxed);
  EXPECT_TRUE(cxx14::pointer_safety::relaxed == relaxed_constant);
  EXPECT_FALSE(relaxed_constant != from_getter);
  EXPECT_TRUE(from_getter != cxx14::pointer_safety::strict);
  EXPECT_EQ(0, static_cast<int>(from_getter));

  // const 对象可被拷贝（载体隐式拷贝构造）。
  cxx14::pointer_safety copy_of_const(from_getter);
  EXPECT_TRUE(copy_of_const == relaxed_constant);

  // 默认构造的 const 载体对象 = relaxed（契约 #45 载体说明）。
  const cxx14::pointer_safety default_const;
  EXPECT_TRUE(default_const == cxx14::pointer_safety::relaxed);
  EXPECT_FALSE(default_const == cxx14::pointer_safety::preferred);
}

// CONTRACT: memory:39
TEST(MemoryConst, ConstAllocatorArgTag)
{
  // allocator_arg_t 的 explicit 默认构造：无 int 隐式转换；const 标签对象可拷贝。
  EXPECT_TRUE((cxx14::is_empty<cxx14::allocator_arg_t>::value));
  EXPECT_FALSE(
    (cxx14::is_convertible<int, cxx14::allocator_arg_t>::value));

  const cxx14::allocator_arg_t &arg_ref = cxx14::allocator_arg;
  EXPECT_EQ(sizeof(cxx14::allocator_arg_t), sizeof(arg_ref));

  cxx14::allocator_arg_t copied_from_const(cxx14::allocator_arg);
  const cxx14::allocator_arg_t const_copied(copied_from_const);
  EXPECT_EQ(sizeof(cxx14::allocator_arg_t), sizeof(const_copied));
}
