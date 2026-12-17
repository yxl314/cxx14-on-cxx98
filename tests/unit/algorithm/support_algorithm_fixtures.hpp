// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// algorithm 单元测试共享夹具（辅助头，不是 *_test.cpp，不单独注册 CTest）。
//
// 只使用公开接口：<cxx14/algorithm/algorithm.hpp>、<cxx14/algorithm/numeric.hpp>、
// <cxx14/container/container.hpp>、<cxx14/iterator/iterator.hpp>、
// <cxx14/move/move.hpp>、<cxx14/utility/utility.hpp>。
//
// 夹具分工（全部用于断言「契约承诺的可观察量」，不触碰实现内部）：
//   * operation_counters / tracked_int：比较/写入次数（复杂度契约断言）；
//   * move_only：C++98 tag 移动载体元素（move/move_backward/remove/unique/
//     stable_partition/stable_sort/inplace_merge 的 move-only 支持）；
//   * throwing_copy / throwing_less / throwing_pred：异常透传与异常清理契约；
//   * counting_engine：shuffle 的 `gen(n)` 引擎（B 类边界：引擎调用次数与
//     取值范围）；
//   * 序列构造小工具：把普通数组灌入 cxx14 容器，按迭代器类别取用。
#ifndef CXX14_TESTS_UNIT_ALGORITHM_SUPPORT_ALGORITHM_FIXTURES_HPP
#define CXX14_TESTS_UNIT_ALGORITHM_SUPPORT_ALGORITHM_FIXTURES_HPP 1

#include <cstddef>
#include <sstream>
#include <string>

#include <cxx14/algorithm/algorithm.hpp>
#include <cxx14/container/container.hpp>
#include <cxx14/iterator/iterator.hpp>
#include <cxx14/move/move.hpp>
#include <cxx14/utility/utility.hpp>

namespace algorithm_test_support
{

// ---------------------------------------------------------------------------
// 操作计次：复杂度契约（O(n)/O(n log n)/O(log n)/3n/2）的可观察量。
// ---------------------------------------------------------------------------
struct operation_counters
{
  int predicate_calls;
  int comparisons;
  int writes;
  int engine_calls;

  operation_counters()
    : predicate_calls(0), comparisons(0), writes(0), engine_calls(0)
  { }

  void reset()
  {
    predicate_calls = 0;
    comparisons = 0;
    writes = 0;
    engine_calls = 0;
  }
};

// 计次元素：拷贝赋值计一次写入（C++98 无移动语义时排序/归并/划分都以写入
// 体现搬移；算法语义只承诺「写入次数同阶」，不断言具体次数）。
class tracked_int
{
public:
  tracked_int() : _value(0), _counters(0) { }
  explicit tracked_int(int value) : _value(value), _counters(0) { }
  tracked_int(int value, operation_counters* counters)
    : _value(value), _counters(counters)
  { }

  tracked_int(const tracked_int& other)
    : _value(other._value), _counters(other._counters)
  { }

  tracked_int& operator=(const tracked_int& other)
  {
    _value = other._value;
    _counters = other._counters;
    if (_counters) ++_counters->writes;
    return *this;
  }

  int value() const { return _value; }
  operation_counters* counters() const { return _counters; }

private:
  int _value;
  operation_counters* _counters;
};

inline bool operator<(const tracked_int& lhs, const tracked_int& rhs)
{ return lhs.value() < rhs.value(); }

inline bool operator==(const tracked_int& lhs, const tracked_int& rhs)
{ return lhs.value() == rhs.value(); }

inline bool operator!=(const tracked_int& lhs, const tracked_int& rhs)
{ return lhs.value() != rhs.value(); }

// 计次比较器（int 元素）：每次调用计一次比较。
struct counting_less
{
  operation_counters* counters;
  explicit counting_less(operation_counters* c = 0) : counters(c) { }
  bool operator()(int lhs, int rhs) const
  {
    if (counters) ++counters->comparisons;
    return lhs < rhs;
  }
};

struct counting_greater
{
  operation_counters* counters;
  explicit counting_greater(operation_counters* c = 0) : counters(c) { }
  bool operator()(int lhs, int rhs) const
  {
    if (counters) ++counters->comparisons;
    return lhs > rhs;
  }
};

// 计次谓词（int 元素）。
struct counting_predicate
{
  operation_counters* counters;
  explicit counting_predicate(operation_counters* c = 0) : counters(c) { }
  bool operator()(int value) const
  {
    if (counters) ++counters->predicate_calls;
    return value % 2 == 0;
  }
};

struct is_even
{
  bool operator()(int value) const { return value % 2 == 0; }
};

struct is_odd
{
  bool operator()(int value) const { return value % 2 != 0; }
};

struct is_positive
{
  bool operator()(int value) const { return value > 0; }
};

// tracked_int 上的谓词/比较器（用于修改/排序族写入与比较计数）。
struct tracked_is_even
{
  bool operator()(const tracked_int& value) const
  { return value.value() % 2 == 0; }
};

struct tracked_less
{
  operation_counters* counters;
  explicit tracked_less(operation_counters* c = 0) : counters(c) { }
  bool operator()(const tracked_int& lhs, const tracked_int& rhs) const
  {
    if (counters) ++counters->comparisons;
    return lhs.value() < rhs.value();
  }
};

// ---------------------------------------------------------------------------
// move-only 元素：C++98 用 cxx14::tag<T> 移动构造/赋值，显式删除拷贝语义。
// 只能直接初始化（tag 构造函数 explicit），符合容器/算法的 tag 载体协议。
// ---------------------------------------------------------------------------
class move_only
{
public:
  enum { moved_from = -999 };

  move_only() : _value(0) { }
  explicit move_only(int value) : _value(value) { }

  move_only(const cxx14::tag<move_only>& other)
    : _value(other.get()._value)
  { other.get()._value = moved_from; }

  move_only& operator=(const cxx14::tag<move_only>& other)
  {
    _value = other.get()._value;
    other.get()._value = moved_from;
    return *this;
  }

  int value() const { return _value; }

private:
  move_only(const move_only&);
  move_only& operator=(const move_only&);
  int _value;
};

inline bool operator<(const move_only& lhs, const move_only& rhs)
{ return lhs.value() < rhs.value(); }

inline bool operator==(const move_only& lhs, const move_only& rhs)
{ return lhs.value() == rhs.value(); }

inline bool operator!=(const move_only& lhs, const move_only& rhs)
{ return lhs.value() != rhs.value(); }

struct move_only_less
{
  bool operator()(const move_only& lhs, const move_only& rhs) const
  { return lhs.value() < rhs.value(); }
};

// ---------------------------------------------------------------------------
// 异常路径：拷贝构造/赋值抛异常（异常清理 + 透传），谓词/比较器抛异常。
// ---------------------------------------------------------------------------
struct copy_failure { };
struct predicate_failure { };
struct comparison_failure { };

// 拷贝/赋值预算：budget 指向「还允许的拷贝次数」；用尽后抛 copy_failure。
// 算法用栈上局部对象持有元素时，拷贝出的对象共享同一预算指针。
class throwing_copy
{
public:
  throwing_copy() : _value(0), _budget(0) { }
  explicit throwing_copy(int value) : _value(value), _budget(0) { }
  throwing_copy(int value, int* budget) : _value(value), _budget(budget) { }

  throwing_copy(const throwing_copy& other)
    : _value(other._value), _budget(other._budget)
  { spend_copy(); }

  throwing_copy& operator=(const throwing_copy& other)
  {
    spend_copy();
    _value = other._value;
    _budget = other._budget;
    return *this;
  }

  int value() const { return _value; }

private:
  void spend_copy()
  {
    if (_budget)
      {
        --(*_budget);
        if (*_budget < 0) throw copy_failure();
      }
  }

  int _value;
  int* _budget;
};

inline bool operator<(const throwing_copy& lhs, const throwing_copy& rhs)
{ return lhs.value() < rhs.value(); }

inline bool operator==(const throwing_copy& lhs, const throwing_copy& rhs)
{ return lhs.value() == rhs.value(); }

inline bool operator!=(const throwing_copy& lhs, const throwing_copy& rhs)
{ return lhs.value() != rhs.value(); }

struct throwing_less
{
  bool operator()(int, int) const { throw comparison_failure(); }
};

struct throwing_predicate
{
  bool operator()(int) const { throw predicate_failure(); }
};

// ---------------------------------------------------------------------------
// shuffle 的确定性引擎（B 类边界：接口是 `gen(n) -> [0,n)`）。
// 记录调用次数与每次的 n，用于断言「每元素都用引擎」且 O(n) 次调用；
// 返回值用可复现的 LCG，保证同一输入两次洗牌结果相同。
// ---------------------------------------------------------------------------
struct counting_engine
{
  unsigned long state;
  int calls;
  unsigned long smallest_n;
  unsigned long largest_n;
  bool range_violation;

  explicit counting_engine(unsigned long seed)
    : state(seed), calls(0), smallest_n(0), largest_n(0), range_violation(false)
  { }

  unsigned long operator()(unsigned long n)
  {
    ++calls;
    if (calls == 1 || n < smallest_n) smallest_n = n;
    if (n > largest_n) largest_n = n;
    if (n == 0) return 0;
    state = state * 1103515245u + 12345u;
    const unsigned long raw = (state >> 16) % n;
    if (raw >= n) range_violation = true;   // 防御：模运算不应越界
    return raw;
  }
};

// ---------------------------------------------------------------------------
// 序列小工具：只做「构造测试输入」这一件事，不做算法断言。
// ---------------------------------------------------------------------------
inline cxx14::vector<int> make_vector(const int* first, const int* last)
{ return cxx14::vector<int>(first, last); }

inline cxx14::deque<int> make_deque(const int* first, const int* last)
{ return cxx14::deque<int>(first, last); }

inline cxx14::list<int> make_list(const int* first, const int* last)
{ return cxx14::list<int>(first, last); }

inline cxx14::forward_list<int> make_forward_list(const int* first,
                                                  const int* last)
{ return cxx14::forward_list<int>(first, last); }

template<typename _Sequence>
inline cxx14::vector<int> collect_ints(const _Sequence& sequence)
{
  cxx14::vector<int> out;
  typename _Sequence::const_iterator it = sequence.begin();
  for (; it != sequence.end(); ++it) out.push_back(*it);
  return out;
}

inline cxx14::vector<int> iota_vector(int count, int start)
{
  cxx14::vector<int> out;
  for (int i = 0; i < count; ++i) out.push_back(start + i);
  return out;
}

} // namespace algorithm_test_support

#endif // CXX14_TESTS_UNIT_ALGORITHM_SUPPORT_ALGORITHM_FIXTURES_HPP
