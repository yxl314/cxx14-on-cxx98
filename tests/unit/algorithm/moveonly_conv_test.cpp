// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <cxx14/algorithm/algorithm.hpp>
#include <cxx14/container/container.hpp>
#include <cxx14/functional/functional.hpp>
#include <cxx14/move/move.hpp>
#include <cxx14/smart_ptr/smart_ptr.hpp>

#include <gtest/gtest.h>

#include <cstddef>

namespace
{

typedef cxx14::unique_ptr<int> owned_int;

struct deref_less
{
  bool operator()(const owned_int& lhs, const owned_int& rhs) const
  { return *lhs < *rhs; }
};

struct deref_equal
{
  bool operator()(const owned_int& lhs, const owned_int& rhs) const
  { return *lhs == *rhs; }
};

struct deref_even
{
  bool operator()(const owned_int& value) const
  { return (*value % 2) == 0; }
};

struct deref_is_four
{
  bool operator()(const owned_int& value) const
  { return *value == 4; }
};

class tag_generator
{
public:
  int state;
  tag_generator() : state(0) { }
  tag_generator(const cxx14::tag<tag_generator>& other)
    : state(other.get().state)
  { other.get().state = -1; }
  tag_generator& operator=(const cxx14::tag<tag_generator>& other)
  {
    state = other.get().state;
    other.get().state = -1;
    return *this;
  }
  int operator()() { return state++; }

private:
  tag_generator(const tag_generator&);
  tag_generator& operator=(const tag_generator&);
};

struct copy_generator
{
  int state;
  copy_generator() : state(0) { }
  int operator()() { return state++; }
};

class tag_functor
{
public:
  int calls;
  tag_functor() : calls(0) { }
  tag_functor(const cxx14::tag<tag_functor>& other)
    : calls(other.get().calls)
  { other.get().calls = -1; }
  void operator()(int) { ++calls; }

private:
  tag_functor(const tag_functor&);
  tag_functor& operator=(const tag_functor&);
};

struct ptr_generator
{
  int next;
  ptr_generator() : next(0) { }
  cxx14::rvalue<owned_int> operator()()
  {
    owned_int p;
    p.reset(new int(100 + next));
    ++next;
    return cxx14::make_rvalue(new owned_int(cxx14::move(p)));
  }
};

struct scale_ptr
{
  cxx14::rvalue<owned_int> operator()(const owned_int& p) const
  {
    owned_int q;
    q.reset(new int(*p * 10));
    return cxx14::make_rvalue(new owned_int(cxx14::move(q)));
  }
};

struct bool_proxy
{
  bool value;
  operator bool() const { return value; }
};

struct proxy_pred
{
  bool_proxy operator()(int value) const
  {
    bool_proxy p;
    p.value = (value % 2 == 0);
    return p;
  }
};

struct int_pred_functor
{
  int operator()(int value) const { return (value % 2) == 0; }
};

struct ptr_pred_functor
{
  const void* operator()(int value) const
  { return (value % 2 == 0) ? reinterpret_cast<const void*>(1) : 0; }
};

struct int_less
{
  int operator()(int lhs, int rhs) const { return lhs < rhs; }
};

typedef bool (*less_fn_t)(int, int);
bool less_impl(int lhs, int rhs) { return lhs < rhs; }

struct convert_to_fnptr_less
{
  operator less_fn_t() const { return &less_impl; }
};

int visited;
void visit_fn(int) { ++visited; }
int gen_fn() { return ++visited; }

}

TEST(AlgorithmMoveOnly, MoveOnlyElementsThroughAlgorithms)
{
  owned_int a[6];
  const int values[6] = { 5, 1, 4, 2, 3, 0 };
  for (int i = 0; i < 6; ++i) a[i].reset(new int(values[i]));

  cxx14::sort(a, a + 6, deref_less());
  EXPECT_EQ(0, *a[0]);
  EXPECT_EQ(5, *a[5]);
  EXPECT_TRUE(cxx14::is_sorted(a, a + 6, deref_less()));

  cxx14::stable_sort(a, a + 6, deref_less());
  EXPECT_EQ(5, *a[5]);

  cxx14::partial_sort(a, a + 3, a + 6, deref_less());
  EXPECT_EQ(0, *a[0]);
  EXPECT_EQ(2, *a[2]);

  cxx14::nth_element(a, a + 3, a + 6, deref_less());
  EXPECT_EQ(3, *a[3]);

  cxx14::make_heap(a, a + 6, deref_less());
  EXPECT_TRUE(cxx14::is_heap(a, a + 6, deref_less()));
  cxx14::sort_heap(a, a + 6, deref_less());
  EXPECT_TRUE(cxx14::is_sorted(a, a + 6, deref_less()));

  owned_int b[5];
  for (int i = 0; i < 5; ++i) b[i].reset(new int(i / 2));
  owned_int* unique_end = cxx14::unique(b, b + 5, deref_equal());
  EXPECT_EQ(b + 3, unique_end);
  EXPECT_EQ(0, *b[0]);
  EXPECT_EQ(1, *b[1]);
  EXPECT_EQ(2, *b[2]);

  owned_int c[6];
  for (int i = 0; i < 6; ++i) c[i].reset(new int(values[i]));
  owned_int* removed = cxx14::remove_if(c, c + 6, deref_is_four());
  EXPECT_EQ(c + 5, removed);
  owned_int* even_end = cxx14::stable_partition(c, c + 5, deref_even());
  EXPECT_EQ(c + 2, even_end);
  EXPECT_TRUE(cxx14::is_partitioned(c, c + 5, deref_even()));

  cxx14::reverse(a, a + 6);
  EXPECT_EQ(0, *a[5]);
  cxx14::rotate(a, a + 2, a + 6);
  EXPECT_EQ(3, *a[0]);
  EXPECT_EQ(5, *a[4]);

  owned_int m[6];
  const int merge_src[6] = { 1, 3, 5, 2, 4, 6 };
  for (int i = 0; i < 6; ++i) m[i].reset(new int(merge_src[i]));
  cxx14::inplace_merge(m, m + 3, m + 6, deref_less());
  EXPECT_TRUE(cxx14::is_sorted(m, m + 6, deref_less()));

  owned_int dst[3];
  cxx14::move(a, a + 3, dst);
  EXPECT_EQ(3, *dst[0]);
  EXPECT_EQ(2, *dst[1]);
  owned_int back[6];
  for (int i = 0; i < 6; ++i) back[i].reset(new int(i));
  cxx14::move_backward(back, back + 3, back + 6);
  EXPECT_EQ(0, *back[3]);
  EXPECT_EQ(2, *back[5]);
}

TEST(AlgorithmMoveOnly, MoveOnlyMinMaxWithoutCopy)
{
  owned_int a[3];
  a[0].reset(new int(5));
  a[1].reset(new int(1));
  a[2].reset(new int(3));

  const owned_int& lo = (cxx14::min)(a[0], a[1], deref_less());
  const owned_int& hi = (cxx14::max)(a[0], a[1], deref_less());
  EXPECT_EQ(&a[1], &lo);
  EXPECT_EQ(&a[0], &hi);

  cxx14::pair<const owned_int&, const owned_int&> mm =
      (cxx14::minmax)(a[0], a[1], deref_less());
  EXPECT_EQ(&a[1], &mm.first);
  EXPECT_EQ(&a[0], &mm.second);

  owned_int* minimum = cxx14::min_element(a, a + 3, deref_less());
  owned_int* maximum = cxx14::max_element(a, a + 3, deref_less());
  EXPECT_EQ(&a[1], minimum);
  EXPECT_EQ(&a[0], maximum);
  cxx14::pair<owned_int*, owned_int*> range =
      cxx14::minmax_element(a, a + 3, deref_less());
  EXPECT_EQ(&a[1], range.first);
  EXPECT_EQ(&a[0], range.second);
}

TEST(AlgorithmMoveOnly, GenerateMoveOnlyTagGenerator)
{
  int values[4] = { 0, 0, 0, 0 };
  tag_generator generator;
  cxx14::generate(values, values + 4, cxx14::move(generator));
  EXPECT_EQ(0, values[0]);
  EXPECT_EQ(1, values[1]);
  EXPECT_EQ(2, values[2]);
  EXPECT_EQ(3, values[3]);
  EXPECT_EQ(-1, generator.state);

  int other[3] = { 7, 7, 7 };
  tag_generator second;
  cxx14::generate_n(other, 3, cxx14::move(second));
  EXPECT_EQ(0, other[0]);
  EXPECT_EQ(2, other[2]);
  EXPECT_EQ(-1, second.state);
}

TEST(AlgorithmMoveOnly, GenerateCopyFallbackForTaggedCopyable)
{
  int values[4] = { 0, 0, 0, 0 };
  copy_generator generator;
  cxx14::generate(values, values + 4, cxx14::move(generator));
  EXPECT_EQ(0, values[0]);
  EXPECT_EQ(3, values[3]);
  EXPECT_EQ(0, generator.state);

  int other[3] = { 7, 7, 7 };
  copy_generator second;
  cxx14::generate_n(other, 3, cxx14::move(second));
  EXPECT_EQ(0, other[0]);
  EXPECT_EQ(2, other[2]);
  EXPECT_EQ(0, second.state);
}

TEST(AlgorithmMoveOnly, GenerateOverloadSetNoHijack)
{
  int values[4] = { 0, 0, 0, 0 };
  copy_generator lvalue;
  cxx14::generate(values, values + 4, lvalue);
  EXPECT_EQ(3, values[3]);

  int other[4] = { 0, 0, 0, 0 };
  cxx14::generate(other, other + 4, copy_generator());
  EXPECT_EQ(3, other[3]);

  int third[4] = { 0, 0, 0, 0 };
  visited = 0;
  cxx14::generate(third, third + 4, gen_fn);
  EXPECT_EQ(1, third[0]);
  EXPECT_EQ(4, third[3]);
}

TEST(AlgorithmMoveOnly, ForEachMoveOnlyFunctorViaRef)
{
  int values[6] = { 1, 2, 3, 4, 5, 6 };
  tag_functor functor;
  cxx14::for_each(values, values + 6, cxx14::ref(functor));
  EXPECT_EQ(6, functor.calls);
}

TEST(AlgorithmMoveOnly, RvalueCarrierMoveOnlyOutput)
{
  owned_int in[3];
  for (int i = 0; i < 3; ++i) in[i].reset(new int(i + 1));
  owned_int out[3];
  cxx14::transform(in, in + 3, out, scale_ptr());
  EXPECT_EQ(10, *out[0]);
  EXPECT_EQ(20, *out[1]);
  EXPECT_EQ(30, *out[2]);

  owned_int generated[3];
  cxx14::generate(generated, generated + 3, ptr_generator());
  EXPECT_EQ(100, *generated[0]);
  EXPECT_EQ(101, *generated[1]);
  EXPECT_EQ(102, *generated[2]);
}

TEST(AlgorithmImplicitConversion, ImplicitBoolPredicates)
{
  int values[6] = { 5, 1, 4, 2, 3, 0 };
  EXPECT_EQ(3, cxx14::count_if(values, values + 6, int_pred_functor()));
  EXPECT_EQ(values + 2, cxx14::find_if(values, values + 6, int_pred_functor()));
  EXPECT_TRUE(cxx14::any_of(values, values + 6, int_pred_functor()));
  EXPECT_FALSE(cxx14::all_of(values, values + 6, int_pred_functor()));
  EXPECT_FALSE(cxx14::none_of(values, values + 6, int_pred_functor()));
  EXPECT_EQ(3, cxx14::count_if(values, values + 6, ptr_pred_functor()));
  EXPECT_EQ(3, cxx14::count_if(values, values + 6, proxy_pred()));
  int copy[6];
  for (int i = 0; i < 6; ++i) copy[i] = values[i];
  cxx14::partition(copy, copy + 6, proxy_pred());
  EXPECT_TRUE(cxx14::is_partitioned(copy, copy + 6, proxy_pred()));
}

TEST(AlgorithmImplicitConversion, ComparatorImplicitConversions)
{
  int values[6] = { 5, 1, 4, 2, 3, 0 };
  cxx14::sort(values, values + 6, int_less());
  EXPECT_TRUE(cxx14::is_sorted(values, values + 6));
  cxx14::reverse(values, values + 6);
  cxx14::sort(values, values + 6, convert_to_fnptr_less());
  EXPECT_TRUE(cxx14::is_sorted(values, values + 6));
  cxx14::reverse(values, values + 6);
  cxx14::sort(values, values + 6, less_impl);
  EXPECT_TRUE(cxx14::is_sorted(values, values + 6));
}

TEST(AlgorithmImplicitConversion, ValueIteratorAndExplicitTemplateConversions)
{
  int values[6] = { 5, 1, 4, 2, 3, 0 };
  cxx14::sort(values, values + 6);

  const long long_value = 4;
  const short short_value = 2;
  EXPECT_EQ(values + 4, cxx14::find(values, values + 6, long_value));
  EXPECT_EQ(values + 2, cxx14::find(values, values + 6, short_value));
  EXPECT_EQ(1, cxx14::count(values, values + 6, long_value));
  EXPECT_TRUE(cxx14::binary_search(values, values + 6, long_value));
  int removed[6] = { 0 };
  EXPECT_EQ(removed + 5,
            cxx14::remove_copy(values, values + 6, removed, long_value));

  const long longs[4] = { 1, 2, 3, 4 };
  EXPECT_EQ(10, cxx14::accumulate(longs, longs + 4, 0));
  EXPECT_EQ(10L, cxx14::accumulate(longs, longs + 4, 0L));

  const int const_values[6] = { 0, 1, 2, 3, 4, 5 };
  EXPECT_TRUE(cxx14::equal(values, values + 6, const_values));
  EXPECT_EQ(values + 6, cxx14::mismatch(values, values + 6, const_values).first);

  const int a = 3;
  const long b = 8L;
  EXPECT_EQ(3L, cxx14::min<long>(a, b));
  EXPECT_EQ(8, cxx14::max<int>(b, a));

  visited = 0;
  cxx14::for_each(values, values + 6, visit_fn);
  EXPECT_EQ(6, visited);
  int generated[4] = { 0, 0, 0, 0 };
  visited = 0;
  cxx14::generate(generated, generated + 4, gen_fn);
  EXPECT_EQ(1, generated[0]);
  EXPECT_EQ(4, generated[3]);
}
