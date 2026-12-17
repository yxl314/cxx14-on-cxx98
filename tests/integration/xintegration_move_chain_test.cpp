// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// 集成测试（第二部分）· 跨模块链路 1：容器 + 算法 + move + smart_ptr。
//
// 契约来源（docs/test-contract/，只从承诺出发）：
//   container-sequences #20/#23（vector 的 tag 移动构造/赋值载体）、
//                       #41（erase 单点/区间）、#42（push_back(tag)）；
//   algorithm           #48（unique：move-only 稳定去重）、
//                       #55（sort：比较器排序）；
//   move                #20（swap 三档移动分派）、#31（移动后源对象有效）；
//   smart_ptr           S4（shared_ptr 的 tag 移动）、S6（shared_ptr 接管
//                       unique_ptr）、U6（unique_ptr 析构调用删除器）。
//
// 黑盒：只 include 伞头 <cxx14/cxx14.hpp>；纯 C++98；无平台/编译器分支；
// 无 sleep、无线程——所有权计数配平在单线程内确定性可观察。

#include <gtest/gtest.h>

#include <cxx14/cxx14.hpp>

namespace
{

int g_live = 0;
int g_tag_moves = 0;
int g_copies = 0;

// move-only 元素：只有 tag 移动构造/赋值，拷贝被私有封印。
// 契约 move #31：被搬空的一侧必须仍是“有效（可析构/可赋值）”对象。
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

// 堆资源载体：验证 unique_ptr -> shared_ptr 接管后的删除器调用次数。
struct Payload
{
  static int live;

  int value;

  explicit Payload(int __value) : value(__value) { ++live; }
  ~Payload() { --live; }
};

int Payload::live = 0;

bool payload_less(const cxx14::shared_ptr<Payload> &__a,
                  const cxx14::shared_ptr<Payload> &__b)
{
  return __a->value < __b->value;
}

} // namespace

// CONTRACT: container-sequences:42 —— push_back(tag) 以 C++98 载体移动入容器
// CONTRACT: algorithm:48 —— unique 的 move-only 元素稳定去重（经 __move_assign）
// CONTRACT: algorithm:55 —— sort 的比较器排序
// CONTRACT: move:20 —— sort/unique 的交换与搬移落到 swap 三档移动分派
// CONTRACT: move:31 —— 搬移后源对象仍有效（可析构、可再赋值）
// CONTRACT: container-sequences:41 —— erase(first,last) 收缩到去重后的新尾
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
        values.push_back(cxx14::move(item));      // 元素身份移入容器
        EXPECT_EQ(-1, item.id());                 // 源被搬空但仍可析构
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
    EXPECT_EQ(4, g_live);                          // 去重后存活元素恰为 4
    EXPECT_EQ(0, g_copies);                        // move-only：没有任何拷贝
    EXPECT_TRUE(g_tag_moves > 0);                  // 搬移确实走了 tag 移动入口
  }
  EXPECT_EQ(0, g_live);                            // 容器析构全部回收
}

// CONTRACT: smart_ptr:S6 —— shared_ptr 接管 unique_ptr（tag 移动）
// CONTRACT: smart_ptr:S4 —— shared_ptr 的 tag 移动构造
// CONTRACT: smart_ptr:U6 —— unique_ptr 析构调用删除器（所有权唯一）
// CONTRACT: smart_ptr:S8 —— shared_ptr 析构/重置递减计数，归零删除资源
// CONTRACT: container-sequences:42 —— 共享所有权对象作为容器元素
// CONTRACT: algorithm:55 —— 按被指向值排序（shared_ptr swap 走 tag 移动）
TEST(IntegrationMoveChain, UniqueToSharedOwnershipAcrossSortedContainer)
{
  Payload::live = 0;
  {
    cxx14::unique_ptr<Payload> first(new Payload(30));
    EXPECT_EQ(1, Payload::live);
    cxx14::unique_ptr<Payload> second(new Payload(10));
    EXPECT_EQ(2, Payload::live);

    // unique_ptr -> shared_ptr 的所有权转移：源 unique_ptr 必被搬空。
    cxx14::shared_ptr<Payload> a(cxx14::move(first));
    cxx14::shared_ptr<Payload> b(cxx14::move(second));
    EXPECT_TRUE(first.get() == 0);
    EXPECT_TRUE(second.get() == 0);
    EXPECT_EQ(1L, a.use_count());
    EXPECT_EQ(1L, b.use_count());

    cxx14::vector<cxx14::shared_ptr<Payload> > pool;
    pool.push_back(a);
    pool.push_back(b);
    EXPECT_EQ(2L, a.use_count());                 // 容器副本共享同一控制块
    EXPECT_EQ(2L, b.use_count());
    EXPECT_EQ(2, Payload::live);

    // 排序只交换控制块所有权，不改变共享计数总和。
    cxx14::sort(pool.begin(), pool.end(), payload_less);
    EXPECT_EQ(10, pool[0]->value);
    EXPECT_EQ(30, pool[1]->value);
    EXPECT_EQ(2L, a.use_count());
    EXPECT_EQ(2L, b.use_count());
    EXPECT_EQ(2, Payload::live);

    pool.clear();                                 // 容器内共享副本释放
    EXPECT_EQ(1L, a.use_count());
    EXPECT_EQ(1L, b.use_count());
    EXPECT_EQ(2, Payload::live);
  }
  EXPECT_EQ(0, Payload::live);                    // 最后一个 shared_ptr 归零后删除
}
