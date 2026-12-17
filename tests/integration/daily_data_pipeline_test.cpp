// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// 集成测试（daily 3）：数据流水线。
//
// 场景：vector / deque / list + algorithm（transform / sort / copy_if / remove_if
// / partial_sort / nth_element / count_if）+ move / unique_ptr（move-only 元素）
// + numeric（accumulate / inner_product）。断言流水线结果、所有权计数配平，
// 以及元素拷贝抛出时容器增长回滚（强异常保证）。
//
// 确定性：全部单线程、无时钟/调度依赖；所有权用静态计数配平观察。
//
// 黑盒：只 include 伞头 <cxx14/cxx14.hpp>；纯 C++98；无平台/编译器分支。

#include <gtest/gtest.h>

#include <cxx14/cxx14.hpp>

#include <cstddef>
#include <stdexcept>

namespace
{

struct double_value
{
  int operator()(int value) const { return value * 2; }
};

struct is_even
{
  bool operator()(int value) const { return value % 2 == 0; }
};

struct greater_than_nine
{
  bool operator()(int value) const { return value > 9; }
};

// unique_ptr 的自定义删除器：以静态计数观察资源回收（所有权配平）。
struct counting_deleter
{
  static int deleted;

  void operator()(int *pointer) const
  {
    ++deleted;
    delete pointer;
  }
};

int counting_deleter::deleted = 0;

struct unique_less
{
  bool operator()(const cxx14::unique_ptr<int, counting_deleter> &lhs,
                  const cxx14::unique_ptr<int, counting_deleter> &rhs) const
  {
    return *lhs < *rhs;
  }
};

struct unique_is_even
{
  bool operator()(const cxx14::unique_ptr<int, counting_deleter> &owner) const
  {
    return *owner % 2 == 0;
  }
};

// 可抛拷贝元素：第 N 次拷贝抛异常，用于验证 vector 增长失败的强保证。
struct throwing_value
{
  static int live;

  explicit throwing_value(int value) : value(value) { ++live; }

  throwing_value(const throwing_value &other) : value(other.value)
  {
    if (copies_before_throw == 0)
      throw std::runtime_error("copy failure");
    --copies_before_throw;
    ++live;
  }

  ~throwing_value() { --live; }

  throwing_value &operator=(const throwing_value &other)
  {
    value = other.value;
    return *this;
  }

  static int copies_before_throw;

  int value;
};

int throwing_value::live = 0;
int throwing_value::copies_before_throw = -1;

} // namespace

// CONTRACT: cxx14:1 —— 伞头一次 include 组合全部模块
// CONTRACT: container-sequences:61 —— deque push_back 输入流水线
// CONTRACT: algorithm:28 —— transform 一元映射
// CONTRACT: algorithm:55 —— sort 升序排序
// CONTRACT: algorithm:35 —— remove_if 条件删除
// CONTRACT: container-sequences:41 —— erase(first,last) 收缩容器
// CONTRACT: algorithm:23 —— copy_if 条件复制
// CONTRACT: algorithm:12 —— count_if 计数
// CONTRACT: algorithm:57 —— partial_sort 前 k 个有序
// CONTRACT: algorithm:59 —— nth_element 第 n 位就位
// CONTRACT: algorithm:88 —— accumulate 求和
// CONTRACT: algorithm:89 —— inner_product 内积
TEST(DailyDataPipeline, SequenceTransformSortFilterAndNumeric)
{
  cxx14::deque<int> raw;
  const int raw_values[] = { 5, 3, 8, 1, 4, 2 };
  for (std::size_t i = 0; i < sizeof(raw_values) / sizeof(raw_values[0]); ++i)
    raw.push_back(raw_values[i]);

  // transform：deque -> vector，逐元素乘 2。
  cxx14::vector<int> doubled(raw.size());
  cxx14::transform(raw.begin(), raw.end(), doubled.begin(), double_value());
  cxx14::sort(doubled.begin(), doubled.end());
  ASSERT_EQ(6u, doubled.size());
  const int sorted_doubled[] = { 2, 4, 6, 8, 10, 16 };
  for (std::size_t i = 0; i < doubled.size(); ++i)
    EXPECT_EQ(sorted_doubled[i], doubled[i]);

  // remove_if + erase：删除 > 9 的元素。
  cxx14::vector<int>::iterator new_end =
    cxx14::remove_if(doubled.begin(), doubled.end(), greater_than_nine());
  doubled.erase(new_end, doubled.end());
  ASSERT_EQ(4u, doubled.size());
  EXPECT_EQ(2, doubled[0]);
  EXPECT_EQ(8, doubled[3]);

  // copy_if + count_if：把偶数复制进 deque。
  const std::size_t even_count = static_cast<std::size_t>(
    cxx14::count_if(doubled.begin(), doubled.end(), is_even()));
  EXPECT_EQ(4u, even_count);
  cxx14::deque<int> evens(even_count);
  cxx14::copy_if(doubled.begin(), doubled.end(), evens.begin(), is_even());
  ASSERT_EQ(4u, evens.size());
  EXPECT_EQ(6, evens[2]);

  // partial_sort：前 3 个升序就位，其余更高。
  int shuffled[] = { 9, 2, 7, 1, 8, 3 };
  cxx14::partial_sort(shuffled, shuffled + 3, shuffled + 6);
  EXPECT_EQ(1, shuffled[0]);
  EXPECT_EQ(2, shuffled[1]);
  EXPECT_EQ(3, shuffled[2]);
  for (int i = 3; i < 6; ++i)
    EXPECT_GE(shuffled[i], 3);

  // nth_element：第 2 位（0 基）为第 3 小元素，且左右分区正确。
  int unordered[] = { 9, 2, 7, 1, 8, 3 };
  cxx14::nth_element(unordered, unordered + 2, unordered + 6);
  EXPECT_EQ(3, unordered[2]);
  for (int i = 0; i < 2; ++i)
    EXPECT_LE(unordered[i], unordered[2]);
  for (int i = 3; i < 6; ++i)
    EXPECT_GE(unordered[i], unordered[2]);

  // numeric：同一流水线结果求和 / 内积。
  EXPECT_EQ(20, cxx14::accumulate(doubled.begin(), doubled.end(), 0));
  EXPECT_EQ(120, cxx14::inner_product(doubled.begin(), doubled.end(),
                                      doubled.begin(), 0));
  EXPECT_EQ(6, cxx14::accumulate(shuffled, shuffled + 3, 0));
}

// CONTRACT: cxx14:1 —— 伞头组合容器 + 算法 + 智能指针
// CONTRACT: move:11 —— 非平凡左值经 move() 得到 tag 载体
// CONTRACT: move:20 —— sort/交换走移动分派
// CONTRACT: move:31 —— 搬移后源对象仍有效（空 unique_ptr 可析构/再赋值）
// CONTRACT: smart_ptr:U3 —— unique_ptr(pointer, D) 自定义删除器
// CONTRACT: smart_ptr:U6 —— unique_ptr 析构调用删除器
// CONTRACT: smart_ptr:U9 —— release 交出裸指针
// CONTRACT: container-sequences:42 —— vector push_back(tag) 移入容器
// CONTRACT: container-sequences:80 —— list push_back(tag) 移入容器
// CONTRACT: algorithm:55 —— sort 支持 move-only 元素
// CONTRACT: algorithm:12 —— count_if 观察 move-only 元素
// CONTRACT: container-sequences:35 —— clear 析构全部元素（删除器配平）
TEST(DailyDataPipeline, MoveOnlyOwnershipPipelineBalancesDeletions)
{
  counting_deleter::deleted = 0;
  int created = 0;

  // release 交出裸指针（不调用删除器）；所有权由调用方接管。
  {
    cxx14::unique_ptr<int, counting_deleter> released(new int(3),
                                                      counting_deleter());
    int *raw = released.release();
    ASSERT_TRUE(raw != 0);
    EXPECT_TRUE(released.get() == 0);
    EXPECT_EQ(0, counting_deleter::deleted); // release 不调用删除器
    delete raw;
  }

  {
    cxx14::vector<cxx14::unique_ptr<int, counting_deleter> > owners;
    const int values[] = { 8, 1, 5, 3, 2 };
    for (std::size_t i = 0; i < sizeof(values) / sizeof(values[0]); ++i)
      {
        cxx14::unique_ptr<int, counting_deleter> owner(
          new int(values[i]), counting_deleter());
        ++created;
        EXPECT_TRUE(owner.get() != 0);
        owners.push_back(cxx14::move(owner)); // 源被搬空
        EXPECT_TRUE(owner.get() == 0);
      }
    ASSERT_EQ(static_cast<std::size_t>(created), owners.size());

    cxx14::sort(owners.begin(), owners.end(), unique_less());
    EXPECT_EQ(1, *owners[0]);
    EXPECT_EQ(2, *owners[1]);
    EXPECT_EQ(8, *owners[4]);

    EXPECT_EQ(2, static_cast<int>(
                   cxx14::count_if(owners.begin(), owners.end(),
                                   unique_is_even())));

    // partial_sort + list 转移：所有权在容器之间继续移动，不复制、不泄漏。
    cxx14::partial_sort(owners.begin(), owners.begin() + 3, owners.end(),
                        unique_less());
    EXPECT_EQ(1, *owners[0]);
    EXPECT_EQ(2, *owners[1]);
    EXPECT_EQ(3, *owners[2]);

    cxx14::list<cxx14::unique_ptr<int, counting_deleter> > moved;
    for (std::size_t i = 0; i < owners.size(); ++i)
      {
        moved.push_back(cxx14::move(owners[i]));
        EXPECT_TRUE(owners[i].get() == 0); // 源元素仍有效（空载体）
      }
    EXPECT_EQ(5u, moved.size());
    EXPECT_EQ(0, counting_deleter::deleted); // 尚未回收任何资源

    cxx14::list<cxx14::unique_ptr<int, counting_deleter> >::iterator it =
      moved.begin();
    EXPECT_EQ(1, **it);
    ++it;
    EXPECT_EQ(2, **it);

    moved.clear();
    EXPECT_EQ(created, counting_deleter::deleted); // 全部回收，恰好一次
  }
  EXPECT_EQ(created, counting_deleter::deleted);
}

// CONTRACT: cxx14:1 —— 伞头组合容器与算法
// CONTRACT: container-sequences:42 —— push_back 的强异常保证（单元素）
// CONTRACT: container-sequences:33 —— reserve 预留容量
// CONTRACT: container-sequences:32 —— size/capacity 观察增长状态
// CONTRACT: container-sequences:35 —— clear 析构全部
// CONTRACT: algorithm:12 —— count_if 校验元素集合不变
TEST(DailyDataPipeline, ThrowingElementCopyRollsBackContainerGrowth)
{
  throwing_value::live = 0;
  throwing_value::copies_before_throw = -1;

  cxx14::vector<throwing_value> values;
  values.reserve(4);
  EXPECT_EQ(0u, values.size());
  EXPECT_GE(values.capacity(), 4u);

  for (int i = 1; i <= 4; ++i)
    values.push_back(throwing_value(i));
  ASSERT_EQ(4u, values.size());
  EXPECT_EQ(4, throwing_value::live);

  // 第 5 次 push_back 触发重新分配：第 2 次元素拷贝抛出 -> 强保证回滚。
  throwing_value::copies_before_throw = 1;
  bool thrown = false;
  try
    {
      values.push_back(throwing_value(5));
    }
  catch (const std::runtime_error &error)
    {
      thrown = true;
      EXPECT_STREQ("copy failure", error.what());
    }
  EXPECT_TRUE(thrown);
  throwing_value::copies_before_throw = -1; // 后续拷贝不再抛

  // 回滚后容器保持原值、原大小；存活对象数不变（新缓冲已构造部分被析构）。
  ASSERT_EQ(4u, values.size());
  for (int i = 0; i < 4; ++i)
    EXPECT_EQ(i + 1, values[static_cast<std::size_t>(i)].value);
  EXPECT_EQ(4, throwing_value::live);

  // 回滚后容器仍可用：下一次插入成功，计数配平。
  values.push_back(throwing_value(5));
  EXPECT_EQ(5u, values.size());
  EXPECT_EQ(5, throwing_value::live);

  values.clear();
  EXPECT_EQ(0, throwing_value::live);
}
