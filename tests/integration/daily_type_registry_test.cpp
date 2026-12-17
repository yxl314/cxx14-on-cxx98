// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// 集成测试（daily 4）：缓存 / 类型注册表。
//
// 场景：unordered_map（type_index 键 -> 工厂 / 弱缓存）+ type_index（RTTI 类型键）
// + shared_ptr / weak_ptr（工厂产出强引用、缓存只弱持有）+ function（工厂函数）
// + mutex / condition_variable（并发注册表访问握手）。断言按 RTTI 类型注册与
// 解析、弱引用过期清理、并发访问。
//
// 确定性：并发部分用 condition_variable 的「就绪 -> 放行 -> 完成」三段握手，
// 不使用 sleep；断言只取与调度无关的可观察量（解析次数 / 成功次数）。
//
// 黑盒：只 include 伞头 <cxx14/cxx14.hpp>；纯 C++98；无平台/编译器分支。

#include <gtest/gtest.h>

#include <cxx14/cxx14.hpp>

#include <cstddef>
#include <cstring>

namespace
{

class base
{
public:
  virtual ~base() { }
  virtual int kind() const = 0;
};

class type_alpha : public base
{
public:
  static int made;

  type_alpha() { ++made; }
  int kind() const { return 1; }
};

int type_alpha::made = 0;

class type_beta : public base
{
public:
  static int made;

  type_beta() { ++made; }
  int kind() const { return 2; }
};

int type_beta::made = 0;

// function<shared_ptr<base>()> 承接的零参工厂（函数指针形态）。
template <typename T>
cxx14::shared_ptr<base> make_instance()
{
  return cxx14::make_shared<T>();
}

// RTTI 类型注册表：以 type_index 为键登记工厂；解析结果按弱引用缓存
// （缓存不延长对象生命周期），过期项可显式清理或解析时覆盖。
class type_registry
{
public:
  type_registry()
    : lookups_(0), misses_(0), created_(0), cache_hits_(0) { }

  template <typename T>
  void register_type()
  {
    cxx14::lock_guard<cxx14::mutex> guard(mutex_);
    cxx14::function<cxx14::shared_ptr<base> ()> factory(&make_instance<T>);
    factories_[cxx14::type_index(typeid(T))] = factory;
  }

  cxx14::shared_ptr<base> resolve(const cxx14::type_index &key)
  {
    cxx14::lock_guard<cxx14::mutex> guard(mutex_);
    ++lookups_;
    cxx14::unordered_map<cxx14::type_index,
                         cxx14::function<cxx14::shared_ptr<base> ()> >::iterator
      factory = factories_.find(key);
    if (factory == factories_.end())
      {
        ++misses_;
        return cxx14::shared_ptr<base>();
      }
    cxx14::shared_ptr<base> cached = cache_[key].lock();
    if (cached)
      {
        ++cache_hits_;
        return cached;
      }
    cxx14::shared_ptr<base> made = factory->second();
    cache_[key] = made;
    ++created_;
    return made;
  }

  template <typename T>
  cxx14::shared_ptr<base> resolve_type()
  {
    return resolve(cxx14::type_index(typeid(T)));
  }

  std::size_t prune()
  {
    cxx14::lock_guard<cxx14::mutex> guard(mutex_);
    std::size_t removed = 0;
    cxx14::unordered_map<cxx14::type_index,
                         cxx14::weak_ptr<base> >::iterator it = cache_.begin();
    while (it != cache_.end())
      {
        if (it->second.expired())
          {
            it = cache_.erase(it);
            ++removed;
          }
        else
          ++it;
      }
    return removed;
  }

  std::size_t factory_count() const
  {
    cxx14::lock_guard<cxx14::mutex> guard(mutex_);
    return factories_.size();
  }

  std::size_t cache_size() const
  {
    cxx14::lock_guard<cxx14::mutex> guard(mutex_);
    return cache_.size();
  }

  int lookups() const
  {
    cxx14::lock_guard<cxx14::mutex> guard(mutex_);
    return lookups_;
  }

  int misses() const
  {
    cxx14::lock_guard<cxx14::mutex> guard(mutex_);
    return misses_;
  }

  int created() const
  {
    cxx14::lock_guard<cxx14::mutex> guard(mutex_);
    return created_;
  }

  int cache_hits() const
  {
    cxx14::lock_guard<cxx14::mutex> guard(mutex_);
    return cache_hits_;
  }

private:
  type_registry(const type_registry &);
  type_registry &operator=(const type_registry &);

  mutable cxx14::mutex mutex_;
  cxx14::unordered_map<cxx14::type_index,
                       cxx14::function<cxx14::shared_ptr<base> ()> > factories_;
  cxx14::unordered_map<cxx14::type_index, cxx14::weak_ptr<base> > cache_;
  int lookups_;
  int misses_;
  int created_;
  int cache_hits_;
};

// 并发解析工作线程：三段握手（就绪 / 放行 / 完成），每轮解析两种已注册类型。
struct resolve_worker
{
  void operator()() const
  {
    {
      cxx14::unique_lock<cxx14::mutex> lock(*mutex);
      ++*ready;
      condition->notify_all();
      while (!*go)
        condition->wait(lock);
    }

    int ok = 0;
    for (int i = 0; i < iterations; ++i)
      {
        cxx14::shared_ptr<base> alpha = registry->resolve_type<type_alpha>();
        if (alpha.get() != 0 && alpha->kind() == 1)
          ++ok;
        cxx14::shared_ptr<base> beta = registry->resolve_type<type_beta>();
        if (beta.get() != 0 && beta->kind() == 2)
          ++ok;
      }
    *successes = ok;

    cxx14::lock_guard<cxx14::mutex> guard(*mutex);
    ++*finished;
    condition->notify_all();
  }

  type_registry *registry;
  cxx14::mutex *mutex;
  cxx14::condition_variable *condition;
  int *ready;
  int *finished;
  bool *go;
  int iterations;
  int *successes;
};

} // namespace

// CONTRACT: cxx14:1 —— 伞头一次 include 组合全部模块
// CONTRACT: typeindex:A1 —— type_index 可由 type_info 构造
// CONTRACT: typeindex:A2 —— type_index 拷贝构造
// CONTRACT: typeindex:A3 —— type_index 拷贝赋值
// CONTRACT: typeindex:A4 —— operator==（同类型相等）
// CONTRACT: typeindex:A6 —— operator<（类型键全序）
// CONTRACT: typeindex:A10 —— hash_code（同类型同值）
// CONTRACT: typeindex:A11 —— name() 非空
// CONTRACT: typeindex:A12 —— hash<type_index> 特化（同类型同哈希）
// CONTRACT: container-associative:26 —— type_index 作无序容器键（B 边界）
// CONTRACT: container-associative:17 —— unordered_map 插入/查找/改写
// CONTRACT: container-associative:18 —— unordered_map find/count 查找
// CONTRACT: functional:38 —— function 由零参函数指针构造
// CONTRACT: functional:40 —— function 模板赋值保存工厂
// CONTRACT: functional:44 —— function::operator() 调用工厂
// CONTRACT: smart_ptr:S14 —— make_shared 产出共享所有权
// CONTRACT: smart_ptr:S4 —— shared_ptr 派生 -> 基类转换构造
TEST(DailyTypeRegistry, RegisterFactoriesAndResolveByRttiType)
{
  type_alpha::made = 0;
  type_beta::made = 0;

  type_registry registry;
  registry.register_type<type_alpha>();
  registry.register_type<type_beta>();
  registry.register_type<type_alpha>(); // 同类型重复注册：覆盖而不新增键
  EXPECT_EQ(2u, registry.factory_count());

  cxx14::shared_ptr<base> alpha = registry.resolve_type<type_alpha>();
  ASSERT_TRUE(alpha.get() != 0);
  EXPECT_EQ(1, alpha->kind());
  EXPECT_EQ(1, type_alpha::made);

  cxx14::shared_ptr<base> beta = registry.resolve_type<type_beta>();
  ASSERT_TRUE(beta.get() != 0);
  EXPECT_EQ(2, beta->kind());
  EXPECT_EQ(1, type_beta::made);

  // type_index 的 RTTI 可观察量：同类型相等且 hash 一致；不同类型有序互异。
  const cxx14::type_index alpha_key(typeid(type_alpha));
  const cxx14::type_index alpha_key_again(typeid(type_alpha));
  const cxx14::type_index beta_key(typeid(type_beta));
  cxx14::type_index assigned(typeid(type_beta));
  assigned = alpha_key; // 拷贝赋值（A3）
  const cxx14::type_index copied(alpha_key); // 拷贝构造（A2）
  EXPECT_TRUE(copied == alpha_key);
  EXPECT_TRUE(assigned == alpha_key);
  EXPECT_TRUE(alpha_key == alpha_key_again);
  EXPECT_FALSE(alpha_key != alpha_key_again);
  EXPECT_TRUE(alpha_key != beta_key);
  EXPECT_EQ(alpha_key.hash_code(), alpha_key_again.hash_code());
  EXPECT_EQ(cxx14::hash<cxx14::type_index>()(alpha_key),
            cxx14::hash<cxx14::type_index>()(alpha_key_again));
  EXPECT_TRUE(alpha_key < beta_key || beta_key < alpha_key); // 全序
  ASSERT_TRUE(alpha_key.name() != 0);
  EXPECT_GT(std::strlen(alpha_key.name()), 0u);

  // 以 type_index 为键的有序容器（map 用 operator<）与无序容器键等价性。
  cxx14::map<cxx14::type_index, int> ordered;
  ordered.insert(cxx14::make_pair(alpha_key, 10));
  ordered.insert(cxx14::make_pair(beta_key, 20));
  EXPECT_EQ(2u, ordered.size());
  EXPECT_EQ(10, ordered.find(alpha_key)->second);
  EXPECT_EQ(20, ordered.find(beta_key)->second);

  // 未注册类型：解析返回空强引用并计入 miss（不抛异常）。
  cxx14::shared_ptr<base> unknown =
    registry.resolve(cxx14::type_index(typeid(int)));
  EXPECT_TRUE(unknown.get() == 0);
  EXPECT_EQ(1, registry.misses());
}

// CONTRACT: cxx14:1 —— 伞头组合智能指针与容器
// CONTRACT: typeindex:A4 —— type_index 相等性（缓存键）
// CONTRACT: container-associative:26 —— unordered_map 的 type_index 键
// CONTRACT: container-associative:17 —— operator[] 插入缓存项 / erase(iterator)
// CONTRACT: smart_ptr:S16 —— weak_ptr 从 shared_ptr 构造
// CONTRACT: smart_ptr:S17 —— weak_ptr::lock 取强引用
// CONTRACT: smart_ptr:S18 —— weak_ptr::expired 过期判定
// CONTRACT: smart_ptr:S9 —— shared_ptr::use_count 共享计数
// CONTRACT: smart_ptr:S8 —— shared_ptr::reset 释放强引用
// CONTRACT: smart_ptr:S14 —— make_shared 工厂
TEST(DailyTypeRegistry, WeakCacheExpiresAndPruneReclaimsEntries)
{
  type_alpha::made = 0;

  type_registry registry;
  registry.register_type<type_alpha>();

  cxx14::shared_ptr<base> first = registry.resolve_type<type_alpha>();
  ASSERT_TRUE(first.get() != 0);
  EXPECT_EQ(1, type_alpha::made);
  EXPECT_EQ(1, registry.created());
  EXPECT_EQ(1u, registry.cache_size());
  EXPECT_EQ(1L, first.use_count());

  // 缓存命中不新建对象：强引用存活期间解析返回同一控制块的副本。
  cxx14::shared_ptr<base> second = registry.resolve_type<type_alpha>();
  ASSERT_TRUE(second.get() != 0);
  EXPECT_EQ(1, type_alpha::made);
  EXPECT_EQ(1, registry.created());
  EXPECT_EQ(1, registry.cache_hits());
  EXPECT_EQ(2L, first.use_count());

  second.reset();
  first.reset();
  EXPECT_EQ(0L, first.use_count());
  EXPECT_EQ(1u, registry.cache_size()); // 弱引用项仍在，但已过期

  EXPECT_EQ(1u, registry.prune());      // 显式清理过期项
  EXPECT_EQ(0u, registry.cache_size());

  // 过期后再次解析：重建对象（弱缓存不延长生命周期）。
  cxx14::shared_ptr<base> third = registry.resolve_type<type_alpha>();
  ASSERT_TRUE(third.get() != 0);
  EXPECT_EQ(2, type_alpha::made);
  EXPECT_EQ(2, registry.created());
  EXPECT_EQ(1u, registry.cache_size());

  third.reset();
  EXPECT_EQ(1u, registry.prune());
  EXPECT_EQ(0u, registry.cache_size());
}

// CONTRACT: cxx14:1 —— 伞头组合并发原语
// CONTRACT: concurrency:1 —— thread 构造 + join（工作线程生命周期）
// CONTRACT: concurrency:5 —— mutex 保护注册表内部状态
// CONTRACT: concurrency:6 —— lock_guard 临界区
// CONTRACT: concurrency:7 —— unique_lock 配合条件等待释放/重获锁
// CONTRACT: concurrency:11 —— condition_variable 就绪/放行/完成三段握手
// CONTRACT: container-associative:17 —— 并发查找/插入同一 unordered_map（互斥保护）
// CONTRACT: typeindex:A4 —— 并发以 type_index 相等性定位键
// CONTRACT: smart_ptr:S17 —— 并发 weak_ptr::lock 判活
// CONTRACT: smart_ptr:S14 —— 并发工厂调用
TEST(DailyTypeRegistry, ConcurrentResolveWithDeterministicHandshake)
{
  type_alpha::made = 0;
  type_beta::made = 0;

  type_registry registry;
  registry.register_type<type_alpha>();
  registry.register_type<type_beta>();

  const int worker_count = 4;
  const int iterations = 50;

  cxx14::mutex mutex;
  cxx14::condition_variable condition;
  int ready = 0;
  int finished = 0;
  bool go = false;
  int successes[4] = { 0, 0, 0, 0 };

  cxx14::vector<cxx14::thread> workers;
  for (int i = 0; i < worker_count; ++i)
    {
      resolve_worker worker;
      worker.registry = &registry;
      worker.mutex = &mutex;
      worker.condition = &condition;
      worker.ready = &ready;
      worker.finished = &finished;
      worker.go = &go;
      worker.iterations = iterations;
      worker.successes = &successes[i];
      cxx14::thread thread(worker);
      workers.push_back(cxx14::move(thread));
    }

  // 就绪握手：全部工作线程进入等待后放行（并发开始，不依赖调度时序）。
  {
    cxx14::unique_lock<cxx14::mutex> lock(mutex);
    while (ready < worker_count)
      condition.wait(lock);
    go = true;
    condition.notify_all();
    while (finished < worker_count)
      condition.wait(lock);
  }
  for (std::size_t i = 0; i < workers.size(); ++i)
    workers[i].join();

  for (int i = 0; i < worker_count; ++i)
    EXPECT_EQ(2 * iterations, successes[i]);
  EXPECT_EQ(worker_count * 2 * iterations, registry.lookups());
  EXPECT_EQ(0, registry.misses());
  EXPECT_EQ(2u, registry.factory_count());
  // 弱缓存下「是否命中」由线程交错决定（实现无关的不确定量）：
  // 只断言确定边界——至少建成一次、绝不比解析次数更多。
  EXPECT_GE(type_alpha::made, 1);
  EXPECT_LE(type_alpha::made, worker_count * iterations);
  EXPECT_GE(type_beta::made, 1);
  EXPECT_LE(type_beta::made, worker_count * iterations);
  EXPECT_GE(registry.created(), 2);
  EXPECT_LE(registry.created(), worker_count * 2 * iterations);
}
