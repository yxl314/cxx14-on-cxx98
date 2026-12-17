// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// container 序列容器半区：`vector` 单元测试（构造/赋值/访问/迭代器/容量）。
//
// 契约来源：docs/test-contract/container-sequences.md §1.2（行 15–35，A/B 类）。
// 只使用公开聚合头；无平台/编译器分支；纯 C++98 + gtest 1.8.1。
#include <gtest/gtest.h>

#include <cxx14/container/container.hpp>
#include <cxx14/move/move.hpp>
#include <cxx14/type_traits/type_traits.hpp>

#include <cstddef>
#include <stdexcept>

#include "unit/container/seq_support_alloc.hpp"
#include "unit/container/seq_support_types.hpp"

namespace
{
typedef cxx14::vector<int> IntVector;
typedef cxx14::vector<seq_support::Tracked> TrackedVector;
typedef cxx14::vector<seq_support::Multi> MultiVector;
} // namespace

// CONTRACT: container-sequences:15
// 类型别名齐全；iterator 可单向转换到 const_iterator（反向不可，负向冻结）。
TEST(SeqVector, TypeAliasesAndIteratorConversion)
{
  EXPECT_TRUE((cxx14::is_same<IntVector::value_type, int>::value));
  EXPECT_TRUE((cxx14::is_same<IntVector::reference, int&>::value));
  EXPECT_TRUE((cxx14::is_same<IntVector::const_reference, const int&>::value));
  EXPECT_TRUE((cxx14::is_same<IntVector::size_type, std::size_t>::value));
  EXPECT_TRUE((cxx14::is_same<IntVector::difference_type, std::ptrdiff_t>::value));
  EXPECT_TRUE((cxx14::is_same<IntVector::allocator_type,
                              cxx14::container::allocator<int> >::value));

  IntVector values;
  values.push_back(3);
  values.push_back(5);

  IntVector::iterator it = values.begin();
  IntVector::const_iterator cit = it; // iterator -> const_iterator 单向转换
  EXPECT_EQ(3, *cit);
  EXPECT_EQ(values.cbegin(), cit);
  EXPECT_TRUE(it == cit);
  EXPECT_EQ(2, static_cast<int>(values.end() - values.begin()));

  IntVector::reverse_iterator rit = values.rbegin();
  EXPECT_EQ(5, *rit);
  EXPECT_EQ(5, *values.crbegin());
}

// CONTRACT: container-sequences:16
// CONTRACT: container-sequences:17
// CONTRACT: container-sequences:19
// 默认构造为空且不分配；n / (n,v) / 拷贝 / 拷贝+alloc 构造。
TEST(SeqVector, Constructors)
{
  seq_support::AllocStats::reset();
  {
    cxx14::vector<int, seq_support::IdAlloc<int> > empty;
    EXPECT_TRUE(empty.empty());
    EXPECT_EQ(static_cast<std::size_t>(0), empty.size());
    EXPECT_EQ(static_cast<std::size_t>(0), empty.capacity());
    EXPECT_EQ(0L, seq_support::AllocStats::total_allocations());
  }
  EXPECT_TRUE(seq_support::AllocStats::balanced());

  {
    cxx14::vector<int, seq_support::IdAlloc<int> > allocated(
        seq_support::IdAlloc<int>(9));
    EXPECT_TRUE(allocated.empty());
    EXPECT_EQ(9, allocated.get_allocator().id());
  }

  IntVector defaulted(static_cast<std::size_t>(4));
  EXPECT_EQ(static_cast<std::size_t>(4), defaulted.size());
  for (std::size_t i = 0; i < defaulted.size(); ++i)
    EXPECT_EQ(0, defaulted[i]);

  IntVector filled(static_cast<std::size_t>(3), 7);
  EXPECT_EQ(static_cast<std::size_t>(3), filled.size());
  for (std::size_t i = 0; i < filled.size(); ++i)
    EXPECT_EQ(7, filled[i]);

  IntVector filled_alloc(static_cast<std::size_t>(2), 8,
                         IntVector::allocator_type());
  EXPECT_EQ(static_cast<std::size_t>(2), filled_alloc.size());
  EXPECT_EQ(8, filled_alloc[1]);

  IntVector copied(filled);
  EXPECT_EQ(filled.size(), copied.size());
  EXPECT_EQ(7, copied[2]);
  copied[0] = 70;
  EXPECT_EQ(7, filled[0]); // 深拷贝

  IntVector copied_alloc(filled, IntVector::allocator_type());
  EXPECT_EQ(filled.size(), copied_alloc.size());
  EXPECT_EQ(7, copied_alloc[0]);

  const int source[] = {1, 2, 3};
  IntVector range(source, source + 3);
  EXPECT_EQ(static_cast<std::size_t>(3), range.size());
  EXPECT_EQ(1, range[0]);
  EXPECT_EQ(3, range[2]);
}

// CONTRACT: container-sequences:18
// 区间构造：整数实参按 (n, v) 分派；指针区间走拷贝初始化；区间+alloc 形态。
TEST(SeqVector, RangeConstructorsAndIntegerDispatch)
{
  IntVector integer_dispatch(static_cast<std::size_t>(3), 9);
  EXPECT_EQ(static_cast<std::size_t>(3), integer_dispatch.size());
  EXPECT_EQ(9, integer_dispatch[0]);
  EXPECT_EQ(9, integer_dispatch[2]);

  const int source[] = {4, 5, 6, 7};
  IntVector from_pointer(source, source + 4);
  EXPECT_EQ(static_cast<std::size_t>(4), from_pointer.size());
  EXPECT_EQ(4, from_pointer[0]);
  EXPECT_EQ(7, from_pointer[3]);

  IntVector from_pointer_alloc(source, source + 2, IntVector::allocator_type());
  EXPECT_EQ(static_cast<std::size_t>(2), from_pointer_alloc.size());
  EXPECT_EQ(5, from_pointer_alloc[1]);

  IntVector empty_range(source, source);
  EXPECT_TRUE(empty_range.empty());
}

// CONTRACT: container-sequences:20
// tag 载体移动构造（无 alloc 形态）：O(1) 接管存储，源变空。
TEST(SeqVector, TagMoveConstructor)
{
  typedef cxx14::vector<int, seq_support::IdAlloc<int> > IdVector;
  seq_support::AllocStats::reset();
  {
    IdVector source(seq_support::IdAlloc<int>(3));
    source.push_back(1);
    source.push_back(2);
    source.push_back(3);

    const long allocations_before = seq_support::AllocStats::total_allocations();
    IdVector moved(cxx14::move(source));

    EXPECT_EQ(static_cast<std::size_t>(3), moved.size());
    EXPECT_EQ(1, moved[0]);
    EXPECT_EQ(2, moved[1]);
    EXPECT_EQ(3, moved[2]);
    EXPECT_TRUE(source.empty()); // 源变空
    EXPECT_EQ(allocations_before,
              seq_support::AllocStats::total_allocations()); // O(1)

    // 无 alloc 形态传播源 allocator（O(1) 接管的前提）。
    EXPECT_EQ(3, moved.get_allocator().id());
  }
  EXPECT_TRUE(seq_support::AllocStats::balanced());
}

// CONTRACT: container-sequences:21
// 析构：元素全部析构、存储释放（用生命周期计数与分配配平锁定）。
TEST(SeqVector, DestructorReleasesElementsAndStorage)
{
  seq_support::Tracked::reset();
  {
    TrackedVector values;
    values.push_back(seq_support::Tracked(1));
    values.push_back(seq_support::Tracked(2));
    values.push_back(seq_support::Tracked(3));
    EXPECT_EQ(3, seq_support::Tracked::alive());

    values.pop_back();
    EXPECT_EQ(2, seq_support::Tracked::alive());
  }
  EXPECT_EQ(0, seq_support::Tracked::alive());
}

// CONTRACT: container-sequences:22
// 拷贝赋值：自赋值安全；目标容量三路径（分配 / 缩小 / 就地扩容都可观察正确内容）。
TEST(SeqVector, CopyAssignment)
{
  IntVector assigned;
  IntVector large(static_cast<std::size_t>(10), 1);
  assigned = large; // 目标空 -> 分配路径
  EXPECT_EQ(large.size(), assigned.size());
  EXPECT_EQ(1, assigned[9]);

  IntVector small(static_cast<std::size_t>(2), 2);
  assigned = small; // 目标容量大 -> 就地路径
  EXPECT_EQ(static_cast<std::size_t>(2), assigned.size());
  EXPECT_EQ(2, assigned[0]);

  IntVector medium(static_cast<std::size_t>(5), 3);
  assigned = medium; // 目标容量不足 -> 重新分配
  EXPECT_EQ(medium.size(), assigned.size());
  EXPECT_EQ(3, assigned[4]);

  IntVector& self = assigned;
  assigned = self; // 自赋值
  EXPECT_EQ(static_cast<std::size_t>(5), assigned.size());
  EXPECT_EQ(3, assigned[0]);
  EXPECT_EQ(3, assigned[4]);

  seq_support::Tracked::reset();
  TrackedVector tracked;
  {
    TrackedVector source;
    source.push_back(seq_support::Tracked(4));
    source.push_back(seq_support::Tracked(5));
    tracked = source;
    EXPECT_EQ(4, seq_support::Tracked::alive()); // source 2 + tracked 2
  }
  EXPECT_EQ(2, seq_support::Tracked::alive());
  EXPECT_EQ(4, tracked[0].value);
  tracked.clear();
  EXPECT_EQ(0, seq_support::Tracked::alive());
}

// CONTRACT: container-sequences:23
// tag 载体移动赋值：自 tag 赋值安全；等 allocator O(1) 接管，源变空。
TEST(SeqVector, TagMoveAssignment)
{
  cxx14::vector<int, seq_support::IdAlloc<int> > target(
      seq_support::IdAlloc<int>(4));
  target.push_back(99);

  cxx14::vector<int, seq_support::IdAlloc<int> > source(
      seq_support::IdAlloc<int>(4));
  source.push_back(1);
  source.push_back(2);

  target = cxx14::move(source);
  EXPECT_EQ(static_cast<std::size_t>(2), target.size());
  EXPECT_EQ(1, target[0]);
  EXPECT_EQ(2, target[1]);
  EXPECT_TRUE(source.empty());
  EXPECT_EQ(4, target.get_allocator().id());

  // 自 tag 赋值：内容不变、无未定义行为。
  IntVector self_target;
  self_target.push_back(7);
  self_target.push_back(8);
  self_target = cxx14::move(self_target);
  EXPECT_EQ(static_cast<std::size_t>(2), self_target.size());
  EXPECT_EQ(7, self_target[0]);
  EXPECT_EQ(8, self_target[1]);
}

// CONTRACT: container-sequences:24
// assign(n, v)：n 三区间（>capacity / >size 且 <=capacity / <=size）。
TEST(SeqVector, AssignFill)
{
  IntVector values;
  values.assign(static_cast<std::size_t>(100), 1); // > capacity
  EXPECT_EQ(static_cast<std::size_t>(100), values.size());
  EXPECT_EQ(1, values[99]);

  const std::size_t capacity = values.capacity();
  values.assign(static_cast<std::size_t>(3), 2); // <= size
  EXPECT_EQ(static_cast<std::size_t>(3), values.size());
  EXPECT_EQ(2, values[0]);
  EXPECT_EQ(2, values[2]);
  EXPECT_EQ(capacity, values.capacity()); // 缩小不改容量

  values.assign(capacity, 3); // > size, <= capacity
  EXPECT_EQ(capacity, values.size());
  EXPECT_EQ(3, values[values.size() - 1]);
}

// CONTRACT: container-sequences:25
// assign(first, last)：区间替换；空区间清空；整数实参分派。
TEST(SeqVector, AssignRange)
{
  IntVector values;
  values.push_back(1);

  const int source[] = {4, 5, 6};
  values.assign(source, source + 3);
  EXPECT_EQ(static_cast<std::size_t>(3), values.size());
  EXPECT_EQ(4, values[0]);
  EXPECT_EQ(6, values[2]);

  values.assign(source, source); // 空区间清空
  EXPECT_TRUE(values.empty());

  values.assign(source, source + 2);
  IntVector other(values);
  values.assign(other.begin(), other.end()); // 容器迭代器区间
  EXPECT_EQ(static_cast<std::size_t>(2), values.size());
  EXPECT_EQ(5, values[1]);
}

// CONTRACT: container-sequences:26
// get_allocator() 返回构造用分配器。
TEST(SeqVector, GetAllocator)
{
  IntVector default_allocated;
  EXPECT_TRUE(default_allocated.get_allocator() ==
              IntVector::allocator_type());

  cxx14::vector<int, seq_support::IdAlloc<int> > stateful(
      seq_support::IdAlloc<int>(42));
  EXPECT_EQ(42, stateful.get_allocator().id());

  cxx14::vector<int, seq_support::IdAlloc<int> > filled_alloc(
      static_cast<std::size_t>(2), 5, seq_support::IdAlloc<int>(17));
  EXPECT_EQ(17, filled_alloc.get_allocator().id());
  EXPECT_EQ(2u, filled_alloc.size());
}

// CONTRACT: container-sequences:27
// CONTRACT: container-sequences:28
// CONTRACT: container-sequences:29
// at 越界抛 out_of_range；operator[] 不检查；front/back 首尾引用（const 两套）。
TEST(SeqVector, ElementAccess)
{
  IntVector values;
  values.push_back(10);
  values.push_back(20);
  values.push_back(30);

  EXPECT_EQ(10, values.at(0));
  EXPECT_EQ(30, values.at(2));
  values.at(1) = 21;
  EXPECT_EQ(21, values[1]);

  values[0] = 11;
  EXPECT_EQ(11, values[0]);

  EXPECT_EQ(11, values.front());
  EXPECT_EQ(30, values.back());
  values.front() = 12;
  values.back() = 31;
  EXPECT_EQ(12, values[0]);
  EXPECT_EQ(31, values[2]);

  const IntVector& const_values = values;
  EXPECT_EQ(12, const_values.at(0));
  EXPECT_EQ(12, const_values[0]);
  EXPECT_EQ(12, const_values.front());
  EXPECT_EQ(31, const_values.back());

  EXPECT_THROW(values.at(3), std::out_of_range);
  EXPECT_THROW(const_values.at(3), std::out_of_range);
}

// CONTRACT: container-sequences:30
// data()：非空容器返回连续存储首地址，&front() == data()；const 两版。
TEST(SeqVector, DataIsContiguousStorage)
{
  IntVector values;
  values.push_back(1);
  values.push_back(2);
  values.push_back(3);

  int* raw = values.data();
  EXPECT_EQ(raw, &values.front());
  EXPECT_EQ(raw + 1, &values[1]);
  EXPECT_EQ(raw + 2, &values[2]);
  EXPECT_EQ(3, raw[2]);

  const IntVector& const_values = values;
  const int* const_raw = const_values.data();
  EXPECT_EQ(const_raw, &const_values.front());
  EXPECT_EQ(3, const_raw[2]);

  values.push_back(4);
  EXPECT_EQ(values.data(), &values.front());
}

// CONTRACT: container-sequences:31
// 8 个迭代器入口：begin/end/cbegin/cend/rbegin/rend/crbegin/crend（随机访问）。
TEST(SeqVector, Iterators)
{
  IntVector values;
  for (int i = 1; i <= 4; ++i)
    values.push_back(i);

  EXPECT_EQ(1, *values.begin());
  EXPECT_EQ(4, *(values.end() - 1));
  EXPECT_EQ(4, static_cast<int>(values.end() - values.begin()));
  EXPECT_EQ(3, *(values.begin() + 2));

  EXPECT_EQ(values.begin(), values.cbegin());
  EXPECT_EQ(values.end(), values.cend());
  EXPECT_EQ(1, *values.cbegin());

  EXPECT_EQ(4, *values.rbegin());
  EXPECT_EQ(1, *(values.rend() - 1));
  EXPECT_EQ(values.rbegin(), values.crbegin());
  EXPECT_EQ(values.rend(), values.crend());
  EXPECT_EQ(4, static_cast<int>(values.rend() - values.rbegin()));

  const IntVector& const_values = values;
  EXPECT_EQ(1, *const_values.begin());
  EXPECT_EQ(4, *(const_values.end() - 1));
  EXPECT_EQ(4, *const_values.rbegin());
  EXPECT_EQ(1, *(const_values.rend() - 1));

  int sum = 0;
  for (IntVector::const_iterator it = values.cbegin(); it != values.cend(); ++it)
    sum += *it;
  EXPECT_EQ(10, sum);
}

// CONTRACT: container-sequences:32
// size()/max_size()/capacity()/empty() 容量查询。
TEST(SeqVector, CapacityQueries)
{
  IntVector values;
  EXPECT_TRUE(values.empty());
  EXPECT_EQ(static_cast<std::size_t>(0), values.size());
  EXPECT_EQ(static_cast<std::size_t>(0), values.capacity());
  EXPECT_TRUE(values.max_size() > 0);
  EXPECT_TRUE(values.max_size() >= values.capacity());

  values.push_back(1);
  EXPECT_FALSE(values.empty());
  EXPECT_EQ(static_cast<std::size_t>(1), values.size());
  EXPECT_TRUE(values.capacity() >= values.size());
  EXPECT_TRUE(values.max_size() >= values.size());

  values.push_back(2);
  values.push_back(3);
  EXPECT_EQ(static_cast<std::size_t>(3), values.size());
  EXPECT_TRUE(values.capacity() >= values.size());
  EXPECT_EQ(values.size(), values.end() - values.begin());
}

// CONTRACT: container-sequences:33
// reserve：预分配（容量 >= n、内容不变）；不缩小；n > max_size 抛 length_error。
TEST(SeqVector, ReserveAndLengthError)
{
  IntVector values;
  values.push_back(1);
  values.push_back(2);

  values.reserve(static_cast<std::size_t>(64));
  EXPECT_TRUE(values.capacity() >= 64);
  EXPECT_EQ(static_cast<std::size_t>(2), values.size());
  EXPECT_EQ(1, values[0]);
  EXPECT_EQ(2, values[1]);

  const std::size_t capacity = values.capacity();
  values.reserve(static_cast<std::size_t>(2)); // 不缩小
  EXPECT_EQ(capacity, values.capacity());
  values.reserve(static_cast<std::size_t>(0));
  EXPECT_EQ(static_cast<std::size_t>(2), values.size());

  cxx14::vector<int, seq_support::TinyAlloc<int> > tiny;
  EXPECT_THROW(tiny.reserve(static_cast<std::size_t>(5)), std::length_error);
  EXPECT_TRUE(tiny.empty());
  tiny.reserve(static_cast<std::size_t>(4)); // 上界内可用
  EXPECT_TRUE(tiny.capacity() >= 4);
}

// CONTRACT: container-sequences:34
// shrink_to_fit：非绑定请求；内容保持、容量不缩小到低于 size；空容器安全。
TEST(SeqVector, ShrinkToFit)
{
  IntVector values;
  values.reserve(static_cast<std::size_t>(128));
  values.push_back(1);
  values.push_back(2);
  values.push_back(3);

  values.shrink_to_fit();
  EXPECT_TRUE(values.capacity() >= values.size());
  EXPECT_EQ(static_cast<std::size_t>(3), values.size());
  EXPECT_EQ(1, values[0]);
  EXPECT_EQ(3, values[2]);

  IntVector empty;
  empty.reserve(static_cast<std::size_t>(32));
  empty.shrink_to_fit();
  EXPECT_TRUE(empty.empty());
  EXPECT_TRUE(empty.capacity() >= empty.size());

  IntVector already_exact(static_cast<std::size_t>(2), 5);
  already_exact.shrink_to_fit();
  EXPECT_EQ(static_cast<std::size_t>(2), already_exact.size());
  EXPECT_EQ(5, already_exact[1]);
}

// CONTRACT: container-sequences:35
// clear()：析构全部元素、size 归零、容量不变。
TEST(SeqVector, Clear)
{
  seq_support::Tracked::reset();
  TrackedVector values;
  values.push_back(seq_support::Tracked(1));
  values.push_back(seq_support::Tracked(2));
  const std::size_t capacity = values.capacity();

  values.clear();
  EXPECT_TRUE(values.empty());
  EXPECT_EQ(static_cast<std::size_t>(0), values.size());
  EXPECT_EQ(capacity, values.capacity());
  EXPECT_EQ(0, seq_support::Tracked::alive());

  values.clear(); // 空容器再 clear
  EXPECT_TRUE(values.empty());
  EXPECT_EQ(0, seq_support::Tracked::alive());
}

// ===========================================================================
// 覆盖率补充：迭代器复合算术 / 异常回滚 / 决策点分支（行 36–47 的边界路径）。
// ===========================================================================

TEST(SeqVectorCoverage, IteratorCompoundAssignmentAndArithmetic)
{
  IntVector values;
  for (int i = 0; i < 5; ++i)
    values.push_back(i);

  IntVector::iterator it = values.begin();
  it += 2;
  EXPECT_EQ(2, *it);
  it -= 1;
  EXPECT_EQ(1, *it);
  EXPECT_EQ(3, *(it + 2));
  EXPECT_EQ(4, it[3]);
  EXPECT_EQ(4, static_cast<int>(values.end() - it));
  EXPECT_EQ(0, *values.begin());
}

namespace
{
template <typename Container, typename Iterator>
void construct_from_range(Iterator first, Iterator last)
{
  Container values(first, last);
  (void)values;
}
} // namespace

TEST(SeqVectorCoverage, RangeConstructorExceptionRollback)
{
  seq_support::Thrower::reset(1000, 1000);
  seq_support::Thrower source[4];
  seq_support::Thrower::reset(1, 1000); // 允许 1 次拷贝后抛出
  EXPECT_THROW((construct_from_range<
                   cxx14::vector<seq_support::Thrower>,
                   seq_support::Thrower*>(source, source + 4)),
               std::runtime_error);
  seq_support::Thrower::reset(1000, 1000);
}

TEST(SeqVectorCoverage, AllocatorTagMoveConstructorRollback)
{
  typedef seq_support::IdAlloc<seq_support::Thrower> Alloc;
  typedef cxx14::vector<seq_support::Thrower, Alloc> ThrowerVector;
  seq_support::AllocStats::reset();
  {
    seq_support::Thrower::reset(1000, 1000);
    ThrowerVector source(Alloc(1));
    source.push_back(seq_support::Thrower(1));
    source.push_back(seq_support::Thrower(2));
    seq_support::Thrower::reset(0, 0); // 搬移拷贝全部抛出
    EXPECT_THROW(ThrowerVector moved(cxx14::move(source), Alloc(2)),
                 std::runtime_error);
  }
  seq_support::Thrower::reset(1000, 1000);
  EXPECT_TRUE(seq_support::AllocStats::balanced());
}

TEST(SeqVectorCoverage, ResizeWithValueShrink)
{
  IntVector values;
  for (int i = 1; i <= 5; ++i)
    values.push_back(i);

  values.resize(static_cast<std::size_t>(2), 99);
  EXPECT_EQ(static_cast<std::size_t>(2), values.size());
  EXPECT_EQ(1, values[0]);
  EXPECT_EQ(2, values[1]);
}

TEST(SeqVectorCoverage, AssignRangeAllocationRollback)
{
  seq_support::Thrower::reset(1000, 1000);
  cxx14::vector<seq_support::Thrower> values;
  values.push_back(seq_support::Thrower(1));
  values.push_back(seq_support::Thrower(2));
  seq_support::Thrower source[3];
  seq_support::Thrower::reset(0, 0);
  EXPECT_THROW(values.assign(source, source + 3), std::runtime_error);
  EXPECT_EQ(static_cast<std::size_t>(2), values.size()); // 拷贝构造抛出 -> 无效果
  seq_support::Thrower::reset(1000, 1000);
}

TEST(SeqVectorCoverage, CheckLenThrowsLengthError)
{
  cxx14::vector<int, seq_support::TinyAlloc<int> > values;
  values.resize(static_cast<std::size_t>(4), 7);
  EXPECT_EQ(static_cast<std::size_t>(4), values.size());
  EXPECT_THROW(values.push_back(5), std::length_error);
  EXPECT_EQ(static_cast<std::size_t>(4), values.size());
  EXPECT_THROW(values.resize(static_cast<std::size_t>(5)), std::length_error);
  EXPECT_THROW(values.insert(values.begin(), static_cast<std::size_t>(2), 9),
               std::length_error);
  EXPECT_THROW(values.insert(values.begin(), 5, 9), std::length_error);
}

TEST(SeqVectorCoverage, EmplaceBackFastAndAuxArities)
{
  MultiVector fast;
  fast.reserve(static_cast<std::size_t>(32));
  fast.emplace_back(); // 0 元快路径
  fast.emplace_back(1);
  fast.emplace_back(1, 2, 3);
  fast.emplace_back(1, 2, 3, 4, 5);
  fast.emplace_back(1, 2, 3, 4, 5, 6, 7, 8);
  EXPECT_EQ(static_cast<std::size_t>(5), fast.size());
  EXPECT_EQ(8, fast.back().argc);

  // 精确容量边界上的 aux 路径：3/5/6/7 元。
  MultiVector aux3;
  aux3.reserve(1);
  aux3.emplace_back();
  aux3.emplace_back(1, 2, 3);
  EXPECT_EQ(3, aux3.back().argc);

  MultiVector aux5;
  aux5.reserve(2);
  aux5.emplace_back();
  aux5.emplace_back();
  aux5.emplace_back(1, 2, 3, 4, 5);
  EXPECT_EQ(5, aux5.back().argc);

  MultiVector aux6;
  aux6.reserve(4);
  for (int i = 0; i < 4; ++i)
    aux6.emplace_back();
  aux6.emplace_back(1, 2, 3, 4, 5, 6);
  EXPECT_EQ(6, aux6.back().argc);

  MultiVector aux7;
  aux7.reserve(8);
  for (int i = 0; i < 8; ++i)
    aux7.emplace_back();
  aux7.emplace_back(1, 2, 3, 4, 5, 6, 7);
  EXPECT_EQ(7, aux7.back().argc);

  // 无容量时的 1/4 元 aux 路径。
  MultiVector aux1;
  aux1.reserve(1);
  aux1.emplace_back();
  aux1.emplace_back(1);
  EXPECT_EQ(1, aux1.back().argc);

  MultiVector aux4;
  aux4.reserve(2);
  aux4.emplace_back();
  aux4.emplace_back();
  aux4.emplace_back(1, 2, 3, 4);
  EXPECT_EQ(4, aux4.back().argc);
}

TEST(SeqVectorCoverage, EmplaceMiddleArities)
{
  MultiVector values(static_cast<std::size_t>(3));
  values.reserve(static_cast<std::size_t>(64)); // 有富余容量：不搬家路径
  values.emplace(values.begin() + 1);
  values.emplace(values.begin() + 1, 1);
  values.emplace(values.begin() + 1, 1, 2);
  values.emplace(values.begin() + 1, 1, 2, 3);
  values.emplace(values.begin() + 1, 1, 2, 3, 4);
  values.emplace(values.begin() + 1, 1, 2, 3, 4, 5);
  values.emplace(values.begin() + 1, 1, 2, 3, 4, 5, 6);
  values.emplace(values.begin() + 1, 1, 2, 3, 4, 5, 6, 7);
  values.emplace(values.begin() + 1, 1, 2, 3, 4, 5, 6, 7, 8);
  EXPECT_EQ(static_cast<std::size_t>(12), values.size());
  EXPECT_EQ(8, values[1].argc);

  // 无富余容量：搬家路径。
  MultiVector reallocating(static_cast<std::size_t>(3));
  reallocating.emplace(reallocating.begin() + 1, 1, 2);
  reallocating.emplace(reallocating.begin() + 1, 1, 2, 3);
  EXPECT_EQ(static_cast<std::size_t>(5), reallocating.size());
}

TEST(SeqVectorCoverage, InsertHeadroomDecisionPaths)
{
  IntVector values;
  values.reserve(static_cast<std::size_t>(32));
  for (int i = 1; i <= 5; ++i)
    values.push_back(i);

  const cxx14::vector<int>::size_type before = values.size();
  values.insert(values.begin() + 2, 9); // 单元素，有富余容量
  EXPECT_EQ(before + 1, values.size());
  EXPECT_EQ(9, values[2]);

  values.insert(values.begin() + 1, 2, 8); // fill：elems_after > n
  EXPECT_EQ(8, values[1]);
  EXPECT_EQ(8, values[2]);

  values.insert(values.begin() + 4, 4, 7); // fill：elems_after <= n
  EXPECT_EQ(7, values[4]);

  const int extra[] = {11, 12, 13};
  values.insert(values.begin() + 1, extra, extra + 2); // range：elems_after > n
  EXPECT_EQ(11, values[1]);
  values.insert(values.begin() + 5, extra, extra + 3); // range：elems_after <= n
  EXPECT_EQ(12, values[6]); // 插入区间内容正确
  EXPECT_TRUE(values.size() >= 12);
}

TEST(SeqVectorCoverage, InsertReallocationExceptionRollback)
{
  typedef cxx14::vector<seq_support::Thrower> ThrowerVector;
  seq_support::Thrower::reset(1000, 1000);
  ThrowerVector values;
  values.reserve(1);
  values.push_back(seq_support::Thrower(1));
  values.push_back(seq_support::Thrower(2)); // 扩容到 2
  const seq_support::Thrower probe(9);

  seq_support::Thrower::reset(0, 1000);
  EXPECT_THROW(values.insert(values.begin() + 1, probe), std::runtime_error);
  EXPECT_EQ(static_cast<std::size_t>(2), values.size());
  EXPECT_EQ(1, values[0].value);
  EXPECT_EQ(2, values[1].value);

  seq_support::Thrower::reset(0, 1000);
  EXPECT_THROW(values.insert(values.begin() + 1, static_cast<std::size_t>(3),
                             probe),
               std::runtime_error);
  EXPECT_EQ(static_cast<std::size_t>(2), values.size());

  seq_support::Thrower source[2];
  seq_support::Thrower::reset(0, 1000);
  EXPECT_THROW(values.insert(values.begin() + 1, source, source + 2),
               std::runtime_error);
  EXPECT_EQ(static_cast<std::size_t>(2), values.size());

  seq_support::Thrower::reset(0, 1000);
  EXPECT_THROW(values.emplace(values.begin() + 1, probe), std::runtime_error);
  EXPECT_EQ(static_cast<std::size_t>(2), values.size());
  seq_support::Thrower::reset(1000, 1000);
}

TEST(SeqVectorCoverage, ResizeDefaultAppendRollback)
{
  typedef cxx14::vector<seq_support::DefaultThrower> DefaultThrowerVector2;
  seq_support::DefaultThrower::reset(1);
  DefaultThrowerVector2 values;
  values.reserve(static_cast<std::size_t>(8));
  values.push_back(seq_support::DefaultThrower());
  seq_support::DefaultThrower::reset(0);
  EXPECT_THROW(values.resize(static_cast<std::size_t>(4)), std::runtime_error);
  EXPECT_EQ(static_cast<std::size_t>(1), values.size());
}

TEST(SeqVectorCoverage, ShrinkToFitCopyExceptionKeepsContainer)
{
  typedef cxx14::vector<seq_support::Thrower> ThrowerVector;
  seq_support::Thrower::reset(1000, 1000);
  ThrowerVector values;
  values.reserve(static_cast<std::size_t>(16));
  values.push_back(seq_support::Thrower(1));
  values.push_back(seq_support::Thrower(2));
  values.push_back(seq_support::Thrower(3));
  const std::size_t size_before = values.size();
  const std::size_t capacity_before = values.capacity();

  seq_support::Thrower::reset(0, 1000);
  values.shrink_to_fit(); // 拷贝搬移抛出 -> catch 返回 false，容器不变
  EXPECT_EQ(size_before, values.size());
  EXPECT_EQ(capacity_before, values.capacity());
  EXPECT_EQ(1, values[0].value);
  seq_support::Thrower::reset(1000, 1000);
}

// ===========================================================================
// 覆盖率补充（第二轮）：快路径 2/4 元、headroom resize、近尾 fill/range 插入。
// ===========================================================================

TEST(SeqVectorCoverage2, EmplaceBackFastArities)
{
  MultiVector values;
  values.reserve(static_cast<std::size_t>(16));
  values.emplace_back(1, 2); // 2 元快路径
  EXPECT_EQ(2, values.back().argc);
  values.emplace_back(1, 2, 3, 4); // 4 元快路径
  EXPECT_EQ(4, values.back().argc);
  values.emplace_back(1, 2, 3, 4, 5, 6, 7, 8);
  EXPECT_EQ(8, values.back().argc);

  MultiVector aux_two;
  aux_two.reserve(static_cast<std::size_t>(1));
  aux_two.emplace_back();
  aux_two.emplace_back(1, 2);
  EXPECT_EQ(2, aux_two.back().argc);
}

TEST(SeqVectorCoverage2, ResizeHeadroomDefaultAppend)
{
  IntVector values;
  values.reserve(static_cast<std::size_t>(8));
  values.push_back(1);
  values.resize(static_cast<std::size_t>(4)); // 有富余容量：就地默认构造
  EXPECT_EQ(static_cast<std::size_t>(4), values.size());
  EXPECT_EQ(1, values[0]);
  EXPECT_EQ(0, values[3]);
}

TEST(SeqVectorCoverage2, FillInsertNearEndWithHeadroom)
{
  IntVector values;
  values.reserve(static_cast<std::size_t>(32));
  for (int i = 0; i < 10; ++i)
    values.push_back(i);

  values.insert(values.begin() + 8, static_cast<std::size_t>(5), 7); // 尾侧
  EXPECT_EQ(7, values[8]);
  values.insert(values.end() - 1, static_cast<std::size_t>(4), 6); // 更靠尾
  EXPECT_EQ(6, *(values.end() - 2));
}

TEST(SeqVectorCoverage2, RangeInsertNearEndWithHeadroom)
{
  IntVector values;
  values.reserve(static_cast<std::size_t>(32));
  for (int i = 0; i < 10; ++i)
    values.push_back(i);

  const int extra[] = {11, 12, 13, 14};
  values.insert(values.begin() + 8, extra, extra + 4); // elems_after <= n
  EXPECT_EQ(11, values[8]);
  values.insert(values.begin() + 7, extra, extra + 2); // elems_after > n
  EXPECT_EQ(11, values[7]);
}

TEST(SeqVectorCoverage2, ResizeReallocationDefaultThrowAfterPartial)
{
  typedef cxx14::vector<seq_support::DefaultThrower> DefaultThrowerVector;
  seq_support::DefaultThrower::reset(1);
  DefaultThrowerVector values;
  values.push_back(seq_support::DefaultThrower()); // 消耗默认构造预算
  seq_support::DefaultThrower::reset(2); // 有 2 个新元素构造成功，第 3 个抛出
  EXPECT_THROW(values.resize(static_cast<std::size_t>(6)), std::runtime_error);
  EXPECT_EQ(static_cast<std::size_t>(1), values.size());
}

TEST(SeqVectorCoverage2, EmplaceMiddleReallocThrow)
{
  typedef cxx14::vector<seq_support::Thrower> ThrowerVector;
  seq_support::Thrower::reset(1000, 1000);
  ThrowerVector values;
  values.reserve(static_cast<std::size_t>(1));
  values.push_back(seq_support::Thrower(1));
  const seq_support::Thrower probe(2);

  seq_support::Thrower::reset(1, 1000); // 旧元素搬移拷贝成功，探针构造抛出
  EXPECT_THROW(values.emplace(values.begin(), probe), std::runtime_error);
  EXPECT_EQ(static_cast<std::size_t>(1), values.size());
  seq_support::Thrower::reset(1000, 1000);
}

TEST(SeqVectorCoverage2, FillInsertReallocThrowAfterSomeCopies)
{
  typedef cxx14::vector<seq_support::Thrower> ThrowerVector;
  seq_support::Thrower::reset(1000, 1000);
  ThrowerVector values;
  values.reserve(static_cast<std::size_t>(1));
  values.push_back(seq_support::Thrower(1));
  const seq_support::Thrower probe(2);

  seq_support::Thrower::reset(1, 1000); // 搬移旧元素成功，fill 拷贝抛出
  EXPECT_THROW(values.insert(values.begin(), static_cast<std::size_t>(3), probe),
               std::runtime_error);
  EXPECT_EQ(static_cast<std::size_t>(1), values.size());
  seq_support::Thrower::reset(1000, 1000);
}
