// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。
//
// [C++14 迁移] 1.1.6 constexpr / auto / 返回类型专项测试：memory 模块公开
// 载体在 C++14 常量表达式中的可用性，以及公开 API 返回类型/调用侧推导校验。
// 统一参考基准：本地 third_party/gcc-6.4 源码（唯一基准）；宿主 ::std 仅用于
// 标准强制可观察语义的补充对照，实现定义/可选设施不把宿主 std 当基准。
// 仅在现代 C++14 标准模式下构建运行（旧 C++98 编译器不注册）。
//
// 覆盖维度（对齐 docs/验证/1.1.6/memory.md）：
//   * allocator_arg_t / allocator_arg（memory #39）：C++14 literal 类型、
//     `constexpr` 对象/默认构造/函数返回、顶层 const 与 `noexcept` 对拍；
//   * pointer_safety（memory #45）：C++14 literal 类型、`constexpr` 默认构造/
//     枚举值构造/转换/比较、`noexcept`；值域锁本地 GCC6 relaxed/preferred/
//     strict=0/1/2（memory:120-147），不依赖宿主可选 std::pointer_safety；
//   * 公开 API 返回类型（auto / decltype(auto) / 尾置返回审计）：`align` →
//     `void*`、`pointer_traits<T*>::pointer_to` → `T*`、`allocator_traits`
//     静态操作返回类型、`get_pointer_safety` → `pointer_safety`、
//     `undeclare_reachable` → `T*`、`declare_reachable`/`declare_no_pointers`/
//     `undeclare_no_pointers` → `void`；调用侧 `auto`/`decltype(auto)` 推导；
//   * 标准非 constexpr 接口（align/pointer_to/allocator_traits 成员/
//     get_pointer_safety）保持非 constexpr，仅锁返回类型与运行期语义。
//
// 契约行：memory #39（allocator_arg）、#45（pointer_safety）、#26/#27
// （pointer_traits）、#11/#19（allocator_traits）、#30（align）。
// 仅使用公开聚合头 <cxx14/memory/memory.hpp>、<cxx14/type_traits/type_traits.hpp>
// 与 C++14 标准库。

#include <gtest/gtest.h>

#include <cxx14/memory/memory.hpp>
#include <cxx14/type_traits/type_traits.hpp>

#include <cstddef>
#include <memory>
#include <type_traits>
#include <utility>

namespace
{

// ---------------------------------------------------------------------------
// 1. allocator_arg_t / allocator_arg（C++14 [allocator.tag]）
// ---------------------------------------------------------------------------

constexpr cxx14::allocator_arg_t cxx_allocator_arg = cxx14::allocator_arg;
constexpr cxx14::allocator_arg_t cxx_allocator_arg_default =
  cxx14::allocator_arg_t();

constexpr cxx14::allocator_arg_t make_allocator_arg()
{
  return cxx14::allocator_arg;
}

// C++14 下 std::allocator_arg_t 为 literal 类型；cxx14 载体经
// CXX14_DETAIL_CONSTEXPR 构造对齐（修前 is_literal_type 为 0）。
static_assert(std::is_literal_type<cxx14::allocator_arg_t>::value,
              "cxx14::allocator_arg_t must be a literal type in C++14");
static_assert(std::is_literal_type<cxx14::allocator_arg_t>::value
                == std::is_literal_type<std::allocator_arg_t>::value,
              "allocator_arg_t literal parity");
static_assert(std::is_same<decltype(cxx14::allocator_arg),
                           const cxx14::allocator_arg_t>::value,
              "allocator_arg must be a const object");
static_assert(std::is_const<typename std::remove_reference<
                decltype(cxx14::allocator_arg)>::type>::value,
              "allocator_arg const parity with std::allocator_arg");
static_assert(std::is_same<decltype(make_allocator_arg()),
                           cxx14::allocator_arg_t>::value,
              "constexpr function returning allocator_arg_t");
static_assert(noexcept(cxx14::allocator_arg_t()),
              "allocator_arg_t default construction is noexcept");
static_assert(noexcept(cxx14::allocator_arg_t(cxx14::allocator_arg)),
              "allocator_arg_t copy construction is noexcept");
static_assert(!std::is_convertible<int, cxx14::allocator_arg_t>::value,
              "explicit default constructor must block int conversion");

// ---------------------------------------------------------------------------
// 2. pointer_safety（C++14 [util.dynamic.safety]；std 为 scoped enum）
// ---------------------------------------------------------------------------

constexpr cxx14::pointer_safety cxx_ps_relaxed =
  cxx14::pointer_safety::relaxed;
constexpr cxx14::pointer_safety cxx_ps_strict =
  cxx14::pointer_safety::strict;
constexpr cxx14::pointer_safety cxx_ps_default = cxx14::pointer_safety();
constexpr cxx14::pointer_safety cxx_ps_value_init{};
constexpr cxx14::pointer_safety cxx_ps_from_enum(
  cxx14::pointer_safety::preferred);
constexpr int cxx_ps_strict_value = static_cast<int>(cxx_ps_strict);
constexpr bool cxx_ps_eq = (cxx_ps_relaxed == cxx14::pointer_safety::relaxed);
constexpr bool cxx_ps_ne = (cxx_ps_strict != cxx_ps_relaxed);
constexpr bool cxx_ps_default_eq =
  (cxx_ps_default == cxx14::pointer_safety::relaxed);

static_assert(std::is_literal_type<cxx14::pointer_safety>::value,
              "cxx14::pointer_safety must be literal in C++14");
// 不要求 std::pointer_safety 存在/同特征：libc++ 未提供 std::pointer_safety
// （C++14 [util.dynamic.safety] 可选实现面），只校验本库字面类型与取值。
static_assert(std::is_trivially_copyable<cxx14::pointer_safety>::value,
              "cxx14::pointer_safety must be trivially copyable");
static_assert(std::is_standard_layout<cxx14::pointer_safety>::value,
              "cxx14::pointer_safety must be standard layout");
static_assert(cxx_ps_strict_value == 2, "strict enum value");
static_assert(static_cast<int>(cxx_ps_from_enum) == 1, "preferred enum value");
static_assert(static_cast<int>(cxx14::pointer_safety::relaxed) == 0,
              "relaxed enum value");
static_assert(cxx_ps_eq, "relaxed == relaxed must be constant true");
static_assert(cxx_ps_ne, "strict != relaxed must be constant true");
static_assert(cxx_ps_default_eq, "default construction is relaxed");
static_assert(noexcept(cxx14::pointer_safety()),
              "pointer_safety default construction is noexcept");
static_assert(noexcept(static_cast<int>(cxx_ps_relaxed)),
              "pointer_safety value conversion is noexcept");
static_assert(noexcept(cxx_ps_relaxed == cxx_ps_strict),
              "pointer_safety comparison is noexcept");
// 1.1.3 既有 B 边界保持：C++98 用户声明构造使其仍非平凡/非 POD。
static_assert(!std::is_trivially_default_constructible<
                cxx14::pointer_safety>::value,
              "pointer_safety triviality remains a C++98 carrier boundary");
static_assert(std::is_trivially_copyable<cxx14::pointer_safety>::value,
              "pointer_safety remains trivially copyable");

// ---------------------------------------------------------------------------
// 3. 公开 API 返回类型与 noexcept（auto / decltype(auto) / 尾置返回审计）
// ---------------------------------------------------------------------------

typedef cxx14::allocator<int> test_alloc;
typedef cxx14::allocator_traits<test_alloc> test_alloc_traits;

// align 返回 void*（C++14 [ptr.align] 不要求 constexpr；GCC 6.4 非 constexpr）。
static_assert(std::is_same<
                decltype(cxx14::align(std::declval<std::size_t>(),
                                      std::declval<std::size_t>(),
                                      std::declval<void*&>(),
                                      std::declval<std::size_t&>())),
                void*>::value,
              "align returns void*");
static_assert(noexcept(cxx14::align(std::declval<std::size_t>(),
                                    std::declval<std::size_t>(),
                                    std::declval<void*&>(),
                                    std::declval<std::size_t&>())),
              "align is unconditionally noexcept");

// pointer_traits<T*>::pointer_to 返回 T*（C++14 不要求 constexpr）。
static_assert(std::is_same<
                decltype(cxx14::pointer_traits<int*>::pointer_to(
                  std::declval<int&>())),
                int*>::value,
              "pointer_traits<int*>::pointer_to returns int*");
static_assert(noexcept(cxx14::pointer_traits<int*>::pointer_to(
                std::declval<int&>())),
              "pointer_traits<T*>::pointer_to is noexcept");

// allocator_traits 静态操作返回类型（C++14 不要求 constexpr）。
static_assert(std::is_same<decltype(test_alloc_traits::allocate(
                            std::declval<test_alloc&>(),
                            std::declval<std::size_t>())),
                           int*>::value,
              "allocator_traits::allocate returns pointer");
static_assert(std::is_same<decltype(test_alloc_traits::allocate(
                            std::declval<test_alloc&>(),
                            std::declval<std::size_t>(),
                            std::declval<const void*>())),
                           int*>::value,
              "allocator_traits::allocate(hint) returns pointer");
static_assert(std::is_same<decltype(test_alloc_traits::max_size(
                            std::declval<const test_alloc&>())),
                           std::size_t>::value,
              "allocator_traits::max_size returns size_type");
static_assert(std::is_same<decltype(
                            test_alloc_traits::select_on_container_copy_construction(
                              std::declval<const test_alloc&>())),
                           test_alloc>::value,
              "allocator_traits::select_on_container_copy_construction returns allocator");
static_assert(noexcept(test_alloc_traits::max_size(
                std::declval<const test_alloc&>())),
              "allocator_traits::max_size is noexcept");
static_assert(std::is_same<
                typename test_alloc_traits::template rebind_traits<double>::pointer,
                double*>::value,
              "allocator_traits::rebind_traits<double>::pointer is double*");

// pointer_safety 钩子返回类型。
static_assert(std::is_same<decltype(cxx14::get_pointer_safety()),
                           cxx14::pointer_safety>::value,
              "get_pointer_safety returns pointer_safety");
static_assert(noexcept(cxx14::get_pointer_safety()),
              "get_pointer_safety is noexcept");
static_assert(std::is_same<
                decltype(cxx14::undeclare_reachable(std::declval<int*>())),
                int*>::value,
              "undeclare_reachable returns T*");
static_assert(std::is_same<
                decltype(cxx14::declare_reachable(std::declval<void*>())),
                void>::value,
              "declare_reachable returns void");
static_assert(std::is_same<
                decltype(cxx14::declare_no_pointers(std::declval<char*>(),
                                                    std::declval<std::size_t>())),
                void>::value,
              "declare_no_pointers returns void");
static_assert(std::is_same<
                decltype(cxx14::undeclare_no_pointers(std::declval<char*>(),
                                                      std::declval<std::size_t>())),
                void>::value,
              "undeclare_no_pointers returns void");

// ---------------------------------------------------------------------------
// 运行期用例
// ---------------------------------------------------------------------------

// CONTRACT: memory:39
TEST(MemoryConstexprAuto, AllocatorArgIsLiteralAndConstexpr)
{
  // C++14 literal 属性与 std 对拍（修前均为 0）。
  EXPECT_TRUE(std::is_literal_type<cxx14::allocator_arg_t>::value);
  EXPECT_EQ(std::is_literal_type<cxx14::allocator_arg_t>::value,
            std::is_literal_type<std::allocator_arg_t>::value);

  // constexpr 对象/默认构造/函数返回在运行期可用（编译期已由 static_assert 锁定）。
  EXPECT_EQ(sizeof(cxx14::allocator_arg_t), sizeof(cxx_allocator_arg));
  EXPECT_EQ(sizeof(cxx14::allocator_arg_t), sizeof(cxx_allocator_arg_default));
  cxx14::allocator_arg_t from_fn = make_allocator_arg();
  EXPECT_EQ(sizeof(cxx14::allocator_arg_t), sizeof(from_fn));

  // const 对象地址可用；载体仍为空类且显式默认构造。
  const cxx14::allocator_arg_t *arg_addr = &cxx14::allocator_arg;
  EXPECT_NE(static_cast<const void*>(0), static_cast<const void*>(arg_addr));
  EXPECT_TRUE((cxx14::is_empty<cxx14::allocator_arg_t>::value));
  EXPECT_TRUE((cxx14::is_same<decltype(cxx14::allocator_arg),
                              const cxx14::allocator_arg_t>::value));
  EXPECT_TRUE((cxx14::is_same<decltype(make_allocator_arg()),
                              cxx14::allocator_arg_t>::value));
}

// CONTRACT: memory:45
TEST(MemoryConstexprAuto, PointerSafetyLiteralAndConstexpr)
{
  // C++14 literal 属性（本库 scoped enum 模拟载体；不依赖 std::pointer_safety，
  // 因 libc++ 未提供该标准可选设施）。
  EXPECT_TRUE(std::is_literal_type<cxx14::pointer_safety>::value);
  EXPECT_TRUE(std::is_trivially_copyable<cxx14::pointer_safety>::value);
  EXPECT_TRUE(std::is_standard_layout<cxx14::pointer_safety>::value);

  // constexpr 构造/转换/比较结果在运行期保持一致。
  EXPECT_EQ(0, static_cast<int>(cxx_ps_relaxed));
  EXPECT_EQ(1, static_cast<int>(cxx_ps_from_enum));
  EXPECT_EQ(2, static_cast<int>(cxx_ps_strict));
  EXPECT_EQ(0, static_cast<int>(cxx_ps_default));
  EXPECT_EQ(0, static_cast<int>(cxx_ps_value_init));
  EXPECT_TRUE(cxx_ps_eq);
  EXPECT_TRUE(cxx_ps_ne);
  EXPECT_TRUE(cxx_ps_default_eq);
  EXPECT_TRUE(cxx_ps_value_init == cxx14::pointer_safety::relaxed);

  // 运行期构造/转换与 1.1.3 既有语义不变。
  cxx14::pointer_safety default_value;
  EXPECT_TRUE(default_value == cxx14::pointer_safety::relaxed);
  EXPECT_TRUE(cxx14::get_pointer_safety()
              == cxx14::pointer_safety::relaxed);
  EXPECT_TRUE((cxx14::is_nothrow_default_constructible<
               cxx14::pointer_safety>::value));
  EXPECT_TRUE((cxx14::is_trivially_copyable<cxx14::pointer_safety>::value));
  EXPECT_TRUE((cxx14::is_standard_layout<cxx14::pointer_safety>::value));
}

// CONTRACT: memory:30
// CONTRACT: memory:26
// CONTRACT: memory:11
// CONTRACT: memory:19
TEST(MemoryConstexprAuto, PublicApiReturnTypesAndCallSiteDeduction)
{
  // align：返回 void*；auto / decltype(auto) 调用侧推导一致。
  char storage[128];
  void *ptr = storage;
  std::size_t space = sizeof(storage);
  void *aligned = cxx14::align(alignof(double), sizeof(double), ptr, space);
  EXPECT_NE(static_cast<void*>(0), aligned);
  EXPECT_EQ(static_cast<std::size_t>(0),
            reinterpret_cast<std::size_t>(aligned) % alignof(double));

  void *ptr_auto = storage;
  std::size_t space_auto = sizeof(storage);
  auto aligned_auto =
    cxx14::align(alignof(double), sizeof(double), ptr_auto, space_auto);
  EXPECT_EQ(aligned, aligned_auto);

  void *ptr_decl = storage;
  std::size_t space_decl = sizeof(storage);
  decltype(auto) aligned_decl =
    cxx14::align(alignof(double), sizeof(double), ptr_decl, space_decl);
  EXPECT_EQ(aligned, aligned_decl);

  // pointer_traits<T*>::pointer_to：返回 T*；auto / decltype(auto) 一致。
  int value = 7;
  int *p = cxx14::pointer_traits<int*>::pointer_to(value);
  EXPECT_EQ(&value, p);
  auto p_auto = cxx14::pointer_traits<int*>::pointer_to(value);
  decltype(auto) p_decl = cxx14::pointer_traits<int*>::pointer_to(value);
  EXPECT_EQ(p, p_auto);
  EXPECT_EQ(p, p_decl);

  // allocator_traits：返回类型与 auto 推导一致；运行期分配/释放正常。
  test_alloc alloc;
  test_alloc_traits::size_type max_size = test_alloc_traits::max_size(alloc);
  EXPECT_GT(max_size, static_cast<std::size_t>(0));
  auto max_size_auto = test_alloc_traits::max_size(alloc);
  decltype(auto) max_size_decl = test_alloc_traits::max_size(alloc);
  EXPECT_EQ(max_size, max_size_auto);
  EXPECT_EQ(max_size, max_size_decl);

  int *allocated = test_alloc_traits::allocate(alloc, 1);
  EXPECT_NE(static_cast<int*>(0), allocated);
  test_alloc_traits::deallocate(alloc, allocated, 1);

  test_alloc copied = test_alloc_traits::select_on_container_copy_construction(
    alloc);
  auto copied_auto =
    test_alloc_traits::select_on_container_copy_construction(alloc);
  (void)copied;
  (void)copied_auto;

  // pointer_safety 钩子：返回类型与 auto / decltype(auto) 推导一致。
  int reachable = 0;
  int *rp = &reachable;
  cxx14::declare_reachable(rp);
  int *returned = cxx14::undeclare_reachable(rp);
  EXPECT_EQ(rp, returned);
  auto returned_auto = cxx14::undeclare_reachable(rp);
  decltype(auto) returned_decl = cxx14::undeclare_reachable(rp);
  EXPECT_EQ(rp, returned_auto);
  EXPECT_EQ(rp, returned_decl);
  cxx14::declare_no_pointers(reinterpret_cast<char*>(&reachable),
                             sizeof(reachable));
  cxx14::undeclare_no_pointers(reinterpret_cast<char*>(&reachable),
                               sizeof(reachable));

  auto ps_auto = cxx14::get_pointer_safety();
  decltype(auto) ps_decl = cxx14::get_pointer_safety();
  EXPECT_TRUE(ps_auto == cxx14::pointer_safety::relaxed);
  EXPECT_TRUE(ps_decl == cxx14::pointer_safety::relaxed);
}

} // namespace
