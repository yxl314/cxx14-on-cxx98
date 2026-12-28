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
#include <cxx14/chrono/chrono.hpp>
#include <cxx14/error/error.hpp>

#include <cxx14/cxx14.hpp>
#include <cxx14/cxx14.hpp>

#include <typeinfo>

namespace
{

int nullary_result() { return 11; }
int other_result() { return 22; }

struct esft_object : public cxx14::enable_shared_from_this<esft_object>
{
  int value;
  explicit esft_object(int v) : value(v) { }
};

}

TEST(UmbrellaSpecialMembers, VersionSurfaceFreeFunctionAndMacros)
{
  const char *version = cxx14::smart_ptr_module_version();
  ASSERT_TRUE(version != 0);
  const char *const &version_reference = cxx14::smart_ptr_module_version();
  EXPECT_STREQ(version, version_reference);
  EXPECT_STREQ("cxx14::smart_ptr " CXX14_VERSION_STRING
               " (pure C++98, ported from GCC 6.4 libstdc++)",
               version);

  const int &version_binding = CXX14_VERSION;
  EXPECT_EQ(CXX14_VERSION_ENCODE(CXX14_VERSION_MAJOR, CXX14_VERSION_MINOR,
                                 CXX14_VERSION_PATCH),
            version_binding);
  EXPECT_TRUE(CXX14_VERSION_ATLEAST(CXX14_VERSION_MAJOR, CXX14_VERSION_MINOR,
                                    CXX14_VERSION_PATCH));
  EXPECT_TRUE(CXX14_VERSION_ATLEAST(1, 0, 0));
}

TEST(UmbrellaSpecialMembers, UmbrellaCopyableTypeSpecialMembers)
{
  cxx14::shared_ptr<int> shared(new int(1));
  cxx14::shared_ptr<int> shared_copy(shared);
  EXPECT_EQ(2L, shared.use_count());
  cxx14::shared_ptr<int> shared_assigned;
  shared_assigned = shared_copy;
  EXPECT_EQ(3L, shared.use_count());
  EXPECT_EQ(shared.get(), shared_assigned.get());

  cxx14::weak_ptr<int> weak(shared);
  cxx14::weak_ptr<int> weak_copy(weak);
  cxx14::weak_ptr<int> weak_assigned;
  weak_assigned = weak_copy;
  EXPECT_EQ(shared.get(), weak_assigned.lock().get());

  cxx14::bad_weak_ptr error;
  cxx14::bad_weak_ptr error_copy(error);
  cxx14::bad_weak_ptr error_assigned;
  error_assigned = error_copy;
  EXPECT_TRUE(error_assigned.what() != 0);

  cxx14::vector<int> values(1, 2);
  cxx14::vector<int> values_copy(values);
  values_copy[0] = 3;
  EXPECT_EQ(2, values[0]);
  EXPECT_EQ(3, values_copy[0]);
  cxx14::vector<int> values_assigned;
  values_assigned = values;
  EXPECT_EQ(2, values_assigned[0]);

  cxx14::function<int()> callable;
  EXPECT_FALSE(static_cast<bool>(callable));
  callable = &nullary_result;
  cxx14::function<int()> callable_copy(callable);
  EXPECT_EQ(11, callable_copy());
  cxx14::function<int()> callable_assigned;
  callable_assigned = callable_copy;
  EXPECT_EQ(11, callable_assigned());
  callable_copy = &other_result;
  EXPECT_EQ(11, callable());
  EXPECT_EQ(22, callable_copy());

  cxx14::shared_future<int> shared_future_default;
  cxx14::shared_future<int> shared_future_copy(shared_future_default);
  cxx14::shared_future<int> shared_future_assigned;
  shared_future_assigned = shared_future_copy;

  cxx14::promise<int> promise;
  cxx14::shared_future<int> shared_result = promise.get_future().share();
  promise.set_value(7);
  cxx14::shared_future<int> shared_result_copy(shared_result);
  shared_result_copy = shared_result;
  EXPECT_EQ(7, shared_result.get());
  EXPECT_EQ(7, shared_result_copy.get());
}

TEST(UmbrellaSpecialMembers, UmbrellaMoveOnlyAndNonCopyableTypeSpecialMembers)
{
  cxx14::unique_ptr<int> source(new int(5));
  cxx14::unique_ptr<int> moved(cxx14::move(source));
  EXPECT_EQ(static_cast<int *>(0), source.get());
  ASSERT_TRUE(moved.get() != 0);
  EXPECT_EQ(5, *moved);
  cxx14::unique_ptr<int> assigned;
  assigned = cxx14::move(moved);
  EXPECT_EQ(static_cast<int *>(0), moved.get());
  ASSERT_TRUE(assigned.get() != 0);
  EXPECT_EQ(5, *assigned);

  cxx14::unique_ptr<int[]> array_source(new int[2]());
  cxx14::unique_ptr<int[]> array_moved(cxx14::move(array_source));
  EXPECT_EQ(static_cast<int *>(0), array_source.get());
  ASSERT_TRUE(array_moved.get() != 0);
  array_moved[1] = 6;
  EXPECT_EQ(6, array_moved[1]);

  cxx14::thread thread_value;
  EXPECT_FALSE(thread_value.joinable());
  cxx14::thread::id id_first;
  cxx14::thread::id id_copy(id_first);
  EXPECT_TRUE(id_first == id_copy);

  cxx14::mutex mutex_value;
  mutex_value.lock();
  mutex_value.unlock();
  {
    cxx14::lock_guard<cxx14::mutex> guard(mutex_value);
  }
  cxx14::unique_lock<cxx14::mutex> lock(mutex_value);
  EXPECT_TRUE(lock.owns_lock());
  lock.unlock();
  EXPECT_FALSE(lock.owns_lock());

  cxx14::atomic<int> atomic_value(1);
  EXPECT_EQ(1, atomic_value.load());
  atomic_value.store(2);
  EXPECT_EQ(2, atomic_value.load());
  EXPECT_EQ(2, atomic_value.exchange(3));
  EXPECT_EQ(3, atomic_value.load());

  cxx14::atomic_flag flag;
  flag.clear();
  EXPECT_FALSE(flag.test_and_set());
  EXPECT_TRUE(flag.test_and_set());
  flag.clear();

  cxx14::condition_variable condition;
  condition.notify_one();

  cxx14::promise<int> promise;
  cxx14::future<int> future = promise.get_future();
  promise.set_value(8);
  EXPECT_EQ(8, future.get());
  cxx14::future<int> invalid_future;
  EXPECT_FALSE(invalid_future.valid());
}

TEST(UmbrellaSpecialMembers, UmbrellaDefaultConstructionMatrix)
{
  cxx14::unique_ptr<int> unique_empty;
  EXPECT_EQ(static_cast<int *>(0), unique_empty.get());
  cxx14::unique_ptr<int[]> unique_array_empty;
  EXPECT_EQ(static_cast<int *>(0), unique_array_empty.get());
  cxx14::shared_ptr<int> shared_empty;
  EXPECT_EQ(static_cast<int *>(0), shared_empty.get());
  EXPECT_EQ(0L, shared_empty.use_count());
  cxx14::weak_ptr<int> weak_empty;
  EXPECT_TRUE(weak_empty.expired());
  EXPECT_EQ(0L, weak_empty.use_count());
  cxx14::vector<int> vector_empty;
  EXPECT_TRUE(vector_empty.empty());
  EXPECT_EQ(0u, vector_empty.size());
  cxx14::bitset<8> bits_empty;
  EXPECT_TRUE(bits_empty.none());
  EXPECT_EQ(0u, bits_empty.count());
  cxx14::chrono::duration<int> duration_empty;
  EXPECT_EQ(0, duration_empty.count());
  cxx14::error_code error_empty;
  EXPECT_EQ(0, error_empty.value());
  cxx14::exception_ptr exception_empty;
  EXPECT_TRUE(exception_empty == cxx14::exception_ptr());
  cxx14::thread thread_empty;
  EXPECT_FALSE(thread_empty.joinable());
  cxx14::function<int()> function_empty;
  EXPECT_FALSE(static_cast<bool>(function_empty));
  cxx14::future<int> future_empty;
  EXPECT_FALSE(future_empty.valid());
  cxx14::promise<int> promise_empty;
  (void)promise_empty;
  cxx14::packaged_task<int()> task_empty;
  (void)task_empty;
  cxx14::mutex mutex_empty;
  (void)mutex_empty;
  cxx14::condition_variable condition_empty;
  (void)condition_empty;
  cxx14::atomic_flag flag_empty;
  (void)flag_empty;
}

TEST(UmbrellaSpecialMembers, UmbrellaProtectedAccessThroughDerivation)
{
  cxx14::shared_ptr<esft_object> owner = cxx14::make_shared<esft_object>(4);
  cxx14::shared_ptr<esft_object> from_this = owner->shared_from_this();
  EXPECT_EQ(owner.get(), from_this.get());

  esft_object stack_like(5);
  esft_object stack_copy(stack_like);
  EXPECT_EQ(5, stack_copy.value);

  cxx14::shared_ptr<esft_object> raw_owner(new esft_object(6));
  cxx14::shared_ptr<esft_object> raw_from_this = raw_owner->shared_from_this();
  EXPECT_EQ(raw_owner.get(), raw_from_this.get());
}

TEST(UmbrellaSpecialMembers, UmbrellaCopyIndependenceAndValueSemantics)
{
  cxx14::pair<int, int> pair_value(1, 2);
  cxx14::pair<int, int> pair_copy(pair_value);
  pair_copy.first = 10;
  EXPECT_EQ(1, pair_value.first);

  cxx14::tuple<int, char> tuple_value(3, 'a');
  cxx14::tuple<int, char> tuple_copy(tuple_value);
  cxx14::get<0>(tuple_copy) = 30;
  EXPECT_EQ(3, cxx14::get<0>(tuple_value));
  EXPECT_EQ('a', cxx14::get<1>(tuple_copy));

  cxx14::bitset<8> bits(5);
  cxx14::bitset<8> bits_copy(bits);
  bits_copy.reset(0);
  EXPECT_TRUE(bits.test(0));
  EXPECT_FALSE(bits_copy.test(0));

  cxx14::chrono::duration<int> duration_value(4);
  cxx14::chrono::duration<int> duration_copy(duration_value);
  duration_copy = cxx14::chrono::duration<int>(5);
  EXPECT_EQ(4, duration_value.count());
  EXPECT_EQ(5, duration_copy.count());

  cxx14::type_index type_int(typeid(int));
  cxx14::type_index type_int_copy(type_int);
  EXPECT_TRUE(type_int == type_int_copy);
  EXPECT_TRUE(type_int != cxx14::type_index(typeid(char)));

  cxx14::exception_ptr empty_pointer;
  cxx14::exception_ptr empty_pointer_copy(empty_pointer);
  empty_pointer_copy = empty_pointer;
  EXPECT_TRUE(empty_pointer == cxx14::exception_ptr());
  EXPECT_FALSE(empty_pointer != empty_pointer_copy);

  cxx14::exception_ptr thrown = cxx14::make_exception_ptr(42);
  cxx14::exception_ptr thrown_copy(thrown);
  EXPECT_TRUE(thrown_copy != cxx14::exception_ptr());
  int caught = 0;
  try
    {
      cxx14::rethrow_exception(thrown_copy);
    }
  catch (int value)
    {
      caught = value;
    }
  EXPECT_EQ(42, caught);

  cxx14::system_error error(cxx14::error_code(1, cxx14::generic_category()));
  cxx14::system_error error_copy(error);
  cxx14::system_error error_assigned(
      cxx14::error_code(2, cxx14::generic_category()));
  error_assigned = error_copy;
  EXPECT_EQ(1, error_assigned.code().value());
  EXPECT_TRUE(error_assigned.what() != 0);
}

TEST(UmbrellaSpecialMembers, SpecialMemberSemanticsAfterModuleFirstAndRepeatedInclude)
{
  EXPECT_EQ(CXX14_VERSION, CXX14_VERSION_ENCODE(CXX14_VERSION_MAJOR,
                                                CXX14_VERSION_MINOR,
                                                CXX14_VERSION_PATCH));
  const char *version = cxx14::smart_ptr_module_version();
  ASSERT_TRUE(version != 0);
  EXPECT_STREQ("cxx14::smart_ptr " CXX14_VERSION_STRING
               " (pure C++98, ported from GCC 6.4 libstdc++)",
               version);

  cxx14::shared_ptr<int> owner(new int(3));
  cxx14::shared_ptr<int> copy(owner);
  EXPECT_EQ(2L, owner.use_count());
  EXPECT_EQ(owner.get(), copy.get());

  cxx14::unique_ptr<int> moved(new int(4));
  cxx14::unique_ptr<int> target(cxx14::move(moved));
  EXPECT_EQ(static_cast<int *>(0), moved.get());
  ASSERT_TRUE(target.get() != 0);
  EXPECT_EQ(4, *target);

  cxx14::vector<int> values(1, 7);
  cxx14::vector<int> values_copy(values);
  values_copy[0] = 8;
  EXPECT_EQ(7, values[0]);
  EXPECT_EQ(8, values_copy[0]);
}
