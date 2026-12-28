// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <gtest/gtest.h>

#include <cxx14/smart_ptr/smart_ptr.hpp>
#include <cxx14/container/container.hpp>
#include <cxx14/concurrency/concurrency.hpp>
#include <cxx14/functional/functional.hpp>
#include <cxx14/algorithm/algorithm.hpp>
#include <cxx14/move/move.hpp>

#include <cxx14/cxx14.hpp>
#include <cxx14/cxx14.hpp>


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

}

TEST(UmbrellaExplicit, VersionSurfaceReadOnlyAndMacros)
{
  const char *version = cxx14::smart_ptr_module_version();
  ASSERT_TRUE(version != 0);
  const char *const &version_reference = cxx14::smart_ptr_module_version();
  EXPECT_STREQ(version, version_reference);
  EXPECT_STREQ("cxx14::smart_ptr " CXX14_VERSION_STRING
               " (pure C++98, ported from GCC 6.4 libstdc++)",
               version);

  const int &binding = CXX14_VERSION;
  EXPECT_EQ(CXX14_VERSION_ENCODE(CXX14_VERSION_MAJOR, CXX14_VERSION_MINOR,
                                 CXX14_VERSION_PATCH),
            binding);
  EXPECT_TRUE(CXX14_VERSION_ATLEAST(1, 0, 0));
}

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

  cxx14::shared_ptr<int> shared_copy_null = 0;
  EXPECT_EQ(static_cast<int *>(0), shared_copy_null.get());

  cxx14::weak_ptr<int> weak(shared_int);
  cxx14::shared_ptr<int> from_weak(weak);
  ASSERT_TRUE(from_weak.get() != 0);
  EXPECT_EQ(shared_int.get(), from_weak.get());
  EXPECT_EQ(2L, shared_int.use_count());

  cxx14::vector<int> vector_size(3);
  EXPECT_EQ(3u, vector_size.size());
}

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
  EXPECT_EQ(6, trivial);
}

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

  bool copy_unique = unique_present;
  bool copy_shared = shared_present;
  EXPECT_TRUE(copy_unique);
  EXPECT_TRUE(copy_shared);
  take_bool(unique_present);
  take_bool(shared_present);

  cxx14::function<int()> callable = &nullary;
  cxx14::function<int()> empty_callable;
  EXPECT_TRUE(static_cast<bool>(callable));
  EXPECT_FALSE(static_cast<bool>(empty_callable));
  bool function_copy = callable;
  EXPECT_TRUE(function_copy);
}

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

  EXPECT_TRUE(cxx14::is_tag<cxx14::tag<int> >::value);
  EXPECT_TRUE(cxx14::is_rvalue<cxx14::rvalue<int> >::value);

  const bool from_object = cxx14::is_same<int, int>();
  EXPECT_TRUE(from_object);
  const int as_int = cxx14::is_convertible<int *, const int *>();
  EXPECT_EQ(1, as_int);
}

TEST(UmbrellaExplicit, SmartPtrImplicitConversions)
{
  cxx14::shared_ptr<derived_obj> derived(new derived_obj);
  cxx14::shared_ptr<base_obj> base = derived;
  EXPECT_EQ(2L, derived.use_count());
  ASSERT_TRUE(base.get() != 0);
  EXPECT_EQ(7, base->value);

  cxx14::weak_ptr<base_obj> weak_base = derived;
  EXPECT_EQ(derived.get(), weak_base.lock().get());
  EXPECT_EQ(2L, weak_base.use_count());

  cxx14::shared_ptr<heavy> heavy_shared = cxx14::make_shared<heavy>(4);
  cxx14::shared_ptr<const heavy> const_heavy = heavy_shared;
  EXPECT_EQ(4, const_heavy->v);
  cxx14::shared_ptr<void> void_shared = heavy_shared;
  EXPECT_EQ(heavy_shared.get(), void_shared.get());
  EXPECT_EQ(3L, heavy_shared.use_count());

  cxx14::unique_ptr<derived_obj> unique_derived(new derived_obj);
  cxx14::unique_ptr<base_obj> unique_base(cxx14::move(unique_derived));
  EXPECT_EQ(static_cast<derived_obj *>(0), unique_derived.get());
  ASSERT_TRUE(unique_base.get() != 0);
  EXPECT_EQ(7, unique_base->value);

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

  cxx14::unique_ptr<int> left(new int(7));
  cxx14::unique_ptr<int> right(new int(8));
  cxx14::rvalue<cxx14::unique_ptr<int> > old_value =
      cxx14::exchange(left, cxx14::move(right));
  ASSERT_TRUE(old_value.get() != 0);
  EXPECT_EQ(7, *old_value.get());
  ASSERT_TRUE(left.get() != 0);
  EXPECT_EQ(8, *left);
  EXPECT_EQ(static_cast<int *>(0), right.get());

  cxx14::rvalue<cxx14::unique_ptr<int> > carrier = cxx14::make_unique<int>(9);
  EXPECT_FALSE(carrier.empty());
  cxx14::unique_ptr<int> consumed(cxx14::move(carrier));
  ASSERT_TRUE(consumed.get() != 0);
  EXPECT_EQ(9, *consumed);

  cxx14::shared_ptr<int> owner(new int(3));
  cxx14::shared_ptr<int> shared_copy(owner);
  EXPECT_EQ(2L, owner.use_count());
  cxx14::weak_ptr<int> weak(owner);
  cxx14::weak_ptr<int> weak_copy(weak);
  EXPECT_EQ(2L, weak_copy.use_count());
  cxx14::shared_future<int> shared_future_value;
  cxx14::shared_future<int> shared_future_copy(shared_future_value);
  (void)shared_future_copy;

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

  derived_obj derived;
  cxx14::tag<base_obj> base_tag(derived);
  EXPECT_TRUE(&base_tag.get() == static_cast<base_obj *>(&derived));
  EXPECT_EQ(7, base_tag.get().value);
}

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

  cxx14::function<int()> callable = &nullary;
  cxx14::function<int()> callable_copy(callable);
  EXPECT_EQ(11, callable());
  EXPECT_EQ(11, callable_copy());
  callable_copy = callable;
  EXPECT_EQ(11, callable_copy());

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

  cxx14::future<int> async_result =
      cxx14::async(cxx14::launch::async | cxx14::launch::deferred, &nullary);
  EXPECT_EQ(11, async_result.get());
}

TEST(UmbrellaExplicit, ConversionSemanticsAfterModuleFirstAndRepeatedInclude)
{
  EXPECT_EQ(CXX14_VERSION, CXX14_VERSION_ENCODE(CXX14_VERSION_MAJOR,
                                                CXX14_VERSION_MINOR,
                                                CXX14_VERSION_PATCH));
  const char *version = cxx14::smart_ptr_module_version();
  ASSERT_TRUE(version != 0);
  EXPECT_STREQ("cxx14::smart_ptr " CXX14_VERSION_STRING
               " (pure C++98, ported from GCC 6.4 libstdc++)",
               version);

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
