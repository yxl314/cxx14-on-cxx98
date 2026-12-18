// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// algorithm 单元测试：1.1.3 属性轮 —— 算法/比较器/生成器的特殊成员与访问属性。
//
// 覆盖（docs/验证/1.1.3/algorithm.md）：
//   * 算法按值持有比较器/谓词/生成器：只要求 CopyConstructible，不要求
//     CopyAssignable / DefaultConstructible（引用成员、const 数据成员、
//     private operator= 的调用对象均可用）；
//   * 特殊成员语义：按值传入的原对象不被调用（for_each/find_if/count_if/
//     sort/merge/heap 等），返回的副本携带状态；
//   * 非 const operator() 的比较器可用（算法内部持非 const 副本调用）；
//   * 函数指针比较器；右值临时比较器；
//   * 内部临时缓冲区 `_Temporary_buffer` 的拷贝封印（private 未定义）由负向
//     探针锁定（C++98 测试面无法表达「必须编译失败」）。
//
// 否定形态（私有 operator()/私有拷贝构造/受保护拷贝构造/私有析构/explicit 拷贝
// 构造的拒绝）与 C++14 档 move-only 右值可调用体、`ref` 弱结果 B 边界由桌面 tmp
// 探针锁定（§6）。
//
// 只经公开聚合头；无平台/编译器分支；纯 C++98。
#include <gtest/gtest.h>

#include <cstddef>
#include <vector>

#include <cxx14/algorithm/algorithm.hpp>
#include <cxx14/container/container.hpp>

namespace
{

/* 引用成员：拷贝赋值被隐式删除，拷贝构造可用（C++14 算法只要求 CopyConstructible）。 */
struct reference_member_less
{
  int& calls;
  explicit reference_member_less(int& counter) : calls(counter) { }
  bool operator()(int lhs, int rhs) const
  {
    ++calls;
    return lhs < rhs;
  }
};

struct reference_member_pred
{
  int& calls;
  explicit reference_member_pred(int& counter) : calls(counter) { }
  bool operator()(int value) const
  {
    ++calls;
    return (value % 2) == 0;
  }
};

/* const 数据成员：拷贝赋值被隐式删除。 */
struct const_member_less
{
  const int tag;
  explicit const_member_less(int value) : tag(value) { }
  bool operator()(int lhs, int rhs) const { return lhs < rhs; }
};

/* 显式删除拷贝赋值：仍满足 CopyConstructible。 */
struct no_assign_less
{
  int key;
  no_assign_less() : key(0) { }
  no_assign_less(const no_assign_less&) { }
  bool operator()(int lhs, int rhs) const { return lhs < rhs; }

private:
  no_assign_less& operator=(const no_assign_less&);
};

struct no_assign_pred
{
  no_assign_pred() { }
  no_assign_pred(const no_assign_pred&) { }
  bool operator()(int value) const { return (value % 2) == 0; }

private:
  no_assign_pred& operator=(const no_assign_pred&);
};

/* 无默认构造（C++14 算法不要求比较器/谓词/生成器 DefaultConstructible）。 */
struct no_default_less
{
  int key;
  explicit no_default_less(int value) : key(value) { }
  bool operator()(int lhs, int rhs) const { return lhs < rhs; }
};

struct no_default_pred
{
  int mod;
  explicit no_default_pred(int value) : mod(value) { }
  bool operator()(int value) const { return (value % mod) == 0; }
};

struct no_default_generator
{
  int state;
  explicit no_default_generator(int start) : state(start) { }
  int operator()() { return state++; }
};

/* 非 const operator()：算法内部持有的是非 const 副本，调用合法。 */
struct mutable_less
{
  bool operator()(int lhs, int rhs) { return lhs < rhs; }
};

/* 状态可观察的可调用体：按值传入后原对象不应被调用。 */
struct counting_less
{
  int calls;
  counting_less() : calls(0) { }
  bool operator()(int lhs, int rhs)
  {
    ++calls;
    return lhs < rhs;
  }
};

struct counting_pred
{
  int calls;
  counting_pred() : calls(0) { }
  bool operator()(int value)
  {
    ++calls;
    return (value % 2) == 0;
  }
};

struct counting_generator
{
  int state;
  counting_generator() : state(0) { }
  int operator()() { return state++; }
};

bool less_function(int lhs, int rhs) { return lhs < rhs; }

cxx14::vector<int> make_values()
{
  const int source[6] = { 5, 1, 4, 2, 3, 0 };
  return cxx14::vector<int>(source, source + 6);
}

} // namespace

// CONTRACT: algorithm:55
TEST(AlgorithmSpecialMembers, ComparatorWithReferenceMember)
{
  cxx14::vector<int> values = make_values();
  int calls = 0;
  reference_member_less less(calls);
  cxx14::sort(values.begin(), values.end(), less);
  EXPECT_TRUE(cxx14::is_sorted(values.begin(), values.end()));
  EXPECT_GT(calls, 0);
  EXPECT_EQ(0, values[0]);
  EXPECT_EQ(5, values[5]);
}

// CONTRACT: algorithm:5
TEST(AlgorithmSpecialMembers, PredicateWithReferenceMember)
{
  cxx14::vector<int> values = make_values();
  int calls = 0;
  reference_member_pred even(calls);
  EXPECT_EQ(3, cxx14::count_if(values.begin(), values.end(), even));
  EXPECT_GT(calls, 0);
  EXPECT_EQ(values.begin() + 2,
            cxx14::find_if(values.begin(), values.end(), even));
}

// CONTRACT: algorithm:79
TEST(AlgorithmSpecialMembers, ComparatorWithConstMember)
{
  const int low = 1;
  const int high = 8;
  const cxx14::pair<const int&, const int&> result =
      (cxx14::minmax)(high, low, const_member_less(7));
  EXPECT_EQ(&low, &result.first);
  EXPECT_EQ(&high, &result.second);
}

// CONTRACT: algorithm:55
TEST(AlgorithmSpecialMembers, ComparatorWithDeletedCopyAssignment)
{
  cxx14::vector<int> values = make_values();
  no_assign_less less;
  cxx14::sort(values.begin(), values.end(), less);
  EXPECT_TRUE(cxx14::is_sorted(values.begin(), values.end()));

  /* 谓词 version：partition / for_each 只要求 CopyConstructible */
  no_assign_pred even;
  cxx14::partition(values.begin(), values.end(), even);
  EXPECT_TRUE(cxx14::is_partitioned(values.begin(), values.end(), even));
  cxx14::for_each(values.begin(), values.end(), no_assign_pred());
}

// CONTRACT: algorithm:11
// CONTRACT: algorithm:32
TEST(AlgorithmSpecialMembers, FunctorsWithoutDefaultConstructor)
{
  cxx14::vector<int> values = make_values();
  EXPECT_EQ(3, cxx14::count_if(values.begin(), values.end(),
                               no_default_pred(2)));
  cxx14::vector<int>::iterator minimum =
      cxx14::min_element(values.begin(), values.end(), no_default_less(0));
  EXPECT_EQ(values.begin() + 5, minimum);   /* 值 0 在末尾 */
  EXPECT_EQ(0, *minimum);

  /* 生成器无默认构造：按值传入实例即可 */
  cxx14::vector<int> generated(values.size(), 0);
  cxx14::generate(generated.begin(), generated.end(),
                  no_default_generator(7));
  EXPECT_EQ(7, generated[0]);
}

// CONTRACT: algorithm:4
TEST(AlgorithmSpecialMembers, FunctorStateIsolationByValue)
{
  cxx14::vector<int> values = make_values();

  /* 左值 functor 按值传入：原对象不被调用；返回的副本携带调用次数 */
  counting_less less;
  cxx14::sort(values.begin(), values.end(), less);
  EXPECT_EQ(0, less.calls);
  EXPECT_TRUE(cxx14::is_sorted(values.begin(), values.end()));

  counting_pred even;
  EXPECT_EQ(3, cxx14::count_if(values.begin(), values.end(), even));
  EXPECT_EQ(0, even.calls);

  /* for_each 返回副本：状态在返回值上可观察 */
  counting_pred for_each_result =
      cxx14::for_each(values.begin(), values.end(), counting_pred());
  EXPECT_EQ(6, for_each_result.calls);
}

// CONTRACT: algorithm:33
TEST(AlgorithmSpecialMembers, GeneratorStateIsolationByValue)
{
  cxx14::vector<int> values(4, 0);
  counting_generator generator;
  cxx14::generate(values.begin(), values.end(), generator);
  EXPECT_EQ(0, values[0]);
  EXPECT_EQ(3, values[3]);
  EXPECT_EQ(0, generator.state);       /* 生成器按值复制，原对象状态不变 */

  cxx14::generate_n(values.begin(), 4, counting_generator());
  EXPECT_EQ(0, values[0]);
  EXPECT_EQ(3, values[3]);
}

// CONTRACT: algorithm:55
TEST(AlgorithmSpecialMembers, MutableCallOperatorComparator)
{
  cxx14::vector<int> values = make_values();
  mutable_less less;
  cxx14::sort(values.begin(), values.end(), less);
  EXPECT_TRUE(cxx14::is_sorted(values.begin(), values.end()));
}

// CONTRACT: algorithm:55
TEST(AlgorithmSpecialMembers, FunctionPointerComparator)
{
  cxx14::vector<int> values = make_values();
  cxx14::sort(values.begin(), values.end(), less_function);
  EXPECT_TRUE(cxx14::is_sorted(values.begin(), values.end()));
  EXPECT_EQ(values.begin() + 1,
            cxx14::lower_bound(values.begin(), values.end(), 1, less_function));
}

// CONTRACT: algorithm:73
// CONTRACT: algorithm:75
TEST(AlgorithmSpecialMembers, HeapAlgorithmsCopyOnlyComparator)
{
  cxx14::vector<int> values = make_values();
  no_assign_less less;
  cxx14::make_heap(values.begin(), values.end(), less);
  EXPECT_TRUE(cxx14::is_heap(values.begin(), values.end(), less));
  cxx14::sort_heap(values.begin(), values.end(), less);
  EXPECT_TRUE(cxx14::is_sorted(values.begin(), values.end()));
}

// CONTRACT: algorithm:66
TEST(AlgorithmSpecialMembers, MergeAndSetAlgorithmsComparatorCopies)
{
  const int left_source[3] = { 1, 3, 5 };
  const int right_source[3] = { 2, 4, 6 };
  cxx14::vector<int> left(left_source, left_source + 3);
  cxx14::vector<int> right(right_source, right_source + 3);
  cxx14::vector<int> merged(6, 0);
  no_assign_less less;
  EXPECT_EQ(merged.end(),
            cxx14::merge(left.begin(), left.end(), right.begin(), right.end(),
                         merged.begin(), less));
  EXPECT_TRUE(cxx14::is_sorted(merged.begin(), merged.end()));

  cxx14::vector<int> union_out(6, 0);
  EXPECT_EQ(union_out.begin() + 6,
            cxx14::set_union(left.begin(), left.end(), right.begin(),
                             right.end(), union_out.begin(), less));
}
