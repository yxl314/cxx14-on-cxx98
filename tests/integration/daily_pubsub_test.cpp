// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// 集成测试（daily 2）：发布订阅 / 事件总线。
//
// 场景：map（按订阅序号有序分发）+ unordered_map（事件命中统计）+ function /
// bind（订阅者回调）+ shared_ptr / weak_ptr（总线只弱引用订阅者，订阅者析构后
// 自动清理）+ mutex（总线并发安全）。断言订阅/退订、事件分发顺序、weak_ptr
// 失效自动清理、发布者与消费者生命周期，以及并发发布。
//
// 确定性：并发部分只用 join 收敛（发布线程 join 后才读订阅者状态），无 sleep。
//
// 黑盒：只 include 伞头 <cxx14/cxx14.hpp>；纯 C++98；无平台/编译器分支。

#include <gtest/gtest.h>

#include <cxx14/cxx14.hpp>

#include <cstddef>

namespace
{

// 订阅者：receive 由发布线程调用（可能并发），内部用 mutex 保护记录；
// handler_ 由 bind 绑定成员函数得到，总线通过 function<void(int)> 调用它。
class subscriber
{
public:
  subscriber(int id, cxx14::atomic<int> *sequence)
    : id_(id), sequence_(sequence)
  {
    handler_ = cxx14::bind(&subscriber::receive, this,
                           cxx14::placeholders::_1);
  }

  void receive(int event)
  {
    cxx14::lock_guard<cxx14::mutex> guard(mutex_);
    events_.push_back(event);
    ordinals_.push_back(sequence_->fetch_add(1));
  }

  int id() const { return id_; }

  const cxx14::function<void(int)> &handler() const { return handler_; }

  std::size_t seen_count() const
  {
    cxx14::lock_guard<cxx14::mutex> guard(mutex_);
    return events_.size();
  }

  int event_at(std::size_t index) const
  {
    cxx14::lock_guard<cxx14::mutex> guard(mutex_);
    return events_[index];
  }

  int ordinal_at(std::size_t index) const
  {
    cxx14::lock_guard<cxx14::mutex> guard(mutex_);
    return ordinals_[index];
  }

  cxx14::vector<int> events() const
  {
    cxx14::lock_guard<cxx14::mutex> guard(mutex_);
    return events_;
  }

private:
  subscriber(const subscriber &);
  subscriber &operator=(const subscriber &);

  int id_;
  cxx14::atomic<int> *sequence_;
  mutable cxx14::mutex mutex_;
  cxx14::vector<int> events_;
  cxx14::vector<int> ordinals_;
  cxx14::function<void(int)> handler_;
};

// 事件总线：只弱引用订阅者；分发给仍存活者，顺带清理过期弱引用。
class event_bus
{
public:
  event_bus() : next_id_(1) { }

  int subscribe(const cxx14::shared_ptr<subscriber> &sub)
  {
    cxx14::lock_guard<cxx14::mutex> guard(mutex_);
    const int id = next_id_++;
    subscribers_.insert(
      cxx14::make_pair(id, cxx14::weak_ptr<subscriber>(sub)));
    return id;
  }

  bool unsubscribe(int id)
  {
    cxx14::lock_guard<cxx14::mutex> guard(mutex_);
    return subscribers_.erase(id) != 0;
  }

  void publish(int event)
  {
    cxx14::lock_guard<cxx14::mutex> guard(mutex_);
    ++hits_[event];
    cxx14::map<int, cxx14::weak_ptr<subscriber> >::iterator it =
      subscribers_.begin();
    while (it != subscribers_.end())
      {
        cxx14::shared_ptr<subscriber> target = it->second.lock();
        if (!target)
          {
            // 订阅者已析构：弱引用失效，自动清理该订阅项。
            it = subscribers_.erase(it);
            continue;
          }
        target->handler()(event);
        ++it;
      }
  }

  std::size_t size() const
  {
    cxx14::lock_guard<cxx14::mutex> guard(mutex_);
    return subscribers_.size();
  }

  int hits(int event) const
  {
    cxx14::lock_guard<cxx14::mutex> guard(mutex_);
    cxx14::unordered_map<int, int>::const_iterator found = hits_.find(event);
    return found == hits_.end() ? 0 : found->second;
  }

private:
  event_bus(const event_bus &);
  event_bus &operator=(const event_bus &);

  mutable cxx14::mutex mutex_;
  cxx14::map<int, cxx14::weak_ptr<subscriber> > subscribers_;
  cxx14::unordered_map<int, int> hits_;
  int next_id_;
};

struct publish_worker
{
  void operator()() const
  {
    for (int i = 0; i < count; ++i)
      bus->publish(first + i);
  }

  event_bus *bus;
  int first;
  int count;
};

} // namespace

// CONTRACT: cxx14:1 —— 伞头一次 include 组合全部模块
// CONTRACT: container-associative:6 —— map insert/erase（订阅表）
// CONTRACT: container-associative:4 —— map 迭代器有序遍历（订阅序号升序）
// CONTRACT: container-associative:17 —— unordered_map operator[]/find 统计
// CONTRACT: functional:28 —— bind 绑定成员函数为回调
// CONTRACT: functional:33 —— function<void(int)> 类型擦除保存回调
// CONTRACT: functional:44 —— function::operator() 调用订阅者事件处理
// CONTRACT: smart_ptr:S16 —— weak_ptr 从 shared_ptr 构造
// CONTRACT: smart_ptr:S17 —— weak_ptr::lock 取得强引用
TEST(DailyPubSub, SubscribePublishDispatchOrderAndBindCallback)
{
  event_bus bus;
  cxx14::atomic<int> sequence(0);

  cxx14::shared_ptr<subscriber> first = cxx14::make_shared<subscriber>(11, &sequence);
  cxx14::shared_ptr<subscriber> second = cxx14::make_shared<subscriber>(22, &sequence);
  cxx14::shared_ptr<subscriber> third = cxx14::make_shared<subscriber>(33, &sequence);
  const int first_id = bus.subscribe(first);
  const int second_id = bus.subscribe(second);
  const int third_id = bus.subscribe(third);
  EXPECT_EQ(3u, bus.size());

  bus.publish(7);
  bus.publish(8);

  // 每个订阅者按事件发布顺序收到事件。
  for (int i = 0; i < 2; ++i)
    {
      EXPECT_EQ(7 + i, first->event_at(static_cast<std::size_t>(i)));
      EXPECT_EQ(7 + i, second->event_at(static_cast<std::size_t>(i)));
      EXPECT_EQ(7 + i, third->event_at(static_cast<std::size_t>(i)));
    }
  EXPECT_EQ(2u, first->seen_count());
  EXPECT_EQ(2u, second->seen_count());
  EXPECT_EQ(2u, third->seen_count());

  // 分发顺序 = 订阅顺序（map 以递增订阅 id 为键）：第 k 次分发里三个订阅者
  // 收到的全局序号恰为 3k, 3k+1, 3k+2。
  EXPECT_EQ(0, first->ordinal_at(0));
  EXPECT_EQ(1, second->ordinal_at(0));
  EXPECT_EQ(2, third->ordinal_at(0));
  EXPECT_EQ(3, first->ordinal_at(1));
  EXPECT_EQ(4, second->ordinal_at(1));
  EXPECT_EQ(5, third->ordinal_at(1));

  // 事件类型命中统计（unordered_map 键值查找）。
  EXPECT_EQ(1, bus.hits(7));
  EXPECT_EQ(1, bus.hits(8));
  EXPECT_EQ(0, bus.hits(99));

  EXPECT_GT(second_id, first_id);
  EXPECT_GT(third_id, second_id);
}

// CONTRACT: cxx14:1 —— 伞头组合容器与智能指针
// CONTRACT: container-associative:6 —— map erase(key) 返回删除个数
// CONTRACT: container-associative:18 —— unordered_map count/find 查找
// CONTRACT: smart_ptr:S17 —— weak_ptr::lock 判活
// CONTRACT: smart_ptr:S18 —— weak_ptr::expired/use_count
// CONTRACT: smart_ptr:S9 —— shared_ptr::use_count 观察共享数
// CONTRACT: smart_ptr:S8 —— shared_ptr::reset 释放强引用
TEST(DailyPubSub, UnsubscribeAndExpiredWeakReferencesAreCleaned)
{
  cxx14::atomic<int> sequence(0);

  cxx14::shared_ptr<subscriber> kept = cxx14::make_shared<subscriber>(1, &sequence);
  cxx14::shared_ptr<subscriber> dropped;

  {
    event_bus bus;
    dropped = cxx14::make_shared<subscriber>(2, &sequence);
    const int second_id = bus.subscribe(dropped);
    bus.subscribe(kept);
    EXPECT_EQ(2u, bus.size());

    // 显式退订：之后不再收到事件，大小递减。
    EXPECT_TRUE(bus.unsubscribe(second_id));
    EXPECT_FALSE(bus.unsubscribe(second_id)); // 幂等：未知 id 返回 false
    bus.publish(1);
    EXPECT_EQ(0u, dropped->seen_count());
    EXPECT_EQ(1u, kept->seen_count());
    EXPECT_EQ(1u, bus.size());

    // 再次订阅后销毁最后一个强引用：弱引用失效，发布时自动清理。
    bus.subscribe(dropped);
    EXPECT_EQ(2u, bus.size());
    dropped.reset();
    EXPECT_EQ(0L, dropped.use_count());
    bus.publish(2);
    EXPECT_EQ(1u, bus.size()); // 失效弱引用已被清理
    EXPECT_EQ(2u, kept->seen_count());

    // 消费者（订阅者）生命周期长于发布者（总线）：总线析构不触碰订阅者。
  }

  EXPECT_EQ(1, kept->event_at(0));
  EXPECT_EQ(2, kept->event_at(1));
  EXPECT_EQ(2u, kept->seen_count());
}

// CONTRACT: cxx14:1 —— 伞头组合并发与容器
// CONTRACT: concurrency:1 —— thread 构造/join 收敛发布者
// CONTRACT: concurrency:5 —— mutex 保护总线订阅表
// CONTRACT: concurrency:6 —— lock_guard 临界区
// CONTRACT: container-sequences:42 —— vector push_back 收集事件
// CONTRACT: algorithm:55 —— sort 校验事件多重集
// CONTRACT: smart_ptr:S18 —— 订阅者析构后 weak_ptr 过期
// CONTRACT: smart_ptr:S9 —— shared_ptr 共享计数不变式
TEST(DailyPubSub, ConcurrentPublishersAndConsumerLifetime)
{
  event_bus bus;
  cxx14::atomic<int> sequence(0);

  cxx14::vector<cxx14::shared_ptr<subscriber> > subscribers;
  subscribers.push_back(cxx14::make_shared<subscriber>(1, &sequence));
  subscribers.push_back(cxx14::make_shared<subscriber>(2, &sequence));
  for (std::size_t i = 0; i < subscribers.size(); ++i)
    bus.subscribe(subscribers[i]);
  EXPECT_EQ(2u, bus.size());

  const int per_publisher = 8;
  publish_worker first;
  first.bus = &bus;
  first.first = 0;
  first.count = per_publisher;
  publish_worker second;
  second.bus = &bus;
  second.first = per_publisher;
  second.count = per_publisher;

  cxx14::thread first_thread(first);
  cxx14::thread second_thread(second);
  first_thread.join();
  second_thread.join();

  // join 后读取订阅者状态：每个订阅者恰好收到 2 * per_publisher 个事件。
  for (std::size_t i = 0; i < subscribers.size(); ++i)
    {
      EXPECT_EQ(static_cast<std::size_t>(2 * per_publisher),
                subscribers[i]->seen_count());
      cxx14::vector<int> seen = subscribers[i]->events();
      cxx14::sort(seen.begin(), seen.end());
      for (int k = 0; k < 2 * per_publisher; ++k)
        EXPECT_EQ(k, seen[static_cast<std::size_t>(k)]);
    }
  // 每个事件值恰被发布一次（两个发布者发布不相交的事件区间）。
  EXPECT_EQ(1, bus.hits(0));
  EXPECT_EQ(1, bus.hits(per_publisher));
  EXPECT_EQ(1, bus.hits(2 * per_publisher - 1));
  EXPECT_EQ(0, bus.hits(2 * per_publisher));

  // 消费者先于发布者销毁：总线在下一次发布时清空失效订阅。
  subscribers.clear();
  bus.publish(100);
  EXPECT_EQ(0u, bus.size());
  EXPECT_EQ(1, bus.hits(100));
}
