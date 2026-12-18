// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// cxx14 伞头单元测试（九）：explicit / safe-bool / 隐式转换 / move-only
// （1.1.4 第一轮）。
//
// 审计面（docs/验证/1.1.4/umbrella-version.md）：
//   * 伞头/版本头自有面：`cxx14.hpp` 纯聚合（52 行、20 include、无 class/struct/
//     enum/union 声明）⇒ explicit 构造、safe-bool、隐式转换、move-only 四维度
//     均 N/A；`version.hpp` 仅 7 个对象式宏 + 1 个公开自由函数（`const char*`
//     只读实例），未宏化 explicit/operator 等关键字。
//   * 经伞头聚合导出的 explicit 构造：`unique_ptr(pointer)`/`unique_ptr<T[]>`
//     裸指针、`shared_ptr(Y*)`、`shared_ptr(weak_ptr)` 均为 explicit（copy-init
//     拒绝由探针锁定）；`vector(size_type)` 显式；`tag(T&)`/`rvalue(T&)` 显式，
//     `rvalue(const tag&)` 非 explicit（契约 #4）。
//   * safe-bool：`unique_ptr`/`shared_ptr` 的 if/!/&&/?:/`static_cast<bool>`/直接
//     初始化 `bool b(up)` 可用；`int i = up`、`up + 1`、`up == true`、`delete up`
//     拒绝（探针锁定）；已知 B3 边界（`bool b = up`、`take_bool(up)` 经 safe-bool
//     隐式转 bool）与 `function` 的 `bool b = f` 可用；`weak_ptr` 无 bool 转换。
//   * 隐式转换：`shared_ptr<Base> = shared_ptr<Derived>`、`weak_ptr<Base> =
//     shared_ptr<Derived>`、加 const/转 void、`unique_ptr<Base>(move(Derived))`、
//     `shared_ptr<Base> = move(unique_ptr<Derived>)`、`make_unique`/`make_shared`
//     隐式接管、weak→shared 显式直构；负向（不相关/向下/去 const/去 void）由
//     探针锁定；`is_convertible` 显式构造不参与。
//   * move-only：`unique_ptr` 拷贝私有封印；tag 移动/转换移动/载体移交/
//     `exchange`/`swap` 经载体；`thread`/`mutex`/`lock_guard`/`atomic`/`future`/
//     `promise` 拷贝封印（探针）；`shared_ptr`/`weak_ptr`/`shared_future` 可拷贝。
//   * 跨模块 1.1.4 P0（本分支基于 1.1.3 未合并）：smart_ptr 弱/强右值互转、move
//     派生→基类 tag 转换、function safe-bool、concurrency launch 位运算、algorithm
//     move-only 生成器 tag、container explicit 对齐——基线形态与归属分支在报告
//     §2.4 登记；本 TU 只断言与这些修复无关的稳定语义。
//
// 只使用公开接口：模块聚合头 + 伞头 + 标准头；无平台/编译器/标准分支。
#include <gtest/gtest.h>

#include "support/cxx14_trait_exact.hpp"

#include <cxx14/smart_ptr/smart_ptr.hpp>
#include <cxx14/container/container.hpp>
#include <cxx14/concurrency/concurrency.hpp>
#include <cxx14/functional/functional.hpp>
#include <cxx14/algorithm/algorithm.hpp>
#include <cxx14/move/move.hpp>

#include <cxx14/cxx14.hpp>
// 重复包含幂等（契约 #3 的包含面部分）。
#include <cxx14/cxx14.hpp>

#include <cstring>

namespace
{

struct heavy
{
  int v;

  explicit heavy(int x) : v(x) { }
  heavy(const cxx14::tag<heavy> &other) : v(other.get().v)
  {
    other.get().v = 0;
  }
  heavy &operator=(const cxx14::tag<heavy> &other)
  {
    v = other.get().v;
    other.get().v = 0;
    return *this;
  }
  heavy(const heavy &other) : v(other.v) { }
  heavy &operator=(const heavy &other)
  {
    v = other.v;
    return *this;
  }
};

struct move_only_res
{
  int v;

  explicit move_only_res(int x) : v(x) { }
  move_only_res(const cxx14::tag<move_only_res> &other) : v(other.get().v)
  {
    other.get().v = 0;
  }
  move_only_res &operator=(const cxx14::tag<move_only_res> &other)
  {
    v = other.get().v;
    other.get().v = 0;
    return *this;
  }

private:
  move_only_res(const move_only_res &);
  move_only_res &operator=(const move_only_res &);
};

struct base_obj
{
  int value;

  explicit base_obj(int x) : value(x) { }
  base_obj(const cxx14::tag<base_obj> &other) : value(other.get().value)
  {
    other.get().value = 0;
  }
  base_obj &operator=(const cxx14::tag<base_obj> &other)
  {
    value = other.get().value;
    other.get().value = 0;
    return *this;
  }
  base_obj(const base_obj &other) : value(other.value) { }
};

struct derived_obj : base_obj
{
  int extra;

  derived_obj() : base_obj(7), extra(8) { }
};

int nullary() { return 11; }

void take_bool(bool value) { (void)value; }

} // namespace

// CONTRACT: cxx14:8 —— 版本面：自由函数只读 `const char*`（无类、无 explicit/
// safe-bool/转换/move-only 维度）；版本宏为常量表达式并嵌入版本串。
TEST(UmbrellaExplicit, VersionSurfaceReadOnlyAndMacros)
{
  const char *version = cxx14::smart_ptr_module_version();
  ASSERT_TRUE(version != 0);
  const char *const &version_reference = cxx14::smart_ptr_module_version();
  EXPECT_STREQ(version, version_reference);
  EXPECT_TRUE(std::strstr(version, CXX14_VERSION_STRING) != 0);

  const int &binding = CXX14_VERSION;
  EXPECT_EQ(CXX14_VERSION_ENCODE(CXX14_VERSION_MAJOR, CXX14_VERSION_MINOR,
                                 CXX14_VERSION_PATCH),
            binding);
  EXPECT_TRUE(CXX14_VERSION_ATLEAST(1, 0, 0));
}

// CONTRACT: cxx14:1 —— 显式构造：裸指针构造必须显式（copy-init 拒绝由探针锁定）；
// `shared_ptr` 空指针、weak→shared 直接构造、容器单参 size 构造显式可用。
TEST(UmbrellaExplicit, ExplicitRawPointerWeakAndContainerConstruction)
{
  cxx14::unique_ptr<int> unique_int(new int(1));
  ASSERT_TRUE(unique_int.get() != 0);
  EXPECT_EQ(1, *unique_int);
  cxx14::unique_ptr<int> unique_null(0);
  EXPECT_EQ(static_cast<int *>(0), unique_null.get());

  cxx14::unique_ptr<int[]> unique_array(new int[2]());
  unique_array[0] = 2;
  EXPECT_EQ(2, unique_array[0]);

  cxx14::shared_ptr<int> shared_int(new int(3));
  ASSERT_TRUE(shared_int.get() != 0);
  EXPECT_EQ(3, *shared_int);
  EXPECT_EQ(1L, shared_int.use_count());
  cxx14::shared_ptr<int> shared_null(0);
  EXPECT_EQ(static_cast<int *>(0), shared_null.get());
  EXPECT_EQ(0L, shared_null.use_count());

  /* shared_ptr(nullptr_t) 非 explicit（C++14 同形）：`= 0` 空指针构造。 */
  cxx14::shared_ptr<int> shared_copy_null = 0;
  EXPECT_EQ(static_cast<int *>(0), shared_copy_null.get());

  /* weak→shared 为 explicit：直接构造可用（copy-init 拒绝由探针锁定）。 */
  cxx14::weak_ptr<int> weak(shared_int);
  cxx14::shared_ptr<int> from_weak(weak);
  ASSERT_TRUE(from_weak.get() != 0);
  EXPECT_EQ(shared_int.get(), from_weak.get());
  EXPECT_EQ(2L, shared_int.use_count());

  cxx14::vector<int> vector_size(3);
  EXPECT_EQ(3u, vector_size.size());
}

// CONTRACT: cxx14:1 —— 显式 tag/rvalue 载体构造：`tag(T&)` 显式、`rvalue(T&)`/
// `rvalue(T*)` 显式、`rvalue(const tag&)` 非 explicit（契约 #4）；平凡 move 即拷贝。
TEST(UmbrellaExplicit, ExplicitTagAndRvalueCarriers)
{
  int scalar = 1;
  cxx14::tag<int> scalar_tag(scalar);
  EXPECT_TRUE(&scalar_tag.get() == &scalar);
  scalar_tag.get() = 2;
  EXPECT_EQ(2, scalar);

  heavy source(3);
  cxx14::rvalue<heavy> from_tag = cxx14::move(source);
  EXPECT_EQ(0, source.v);
  EXPECT_FALSE(from_tag.empty());
  EXPECT_EQ(3, from_tag.get().v);

  cxx14::rvalue<heavy> from_heap(cxx14::make_rvalue(new heavy(4)));
  EXPECT_EQ(4, from_heap.get().v);

  heavy source2(5);
  cxx14::rvalue<heavy> from_copy = cxx14::make_rvalue_copy(source2);
  EXPECT_EQ(5, from_copy.get().v);

  int trivial = 6;
  int trivial_copy = cxx14::move(trivial);
  EXPECT_EQ(6, trivial_copy);
  EXPECT_EQ(6, trivial); /* 平凡类型：move 即拷贝，源不变 */
}

// CONTRACT: cxx14:1 —— safe-bool：上下文/直接初始化可用；B3 边界（`bool b = up`、
// `take_bool(up)`）与 `function` 的 `bool b = f` 记录；int/算术/比较/delete 拒绝
// 由探针锁定；`weak_ptr` 无 bool 转换。
TEST(UmbrellaExplicit, SafeBoolContextsAndDocumentedImplicitBoolBoundary)
{
  cxx14::unique_ptr<int> unique_present(new int(1));
  cxx14::unique_ptr<int> unique_empty;
  cxx14::shared_ptr<int> shared_present(new int(2));
  cxx14::shared_ptr<int> shared_empty;

  EXPECT_TRUE(static_cast<bool>(unique_present));
  EXPECT_FALSE(static_cast<bool>(unique_empty));
  EXPECT_TRUE(static_cast<bool>(shared_present));
  EXPECT_FALSE(static_cast<bool>(shared_empty));

  bool direct_unique(unique_present);
  bool direct_shared(shared_present);
  EXPECT_TRUE(direct_unique);
  EXPECT_TRUE(direct_shared);

  const bool logical = unique_present && !unique_empty;
  EXPECT_TRUE(logical);
  EXPECT_EQ(1, unique_present ? 1 : 0);
  EXPECT_EQ(0, unique_empty ? 1 : 0);
  EXPECT_TRUE(!!shared_present);
  EXPECT_FALSE(!!shared_empty);

  /* B3 已知边界：safe-bool 可隐式转 bool（C++14 explicit operator bool 拒绝）。 */
  bool copy_unique = unique_present;
  bool copy_shared = shared_present;
  EXPECT_TRUE(copy_unique);
  EXPECT_TRUE(copy_shared);
  take_bool(unique_present);
  take_bool(shared_present);

  /* function：上下文/static_cast 可用；`bool b = f` 为既有可用形态（保持）。 */
  cxx14::function<int()> callable = &nullary;
  cxx14::function<int()> empty_callable;
  EXPECT_TRUE(static_cast<bool>(callable));
  EXPECT_FALSE(static_cast<bool>(empty_callable));
  bool function_copy = callable;
  EXPECT_TRUE(function_copy);
}

// CONTRACT: cxx14:1 —— 转换 trait 与 integral_constant 隐式布尔/整型转换：显式
// 构造不参与 `is_convertible`；隐式转换方向与 std 一致；对象→bool/int 与
// `std::integral_constant` 同形。
TEST(UmbrellaExplicit, IntegralConstantAndConversionTraits)
{
  EXPECT_TRUE((cxx14::is_same<int, int>::value));
  EXPECT_FALSE((cxx14::is_convertible<int *, cxx14::shared_ptr<int> >::value));
  EXPECT_FALSE((cxx14::is_convertible<int *, cxx14::unique_ptr<int> >::value));
  EXPECT_TRUE((cxx14::is_convertible<derived_obj *, base_obj *>::value));
  EXPECT_TRUE(
      (cxx14::is_convertible<cxx14::shared_ptr<derived_obj>,
                             cxx14::shared_ptr<base_obj> >::value));
  EXPECT_TRUE((cxx14::is_convertible<cxx14::shared_ptr<int>,
                                     cxx14::weak_ptr<int> >::value));
  EXPECT_FALSE((cxx14::is_convertible<cxx14::weak_ptr<int>,
                                      cxx14::shared_ptr<int> >::value));

  CXX14_EXPECT_TRAIT_TRUE((cxx14::is_constructible<cxx14::unique_ptr<int>, int *>::value));
  CXX14_EXPECT_TRAIT_TRUE((cxx14::is_constructible<cxx14::shared_ptr<int>, int *>::value));
  CXX14_EXPECT_TRAIT_TRUE((cxx14::is_constructible<cxx14::shared_ptr<int>,
                                       cxx14::weak_ptr<int> >::value));

  EXPECT_TRUE(cxx14::is_tag<cxx14::tag<int> >::value);
  EXPECT_TRUE(cxx14::is_rvalue<cxx14::rvalue<int> >::value);

  /* integral_constant 转换：对象 → bool / int（与 std 同形）。 */
  const bool from_object = cxx14::is_same<int, int>();
  EXPECT_TRUE(from_object);
  const int as_int = cxx14::is_convertible<int *, const int *>();
  EXPECT_EQ(1, as_int);
}

// CONTRACT: cxx14:1 —— 智能指针隐式转换：异型/cv/void、unique→shared、工厂隐式
// 接管、weak 从 shared；负向（不相关/向下/去 cv）由探针锁定。
TEST(UmbrellaExplicit, SmartPtrImplicitConversions)
{
  cxx14::shared_ptr<derived_obj> derived(new derived_obj);
  cxx14::shared_ptr<base_obj> base = derived;
  EXPECT_EQ(2L, derived.use_count());
  ASSERT_TRUE(base.get() != 0);
  EXPECT_EQ(7, base->value);

  cxx14::weak_ptr<base_obj> weak_base = derived;
  EXPECT_EQ(derived.get(), weak_base.lock().get());
  EXPECT_EQ(2L, weak_base.use_count()); /* derived + base 两个 shared 持有者 */

  cxx14::shared_ptr<heavy> heavy_shared = cxx14::make_shared<heavy>(4);
  cxx14::shared_ptr<const heavy> const_heavy = heavy_shared;
  EXPECT_EQ(4, const_heavy->v);
  cxx14::shared_ptr<void> void_shared = heavy_shared;
  EXPECT_EQ(heavy_shared.get(), void_shared.get());
  EXPECT_EQ(3L, heavy_shared.use_count());

  /* unique_ptr 转换移动：直接构造（copy-init 为 B-5 边界，探针锁定）。 */
  cxx14::unique_ptr<derived_obj> unique_derived(new derived_obj);
  cxx14::unique_ptr<base_obj> unique_base(cxx14::move(unique_derived));
  EXPECT_EQ(static_cast<derived_obj *>(0), unique_derived.get());
  ASSERT_TRUE(unique_base.get() != 0);
  EXPECT_EQ(7, unique_base->value);

  /* unique→shared 接管、make_unique 隐式接管。 */
  cxx14::unique_ptr<derived_obj> unique2(new derived_obj);
  cxx14::shared_ptr<base_obj> from_unique = cxx14::move(unique2);
  EXPECT_EQ(static_cast<derived_obj *>(0), unique2.get());
  EXPECT_EQ(1L, from_unique.use_count());

  cxx14::shared_ptr<base_obj> from_factory = cxx14::make_unique<derived_obj>();
  EXPECT_EQ(1L, from_factory.use_count());
  ASSERT_TRUE(from_factory.get() != 0);

  cxx14::shared_ptr<base_obj> owner = cxx14::make_shared<derived_obj>();
  cxx14::weak_ptr<base_obj> weak_owner(owner);
  EXPECT_EQ(owner.get(), weak_owner.lock().get());
}

// CONTRACT: cxx14:1 —— move-only 封印与 tag 移动：unique_ptr/数组拷贝私有（探针
// 锁定）；tag 移动/转换/载体移交/exchange/swap；并发原子类默认构造可用、拷贝
// 封印由探针锁定；shared_ptr/weak_ptr/shared_future 可拷贝。
TEST(UmbrellaExplicit, MoveOnlySealsAndTagMoves)
{
  cxx14::unique_ptr<int> first(new int(1));
  cxx14::unique_ptr<int> second(new int(2));
  cxx14::unique_ptr<int> moved(cxx14::move(first));
  EXPECT_EQ(static_cast<int *>(0), first.get());
  ASSERT_TRUE(moved.get() != 0);
  EXPECT_EQ(1, *moved);
  moved = cxx14::move(second);
  EXPECT_EQ(static_cast<int *>(0), second.get());
  ASSERT_TRUE(moved.get() != 0);
  EXPECT_EQ(2, *moved);

  cxx14::unique_ptr<int[]> array_first(new int[2]());
  array_first[1] = 9;
  cxx14::unique_ptr<int[]> array_moved(cxx14::move(array_first));
  EXPECT_EQ(static_cast<int *>(0), array_first.get());
  ASSERT_TRUE(array_moved.get() != 0);
  EXPECT_EQ(9, array_moved[1]);

  /* exchange(unique_ptr) 经载体交付旧值；新值经 tag 移动赋值。 */
  cxx14::unique_ptr<int> left(new int(7));
  cxx14::unique_ptr<int> right(new int(8));
  cxx14::rvalue<cxx14::unique_ptr<int> > old_value =
      cxx14::exchange(left, cxx14::move(right));
  ASSERT_TRUE(old_value.get() != 0);
  EXPECT_EQ(7, *old_value.get());
  ASSERT_TRUE(left.get() != 0);
  EXPECT_EQ(8, *left);
  EXPECT_EQ(static_cast<int *>(0), right.get());

  /* 载体移交：make_unique 返回 rvalue 载体，经 move 载体消费。 */
  cxx14::rvalue<cxx14::unique_ptr<int> > carrier = cxx14::make_unique<int>(9);
  EXPECT_FALSE(carrier.empty());
  cxx14::unique_ptr<int> consumed(cxx14::move(carrier));
  ASSERT_TRUE(consumed.get() != 0);
  EXPECT_EQ(9, *consumed);

  /* 可拷贝类型：shared_ptr/weak_ptr/shared_future 拷贝。 */
  cxx14::shared_ptr<int> owner(new int(3));
  cxx14::shared_ptr<int> shared_copy(owner);
  EXPECT_EQ(2L, owner.use_count());
  cxx14::weak_ptr<int> weak(owner);
  cxx14::weak_ptr<int> weak_copy(weak);
  EXPECT_EQ(2L, weak_copy.use_count());
  cxx14::shared_future<int> shared_future_value;
  cxx14::shared_future<int> shared_future_copy(shared_future_value);
  (void)shared_future_copy;

  /* 并发/原子类型默认构造与正常使用（拷贝封印由探针锁定）。 */
  cxx14::thread thread_value;
  EXPECT_FALSE(thread_value.joinable());
  cxx14::mutex mutex_value;
  mutex_value.lock();
  mutex_value.unlock();
  {
    cxx14::lock_guard<cxx14::mutex> guard(mutex_value);
  }
  cxx14::atomic<int> atomic_value(4);
  EXPECT_EQ(4, atomic_value.load());
  atomic_value.store(5);
  EXPECT_EQ(5, atomic_value.load());
  cxx14::promise<int> promise;
  cxx14::future<int> future_value = promise.get_future();
  promise.set_value(6);
  EXPECT_EQ(6, future_value.get());
}

// CONTRACT: cxx14:1 —— 移动语义隐式转换：可拷贝 copy-init/直接初始化搬空源；
// move-only 直接初始化；`const T&` 绑定 move 结果（B：经 tag 构造临时量）；
// fwd/move_if_noexcept/exchange/swap 经伞头可用；派生→基类显式 tag 构造可用。
TEST(UmbrellaExplicit, MoveModuleConversionConventions)
{
  heavy copy_init_source(1);
  heavy copy_init = cxx14::move(copy_init_source);
  EXPECT_EQ(1, copy_init.v);
  EXPECT_EQ(0, copy_init_source.v);

  heavy direct_source(2);
  heavy direct_target(cxx14::move(direct_source));
  EXPECT_EQ(2, direct_target.v);
  EXPECT_EQ(0, direct_source.v);

  move_only_res resource(3);
  move_only_res resource_target(cxx14::move(resource));
  EXPECT_EQ(3, resource_target.v);
  EXPECT_EQ(0, resource.v);

  /* B 边界：const T& 绑定 move 结果——经 tag 构造临时量并搬空源（std 绑定原对象）。 */
  heavy const_ref_source(4);
  const heavy &const_ref = cxx14::move(const_ref_source);
  EXPECT_EQ(4, const_ref.v);
  EXPECT_EQ(0, const_ref_source.v);

  heavy noexcept_source(5);
  heavy noexcept_copy = cxx14::move_if_noexcept(noexcept_source);
  EXPECT_EQ(5, noexcept_copy.v);
  EXPECT_EQ(0, noexcept_source.v);

  heavy fwd_source(6);
  heavy fwd_target(cxx14::fwd(cxx14::move(fwd_source)));
  EXPECT_EQ(6, fwd_target.v);
  EXPECT_EQ(0, fwd_source.v);
  const heavy &plain_forward = cxx14::fwd(direct_target);
  EXPECT_TRUE(&plain_forward == &direct_target);

  /* exchange 拷贝入口 / tag 入口；swap。 */
  heavy left(7);
  heavy right(8);
  heavy old_copy = cxx14::exchange(left, right);
  EXPECT_EQ(7, old_copy.v);
  EXPECT_EQ(8, left.v);
  EXPECT_EQ(8, right.v);

  heavy tag_left(9);
  heavy tag_right(10);
  cxx14::rvalue<heavy> old_tag =
      cxx14::exchange(tag_left, cxx14::move(tag_right));
  EXPECT_EQ(9, old_tag.get().v);
  EXPECT_EQ(10, tag_left.v);
  EXPECT_EQ(0, tag_right.v);

  move_only_res move_left(11);
  move_only_res move_right(12);
  cxx14::rvalue<move_only_res> old_resource =
      cxx14::exchange(move_left, cxx14::move(move_right));
  EXPECT_EQ(11, old_resource.get().v);
  EXPECT_EQ(12, move_left.v);
  EXPECT_EQ(0, move_right.v);

  heavy swap_left(13);
  heavy swap_right(14);
  cxx14::swap(swap_left, swap_right);
  EXPECT_EQ(14, swap_left.v);
  EXPECT_EQ(13, swap_right.v);

  /* 派生→基类显式 tag 构造（隐式 tag 转换由 move 1.1.4 分支补齐，报告 §2.4）。 */
  derived_obj derived;
  cxx14::tag<base_obj> base_tag(derived);
  EXPECT_TRUE(&base_tag.get() == static_cast<base_obj *>(&derived));
  EXPECT_EQ(7, base_tag.get().value);
}

// CONTRACT: cxx14:1 —— 容器/函数/引用包装/并发 launch 的隐式转换与显式构造面：
// 容器拷贝与迭代器→const_iterator、function 从函数指针 copy-init、refwrap 隐式
// 引用转换、launch 位或枚举实参；vector size 显式（copy-init 拒绝由探针锁定）。
TEST(UmbrellaExplicit, ContainerFunctionAndRefwrapConventions)
{
  cxx14::vector<int> vector_value(3, 5);
  cxx14::vector<int> vector_copy = vector_value;
  vector_copy[0] = 6;
  EXPECT_EQ(5, vector_value[0]);
  EXPECT_EQ(6, vector_copy[0]);

  cxx14::vector<int> vector_moved(cxx14::move(vector_value));
  ASSERT_EQ(3u, vector_moved.size());
  cxx14::vector<int>::const_iterator const_iterator = vector_moved.begin();
  EXPECT_EQ(5, *const_iterator);

  /* function 从函数指针非 explicit 构造（copy-init）与拷贝。 */
  cxx14::function<int()> callable = &nullary;
  cxx14::function<int()> callable_copy(callable);
  EXPECT_EQ(11, callable());
  EXPECT_EQ(11, callable_copy());
  callable_copy = callable;
  EXPECT_EQ(11, callable_copy());

  /* reference_wrapper：ref/cref 与隐式回 T& / const T& 转换。 */
  int referenced = 20;
  cxx14::reference_wrapper<int> wrapper = cxx14::ref(referenced);
  int &mutable_reference = wrapper;
  mutable_reference = 21;
  EXPECT_EQ(21, referenced);
  cxx14::reference_wrapper<int> wrapper_copy = wrapper;
  wrapper_copy.get() = 22;
  EXPECT_EQ(22, referenced);

  const int const_referenced = 23;
  cxx14::reference_wrapper<const int> const_wrapper =
      cxx14::cref(const_referenced);
  const int &const_reference = const_wrapper;
  EXPECT_EQ(23, const_reference);

  /* launch 位或枚举实参（既有 | 重载；缺 ^/~/混合重载由 concurrency 1.1.4 分支补齐）。 */
  cxx14::future<int> async_result =
      cxx14::async(cxx14::launch::async | cxx14::launch::deferred, &nullary);
  EXPECT_EQ(11, async_result.get());
}

// CONTRACT: cxx14:3 —— 「先模块聚合头、后伞头、重复伞头」包含顺序下（本 TU 顶部
// 即该顺序），版本面、explicit/safe-bool/隐式转换与 move-only 语义不变。
TEST(UmbrellaExplicit, ConversionSemanticsAfterModuleFirstAndRepeatedInclude)
{
  EXPECT_EQ(CXX14_VERSION, CXX14_VERSION_ENCODE(CXX14_VERSION_MAJOR,
                                                CXX14_VERSION_MINOR,
                                                CXX14_VERSION_PATCH));
  const char *version = cxx14::smart_ptr_module_version();
  ASSERT_TRUE(version != 0);
  EXPECT_TRUE(std::strstr(version, CXX14_VERSION_STRING) != 0);

  cxx14::unique_ptr<int> unique_value(new int(30));
  cxx14::unique_ptr<int> unique_moved(cxx14::move(unique_value));
  EXPECT_EQ(static_cast<int *>(0), unique_value.get());
  ASSERT_TRUE(unique_moved.get() != 0);
  EXPECT_EQ(30, *unique_moved);
  EXPECT_TRUE(static_cast<bool>(unique_moved));
  EXPECT_TRUE((cxx14::is_convertible<derived_obj *, base_obj *>::value));

  cxx14::shared_ptr<derived_obj> derived_shared(new derived_obj);
  cxx14::shared_ptr<base_obj> base_shared = derived_shared;
  EXPECT_EQ(2L, derived_shared.use_count());
  ASSERT_TRUE(base_shared.get() != 0);
  EXPECT_EQ(7, base_shared->value);
}
