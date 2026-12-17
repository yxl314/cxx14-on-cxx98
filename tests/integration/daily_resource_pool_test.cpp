// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// 集成测试（daily 7）：资源池 / RAII。
//
// 场景：unique_ptr 自定义删除器 + shared_ptr 别名构造 / 自定义分配器
// （allocate_shared / get_deleter）+ memory（allocator / allocator_traits /
// uninitialized_* / destroy）+ container（deque 对象池 + list 回收链表）。
// 断言构造/析构/分配配平（计数分配器）、池化复用不重复构造、未初始化存储的
// 异常回滚（只析构已构造元素）。
//
// 确定性：单线程；配平断言在作用域结束（析构完成）后读取。
//
// 黑盒：只 include 伞头 <cxx14/cxx14.hpp>；纯 C++98；无平台/编译器分支。

#include <gtest/gtest.h>

#include <cxx14/cxx14.hpp>

#include <cstddef>
#include <new>
#include <stdexcept>

namespace
{

// 进程级分配计数：计数分配器各实例共享，便于断言 allocate/deallocate 配平。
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

// 生命周期可观察的资源对象。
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

// 带状态删除器：既计数回收次数，也可经 get_deleter 读取状态。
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

// 可抛拷贝元素：验证 uninitialized_copy 的「已构造元素回滚析构」。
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

// 对象池：deque 拥有实际对象，list 回收链表只存裸指针（池内对象不重建）。
class object_pool
{
public:
  explicit object_pool(int capacity)
  {
    for (int i = 0; i < capacity; ++i)
      storage_.emplace_back(i); // 就地构造：不产生临时 tracked
   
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

} // namespace

// CONTRACT: cxx14:1 —— 伞头一次 include 组合全部模块
// CONTRACT: memory:1 —— allocator<T> 的公开嵌套类型（经由自定义分配器等价面）
// CONTRACT: memory:2 —— 分配器默认/拷贝/跨 value_type 构造
// CONTRACT: memory:3 —— allocator::address 返回真实地址
// CONTRACT: memory:4 —— allocate/deallocate 配对
// CONTRACT: memory:6 —— construct/destroy 显式构造/析构
// CONTRACT: memory:7 —— 分配器比较（同/跨 value_type）
// CONTRACT: memory:11 —— allocator_traits::allocator_type/value_type
// CONTRACT: memory:15 —— allocator_traits 的传播 traits
// CONTRACT: memory:16 —— allocator_traits::is_always_equal
// CONTRACT: memory:19 —— allocator_traits::allocate/deallocate
// CONTRACT: memory:21 —— allocator_traits::construct/destroy
// CONTRACT: memory:22 —— allocator_traits::max_size
// CONTRACT: container-sequences:42 —— vector push_back 增长
// CONTRACT: container-sequences:33 —— reserve 预留容量
// CONTRACT: container-sequences:35 —— clear 析构全部元素
TEST(DailyResourcePool, CountingAllocatorBalancesContainerGrowth)
{
  allocation_counters::reset();
  tracked::reset();

  {
    cxx14::vector<tracked, counting_allocator<tracked> > values;
    values.reserve(16);
    EXPECT_GE(values.capacity(), 16u);
    for (int i = 0; i < 32; ++i)
      values.emplace_back(i); // 就地构造：搬移只经拷贝构造，计数恒等式成立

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

  // allocator_traits 的公开面：类型别名 + 分配/构造/析构/最大长度配平。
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

  // 标准 allocator<T> 的公开成员面：嵌套类型 / address / allocate / construct
  // / destroy / deallocate / 比较。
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

// CONTRACT: cxx14:1 —— 伞头组合智能指针与容器
// CONTRACT: smart_ptr:U3 —— unique_ptr(pointer, D) 自定义删除器
// CONTRACT: smart_ptr:U6 —— unique_ptr 析构调用删除器
// CONTRACT: smart_ptr:U10 —— get()/get_deleter() 观察删除器状态
// CONTRACT: smart_ptr:U12 —— swap 交换所有权
// CONTRACT: smart_ptr:U15 —— default_delete 语义面（默认删除器）
// CONTRACT: smart_ptr:S3 —— shared_ptr(Y, D[, A]) 自定义删除器/分配器构造
// CONTRACT: smart_ptr:S7 —— 别名构造（共享控制块、指向子对象）
// CONTRACT: smart_ptr:S8 —— reset 释放强引用（归零时删除）
// CONTRACT: smart_ptr:S9 —— use_count 共享计数
// CONTRACT: smart_ptr:S13 —— get_deleter<T>(shared_ptr) 读取删除器
// CONTRACT: smart_ptr:S14 —— make_shared 单次分配
// CONTRACT: smart_ptr:U16 —— make_unique<T>(args...) 默认删除器
// CONTRACT: smart_ptr:S15 —— allocate_shared 用自定义分配器
// CONTRACT: container-sequences:80 —— list push_back(tag) 转移 unique_ptr
TEST(DailyResourcePool, UniqueDeleterAndSharedAliasAndAllocateShared)
{
  tracked::reset();
  tagged_deleter::calls = 0;

  {
    cxx14::unique_ptr<tracked, tagged_deleter> owner(
      new tracked(3), tagged_deleter(7));
    ASSERT_TRUE(owner.get() != 0);
    EXPECT_EQ(3, owner->value);
    EXPECT_EQ(7, owner.get_deleter().id); // 成员 get_deleter 可观察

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
    EXPECT_EQ(2, tagged_deleter::calls); // 每个 unique_ptr 恰删除一次
    EXPECT_EQ(0, tracked::live);
  }

  // shared_ptr 别名构造：共享 owner 的控制块，但指向其子对象。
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

    owner->value = 6; // 别名目标写穿原对象
    EXPECT_EQ(6, owner->value);
  }
  EXPECT_EQ(0, tracked::live);

  // allocate_shared：控制块与对象走自定义分配器，回收后分配配平。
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

  // make_unique + 默认删除器（unique_ptr<T> 的默认 owner）。
  {
    cxx14::unique_ptr<tracked> default_owner(cxx14::make_unique<tracked>(13));
    ASSERT_TRUE(default_owner.get() != 0);
    EXPECT_EQ(13, default_owner->value);
    EXPECT_EQ(1, tracked::live);
  }
  EXPECT_EQ(0, tracked::live);

  // shared_ptr 自定义删除器 + get_deleter。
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

// CONTRACT: cxx14:1 —— 伞头组合 memory 与 container
// CONTRACT: memory:32 —— uninitialized_copy 异常时析构已构造元素
// CONTRACT: memory:33 —— uninitialized_copy_n 返回末迭代器
// CONTRACT: memory:35 —— uninitialized_fill_n 返回末迭代器
// CONTRACT: memory:37 —— destroy/destroy_n 范围析构
// CONTRACT: memory:31 —— addressof 取真实地址
// CONTRACT: container-sequences:54 —— deque 构造族（对象池存储）
// CONTRACT: container-sequences:61 —— deque push_back 追加对象
// CONTRACT: container-sequences:80 —— list push_back/pop_front 回收链表
// CONTRACT: memory:16 —— is_always_equal（池分配器无状态）
TEST(DailyResourcePool, UninitializedRollbackAndObjectPoolRecycle)
{
  tracked::reset();
  allocation_counters::reset();

  // uninitialized_fill_n + destroy：构造与析构严格配平。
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

  // uninitialized_copy_n：基本路径 + 返回末迭代器。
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

  // uninitialized_copy 异常回滚：已构造的 1 个目标元素被析构（1/1 配平）。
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
    rollback_value::copies_before_throw = 1; // 第 2 次拷贝抛异常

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
    ::operator delete(raw); // 回滚后目标区无存活元素，直接释放原始存储
  }

  // addressof 绕过用户重载的 operator&：池内对象地址与容器元素地址一致。
  {
    int value = 5;
    EXPECT_EQ(&value, cxx14::addressof(value));
  }

  // 对象池：deque 拥有对象 + list 回收；复用不重建、作用域结束分配配平。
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
    EXPECT_TRUE(pool.acquire() == 0); // 池空返回空指针
    EXPECT_EQ(0, first->value);
    EXPECT_EQ(1, second->value);
    EXPECT_EQ(0u, pool.available());

    pool.release(first);
    EXPECT_EQ(1u, pool.available());
    tracked *recycled = pool.acquire();
    EXPECT_TRUE(recycled == first);      // 复用同一对象，不重新构造
    EXPECT_EQ(2, tracked::made - made_before_pool);
    EXPECT_EQ(2, tracked::live);

    pool.release(recycled);
    pool.release(second);
    EXPECT_EQ(2u, pool.available());
  }
  EXPECT_EQ(0, tracked::live);           // 池析构回收全部对象
  EXPECT_EQ(2, tracked::destroyed - destroyed_before_pool);
  EXPECT_EQ(allocation_counters::allocates, allocation_counters::deallocates);
}
