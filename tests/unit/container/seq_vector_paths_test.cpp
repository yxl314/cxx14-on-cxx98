// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// container 序列容器半区：`vector` / `vector<bool>` 覆盖率缺口（异常回滚臂 +
// 决策点短臂）单元测试。
//
// 契约来源：docs/test-contract/container-sequences.md §1.2（行 15–52，A/B 类）的
// 异常保证与位实现承诺；只经公开聚合头调用公开接口，无平台/编译器分支，
// 纯 C++98 + gtest 1.8.1。抛出型元素、上限分配器均在文件内定义。
#include <gtest/gtest.h>

#include <cxx14/container/container.hpp>
#include <cxx14/move/move.hpp>

#include <cstddef>
#include <new>
#include <stdexcept>

#include "unit/container/seq_support_alloc.hpp"

namespace
{

// 拷贝构造预算耗尽即抛；alive 计数断言回滚不泄漏/不重复析构。
class PathThrower
{
public:
  static int& alive()
  {
    static int value = 0;
    return value;
  }
  static int& copies()
  {
    static int value = 0;
    return value;
  }
  static void reset(int copy_budget)
  {
    alive() = 0;
    copies() = copy_budget;
  }

  explicit PathThrower(int value_ = 0) : value(value_) { ++alive(); }

  PathThrower(const PathThrower& other) : value(other.value)
  {
    if (copies() <= 0)
      throw std::runtime_error("PathThrower: copy budget exhausted");
    --copies();
    ++alive();
  }

  PathThrower& operator=(const PathThrower& other)
  {
    value = other.value;
    return *this;
  }

  ~PathThrower() { --alive(); }

  int value;
};

// 定长实参构造预算耗尽即抛（emplace_back 扩容路径中「就地构造新元素」抛出）。
class PathCtorThrower
{
public:
  static int& alive()
  {
    static int value = 0;
    return value;
  }
  static int& budget()
  {
    static int value = 0;
    return value;
  }
  static void reset(int ctor_budget)
  {
    alive() = 0;
    budget() = ctor_budget;
  }

  explicit PathCtorThrower(int value_ = 0) : value(value_)
  {
    if (budget() <= 0)
      throw std::runtime_error("PathCtorThrower: budget exhausted");
    --budget();
    ++alive();
  }

  PathCtorThrower(const PathCtorThrower& other) : value(other.value) { ++alive(); }

  PathCtorThrower& operator=(const PathCtorThrower& other)
  {
    value = other.value;
    return *this;
  }

  ~PathCtorThrower() { --alive(); }

  int value;
};

typedef cxx14::vector<int> IntVector;
typedef cxx14::vector<PathThrower> ThrowerVector;
typedef cxx14::vector<bool> BoolVector;

} // namespace

// ---------------------------------------------------------------------------
// vector<bool>::_M_check_len 的 length_error 臂：max_size 被分配器压到 256 位，
// 恰好填满后 push_back 触发扩容长度检查（不做真实巨分配）。
// ---------------------------------------------------------------------------
TEST(SeqVectorPaths, VectorBoolCheckLenLengthError)
{
  typedef seq_support::TinyAlloc<bool> Alloc;
  typedef cxx14::vector<bool, Alloc> TinyBoolVector;

  // 用公开 max_size() 推导平台字宽，不硬编码字大小（位图容量恰为 max_size）。
  TinyBoolVector values;
  const std::size_t limit = values.max_size();
  EXPECT_TRUE(limit > 0);
  values.resize(limit);
  EXPECT_EQ(limit, values.size());
  EXPECT_THROW(values.push_back(true), std::length_error);

  TinyBoolVector short_values;
  short_values.resize(limit - 1);
  short_values.push_back(true); // 仍有 1 位余量：正常完成
  EXPECT_EQ(limit, short_values.size());
}

// ---------------------------------------------------------------------------
// _M_realloc_insert 的「搬移旧元素抛出」回滚臂（__new_finish==0）。
// ---------------------------------------------------------------------------
TEST(SeqVectorPaths, ReallocInsertMoveRollback)
{
  PathThrower::reset(1000000);
  {
    ThrowerVector values;
    values.reserve(static_cast<std::size_t>(4));
    for (int i = 0; i < 4; ++i)
      values.push_back(PathThrower(i));

    PathThrower probe(99);
    PathThrower::copies() = 1; // 新元素拷贝成功，搬移首个旧元素时抛出
    EXPECT_THROW(values.push_back(probe), std::runtime_error);
    EXPECT_EQ(static_cast<std::size_t>(4), values.size());
    EXPECT_EQ(0, values[0].value);
    EXPECT_EQ(3, values[3].value);
    PathThrower::copies() = 1000000;
  }
  EXPECT_EQ(0, PathThrower::alive());
}

// ---------------------------------------------------------------------------
// _M_fill_insert 的「搬移旧元素抛出」回滚臂（__new_finish==0）。
// ---------------------------------------------------------------------------
TEST(SeqVectorPaths, FillInsertMoveRollback)
{
  PathThrower::reset(1000000);
  {
    ThrowerVector values;
    values.reserve(static_cast<std::size_t>(2));
    values.push_back(PathThrower(1));
    values.push_back(PathThrower(2));

    PathThrower probe(7);
    // 先成功填 2 个新元素，随后搬移 position 之前的 1 个旧元素时抛出
    // （回滚臂要求 __new_finish 仍为空，故插入点必须在 begin() 之后）。
    PathThrower::copies() = 2;
    EXPECT_THROW(values.insert(values.begin() + 1, static_cast<std::size_t>(2), probe),
                 std::runtime_error);
    EXPECT_EQ(static_cast<std::size_t>(2), values.size());
    EXPECT_EQ(1, values[0].value);
    EXPECT_EQ(2, values[1].value);
    PathThrower::copies() = 1000000;
  }
  EXPECT_EQ(0, PathThrower::alive());
}

// ---------------------------------------------------------------------------
// emplace_back 扩容回滚的两个臂：首个旧元素搬移即抛（__new_finish==0）与搬移
// 部分后抛出（销毁已搬移区间）。
// ---------------------------------------------------------------------------
TEST(SeqVectorPaths, EmplaceBackReallocRollback)
{
  PathThrower::reset(1000000);
  {
    ThrowerVector first;
    first.reserve(static_cast<std::size_t>(2));
    first.push_back(PathThrower(1));
    first.push_back(PathThrower(2));
    PathThrower::copies() = 0;
    EXPECT_THROW(first.emplace_back(5), std::runtime_error);
    EXPECT_EQ(static_cast<std::size_t>(2), first.size());

    PathThrower::copies() = 1000000;
    ThrowerVector second;
    second.reserve(static_cast<std::size_t>(2));
    second.push_back(PathThrower(1));
    second.push_back(PathThrower(2));
    PathThrower::copies() = 1; // 搬移 1 个旧元素后抛出
    EXPECT_THROW(second.emplace_back(5), std::runtime_error);
    EXPECT_EQ(static_cast<std::size_t>(2), second.size());
    EXPECT_EQ(1, second[0].value);
    EXPECT_EQ(2, second[1].value);
    PathThrower::copies() = 1000000;
  }
  EXPECT_EQ(0, PathThrower::alive());
}

// ---------------------------------------------------------------------------
// 扩容路径中「就地构造新元素」抛出的回滚臂（__new_finish 非空 → 销毁空区间后释放）。
// ---------------------------------------------------------------------------
TEST(SeqVectorPaths, EmplaceBackCtorRollback)
{
  PathCtorThrower::reset(100000);
  {
    cxx14::vector<PathCtorThrower> values;
    values.reserve(static_cast<std::size_t>(2));
    values.push_back(PathCtorThrower(1));
    values.push_back(PathCtorThrower(2));

    PathCtorThrower::budget() = 0; // 新元素构造抛出
    EXPECT_THROW(values.emplace_back(5), std::runtime_error);
    EXPECT_EQ(static_cast<std::size_t>(2), values.size());
    EXPECT_EQ(1, values[0].value);
    EXPECT_EQ(2, values[1].value);
  }
  EXPECT_EQ(0, PathCtorThrower::alive());
}

// ---------------------------------------------------------------------------
// 原地（有富余容量）insert 与「不扩容的 fill-insert」路径：让 PathThrower 实例
// 的收尾块（gcov 行归属点）也被执行。
// ---------------------------------------------------------------------------
TEST(SeqVectorPaths, InPlaceInsertPaths)
{
  PathThrower::reset(1000000);
  {
    ThrowerVector values;
    values.reserve(static_cast<std::size_t>(8));
    values.push_back(PathThrower(1));
    values.push_back(PathThrower(3));

    // 有富余：_M_insert_aux 原地右移 + 赋值。
    ThrowerVector::iterator inserted = values.insert(values.begin() + 1, PathThrower(2));
    EXPECT_EQ(2, inserted->value);
    EXPECT_EQ(static_cast<std::size_t>(3), values.size());

    // 有富余：_M_fill_insert 的非扩容 else 分支（elems_after > n 与 <= n）。
    PathThrower probe(7);
    values.insert(values.begin() + 1, static_cast<std::size_t>(2), probe);
    EXPECT_EQ(static_cast<std::size_t>(5), values.size());
    EXPECT_EQ(7, values[1].value);
    values.insert(values.end(), static_cast<std::size_t>(2), probe);
    EXPECT_EQ(static_cast<std::size_t>(7), values.size());
    EXPECT_EQ(7, values[6].value);
  }
  EXPECT_EQ(0, PathThrower::alive());
}

// ---------------------------------------------------------------------------
// reserve 的强异常保证回滚臂：搬移到新存储时元素拷贝抛出，只释放新存储、
// 旧容器内容不变。
// ---------------------------------------------------------------------------
TEST(SeqVectorPaths, ReserveMoveRollback)
{
  PathThrower::reset(1000000);
  {
    ThrowerVector values;
    for (int i = 0; i < 3; ++i)
      values.push_back(PathThrower(i));

    PathThrower::copies() = 0;
    EXPECT_THROW(values.reserve(static_cast<std::size_t>(100)), std::runtime_error);
    EXPECT_EQ(static_cast<std::size_t>(3), values.size());
    EXPECT_EQ(0, values[0].value);
    EXPECT_EQ(1, values[1].value);
    EXPECT_EQ(2, values[2].value);
    PathThrower::copies() = 1000000;
  }
  EXPECT_EQ(0, PathThrower::alive());
}

// ---------------------------------------------------------------------------
// resize(size) / resize(size, value) 的等长/增长/收缩三条臂。
// ---------------------------------------------------------------------------
TEST(SeqVectorPaths, ResizeEqualGrowShrink)
{
  IntVector values(static_cast<std::size_t>(2), 1);
  values.resize(values.size(), 9); // 等长：增长/收缩两条均不进入
  EXPECT_EQ(static_cast<std::size_t>(2), values.size());
  EXPECT_EQ(1, values[0]);

  values.resize(static_cast<std::size_t>(5), 7); // 增长
  EXPECT_EQ(static_cast<std::size_t>(5), values.size());
  EXPECT_EQ(7, values[4]);

  values.resize(static_cast<std::size_t>(1), 7); // 收缩
  EXPECT_EQ(static_cast<std::size_t>(1), values.size());
  EXPECT_EQ(1, values[0]);
}

// ---------------------------------------------------------------------------
// vector 比较的 && 短路臂：长度不等时不逐元素比较。
// ---------------------------------------------------------------------------
TEST(SeqVectorPaths, EqualitySizeShortCircuit)
{
  IntVector shorter(2, 5);
  IntVector longer(3, 5);
  EXPECT_FALSE(shorter == longer);
  EXPECT_TRUE(shorter != longer);
  EXPECT_TRUE(shorter == IntVector(2, 5));
}

// ---------------------------------------------------------------------------
// vector<bool> 位迭代器 operator< 的「同字偏移」与「跨字」两臂。
// ---------------------------------------------------------------------------
TEST(SeqVectorPaths, VectorBoolIteratorLessArms)
{
  BoolVector values(static_cast<std::size_t>(300), false);
  BoolVector::iterator first = values.begin();

  EXPECT_TRUE(first < first + 5);      // 同字：offset 比较
  EXPECT_FALSE(first + 5 < first);     // 同字：offset 反向
  EXPECT_TRUE(first + 5 < first + 70); // 跨字：_M_p 比较
  EXPECT_FALSE(first + 70 < first + 5); // 跨字反向
  EXPECT_TRUE(first < values.end());
}

// ---------------------------------------------------------------------------
// vector<bool> 的位填充在跨字区间上的 true/false 两臂。
// ---------------------------------------------------------------------------
TEST(SeqVectorPaths, VectorBoolFillCrossWordArms)
{
  BoolVector values(static_cast<std::size_t>(300), false);
  values.insert(values.begin() + 5, static_cast<std::size_t>(100), true);
  EXPECT_EQ(static_cast<std::size_t>(400), values.size());
  EXPECT_FALSE(values[4]);
  EXPECT_TRUE(values[5]);
  EXPECT_TRUE(values[104]);
  EXPECT_FALSE(values[105]);

  BoolVector cleared(static_cast<std::size_t>(300), true);
  cleared.insert(cleared.begin() + 5, static_cast<std::size_t>(100), false);
  EXPECT_EQ(static_cast<std::size_t>(400), cleared.size());
  EXPECT_TRUE(cleared[4]);
  EXPECT_FALSE(cleared[5]);
  EXPECT_FALSE(cleared[104]);
  EXPECT_TRUE(cleared[105]);
}

// ---------------------------------------------------------------------------
// vector<bool>::resize 收缩臂与 erase 的尾元素/空区间臂。
// ---------------------------------------------------------------------------
TEST(SeqVectorPaths, VectorBoolResizeAndEraseArms)
{
  BoolVector values(static_cast<std::size_t>(10), true);
  values.resize(static_cast<std::size_t>(3));
  EXPECT_EQ(static_cast<std::size_t>(3), values.size());
  values.resize(static_cast<std::size_t>(6), false);
  EXPECT_EQ(static_cast<std::size_t>(6), values.size());
  EXPECT_TRUE(values[2]);
  EXPECT_FALSE(values[5]);
  values.resize(values.size()); // 等长：`<` 与 `>` 两条均不进入
  EXPECT_EQ(static_cast<std::size_t>(6), values.size());

  values.erase(values.end() - 1); // 尾元素：__position+1 == end()
  EXPECT_EQ(static_cast<std::size_t>(5), values.size());
  values.erase(values.begin() + 1, values.begin() + 1); // 空区间
  EXPECT_EQ(static_cast<std::size_t>(5), values.size());
}

// ---------------------------------------------------------------------------
// vector<bool> 空区间 insert（forward 迭代器）与「有富余时中间插入」的分支臂。
// ---------------------------------------------------------------------------
TEST(SeqVectorPaths, VectorBoolInsertArms)
{
  BoolVector values(static_cast<std::size_t>(10), false);
  const std::size_t before = values.size();
  values.insert(values.begin(), values.begin(), values.begin()); // 空区间
  EXPECT_EQ(before, values.size());

  values.insert(values.begin() + 3, true); // 有富余容量 + 非末尾位置
  EXPECT_EQ(static_cast<std::size_t>(11), values.size());
  EXPECT_TRUE(values[3]);

  values.insert(values.end(), true); // 有富余容量 + 末尾位置（第二操作数为真）
  EXPECT_EQ(static_cast<std::size_t>(12), values.size());
  EXPECT_TRUE(values[11]);

  BoolVector full(static_cast<std::size_t>(64), false); // 位图恰好填满一个字
  EXPECT_EQ(static_cast<std::size_t>(64), full.capacity());
  full.insert(full.end(), true); // 无富余容量 -> 走 _M_insert_aux 扩容
  EXPECT_EQ(static_cast<std::size_t>(65), full.size());
  EXPECT_TRUE(full[64]);
}

// ---------------------------------------------------------------------------
// vector<bool>::_M_fill_assign 的 n>size / n<=size × true 填充两臂，以及拷贝
// 赋值「源大于容量」臂。
// ---------------------------------------------------------------------------
TEST(SeqVectorPaths, VectorBoolFillAssignAndCopyAssignArms)
{
  BoolVector values(static_cast<std::size_t>(3), false);
  values.assign(static_cast<std::size_t>(200), true); // n > size，填充 ~0
  EXPECT_EQ(static_cast<std::size_t>(200), values.size());
  EXPECT_TRUE(values[0]);
  EXPECT_TRUE(values[199]);

  values.assign(static_cast<std::size_t>(2), true); // n <= size，填充 ~0
  EXPECT_EQ(static_cast<std::size_t>(2), values.size());
  EXPECT_TRUE(values[1]);

  values.assign(static_cast<std::size_t>(10), false); // n > size，填充 0 臂
  EXPECT_EQ(static_cast<std::size_t>(10), values.size());
  EXPECT_FALSE(values[9]);
  values.assign(static_cast<std::size_t>(2), false); // n <= size，填充 0 臂
  EXPECT_EQ(static_cast<std::size_t>(2), values.size());
  EXPECT_FALSE(values[1]);

  BoolVector target(static_cast<std::size_t>(3), false);
  BoolVector source(static_cast<std::size_t>(100), true);
  target = source; // 源 size > capacity：重新分配位图
  EXPECT_EQ(static_cast<std::size_t>(100), target.size());
  EXPECT_TRUE(target[99]);

  BoolVector roomy(static_cast<std::size_t>(100), false);
  BoolVector small(static_cast<std::size_t>(5), true);
  roomy = small; // 源 size <= capacity：不重新分配
  EXPECT_EQ(static_cast<std::size_t>(5), roomy.size());
  EXPECT_TRUE(roomy[4]);
}

// ---------------------------------------------------------------------------
// vector<bool> tag 移动赋值的自赋值守卫与「分配器相等」分支。
// ---------------------------------------------------------------------------
TEST(SeqVectorPaths, VectorBoolTagMoveAssignArms)
{
  BoolVector values(static_cast<std::size_t>(4), true);
  values[1] = false;
  values = cxx14::move(values); // 自移动守卫：不改内容
  EXPECT_EQ(static_cast<std::size_t>(4), values.size());
  EXPECT_TRUE(values[0]);
  EXPECT_FALSE(values[1]);

  // 非自身源：默认分配器分支完整执行（分配器相等 + 不等两种实例都跑到）。
  BoolVector other(static_cast<std::size_t>(2), false);
  other[0] = true;
  values = cxx14::move(other);
  EXPECT_EQ(static_cast<std::size_t>(2), values.size());
  EXPECT_TRUE(values[0]);
  EXPECT_FALSE(values[1]);
  EXPECT_TRUE(other.empty());

  typedef seq_support::IdAlloc<bool> Alloc;
  typedef cxx14::vector<bool, Alloc> IdBoolVector;
  seq_support::AllocStats::reset();
  {
    IdBoolVector source(Alloc(1));
    source.push_back(true);
    source.push_back(false);
    source.push_back(true);

    IdBoolVector target(Alloc(1));
    target = cxx14::move(source); // 分配器相等：O(1) 接管位图
    EXPECT_EQ(static_cast<std::size_t>(3), target.size());
    EXPECT_TRUE(target[0]);
    EXPECT_FALSE(target[1]);
    EXPECT_TRUE(source.empty());
  }
  EXPECT_TRUE(seq_support::AllocStats::balanced());

  // 分配器不等：复制位图到目标 allocator 的存储后清空源（另一条分支）。
  seq_support::AllocStats::reset();
  {
    IdBoolVector source(Alloc(1));
    source.push_back(true);
    source.push_back(false);
    IdBoolVector target(Alloc(2));
    target = cxx14::move(source);
    EXPECT_EQ(static_cast<std::size_t>(2), target.size());
    EXPECT_TRUE(target[0]);
    EXPECT_FALSE(target[1]);
    EXPECT_TRUE(source.empty());
    EXPECT_EQ(2, target.get_allocator().id());
  }
  EXPECT_TRUE(seq_support::AllocStats::balanced());
}
