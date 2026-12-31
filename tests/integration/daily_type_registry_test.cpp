// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <gtest/gtest.h>

#include <cxx14/cxx14.hpp>

#include <cstddef>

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

template <typename T>
cxx14::shared_ptr<base> make_instance()
{
  return cxx14::make_shared<T>();
}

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

}

TEST(DailyTypeRegistry, RegisterFactoriesAndResolveByRttiType)
{
  type_alpha::made = 0;
  type_beta::made = 0;

  type_registry registry;
  registry.register_type<type_alpha>();
  registry.register_type<type_beta>();
  registry.register_type<type_alpha>();
  EXPECT_EQ(2u, registry.factory_count());

  cxx14::shared_ptr<base> alpha = registry.resolve_type<type_alpha>();
  ASSERT_TRUE(alpha.get() != 0);
  EXPECT_EQ(1, alpha->kind());
  EXPECT_EQ(1, type_alpha::made);

  cxx14::shared_ptr<base> beta = registry.resolve_type<type_beta>();
  ASSERT_TRUE(beta.get() != 0);
  EXPECT_EQ(2, beta->kind());
  EXPECT_EQ(1, type_beta::made);

  const cxx14::type_index alpha_key(typeid(type_alpha));
  const cxx14::type_index alpha_key_again(typeid(type_alpha));
  const cxx14::type_index beta_key(typeid(type_beta));
  cxx14::type_index assigned(typeid(type_beta));
  assigned = alpha_key;
  const cxx14::type_index copied(alpha_key);
  EXPECT_TRUE(copied == alpha_key);
  EXPECT_TRUE(assigned == alpha_key);
  EXPECT_TRUE(alpha_key == alpha_key_again);
  EXPECT_FALSE(alpha_key != alpha_key_again);
  EXPECT_TRUE(alpha_key != beta_key);
  EXPECT_EQ(alpha_key.hash_code(), alpha_key_again.hash_code());
  EXPECT_EQ(cxx14::hash<cxx14::type_index>()(alpha_key),
            cxx14::hash<cxx14::type_index>()(alpha_key_again));
  EXPECT_TRUE(alpha_key < beta_key || beta_key < alpha_key);
  ASSERT_TRUE(alpha_key.name() != 0);
  EXPECT_STRNE("", alpha_key.name());

  cxx14::map<cxx14::type_index, int> ordered;
  ordered.insert(cxx14::make_pair(alpha_key, 10));
  ordered.insert(cxx14::make_pair(beta_key, 20));
  EXPECT_EQ(2u, ordered.size());
  EXPECT_EQ(10, ordered.find(alpha_key)->second);
  EXPECT_EQ(20, ordered.find(beta_key)->second);

  cxx14::shared_ptr<base> unknown =
    registry.resolve(cxx14::type_index(typeid(int)));
  EXPECT_TRUE(unknown.get() == 0);
  EXPECT_EQ(1, registry.misses());
}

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

  cxx14::shared_ptr<base> second = registry.resolve_type<type_alpha>();
  ASSERT_TRUE(second.get() != 0);
  EXPECT_EQ(1, type_alpha::made);
  EXPECT_EQ(1, registry.created());
  EXPECT_EQ(1, registry.cache_hits());
  EXPECT_EQ(2L, first.use_count());

  second.reset();
  first.reset();
  EXPECT_EQ(0L, first.use_count());
  EXPECT_EQ(1u, registry.cache_size());

  EXPECT_EQ(1u, registry.prune());
  EXPECT_EQ(0u, registry.cache_size());

  cxx14::shared_ptr<base> third = registry.resolve_type<type_alpha>();
  ASSERT_TRUE(third.get() != 0);
  EXPECT_EQ(2, type_alpha::made);
  EXPECT_EQ(2, registry.created());
  EXPECT_EQ(1u, registry.cache_size());

  third.reset();
  EXPECT_EQ(1u, registry.prune());
  EXPECT_EQ(0u, registry.cache_size());
}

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
  EXPECT_GE(type_alpha::made, 1);
  EXPECT_LE(type_alpha::made, worker_count * iterations);
  EXPECT_GE(type_beta::made, 1);
  EXPECT_LE(type_beta::made, worker_count * iterations);
  EXPECT_GE(registry.created(), 2);
  EXPECT_LE(registry.created(), worker_count * 2 * iterations);
}
