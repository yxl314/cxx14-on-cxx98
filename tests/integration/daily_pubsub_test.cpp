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

}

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

  for (int i = 0; i < 2; ++i)
    {
      EXPECT_EQ(7 + i, first->event_at(static_cast<std::size_t>(i)));
      EXPECT_EQ(7 + i, second->event_at(static_cast<std::size_t>(i)));
      EXPECT_EQ(7 + i, third->event_at(static_cast<std::size_t>(i)));
    }
  EXPECT_EQ(2u, first->seen_count());
  EXPECT_EQ(2u, second->seen_count());
  EXPECT_EQ(2u, third->seen_count());

  EXPECT_EQ(0, first->ordinal_at(0));
  EXPECT_EQ(1, second->ordinal_at(0));
  EXPECT_EQ(2, third->ordinal_at(0));
  EXPECT_EQ(3, first->ordinal_at(1));
  EXPECT_EQ(4, second->ordinal_at(1));
  EXPECT_EQ(5, third->ordinal_at(1));

  EXPECT_EQ(1, bus.hits(7));
  EXPECT_EQ(1, bus.hits(8));
  EXPECT_EQ(0, bus.hits(99));

  EXPECT_GT(second_id, first_id);
  EXPECT_GT(third_id, second_id);
}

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

    EXPECT_TRUE(bus.unsubscribe(second_id));
    EXPECT_FALSE(bus.unsubscribe(second_id));
    bus.publish(1);
    EXPECT_EQ(0u, dropped->seen_count());
    EXPECT_EQ(1u, kept->seen_count());
    EXPECT_EQ(1u, bus.size());

    bus.subscribe(dropped);
    EXPECT_EQ(2u, bus.size());
    dropped.reset();
    EXPECT_EQ(0L, dropped.use_count());
    bus.publish(2);
    EXPECT_EQ(1u, bus.size());
    EXPECT_EQ(2u, kept->seen_count());

  }

  EXPECT_EQ(1, kept->event_at(0));
  EXPECT_EQ(2, kept->event_at(1));
  EXPECT_EQ(2u, kept->seen_count());
}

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

  for (std::size_t i = 0; i < subscribers.size(); ++i)
    {
      EXPECT_EQ(static_cast<std::size_t>(2 * per_publisher),
                subscribers[i]->seen_count());
      cxx14::vector<int> seen = subscribers[i]->events();
      cxx14::sort(seen.begin(), seen.end());
      for (int k = 0; k < 2 * per_publisher; ++k)
        EXPECT_EQ(k, seen[static_cast<std::size_t>(k)]);
    }
  EXPECT_EQ(1, bus.hits(0));
  EXPECT_EQ(1, bus.hits(per_publisher));
  EXPECT_EQ(1, bus.hits(2 * per_publisher - 1));
  EXPECT_EQ(0, bus.hits(2 * per_publisher));

  subscribers.clear();
  bus.publish(100);
  EXPECT_EQ(0u, bus.size());
  EXPECT_EQ(1, bus.hits(100));
}
