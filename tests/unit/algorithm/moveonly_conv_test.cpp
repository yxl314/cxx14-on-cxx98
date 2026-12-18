// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// algorithm 单元测试：1.1.4 属性轮 —— explicit / safe-bool / 隐式转换 / move-only。
//
// 覆盖（docs/验证/1.1.4/algorithm.md）：
//   1. move-only 元素（cxx14::unique_ptr，tag 移动协议）通过 sort/stable_sort/
//      partial_sort/nth_element/heap/remove/unique/partition/stable_partition/
//      reverse/rotate/inplace_merge/move/min/max/minmax/minmax_element 等；
//      拷贝语义算法（copy/merge/remove_copy）与 C++14 一样拒绝（负向探针）；
//   2. move-only 生成器的 tag 调用点（1.1.4 P0 修复）：generate/generate_n 接受
//      `cxx14::move(gen)`，真正搬移；可拷贝生成器走拷贝回退；
//   3. move-only 输出：transform/generate 经 rvalue<T> 持有式载体返回 move-only 值；
//   4. 隐式转换：谓词返回 int/指针/隐式 bool 代理；比较器返回 int / 隐式转函数指针；
//      值参数 long/short 隐式转换；迭代器 int*/const int* 混用；函数指针 functor；
//      min/max 显式模板实参触发转换；
//   5. 显式/私有拷贝形态（move-only、无默认构造）由探针与既有负向用例锁定。
//
// 只经公开聚合头；无平台/编译器分支；纯 C++98。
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

/* tag 移动协议的 move-only 生成器（无拷贝构造） */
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

/* 可拷贝生成器：cxx14::move 后走 move_if_noexcept 的拷贝回退（源状态不变） */
struct copy_generator
{
  int state;
  copy_generator() : state(0) { }
  int operator()() { return state++; }
};

/* 无拷贝的 tag functor：经 reference_wrapper 传给 for_each */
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

/* 返回 rvalue 载体的 move-only 生成器/变换器（C++98 下 move-only 返回值形态） */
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

} // namespace

// CONTRACT: algorithm:55
// CONTRACT: algorithm:73
// CONTRACT: algorithm:75
// CONTRACT: algorithm:79
TEST(AlgorithmMoveOnly, MoveOnlyElementsThroughAlgorithms)
{
  owned_int a[6];
  const int values[6] = { 5, 1, 4, 2, 3, 0 };
  for (int i = 0; i < 6; ++i) a[i].reset(new int(values[i]));

  /* 排序族 */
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

  /* 堆族 */
  cxx14::make_heap(a, a + 6, deref_less());
  EXPECT_TRUE(cxx14::is_heap(a, a + 6, deref_less()));
  cxx14::sort_heap(a, a + 6, deref_less());
  EXPECT_TRUE(cxx14::is_sorted(a, a + 6, deref_less()));

  /* 删除/唯一/划分/逆序/旋转/归并 */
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

  /* a 当前升序 {0,1,2,3,4,5}：reverse → {5,4,3,2,1,0}；rotate 左移 2 → {3,2,1,0,5,4} */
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

  /* move/move_backward 算法（tag 载体） */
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

// CONTRACT: algorithm:79
// CONTRACT: algorithm:80
// CONTRACT: algorithm:81
// CONTRACT: algorithm:84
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

// CONTRACT: algorithm:32
// CONTRACT: algorithm:33
TEST(AlgorithmMoveOnly, GenerateMoveOnlyTagGenerator)
{
  /* 1.1.4 P0 修复：generate/generate_n 接受 tag 载体（cxx14::move(gen)） */
  int values[4] = { 0, 0, 0, 0 };
  tag_generator generator;
  cxx14::generate(values, values + 4, cxx14::move(generator));
  EXPECT_EQ(0, values[0]);
  EXPECT_EQ(1, values[1]);
  EXPECT_EQ(2, values[2]);
  EXPECT_EQ(3, values[3]);
  EXPECT_EQ(-1, generator.state);       /* 真正搬移：源生成器 moved-from */

  int other[3] = { 7, 7, 7 };
  tag_generator second;
  cxx14::generate_n(other, 3, cxx14::move(second));
  EXPECT_EQ(0, other[0]);
  EXPECT_EQ(2, other[2]);
  EXPECT_EQ(-1, second.state);
}

// CONTRACT: algorithm:32
// CONTRACT: algorithm:33
TEST(AlgorithmMoveOnly, GenerateCopyFallbackForTaggedCopyable)
{
  /* 可拷贝生成器经 cxx14::move 传入：move_if_noexcept 拷贝回退，源状态不变 */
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

// CONTRACT: algorithm:32
// CONTRACT: algorithm:33
TEST(AlgorithmMoveOnly, GenerateOverloadSetNoHijack)
{
  /* 非 tag 实参（左值/右值/函数指针）仍走通用按值重载 */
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

// CONTRACT: algorithm:4
TEST(AlgorithmMoveOnly, ForEachMoveOnlyFunctorViaRef)
{
  /* for_each 返回 Function 本身，C++98 无法按值返回 move-only；ref 代理可用 */
  int values[6] = { 1, 2, 3, 4, 5, 6 };
  tag_functor functor;
  cxx14::for_each(values, values + 6, cxx14::ref(functor));
  EXPECT_EQ(6, functor.calls);
}

// CONTRACT: algorithm:32
// CONTRACT: algorithm:33
TEST(AlgorithmMoveOnly, RvalueCarrierMoveOnlyOutput)
{
  /* transform：move-only 输入 → move-only 输出（经 rvalue 载体返回） */
  owned_int in[3];
  for (int i = 0; i < 3; ++i) in[i].reset(new int(i + 1));
  owned_int out[3];
  cxx14::transform(in, in + 3, out, scale_ptr());
  EXPECT_EQ(10, *out[0]);
  EXPECT_EQ(20, *out[1]);
  EXPECT_EQ(30, *out[2]);

  /* generate：move-only 输出（生成器返回 rvalue 载体） */
  owned_int generated[3];
  cxx14::generate(generated, generated + 3, ptr_generator());
  EXPECT_EQ(100, *generated[0]);
  EXPECT_EQ(101, *generated[1]);
  EXPECT_EQ(102, *generated[2]);
}

// CONTRACT: algorithm:2
// CONTRACT: algorithm:3
TEST(AlgorithmImplicitConversion, ImplicitBoolPredicates)
{
  int values[6] = { 5, 1, 4, 2, 3, 0 };
  /* 谓词返回 int（上下文转换到 bool） */
  EXPECT_EQ(3, cxx14::count_if(values, values + 6, int_pred_functor()));
  EXPECT_EQ(values + 2, cxx14::find_if(values, values + 6, int_pred_functor()));
  EXPECT_TRUE(cxx14::any_of(values, values + 6, int_pred_functor()));
  EXPECT_FALSE(cxx14::all_of(values, values + 6, int_pred_functor()));
  EXPECT_FALSE(cxx14::none_of(values, values + 6, int_pred_functor()));
  /* 谓词返回指针 */
  EXPECT_EQ(3, cxx14::count_if(values, values + 6, ptr_pred_functor()));
  /* 谓词返回隐式 bool 代理 */
  EXPECT_EQ(3, cxx14::count_if(values, values + 6, proxy_pred()));
  int copy[6];
  for (int i = 0; i < 6; ++i) copy[i] = values[i];
  cxx14::partition(copy, copy + 6, proxy_pred());
  EXPECT_TRUE(cxx14::is_partitioned(copy, copy + 6, proxy_pred()));
}

// CONTRACT: algorithm:55
TEST(AlgorithmImplicitConversion, ComparatorImplicitConversions)
{
  int values[6] = { 5, 1, 4, 2, 3, 0 };
  /* 比较器返回 int（上下文转换到 bool） */
  cxx14::sort(values, values + 6, int_less());
  EXPECT_TRUE(cxx14::is_sorted(values, values + 6));
  /* 比较器隐式转换为函数指针（surrogate call） */
  cxx14::reverse(values, values + 6);
  cxx14::sort(values, values + 6, convert_to_fnptr_less());
  EXPECT_TRUE(cxx14::is_sorted(values, values + 6));
  /* 函数指针比较器 */
  cxx14::reverse(values, values + 6);
  cxx14::sort(values, values + 6, less_impl);
  EXPECT_TRUE(cxx14::is_sorted(values, values + 6));
}

// CONTRACT: algorithm:5
// CONTRACT: algorithm:11
// CONTRACT: algorithm:88
// CONTRACT: algorithm:79
TEST(AlgorithmImplicitConversion, ValueIteratorAndExplicitTemplateConversions)
{
  int values[6] = { 5, 1, 4, 2, 3, 0 };
  cxx14::sort(values, values + 6);

  /* 值参数：long/short 隐式转换为 int 元素类型 */
  const long long_value = 4;
  const short short_value = 2;
  EXPECT_EQ(values + 4, cxx14::find(values, values + 6, long_value));
  EXPECT_EQ(values + 2, cxx14::find(values, values + 6, short_value));
  EXPECT_EQ(1, cxx14::count(values, values + 6, long_value));
  EXPECT_TRUE(cxx14::binary_search(values, values + 6, long_value));
  int removed[6] = { 0 };
  EXPECT_EQ(removed + 5,
            cxx14::remove_copy(values, values + 6, removed, long_value));

  /* 累积类：long 元素 + int 初值（隐式收窄） */
  const long longs[4] = { 1, 2, 3, 4 };
  EXPECT_EQ(10, cxx14::accumulate(longs, longs + 4, 0));
  EXPECT_EQ(10L, cxx14::accumulate(longs, longs + 4, 0L));

  /* 迭代器隐式转换：int* 与 const int* 混用（不同模板形参；values 已升序） */
  const int const_values[6] = { 0, 1, 2, 3, 4, 5 };
  EXPECT_TRUE(cxx14::equal(values, values + 6, const_values));
  EXPECT_EQ(values + 6, cxx14::mismatch(values, values + 6, const_values).first);

  /* min/max 显式模板实参触发隐式转换 */
  const int a = 3;
  const long b = 8L;
  EXPECT_EQ(3L, cxx14::min<long>(a, b));
  EXPECT_EQ(8, cxx14::max<int>(b, a));

  /* 函数指针作为 functor / generator */
  visited = 0;
  cxx14::for_each(values, values + 6, visit_fn);
  EXPECT_EQ(6, visited);
  int generated[4] = { 0, 0, 0, 0 };
  visited = 0;
  cxx14::generate(generated, generated + 4, gen_fn);
  EXPECT_EQ(1, generated[0]);
  EXPECT_EQ(4, generated[3]);
}
