// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// tuple 单元测试共享辅助（纯 C++98，辅助头，不单独注册 CTest）。
//
// 只使用公开接口：<cxx14/tuple/tuple.hpp>（含 pair 互操作）、
// <cxx14/move/move.hpp>（tag 移动载体）、<cxx14/type_traits/type_traits.hpp>、
// <cxx14/functional/functional.hpp>（reference_wrapper 解包）。禁止 detail/ 与
// 平台/编译器分支。
//
// 夹具分工（可观察量都来自契约承诺，不硬编码编译器实现细节）：
//   * empty1/empty2        —— EBO 布局观察（契约 #22）；
//   * counted              —— 逐元素比较计数，锁定字典序与短路（#21/#42）；
//   * adl_swapped          —— 命名空间内定制 swap，锁定 ADL 交换（#19）；
//   * move_only            —— 仅 tag 移动入口的可移动类型（#7/#25）；
//   * throwing_value       —— 构造抛出计数，锁定基础异常保证（#26）；
//   * throwing_compare     —— 元素比较抛出，锁定异常透传（#21）；
//   * nested_value         —— 嵌套自定义类型比较（#21）；
//   * type-code 探针       —— 重载决议区分结果 tuple 的元素类型（#14/#17/#18）。
//
// 静态计数一律经 inline 函数内局部静态量（C++98 保证跨 TU 唯一实例），
// 避免头文件里的外部链接定义。
#ifndef CXX14_TESTS_UNIT_TUPLE_SUPPORT_TUPLE_TYPES_HPP
#define CXX14_TESTS_UNIT_TUPLE_SUPPORT_TUPLE_TYPES_HPP 1

#include <cxx14/functional/functional.hpp>
#include <cxx14/move/move.hpp>
#include <cxx14/tuple/tuple.hpp>
#include <cxx14/type_traits/type_traits.hpp>

namespace tuple_test_support
{

// ---------------------------------------------------------------------------
// 空类：EBO 与空元素地址（契约 #22）
// ---------------------------------------------------------------------------
struct empty1
{
};

struct empty2
{
};

// ---------------------------------------------------------------------------
// 百分比较计数：锁定逐元素比较与短路（契约 #21/#42）
// ---------------------------------------------------------------------------
struct counted
{
  int value;
  counted() : value(0) { }
  explicit counted(int v) : value(v) { }
};

inline int &counted_eq_calls()
{
  static int calls = 0;
  return calls;
}

inline int &counted_lt_calls()
{
  static int calls = 0;
  return calls;
}

inline void counted_reset()
{
  counted_eq_calls() = 0;
  counted_lt_calls() = 0;
}

inline bool operator==(const counted &lhs, const counted &rhs)
{
  ++counted_eq_calls();
  return lhs.value == rhs.value;
}

inline bool operator!=(const counted &lhs, const counted &rhs)
{
  return !(lhs == rhs);
}

inline bool operator<(const counted &lhs, const counted &rhs)
{
  ++counted_lt_calls();
  return lhs.value < rhs.value;
}

inline bool operator>(const counted &lhs, const counted &rhs)
{
  return rhs < lhs;
}

inline bool operator<=(const counted &lhs, const counted &rhs)
{
  return !(rhs < lhs);
}

inline bool operator>=(const counted &lhs, const counted &rhs)
{
  return !(lhs < rhs);
}

// ---------------------------------------------------------------------------
// ADL 定制 swap 类型：无成员 swap、无 tag 移动入口（契约 #19 的 ADL 分支）
// ---------------------------------------------------------------------------
struct adl_swapped
{
  int value;
  adl_swapped() : value(0) { }
  explicit adl_swapped(int v) : value(v) { }
};

inline int &adl_swap_calls()
{
  static int calls = 0;
  return calls;
}

// 定义在被交换类型的命名空间内：tuple 元素交换的 unqualified swap 查找
// 必须经 ADL 命中本函数（而不是只做逐字节/拷贝交换）。
inline void swap(adl_swapped &lhs, adl_swapped &rhs)
{
  ++adl_swap_calls();
  const int tmp = lhs.value;
  lhs.value = rhs.value;
  rhs.value = tmp;
}

// ---------------------------------------------------------------------------
// 仅 tag 移动入口的 move-only 类型（契约 #7/#25）
// ---------------------------------------------------------------------------
class move_only
{
public:
  int value;

  move_only() : value(0) { }
  explicit move_only(int v) : value(v) { }

  // 移动入口（C++98 用 tag 载体表达右值引用）
  move_only(const cxx14::tag<move_only> &marker) : value(marker.get().value)
  {
    marker.get().value = -1;
  }

  move_only &operator=(const cxx14::tag<move_only> &marker)
  {
    value = marker.get().value;
    marker.get().value = -1;
    return *this;
  }

private:
  // 不可拷贝：移动只能走 tag 入口。
  move_only(const move_only &);
  move_only &operator=(const move_only &);
};

// ---------------------------------------------------------------------------
// 可拷贝但带 tag 移动入口的类型：make_tuple 的 tag 载体路径（契约 #14）。
// C++98 中 make_tuple 的返回值要经拷贝构造消费，故用“可拷贝 + tag 入口计数”
// 观察移动入口确实被调用、源被搬空。
// ---------------------------------------------------------------------------
struct tag_moved
{
  int value;

  tag_moved() : value(0) { }
  explicit tag_moved(int v) : value(v) { }
  tag_moved(const tag_moved &other) : value(other.value) { }

  tag_moved &operator=(const tag_moved &other)
  {
    value = other.value;
    return *this;
  }

  tag_moved(const cxx14::tag<tag_moved> &marker) : value(marker.get().value)
  {
    ++tag_calls();
    marker.get().value = -1;
  }

  tag_moved &operator=(const cxx14::tag<tag_moved> &marker)
  {
    ++tag_calls();
    value = marker.get().value;
    marker.get().value = -1;
    return *this;
  }

  static int &tag_calls()
  {
    static int calls = 0;
    return calls;
  }
};

// ---------------------------------------------------------------------------
// 构造抛出计数类型：基础异常保证（契约 #26）
// ---------------------------------------------------------------------------
struct test_error
{
};

struct throwing_value
{
  int value;

  throwing_value() : value(0) { ++live(); }
  explicit throwing_value(int v) : value(v) { ++live(); }

  throwing_value(const throwing_value &other) : value(other.value)
  {
    ++copies();
    if (throw_at() > 0 && copies() >= throw_at())
      {
        throw test_error();
      }
    ++live();
  }

  throwing_value &operator=(const throwing_value &other)
  {
    value = other.value;
    return *this;
  }

  ~throwing_value() { --live(); }

  static int &live()
  {
    static int alive = 0;
    return alive;
  }

  static int &copies()
  {
    static int count = 0;
    return count;
  }

  static int &throw_at()
  {
    static int at = 0;
    return at;
  }

  static void reset()
  {
    live() = 0;
    copies() = 0;
    throw_at() = 0;
  }
};

// ---------------------------------------------------------------------------
// 比较抛出的类型：异常透传（契约 #21）
// ---------------------------------------------------------------------------
struct throwing_compare
{
  int value;
  throwing_compare() : value(0) { }
  explicit throwing_compare(int v) : value(v) { }
};

inline bool operator==(const throwing_compare &lhs, const throwing_compare &rhs)
{
  if (lhs.value == 7 || rhs.value == 7)
    {
      throw test_error();
    }
  return lhs.value == rhs.value;
}

inline bool operator<(const throwing_compare &lhs, const throwing_compare &rhs)
{
  if (lhs.value == 7 || rhs.value == 7)
    {
      throw test_error();
    }
  return lhs.value < rhs.value;
}

// ---------------------------------------------------------------------------
// 嵌套自定义比较类型（契约 #21：嵌套 tuple / 自定义 operator<）
// ---------------------------------------------------------------------------
struct nested_value
{
  int value;
  nested_value() : value(0) { }
  explicit nested_value(int v) : value(v) { }
};

inline bool operator==(const nested_value &lhs, const nested_value &rhs)
{
  return lhs.value == rhs.value;
}

inline bool operator<(const nested_value &lhs, const nested_value &rhs)
{
  return lhs.value < rhs.value;
}

// ---------------------------------------------------------------------------
// 六件套一次调用：每个元数由模板实参各自实例化比较算子（契约 #21）。
// 返回六个布尔结果，一致性由调用方断言。
// ---------------------------------------------------------------------------
struct six_compare_result
{
  bool eq;
  bool ne;
  bool lt;
  bool le;
  bool gt;
  bool ge;
};

template <typename Tuple>
six_compare_result compare_six(const Tuple &lhs, const Tuple &rhs)
{
  six_compare_result result;
  result.eq = (lhs == rhs);
  result.ne = (lhs != rhs);
  result.lt = (lhs < rhs);
  result.le = (lhs <= rhs);
  result.gt = (lhs > rhs);
  result.ge = (lhs >= rhs);
  return result;
}

// ---------------------------------------------------------------------------
// 自由 swap 一次（unqualified 调用，经 ADL 命中 cxx14::swap；契约 #20）。
// 每个元数由模板实参各自实例化。
// ---------------------------------------------------------------------------
template <typename Tuple>
void free_swap(Tuple &lhs, Tuple &rhs)
{
  using cxx14::swap;
  swap(lhs, rhs);
}

// ---------------------------------------------------------------------------
// 结果类型探针：用重载决议区分 tuple 结果元素类型。
// 精确匹配优先于经转换构造的候选，故返回码即“结果类型”的判别式。
// ---------------------------------------------------------------------------

// make_tuple：decay（引用->值、数组->指针且保留 const）、tag 载体、reference_wrapper 解包
inline int make_tuple_type_code(const cxx14::tuple<int> &) { return 1; }
inline int make_tuple_type_code(const cxx14::tuple<long> &) { return 2; }
inline int make_tuple_type_code(const cxx14::tuple<unsigned long> &) { return 3; }
inline int make_tuple_type_code(const cxx14::tuple<const char *> &) { return 4; }
inline int make_tuple_type_code(const cxx14::tuple<char *> &) { return 5; }
inline int make_tuple_type_code(const cxx14::tuple<int &> &) { return 6; }
inline int make_tuple_type_code(const cxx14::tuple<const int &> &) { return 7; }
inline int make_tuple_type_code(const cxx14::tuple<cxx14::reference_wrapper<int> > &) { return 8; }

// forward_as_tuple：实参左值引用保留
inline int forward_tuple_type_code(const cxx14::tuple<int &> &) { return 1; }
inline int forward_tuple_type_code(const cxx14::tuple<long &> &) { return 2; }
inline int forward_tuple_type_code(const cxx14::tuple<int> &) { return 3; }

// tuple_cat：结果元素类型 = 源 tuple 元素类型（不 decay）
inline int cat_type_code(const cxx14::tuple<int &> &) { return 1; }
inline int cat_type_code(const cxx14::tuple<const int> &) { return 2; }
inline int cat_type_code(const cxx14::tuple<int &, const int> &) { return 3; }
inline int cat_type_code(const cxx14::tuple<const int &> &) { return 4; }
inline int cat_type_code(const cxx14::tuple<int> &) { return 5; }

} // namespace tuple_test_support

#endif // CXX14_TESTS_UNIT_TUPLE_SUPPORT_TUPLE_TYPES_HPP
