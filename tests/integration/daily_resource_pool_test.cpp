// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <gtest/gtest.h>

#include <cxx14/cxx14.hpp>

#include <cstddef>
#include <new>
#include <stdexcept>

namespace
{

struct allocation_counters
{
  static int allocates;
  static int deallocates;
  static void reset()
  {
    allocates = 0;
    deallocates = 0;
  }
};

int allocation_counters::allocates = 0;
int allocation_counters::deallocates = 0;

template <typename T>
struct counting_allocator
{
  typedef T value_type;
  typedef std::size_t size_type;
  typedef std::ptrdiff_t difference_type;
  typedef T *pointer;
  typedef const T *const_pointer;
  typedef T &reference;
  typedef const T &const_reference;

  template <typename U>
  struct rebind
  {
    typedef counting_allocator<U> other;
  };

  counting_allocator() { }
  template <typename U>
  counting_allocator(const counting_allocator<U> &) { }

  pointer allocate(size_type count, const void * = 0)
  {
    ++allocation_counters::allocates;
    return static_cast<pointer>(::operator new(count * sizeof(T)));
  }

  void deallocate(pointer pointer, size_type)
  {
    ++allocation_counters::deallocates;
    ::operator delete(pointer);
  }

  size_type max_size() const { return size_type(-1) / sizeof(T); }

  void construct(pointer pointer, const T &value)
  {
    new (static_cast<void *>(pointer)) T(value);
  }

  void destroy(pointer pointer) { pointer->~T(); }
};

template <typename T, typename U>
bool operator==(const counting_allocator<T> &, const counting_allocator<U> &)
{
  return true;
}

template <typename T, typename U>
bool operator!=(const counting_allocator<T> &, const counting_allocator<U> &)
{
  return false;
}

struct tracked
{
  static int live;
  static int made;
  static int destroyed;

  explicit tracked(int value) : value(value)
  {
    ++live;
    ++made;
  }

  tracked(const tracked &other) : value(other.value)
  {
    ++live;
    ++made;
  }

  ~tracked()
  {
    --live;
    ++destroyed;
  }

  tracked &operator=(const tracked &other)
  {
    value = other.value;
    return *this;
  }

  static void reset()
  {
    live = 0;
    made = 0;
    destroyed = 0;
  }

  int value;
};

int tracked::live = 0;
int tracked::made = 0;
int tracked::destroyed = 0;

struct tagged_deleter
{
  static int calls;

  tagged_deleter() : id(0) { }
  explicit tagged_deleter(int id) : id(id) { }

  void operator()(tracked *pointer) const
  {
    ++calls;
    delete pointer;
  }

  int id;
};

int tagged_deleter::calls = 0;

struct rollback_value
{
  static int constructed;
  static int destroyed;
  static int copies_before_throw;

  explicit rollback_value(int value) : value(value) { ++constructed; }

  rollback_value(const rollback_value &other) : value(other.value)
  {
    if (copies_before_throw == 0)
      throw std::runtime_error("copy failure");
    --copies_before_throw;
    ++constructed;
  }

  ~rollback_value() { ++destroyed; }

  rollback_value &operator=(const rollback_value &other)
  {
    value = other.value;
    return *this;
  }

  int value;
};

int rollback_value::constructed = 0;
int rollback_value::destroyed = 0;
int rollback_value::copies_before_throw = -1;

class object_pool
{
public:
  explicit object_pool(int capacity)
  {
    for (int i = 0; i < capacity; ++i)
      storage_.emplace_back(i);
   
    for (std::size_t i = 0; i < storage_.size(); ++i)
      free_.push_back(&storage_[i]);
  }

  tracked *acquire()
  {
    if (free_.empty())
      return 0;
    tracked *item = free_.front();
    free_.pop_front();
    return item;
  }

  void release(tracked *item) { free_.push_back(item); }

  std::size_t available() const { return free_.size(); }

private:
  object_pool(const object_pool &);
  object_pool &operator=(const object_pool &);

  cxx14::deque<tracked, counting_allocator<tracked> > storage_;
  cxx14::list<tracked *> free_;
};

}

TEST(DailyResourcePool, CountingAllocatorBalancesContainerGrowth)
{
  allocation_counters::reset();
  tracked::reset();

  {
    cxx14::vector<tracked, counting_allocator<tracked> > values;
    values.reserve(16);
    EXPECT_GE(values.capacity(), 16u);
    for (int i = 0; i < 32; ++i)
      values.emplace_back(i);

    EXPECT_EQ(32u, values.size());
    EXPECT_EQ(32, tracked::live);
    EXPECT_EQ(tracked::made, tracked::destroyed + tracked::live);
    EXPECT_GE(tracked::made, 32);
    EXPECT_GT(allocation_counters::allocates, 0);

    values.clear();
    EXPECT_EQ(0, tracked::live);
    EXPECT_EQ(tracked::made, tracked::destroyed);
    EXPECT_EQ(0u, values.size());
  }
  EXPECT_EQ(0, tracked::live);
  EXPECT_EQ(allocation_counters::allocates, allocation_counters::deallocates);

  typedef counting_allocator<tracked> allocator_type;
  typedef cxx14::allocator_traits<allocator_type> traits_type;
  EXPECT_TRUE((cxx14::is_same<tracked, traits_type::value_type>::value));
  EXPECT_TRUE((cxx14::is_same<allocator_type,
               traits_type::allocator_type>::value));
  EXPECT_TRUE((bool)(traits_type::is_always_equal::value));
  EXPECT_FALSE((bool)(traits_type::
                      propagate_on_container_copy_assignment::value));
  EXPECT_FALSE((bool)(traits_type::
                      propagate_on_container_move_assignment::value));
  EXPECT_FALSE((bool)(traits_type::propagate_on_container_swap::value));

  allocator_type first_allocator;
  allocator_type second_allocator;
  EXPECT_TRUE(first_allocator == second_allocator);
  EXPECT_FALSE(first_allocator != second_allocator);
  EXPECT_GT(traits_type::max_size(first_allocator), 0u);

  const int allocates_before = allocation_counters::allocates;
  const int deallocates_before = allocation_counters::deallocates;
  const int live_before = tracked::live;
  traits_type::pointer raw = traits_type::allocate(first_allocator, 2);
  traits_type::construct(first_allocator, raw, tracked(41));
  EXPECT_EQ(live_before + 1, tracked::live);
  EXPECT_EQ(41, raw->value);
  traits_type::destroy(first_allocator, raw);
  EXPECT_EQ(live_before, tracked::live);
  traits_type::deallocate(first_allocator, raw, 2);
  EXPECT_EQ(allocates_before + 1, allocation_counters::allocates);
  EXPECT_EQ(deallocates_before + 1, allocation_counters::deallocates);

  EXPECT_TRUE((cxx14::is_same<tracked,
               cxx14::allocator<tracked>::value_type>::value));
  cxx14::allocator<int> standard_allocator;
  cxx14::allocator<int> same_allocator;
  EXPECT_TRUE(standard_allocator == same_allocator);
  EXPECT_FALSE(standard_allocator != same_allocator);
  int *plain = standard_allocator.allocate(2);
  standard_allocator.construct(plain, 41);
  EXPECT_EQ(41, plain[0]);
  EXPECT_EQ(&plain[0], standard_allocator.address(plain[0]));
  standard_allocator.destroy(plain);
  standard_allocator.deallocate(plain, 2);
}

TEST(DailyResourcePool, UniqueDeleterAndSharedAliasAndAllocateShared)
{
  tracked::reset();
  tagged_deleter::calls = 0;

  {
    cxx14::unique_ptr<tracked, tagged_deleter> owner(
      new tracked(3), tagged_deleter(7));
    ASSERT_TRUE(owner.get() != 0);
    EXPECT_EQ(3, owner->value);
    EXPECT_EQ(7, owner.get_deleter().id);

    cxx14::unique_ptr<tracked, tagged_deleter> swapped(
      new tracked(4), tagged_deleter(8));
    owner.swap(swapped);
    EXPECT_EQ(4, owner->value);
    EXPECT_EQ(8, owner.get_deleter().id);

    cxx14::list<cxx14::unique_ptr<tracked, tagged_deleter> > owners;
    owners.push_back(cxx14::move(owner));
    owners.push_back(cxx14::move(swapped));
    EXPECT_TRUE(owner.get() == 0);
    EXPECT_TRUE(swapped.get() == 0);
    EXPECT_EQ(2, tracked::live);
    EXPECT_EQ(0, tagged_deleter::calls);

    owners.clear();
    EXPECT_EQ(2, tagged_deleter::calls);
    EXPECT_EQ(0, tracked::live);
  }

  {
    cxx14::shared_ptr<tracked> owner = cxx14::make_shared<tracked>(5);
    ASSERT_TRUE(owner.get() != 0);
    EXPECT_EQ(1L, owner.use_count());

    cxx14::shared_ptr<int> alias(owner, &owner->value);
    ASSERT_TRUE(alias.get() != 0);
    EXPECT_EQ(&owner->value, alias.get());
    EXPECT_EQ(5, *alias);
    EXPECT_EQ(2L, owner.use_count());
    EXPECT_EQ(2L, alias.use_count());

    alias.reset();
    EXPECT_TRUE(alias.get() == 0);
    EXPECT_EQ(1L, owner.use_count());
    EXPECT_EQ(1, tracked::live);

    owner->value = 6;
    EXPECT_EQ(6, owner->value);
  }
  EXPECT_EQ(0, tracked::live);

  allocation_counters::reset();
  {
    cxx14::shared_ptr<tracked> allocated =
      cxx14::allocate_shared<tracked>(counting_allocator<tracked>(), 11);
    ASSERT_TRUE(allocated.get() != 0);
    EXPECT_EQ(11, allocated->value);
    EXPECT_EQ(1, tracked::live);
    EXPECT_GT(allocation_counters::allocates, 0);
    allocated.reset();
    EXPECT_EQ(0, tracked::live);
  }
  EXPECT_EQ(allocation_counters::allocates, allocation_counters::deallocates);

  {
    cxx14::unique_ptr<tracked> default_owner(cxx14::make_unique<tracked>(13));
    ASSERT_TRUE(default_owner.get() != 0);
    EXPECT_EQ(13, default_owner->value);
    EXPECT_EQ(1, tracked::live);
  }
  EXPECT_EQ(0, tracked::live);

  {
    cxx14::shared_ptr<tracked> custom(new tracked(12), tagged_deleter(21));
    tagged_deleter *deleter = cxx14::get_deleter<tagged_deleter>(custom);
    ASSERT_TRUE(deleter != 0);
    EXPECT_EQ(21, deleter->id);
    EXPECT_EQ(1, tracked::live);
  }
  EXPECT_EQ(0, tracked::live);
  EXPECT_GT(tagged_deleter::calls, 2);
}

TEST(DailyResourcePool, UninitializedRollbackAndObjectPoolRecycle)
{
  tracked::reset();
  allocation_counters::reset();

  {
    void *raw = ::operator new(sizeof(tracked) * 3);
    tracked *storage = static_cast<tracked *>(raw);
    tracked *end = cxx14::uninitialized_fill_n(storage, 3, tracked(9));
    EXPECT_EQ(storage + 3, end);
    EXPECT_EQ(3, tracked::live);
    EXPECT_EQ(9, storage[2].value);
    EXPECT_EQ(storage + 3, cxx14::destroy_n(storage, 3));
    EXPECT_EQ(0, tracked::live);
    ::operator delete(raw);
  }

  {
    const tracked source[2] = { tracked(1), tracked(2) };
    const int live_before = tracked::live;
    void *raw = ::operator new(sizeof(tracked) * 2);
    tracked *storage = static_cast<tracked *>(raw);
    tracked *end = cxx14::uninitialized_copy_n(source, 2, storage);
    EXPECT_EQ(storage + 2, end);
    EXPECT_EQ(live_before + 2, tracked::live);
    cxx14::destroy(storage, end);
    EXPECT_EQ(live_before, tracked::live);
    ::operator delete(raw);
  }

  {
    rollback_value::constructed = 0;
    rollback_value::destroyed = 0;
    rollback_value::copies_before_throw = -1;

    rollback_value source[3] = { rollback_value(1), rollback_value(2),
                                 rollback_value(3) };
    const int constructed_before = rollback_value::constructed;
    const int destroyed_before = rollback_value::destroyed;

    void *raw = ::operator new(sizeof(rollback_value) * 3);
    rollback_value *storage = static_cast<rollback_value *>(raw);
    rollback_value::copies_before_throw = 1;

    bool thrown = false;
    try
      {
        cxx14::uninitialized_copy(source, source + 3, storage);
      }
    catch (const std::runtime_error &error)
      {
        thrown = true;
        EXPECT_STREQ("copy failure", error.what());
      }
    EXPECT_TRUE(thrown);
    EXPECT_EQ(1, rollback_value::constructed - constructed_before);
    EXPECT_EQ(1, rollback_value::destroyed - destroyed_before);
    EXPECT_EQ(3, rollback_value::constructed - rollback_value::destroyed);
    ::operator delete(raw);
  }

  {
    int value = 5;
    EXPECT_EQ(&value, cxx14::addressof(value));
  }

  const int made_before_pool = tracked::made;
  const int destroyed_before_pool = tracked::destroyed;
  {
    object_pool pool(2);
    EXPECT_EQ(2u, pool.available());
    EXPECT_EQ(2, tracked::live);
    EXPECT_EQ(2, tracked::made - made_before_pool);

    tracked *first = pool.acquire();
    tracked *second = pool.acquire();
    ASSERT_TRUE(first != 0);
    ASSERT_TRUE(second != 0);
    EXPECT_TRUE(pool.acquire() == 0);
    EXPECT_EQ(0, first->value);
    EXPECT_EQ(1, second->value);
    EXPECT_EQ(0u, pool.available());

    pool.release(first);
    EXPECT_EQ(1u, pool.available());
    tracked *recycled = pool.acquire();
    EXPECT_TRUE(recycled == first);
    EXPECT_EQ(2, tracked::made - made_before_pool);
    EXPECT_EQ(2, tracked::live);

    pool.release(recycled);
    pool.release(second);
    EXPECT_EQ(2u, pool.available());
  }
  EXPECT_EQ(0, tracked::live);
  EXPECT_EQ(2, tracked::destroyed - destroyed_before_pool);
  EXPECT_EQ(allocation_counters::allocates, allocation_counters::deallocates);
}
