// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <gtest/gtest.h>

#include <cxx14/cxx14.hpp>

namespace
{

int g_live = 0;
int g_tag_moves = 0;
int g_copies = 0;

class Tracked
{
public:
  explicit Tracked(int __id) : _M_id(__id), _M_payload(new int(__id))
  {
    ++g_live;
  }

  Tracked(const cxx14::tag<Tracked> &__other)
    : _M_id(__other.get()._M_id), _M_payload(__other.get()._M_payload)
  {
    ++g_live;
    ++g_tag_moves;
    __other.get()._M_id = -1;
    __other.get()._M_payload = 0;
  }

  Tracked &operator=(const cxx14::tag<Tracked> &__other)
  {
    ++g_tag_moves;
    delete _M_payload;
    _M_id = __other.get()._M_id;
    _M_payload = __other.get()._M_payload;
    __other.get()._M_id = -1;
    __other.get()._M_payload = 0;
    return *this;
  }

  ~Tracked()
  {
    --g_live;
    delete _M_payload;
  }

  int id() const { return _M_id; }

  bool operator<(const Tracked &__other) const
  {
    return _M_id < __other._M_id;
  }

  bool operator==(const Tracked &__other) const
  {
    return _M_id == __other._M_id;
  }

private:
  Tracked(const Tracked &);
  Tracked &operator=(const Tracked &);

  int _M_id;
  int *_M_payload;
};

struct Payload
{
  static int live;

  int value;

  explicit Payload(int __cxx14_value) : value(__cxx14_value) { ++live; }
  ~Payload() { --live; }
};

int Payload::live = 0;

bool payload_less(const cxx14::shared_ptr<Payload> &__a,
                  const cxx14::shared_ptr<Payload> &__b)
{
  return __a->value < __b->value;
}

}

TEST(IntegrationMoveChain, MoveOnlySortUniqueAndEraseOwnershipBalanced)
{
  g_live = 0;
  g_tag_moves = 0;
  g_copies = 0;
  {
    cxx14::vector<Tracked> values;
    const int ids[7] = { 3, 1, 2, 3, 1, 2, 4 };
    for (int i = 0; i < 7; ++i)
      {
        Tracked item(ids[i]);
        values.push_back(cxx14::move(item));
        EXPECT_EQ(-1, item.id());
      }

    EXPECT_EQ(7, g_live);
    EXPECT_EQ(7u, values.size());

    cxx14::sort(values.begin(), values.end());
    for (std::size_t i = 0; i + 1 < values.size(); ++i)
      EXPECT_TRUE(values[i].id() <= values[i + 1].id());

    cxx14::vector<Tracked>::iterator new_end =
      cxx14::unique(values.begin(), values.end());
    const std::size_t kept = static_cast<std::size_t>(new_end - values.begin());
    EXPECT_EQ(4u, kept);
    values.erase(new_end, values.end());

    EXPECT_EQ(4u, values.size());
    EXPECT_EQ(1, values[0].id());
    EXPECT_EQ(2, values[1].id());
    EXPECT_EQ(3, values[2].id());
    EXPECT_EQ(4, values[3].id());
    EXPECT_EQ(4, g_live);
    EXPECT_EQ(0, g_copies);
    EXPECT_TRUE(g_tag_moves > 0);
  }
  EXPECT_EQ(0, g_live);
}

TEST(IntegrationMoveChain, UniqueToSharedOwnershipAcrossSortedContainer)
{
  Payload::live = 0;
  {
    cxx14::unique_ptr<Payload> first(new Payload(30));
    EXPECT_EQ(1, Payload::live);
    cxx14::unique_ptr<Payload> second(new Payload(10));
    EXPECT_EQ(2, Payload::live);

    cxx14::shared_ptr<Payload> a(cxx14::move(first));
    cxx14::shared_ptr<Payload> b(cxx14::move(second));
    EXPECT_TRUE(first.get() == 0);
    EXPECT_TRUE(second.get() == 0);
    EXPECT_EQ(1L, a.use_count());
    EXPECT_EQ(1L, b.use_count());

    cxx14::vector<cxx14::shared_ptr<Payload> > pool;
    pool.push_back(a);
    pool.push_back(b);
    EXPECT_EQ(2L, a.use_count());
    EXPECT_EQ(2L, b.use_count());
    EXPECT_EQ(2, Payload::live);

    cxx14::sort(pool.begin(), pool.end(), payload_less);
    EXPECT_EQ(10, pool[0]->value);
    EXPECT_EQ(30, pool[1]->value);
    EXPECT_EQ(2L, a.use_count());
    EXPECT_EQ(2L, b.use_count());
    EXPECT_EQ(2, Payload::live);

    pool.clear();
    EXPECT_EQ(1L, a.use_count());
    EXPECT_EQ(1L, b.use_count());
    EXPECT_EQ(2, Payload::live);
  }
  EXPECT_EQ(0, Payload::live);
}
