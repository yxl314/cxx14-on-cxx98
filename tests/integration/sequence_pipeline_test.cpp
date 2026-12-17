// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// 集成测试（一）：container + algorithm + smart_ptr + move + iterator 的
// 所有权 / 移动 / 异常安全链。
//
// 依据：README 的两级公开面承诺 + 各模块契约的跨模块可观察语义（不测实现细节）：
//   * container-sequences #42 push_back（含 tag 移动载体）、#35 clear；
//   * algorithm #55 sort（comp 异常透传）；
//   * smart_ptr S14 make_shared、S9 use_count、U4 tag 移动构造；
//   * move #11 move(T&) 载体；
//   * iterator #9 distance；
//   * 伞头 cxx14 #1：以上模块经 <cxx14/cxx14.hpp> 一次 include 即组合可用。
//
// 纯 C++98、只 include 伞头、无平台/编译器/语言标准分支。

#include <gtest/gtest.h>

#include <cxx14/cxx14.hpp>

#include <cstddef>
#include <stdexcept>

namespace
{

// 按所指值比较 shared_ptr（跨 algorithm 直接使用公开比较器）。
struct referent_less
{
  bool operator()(const cxx14::shared_ptr<int> &lhs,
                  const cxx14::shared_ptr<int> &rhs) const
  {
    return *lhs < *rhs;
  }
};

struct referent_is
{
  explicit referent_is(int expected) : expected(expected) { }
  bool operator()(const cxx14::shared_ptr<int> &value) const
  {
    return *value == expected;
  }
  int expected;
};

struct unique_less
{
  bool operator()(const cxx14::unique_ptr<int> &lhs,
                  const cxx14::unique_ptr<int> &rhs) const
  {
    return *lhs < *rhs;
  }
};

// 抛异常的谓词：验证算法把 comp 异常原样透传给调用方。
struct throwing_less
{
  bool operator()(int lhs, int rhs) const
  {
    (void)lhs;
    (void)rhs;
    throw std::runtime_error("comparator failure");
  }
};

} // namespace

// CONTRACT: cxx14:1
// CONTRACT: container-sequences:42 —— push_back 追加元素
// CONTRACT: smart_ptr:S14 —— make_shared 单次分配、use_count==1
// CONTRACT: smart_ptr:S9 —— use_count 观察共享数
// CONTRACT: algorithm:55 —— sort 排序/不稳定升序
// CONTRACT: container-sequences:35 —— clear 析构全部
TEST(SequencePipeline, SharedOwnershipSurvivesSortFindAndClear)
{
  cxx14::vector<cxx14::shared_ptr<int> > values;
  const int unordered[] = { 5, 2, 4, 1, 3 };
  for (std::size_t i = 0; i < sizeof(unordered) / sizeof(unordered[0]); ++i)
    {
      cxx14::shared_ptr<int> element = cxx14::make_shared<int>(unordered[i]);
      EXPECT_EQ(1L, element.use_count());
      values.push_back(element);
      EXPECT_EQ(2L, element.use_count()); // 局部变量 + 容器
    }
  ASSERT_EQ(5u, values.size());

  cxx14::sort(values.begin(), values.end(), referent_less());
  for (std::size_t i = 1; i < values.size(); ++i)
    EXPECT_TRUE(*values[i - 1] < *values[i]);

  cxx14::vector<cxx14::shared_ptr<int> >::iterator found =
    cxx14::find_if(values.begin(), values.end(), referent_is(3));
  ASSERT_TRUE(found != values.end());
  EXPECT_EQ(3, **found);

  // 容器是唯一 owner 时 use_count 归 1；额外持有一份后归 2。
  cxx14::shared_ptr<int> keep = *found;
  EXPECT_EQ(2L, keep.use_count());
  EXPECT_EQ(5, static_cast<int>(cxx14::distance(values.begin(), values.end())));

  values.clear();
  EXPECT_TRUE(values.empty());
  EXPECT_EQ(1L, keep.use_count());
  EXPECT_EQ(3, *keep);
}

// CONTRACT: move:11 —— move(T&) 返回 tag 载体
// CONTRACT: smart_ptr:U4 —— unique_ptr(tag<unique_ptr>) 移动构造
// CONTRACT: container-sequences:42 —— push_back(tag<T>) 移动入容器
// CONTRACT: algorithm:55 —— sort 支持 move-only 元素（按比较器排序）
TEST(SequencePipeline, MoveOnlyOwnersTransferredThroughContainerAndSort)
{
  cxx14::unique_ptr<int> source(new int(9));
  ASSERT_TRUE(source.get() != 0);

  cxx14::unique_ptr<int> recipient(cxx14::move(source));
  EXPECT_TRUE(source.get() == 0);
  ASSERT_TRUE(recipient.get() != 0);
  EXPECT_EQ(9, *recipient);

  cxx14::vector<cxx14::unique_ptr<int> > owners;
  owners.push_back(cxx14::move(recipient));
  EXPECT_TRUE(recipient.get() == 0);
  cxx14::unique_ptr<int> next(new int(2));
  cxx14::unique_ptr<int> last(new int(7));
  owners.push_back(cxx14::move(next));
  owners.push_back(cxx14::move(last));
  ASSERT_EQ(3u, owners.size());

  cxx14::sort(owners.begin(), owners.end(), unique_less());
  EXPECT_EQ(2, *owners[0]);
  EXPECT_EQ(7, *owners[1]);
  EXPECT_EQ(9, *owners[2]);

  // 移动构造把唯一所有权交给新载体，旧载体为空。
  cxx14::unique_ptr<int> final_owner(cxx14::move(owners[0]));
  EXPECT_TRUE(owners[0].get() == 0);
  EXPECT_EQ(2, *final_owner);
}

// CONTRACT: algorithm:55 —— comp 异常原样透传；容器保持基本保证（size 不变、
// 元素仍有效且为原多重集）
TEST(SequencePipeline, ComparatorExceptionPropagatesAndContainerStaysValid)
{
  cxx14::vector<int> values;
  for (int i = 0; i < 8; ++i)
    values.push_back(8 - i);

  bool thrown = false;
  try
    {
      cxx14::sort(values.begin(), values.end(), throwing_less());
    }
  catch (const std::runtime_error &error)
    {
      thrown = true;
      EXPECT_STREQ("comparator failure", error.what());
    }
  EXPECT_TRUE(thrown);

  ASSERT_EQ(8u, values.size());
  int checksum = 0;
  for (std::size_t i = 0; i < values.size(); ++i)
    checksum += values[i];
  EXPECT_EQ(36, checksum); // 1..8 的和：元素一个不少
}
