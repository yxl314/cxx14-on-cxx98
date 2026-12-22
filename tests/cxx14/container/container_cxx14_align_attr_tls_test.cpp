// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GNU Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// container · C++14 标准模式 标准属性 / 对齐 / TLS 审查对拍测试（1.1.8 task-191）。
//
// 审计范围与结论（P0 = 0；B 类边界见 tests/negative/container/ 与契约 §1.7/§1.5）：
//   * 标准属性：容器公开头 0 处 [[noreturn]]/[[deprecated]]/[[carries_dependency]]；
//     at() 越界经 error 模块的 CXX14_NORETURN 助手（detail/error/throw_helpers.hpp）
//     抛出并实测抛 std::out_of_range；本文件在 -Werror 严格档调用公开面，证明无属性
//     误用/误告警；noexcept 规格与 ::std 对拍（at 非 noexcept）；
//   * 对齐：over-aligned 元素（16/32/64/128/256 对齐）在 vector/deque/list/
//     forward_list/array/set/map/multiset/multimap/unordered_*/stack/queue/
//     priority_queue 的构造、插入、扩容、erase、拷贝、tag 移动等操作后，元素地址
//     始终按 alignof(T) 对齐（C++17 前由分配器手工对齐路径保证）；容器对象本身
//     只取指针的自然对齐、不因元素类型变得 over-aligned；array 的对齐/大小等于
//     元素对齐/大小（与 ::std::array 对拍）；大 sizeof 的 over-aligned 元素
//     （sizeof > 512，deque 单节点仅 1 元素）同样保持对齐；
//   * TLS：容器模块无公开 TLS API（C++14 [container.requirements] 无此类接口）、
//     公开头 0 处 thread_local 载体；用户侧 thread_local 容器按线程独立，主线程
//     对象不被工作线程污染；不新增公开 TLS API（见契约 sequences #134）；
//   * >256 对齐桶边界（list/forward_list/unordered_* 与 vector tag 移动插入的
//     容量富余路径）不在本文件断言，由 tests/negative/container/ 的
//     `NEG-STD: c++14` 负向用例锁定（sequences #130/#131、associative #40）。
//
// 口径说明：实现定义项（容器对象默认对齐、array 布局）按本地 GCC 6.4 libstdc++
// 基线锁定，并与宿主 ::std 同名容器对拍；不依赖具体分配地址/桶数/节点布局。
//
// 编译标准：-std=c++14（tests/CMakeLists.txt 源文件级）；只经公开聚合头。
// 不含条件编译/平台探测/实现宏。

#include <cxx14/container/container.hpp>

#include <gtest/gtest.h>

#include <array>
#include <cstddef>
#include <cstdint>
#include <deque>
#include <forward_list>
#include <list>
#include <map>
#include <set>
#include <stdexcept>
#include <thread>
#include <type_traits>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>

namespace
{

// ===========================================================================
// 1. 测试用 over-aligned 元素类型与哈希器
// ===========================================================================
template <std::size_t _Align>
struct OverAligned
{
  alignas(_Align) int value;

  OverAligned() : value(0) {}
  explicit OverAligned(int __v) : value(__v) {}

  bool operator==(const OverAligned& __other) const { return value == __other.value; }
  bool operator!=(const OverAligned& __other) const { return value != __other.value; }
  bool operator<(const OverAligned& __other) const { return value < __other.value; }
};

template <std::size_t _Align>
struct OverAlignedHash
{
  std::size_t operator()(const OverAligned<_Align>& __x) const
  { return static_cast<std::size_t>(__x.value); }
};

// 大 sizeof 的 over-aligned 元素：sizeof > 512，deque 的 512 字节节点只能容纳
// 1 个元素（`__deque_buf_size` 退化为 1），用于覆盖大尺寸对齐分配路径。
template <std::size_t _Align>
struct LargeOverAligned
{
  alignas(_Align) char payload[_Align * 8 + 1];
  int value;

  LargeOverAligned() : value(0) { payload[0] = 0; }
  explicit LargeOverAligned(int __v) : value(__v)
  { payload[0] = static_cast<char>(__v); }

  bool operator==(const LargeOverAligned& __other) const { return value == __other.value; }
  bool operator!=(const LargeOverAligned& __other) const { return value != __other.value; }
  bool operator<(const LargeOverAligned& __other) const { return value < __other.value; }
};

template <std::size_t _Align>
struct LargeOverAlignedHash
{
  std::size_t operator()(const LargeOverAligned<_Align>& __x) const
  { return static_cast<std::size_t>(__x.value); }
};

// 无条件下断言 helper：元素地址必须按 _Align 对齐（所有机器执行同一断言集）。
template <std::size_t _Align>
void expect_aligned(const void* __ptr, const char* __what)
{
  EXPECT_EQ(reinterpret_cast<std::uintptr_t>(__ptr) % _Align,
            static_cast<std::uintptr_t>(0))
      << __what << " 元素地址未按 " << _Align << " 字节对齐";
}

// ===========================================================================
// 2. 顺序容器对齐 helper（每个 TEST 对 16/32/64/128/256 五档各执行一次）
// ===========================================================================
template <std::size_t _Align>
void check_vector_alignment()
{
  typedef OverAligned<_Align> _Tp;
  cxx14::vector<_Tp> __v;
  __v.reserve(6);
  for (int __i = 0; __i < 6; ++__i)
    __v.push_back(_Tp(__i));
  expect_aligned<_Align>(__v.data(), "vector data()");
  for (std::size_t __i = 0; __i < __v.size(); ++__i)
    expect_aligned<_Align>(&__v[__i], "vector push_back");

  __v.insert(__v.begin() + 2, _Tp(50));
  __v.insert(__v.begin(), _Tp(60));
  __v.emplace_back(70);
  __v.emplace(__v.begin() + 1, 80);
  for (std::size_t __i = 0; __i < __v.size(); ++__i)
    expect_aligned<_Align>(&__v[__i], "vector insert/emplace");

  __v.resize(16);
  for (std::size_t __i = 0; __i < __v.size(); ++__i)
    expect_aligned<_Align>(&__v[__i], "vector resize");

  __v.erase(__v.begin() + 1);
  __v.erase(__v.begin() + 1, __v.begin() + 4);
  __v.shrink_to_fit();
  for (std::size_t __i = 0; __i < __v.size(); ++__i)
    expect_aligned<_Align>(&__v[__i], "vector erase/shrink_to_fit");

  cxx14::vector<_Tp> __copy(__v);
  for (std::size_t __i = 0; __i < __copy.size(); ++__i)
    expect_aligned<_Align>(&__copy[__i], "vector copy");

  cxx14::vector<_Tp> __moved(cxx14::move(__copy));
  for (std::size_t __i = 0; __i < __moved.size(); ++__i)
    expect_aligned<_Align>(&__moved[__i], "vector tag move");

  __v = cxx14::move(__moved);
  for (std::size_t __i = 0; __i < __v.size(); ++__i)
    expect_aligned<_Align>(&__v[__i], "vector tag move assign");

  EXPECT_EQ(__v.size(), static_cast<std::size_t>(12));
  EXPECT_EQ(__v.front().value, 60);
  EXPECT_EQ(__v.back().value, 0);
}

template <std::size_t _Align>
void check_deque_alignment()
{
  typedef OverAligned<_Align> _Tp;
  cxx14::deque<_Tp> __d;
  for (int __i = 0; __i < 20; ++__i)
    __d.push_back(_Tp(__i));
  for (int __i = 0; __i < 20; ++__i)
    __d.push_front(_Tp(100 + __i));
  for (std::size_t __i = 0; __i < __d.size(); ++__i)
    expect_aligned<_Align>(&__d[__i], "deque push_back/push_front");

  __d.emplace_back(200);
  __d.emplace_front(201);
  __d.emplace(__d.begin() + 10, 202);
  __d.insert(__d.begin() + 5, _Tp(203));
  for (std::size_t __i = 0; __i < __d.size(); ++__i)
    expect_aligned<_Align>(&__d[__i], "deque emplace/insert");

  __d.resize(60);
  for (std::size_t __i = 0; __i < __d.size(); ++__i)
    expect_aligned<_Align>(&__d[__i], "deque resize");

  __d.erase(__d.begin() + 2);
  __d.erase(__d.begin() + 2, __d.begin() + 6);
  __d.shrink_to_fit();
  for (std::size_t __i = 0; __i < __d.size(); ++__i)
    expect_aligned<_Align>(&__d[__i], "deque erase/shrink_to_fit");

  cxx14::deque<_Tp> __copy(__d);
  for (std::size_t __i = 0; __i < __copy.size(); ++__i)
    expect_aligned<_Align>(&__copy[__i], "deque copy");

  cxx14::deque<_Tp> __moved(cxx14::move(__copy));
  for (std::size_t __i = 0; __i < __moved.size(); ++__i)
    expect_aligned<_Align>(&__moved[__i], "deque tag move");

  EXPECT_EQ(__d.size(), static_cast<std::size_t>(55));
  EXPECT_EQ(__moved.size(), __d.size());
}

template <std::size_t _Align>
void check_list_alignment()
{
  typedef OverAligned<_Align> _Tp;
  cxx14::list<_Tp> __l;
  for (int __i = 0; __i < 8; ++__i)
    __l.push_back(_Tp(__i));
  for (int __i = 0; __i < 8; ++__i)
    __l.push_front(_Tp(10 + __i));
  __l.emplace_back(30);
  __l.emplace_front(31);
  __l.emplace(__l.begin(), 32);
  __l.insert(__l.begin(), _Tp(33));
  __l.sort();
  for (auto __it = __l.begin(); __it != __l.end(); ++__it)
    expect_aligned<_Align>(&*__it, "list node");

  cxx14::list<_Tp> __other;
  __other.push_back(_Tp(99));
  __other.push_back(_Tp(98));
  __l.splice(__l.end(), __other);
  for (auto __it = __l.begin(); __it != __l.end(); ++__it)
    expect_aligned<_Align>(&*__it, "list splice");

  __l.erase(__l.begin());
  cxx14::list<_Tp> __copy(__l);
  for (auto __it = __copy.begin(); __it != __copy.end(); ++__it)
    expect_aligned<_Align>(&*__it, "list copy");

  cxx14::list<_Tp> __moved(cxx14::move(__copy));
  for (auto __it = __moved.begin(); __it != __moved.end(); ++__it)
    expect_aligned<_Align>(&*__it, "list tag move");

  EXPECT_EQ(__l.size(), static_cast<std::size_t>(21));
  EXPECT_EQ(__moved.size(), __l.size());
}

template <std::size_t _Align>
void check_forward_list_alignment()
{
  typedef OverAligned<_Align> _Tp;
  cxx14::forward_list<_Tp> __fl;
  for (int __i = 0; __i < 10; ++__i)
    __fl.push_front(_Tp(__i));
  __fl.emplace_front(20);
  __fl.insert_after(__fl.begin(), _Tp(21));
  __fl.emplace_after(__fl.begin(), 22);
  __fl.sort();
  for (auto __it = __fl.begin(); __it != __fl.end(); ++__it)
    expect_aligned<_Align>(&*__it, "forward_list node");

  __fl.erase_after(__fl.begin());
  __fl.pop_front();
  cxx14::forward_list<_Tp> __copy(__fl);
  for (auto __it = __copy.begin(); __it != __copy.end(); ++__it)
    expect_aligned<_Align>(&*__it, "forward_list copy");

  cxx14::forward_list<_Tp> __moved(cxx14::move(__copy));
  for (auto __it = __moved.begin(); __it != __moved.end(); ++__it)
    expect_aligned<_Align>(&*__it, "forward_list tag move");

  EXPECT_EQ(__fl.empty(), false);
  EXPECT_EQ(__moved.empty(), false);
}

template <std::size_t _Align>
void check_array_alignment()
{
  typedef OverAligned<_Align> _Tp;
  static_assert(alignof(cxx14::array<_Tp, 4>) == _Align,
                "array 对齐必须等于元素对齐（GCC 6.4 基线）");
  static_assert(alignof(cxx14::array<_Tp, 4>) == alignof(::std::array<_Tp, 4>),
                "array 对齐必须与 ::std::array 一致");
  static_assert(sizeof(cxx14::array<_Tp, 4>) == sizeof(::std::array<_Tp, 4>),
                "array 大小必须与 ::std::array 一致");

  cxx14::array<_Tp, 4> __a;
  for (std::size_t __i = 0; __i < __a.size(); ++__i)
  {
    __a[__i] = _Tp(static_cast<int>(__i));
    expect_aligned<_Align>(&__a[__i], "array element");
  }
  EXPECT_EQ(&__a[0], __a.data());
  EXPECT_EQ(__a.front().value, 0);
  EXPECT_EQ(__a.back().value, 3);

  __a.at(1) = _Tp(9);
  EXPECT_EQ(__a[1].value, 9);

  cxx14::array<_Tp, 4> __copy(__a);
  for (std::size_t __i = 0; __i < __copy.size(); ++__i)
    expect_aligned<_Align>(&__copy[__i], "array copy");
  EXPECT_EQ(__copy[2].value, 2);
}

// ===========================================================================
// 3. 关联容器 / 适配器 / 大尺寸元素对齐 helper
// ===========================================================================
template <std::size_t _Align>
void check_ordered_assoc_alignment()
{
  typedef OverAligned<_Align> _Tp;

  cxx14::set<_Tp> __s;
  for (int __i = 0; __i < 8; ++__i)
    __s.insert(_Tp(__i));
  __s.insert(_Tp(3));
  __s.emplace(_Tp(9));
  for (auto __it = __s.begin(); __it != __s.end(); ++__it)
    expect_aligned<_Align>(&*__it, "set key");
  __s.erase(__s.begin());
  __s.insert(_Tp(100));
  for (auto __it = __s.begin(); __it != __s.end(); ++__it)
    expect_aligned<_Align>(&*__it, "set key after erase");
  cxx14::set<_Tp> __s_copy(__s);
  for (auto __it = __s_copy.begin(); __it != __s_copy.end(); ++__it)
    expect_aligned<_Align>(&*__it, "set copy");
  EXPECT_EQ(__s.size(), static_cast<std::size_t>(9));

  cxx14::multiset<_Tp> __ms;
  for (int __i = 0; __i < 6; ++__i)
    __ms.insert(_Tp(__i % 3));
  for (auto __it = __ms.begin(); __it != __ms.end(); ++__it)
    expect_aligned<_Align>(&*__it, "multiset key");
  EXPECT_EQ(__ms.size(), static_cast<std::size_t>(6));

  cxx14::map<int, _Tp> __mv;
  for (int __i = 0; __i < 8; ++__i)
    __mv[__i] = _Tp(10 + __i);
  for (auto __it = __mv.begin(); __it != __mv.end(); ++__it)
    expect_aligned<_Align>(&__it->second, "map mapped_type");
  __mv.erase(3);
  __mv[50] = _Tp(60);
  for (auto __it = __mv.begin(); __it != __mv.end(); ++__it)
    expect_aligned<_Align>(&__it->second, "map mapped_type after erase");
  cxx14::map<int, _Tp> __mv_copy(__mv);
  cxx14::map<int, _Tp> __mv_moved(cxx14::move(__mv_copy));
  for (auto __it = __mv_moved.begin(); __it != __mv_moved.end(); ++__it)
    expect_aligned<_Align>(&__it->second, "map tag move");
  EXPECT_EQ(__mv_moved.size(), __mv.size());

  cxx14::map<_Tp, int> __mk;
  for (int __i = 0; __i < 8; ++__i)
    __mk[_Tp(__i)] = __i;
  for (auto __it = __mk.begin(); __it != __mk.end(); ++__it)
    expect_aligned<_Align>(&__it->first, "map key");
  EXPECT_EQ(__mk.at(_Tp(4)), 4);

  cxx14::multimap<int, _Tp> __mm;
  for (int __i = 0; __i < 6; ++__i)
    __mm.insert(cxx14::pair<const int, _Tp>(__i % 2, _Tp(20 + __i)));
  for (auto __it = __mm.begin(); __it != __mm.end(); ++__it)
    expect_aligned<_Align>(&__it->second, "multimap mapped_type");
  EXPECT_EQ(__mm.size(), static_cast<std::size_t>(6));
}

template <std::size_t _Align>
void check_unordered_alignment()
{
  typedef OverAligned<_Align> _Tp;
  typedef OverAlignedHash<_Align> _Hash;

  cxx14::unordered_set<_Tp, _Hash> __us;
  for (int __i = 0; __i < 24; ++__i)
    __us.insert(_Tp(__i));
  __us.emplace(_Tp(100));
  __us.rehash(128);
  __us.reserve(200);
  for (auto __it = __us.begin(); __it != __us.end(); ++__it)
    expect_aligned<_Align>(&*__it, "unordered_set key");
  __us.erase(__us.begin());
  cxx14::unordered_set<_Tp, _Hash> __us_copy(__us);
  for (auto __it = __us_copy.begin(); __it != __us_copy.end(); ++__it)
    expect_aligned<_Align>(&*__it, "unordered_set copy");
  cxx14::unordered_set<_Tp, _Hash> __us_moved(cxx14::move(__us_copy));
  for (auto __it = __us_moved.begin(); __it != __us_moved.end(); ++__it)
    expect_aligned<_Align>(&*__it, "unordered_set tag move");
  EXPECT_EQ(__us_moved.size(), __us.size());

  cxx14::unordered_multiset<_Tp, _Hash> __ums;
  for (int __i = 0; __i < 6; ++__i)
    __ums.insert(_Tp(__i % 3));
  for (auto __it = __ums.begin(); __it != __ums.end(); ++__it)
    expect_aligned<_Align>(&*__it, "unordered_multiset key");
  EXPECT_EQ(__ums.size(), static_cast<std::size_t>(6));

  cxx14::unordered_map<int, _Tp> __um;
  for (int __i = 0; __i < 12; ++__i)
    __um[__i] = _Tp(40 + __i);
  for (auto __it = __um.begin(); __it != __um.end(); ++__it)
    expect_aligned<_Align>(&__it->second, "unordered_map mapped_type");
  EXPECT_EQ(__um.at(5).value, 45);

  cxx14::unordered_map<_Tp, int, _Hash> __umk;
  for (int __i = 0; __i < 12; ++__i)
    __umk[_Tp(__i)] = __i;
  for (auto __it = __umk.begin(); __it != __umk.end(); ++__it)
    expect_aligned<_Align>(&__it->first, "unordered_map key");
  EXPECT_EQ(__umk.at(_Tp(7)), 7);

  cxx14::unordered_multimap<int, _Tp> __umm;
  for (int __i = 0; __i < 6; ++__i)
    __umm.insert(cxx14::pair<const int, _Tp>(__i % 2, _Tp(70 + __i)));
  for (auto __it = __umm.begin(); __it != __umm.end(); ++__it)
    expect_aligned<_Align>(&__it->second, "unordered_multimap mapped_type");
  EXPECT_EQ(__umm.size(), static_cast<std::size_t>(6));
}

template <std::size_t _Align>
void check_adaptors_alignment()
{
  typedef OverAligned<_Align> _Tp;

  cxx14::stack<_Tp> __st;
  for (int __i = 0; __i < 8; ++__i)
    __st.push(_Tp(__i));
  __st.emplace(30);
  for (int __i = 0; __i < 9; ++__i)
  {
    expect_aligned<_Align>(&__st.top(), "stack top");
    __st.pop();
  }
  EXPECT_EQ(__st.empty(), true);

  cxx14::queue<_Tp> __q;
  for (int __i = 0; __i < 8; ++__i)
    __q.push(_Tp(__i));
  __q.emplace(40);
  for (int __i = 0; __i < 9; ++__i)
  {
    expect_aligned<_Align>(&__q.front(), "queue front");
    expect_aligned<_Align>(&__q.back(), "queue back");
    __q.pop();
  }
  EXPECT_EQ(__q.empty(), true);

  cxx14::priority_queue<_Tp> __pq;
  for (int __i = 0; __i < 10; ++__i)
    __pq.push(_Tp(__i * 3 % 7));
  for (int __i = 0; __i < 10; ++__i)
  {
    expect_aligned<_Align>(&__pq.top(), "priority_queue top");
    __pq.pop();
  }
  EXPECT_EQ(__pq.empty(), true);
}

template <std::size_t _Align>
void check_large_over_aligned()
{
  typedef LargeOverAligned<_Align> _Tp;
  typedef LargeOverAlignedHash<_Align> _Hash;
  static_assert(sizeof(_Tp) > 512,
                "大尺寸 over-aligned 元素须超过 deque 的 512 字节节点容量");

  cxx14::vector<_Tp> __v;
  __v.reserve(3);
  for (int __i = 0; __i < 3; ++__i)
    __v.push_back(_Tp(__i));
  __v.emplace_back(3);
  for (std::size_t __i = 0; __i < __v.size(); ++__i)
    expect_aligned<_Align>(&__v[__i], "large vector");

  cxx14::deque<_Tp> __d;
  for (int __i = 0; __i < 4; ++__i)
    __d.push_back(_Tp(__i));
  __d.emplace_front(9);
  for (std::size_t __i = 0; __i < __d.size(); ++__i)
    expect_aligned<_Align>(&__d[__i], "large deque");

  cxx14::list<_Tp> __l;
  for (int __i = 0; __i < 3; ++__i)
    __l.push_back(_Tp(__i));
  for (auto __it = __l.begin(); __it != __l.end(); ++__it)
    expect_aligned<_Align>(&*__it, "large list");

  cxx14::map<int, _Tp> __m;
  for (int __i = 0; __i < 3; ++__i)
    __m[__i] = _Tp(__i + 5);
  for (auto __it = __m.begin(); __it != __m.end(); ++__it)
    expect_aligned<_Align>(&__it->second, "large map mapped_type");

  cxx14::unordered_set<_Tp, _Hash> __us;
  for (int __i = 0; __i < 4; ++__i)
    __us.insert(_Tp(__i));
  for (auto __it = __us.begin(); __it != __us.end(); ++__it)
    expect_aligned<_Align>(&*__it, "large unordered_set");

  cxx14::priority_queue<_Tp> __pq;
  for (int __i = 0; __i < 4; ++__i)
    __pq.push(_Tp(__i));
  for (int __i = 0; __i < 4; ++__i)
  {
    expect_aligned<_Align>(&__pq.top(), "large priority_queue");
    __pq.pop();
  }

  EXPECT_EQ(__v.size(), static_cast<std::size_t>(4));
  EXPECT_EQ(__d.size(), static_cast<std::size_t>(5));
  EXPECT_EQ(__l.size(), static_cast<std::size_t>(3));
  EXPECT_EQ(__m.size(), static_cast<std::size_t>(3));
  EXPECT_EQ(__us.size(), static_cast<std::size_t>(4));
}

// ===========================================================================
// 4. TLS：用户侧 thread_local 容器（每线程独立实例）
// ===========================================================================
thread_local cxx14::vector<int> g_tls_vector;
thread_local cxx14::map<int, int> g_tls_map;

struct TlsSnapshot
{
  std::size_t vec_size;
  int vec_sum;
  std::size_t map_size;
  int map_first;
  int arr_sum;
};

TlsSnapshot tls_worker(int __base, int __count)
{
  thread_local cxx14::array<int, 3> __arr;
  g_tls_vector.clear();
  for (int __i = 0; __i < __count; ++__i)
    g_tls_vector.push_back(__base + __i);
  g_tls_map.clear();
  g_tls_map[__base] = __base * 10;
  g_tls_map[__base + 1] = __base * 10 + 1;
  __arr[0] = __base;
  __arr[1] = __base + 1;
  __arr[2] = __base + 2;

  TlsSnapshot __s;
  __s.vec_size = g_tls_vector.size();
  __s.vec_sum = 0;
  for (std::size_t __i = 0; __i < g_tls_vector.size(); ++__i)
    __s.vec_sum += g_tls_vector[__i];
  __s.map_size = g_tls_map.size();
  __s.map_first = g_tls_map[__base];
  __s.arr_sum = __arr[0] + __arr[1] + __arr[2];

  EXPECT_EQ(g_tls_vector.size(), static_cast<std::size_t>(__count));
  EXPECT_EQ(g_tls_vector.front(), __base);
  EXPECT_EQ(g_tls_vector.back(), __base + __count - 1);
  EXPECT_EQ(g_tls_map.size(), static_cast<std::size_t>(2));
  EXPECT_EQ(g_tls_map[__base], __base * 10);
  EXPECT_EQ(g_tls_map[__base + 1], __base * 10 + 1);
  EXPECT_EQ(__arr[0], __base);
  EXPECT_EQ(__arr[1], __base + 1);
  EXPECT_EQ(__arr[2], __base + 2);
  return __s;
}

} // namespace

// ===========================================================================
// 5. 对拍用例
// ===========================================================================

// CONTRACT: container-sequences:132
TEST(ContainerCxx14AlignAttrTls, VectorKeepsOverAlignedElementAlignment)
{
  check_vector_alignment<16>();
  check_vector_alignment<32>();
  check_vector_alignment<64>();
  check_vector_alignment<128>();
  check_vector_alignment<256>();
  static_assert(alignof(OverAligned<256>) == 256, "测试类型对齐");
}

// CONTRACT: container-sequences:132
TEST(ContainerCxx14AlignAttrTls, DequeKeepsOverAlignedElementAlignment)
{
  check_deque_alignment<16>();
  check_deque_alignment<32>();
  check_deque_alignment<64>();
  check_deque_alignment<128>();
  check_deque_alignment<256>();
  static_assert(alignof(OverAligned<128>) == 128, "测试类型对齐");
}

// CONTRACT: container-sequences:132
TEST(ContainerCxx14AlignAttrTls, NodeSequenceContainersKeepOverAlignedElementAlignment)
{
  check_list_alignment<16>();
  check_list_alignment<32>();
  check_list_alignment<64>();
  check_list_alignment<128>();
  check_list_alignment<256>();
  check_forward_list_alignment<16>();
  check_forward_list_alignment<32>();
  check_forward_list_alignment<64>();
  check_forward_list_alignment<128>();
  check_forward_list_alignment<256>();
  static_assert(alignof(OverAligned<64>) == 64, "测试类型对齐");
}

// CONTRACT: container-sequences:132
TEST(ContainerCxx14AlignAttrTls, ArrayKeepsOverAlignedElementAlignmentAndLayout)
{
  check_array_alignment<16>();
  check_array_alignment<32>();
  check_array_alignment<64>();
  check_array_alignment<128>();
  check_array_alignment<256>();
}

// CONTRACT: container-sequences:132
// CONTRACT: container-associative:41
TEST(ContainerCxx14AlignAttrTls, OrderedAssociativeContainersKeepOverAlignedElementAlignment)
{
  check_ordered_assoc_alignment<16>();
  check_ordered_assoc_alignment<32>();
  check_ordered_assoc_alignment<64>();
  check_ordered_assoc_alignment<128>();
  check_ordered_assoc_alignment<256>();
  static_assert(alignof(OverAligned<32>) == 32, "测试类型对齐");
}

// CONTRACT: container-sequences:132
// CONTRACT: container-associative:41
TEST(ContainerCxx14AlignAttrTls, UnorderedContainersKeepOverAlignedElementAlignment)
{
  check_unordered_alignment<16>();
  check_unordered_alignment<32>();
  check_unordered_alignment<64>();
  check_unordered_alignment<128>();
  check_unordered_alignment<256>();
  static_assert(alignof(OverAligned<128>) == 128, "测试类型对齐");
}

// CONTRACT: container-sequences:132
// CONTRACT: container-associative:41
TEST(ContainerCxx14AlignAttrTls, AdaptorsKeepOverAlignedElementAlignment)
{
  check_adaptors_alignment<16>();
  check_adaptors_alignment<32>();
  check_adaptors_alignment<64>();
  check_adaptors_alignment<128>();
  check_adaptors_alignment<256>();
  static_assert(alignof(OverAligned<16>) == 16, "测试类型对齐");
}

// CONTRACT: container-sequences:132
// CONTRACT: container-associative:41
TEST(ContainerCxx14AlignAttrTls, LargeOverAlignedElementsKeepAlignment)
{
  check_large_over_aligned<64>();
  check_large_over_aligned<256>();
  static_assert(alignof(LargeOverAligned<256>) == 256, "大尺寸测试类型对齐");
}

// CONTRACT: container-sequences:132
// CONTRACT: container-associative:41
TEST(ContainerCxx14AlignAttrTls, ContainerObjectAlignmentIsNatural)
{
  static_assert(alignof(cxx14::vector<int>) == alignof(void *), "vector 对象自然对齐");
  static_assert(alignof(cxx14::deque<int>) == alignof(void *), "deque 对象自然对齐");
  static_assert(alignof(cxx14::list<int>) == alignof(void *), "list 对象自然对齐");
  static_assert(alignof(cxx14::forward_list<int>) == alignof(void *), "forward_list 对象自然对齐");
  static_assert(alignof(cxx14::set<int>) == alignof(void *), "set 对象自然对齐");
  static_assert(alignof(cxx14::multiset<int>) == alignof(void *), "multiset 对象自然对齐");
  static_assert(alignof(cxx14::map<int, int>) == alignof(void *), "map 对象自然对齐");
  static_assert(alignof(cxx14::multimap<int, int>) == alignof(void *), "multimap 对象自然对齐");
  static_assert(alignof(cxx14::unordered_set<int>) == alignof(void *), "unordered_set 对象自然对齐");
  static_assert(alignof(cxx14::unordered_multiset<int>) == alignof(void *), "unordered_multiset 对象自然对齐");
  static_assert(alignof(cxx14::unordered_map<int, int>) == alignof(void *), "unordered_map 对象自然对齐");
  static_assert(alignof(cxx14::unordered_multimap<int, int>) == alignof(void *), "unordered_multimap 对象自然对齐");

  static_assert(alignof(cxx14::vector<int>) == alignof(::std::vector<int>), "vector 对齐与 ::std 一致");
  static_assert(alignof(cxx14::deque<int>) == alignof(::std::deque<int>), "deque 对齐与 ::std 一致");
  static_assert(alignof(cxx14::list<int>) == alignof(::std::list<int>), "list 对齐与 ::std 一致");
  static_assert(alignof(cxx14::forward_list<int>) == alignof(::std::forward_list<int>), "forward_list 对齐与 ::std 一致");
  static_assert(alignof(cxx14::set<int>) == alignof(::std::set<int>), "set 对齐与 ::std 一致");
  static_assert(alignof(cxx14::multiset<int>) == alignof(::std::multiset<int>), "multiset 对齐与 ::std 一致");
  static_assert(alignof(cxx14::map<int, int>) == alignof(::std::map<int, int>), "map 对齐与 ::std 一致");
  static_assert(alignof(cxx14::multimap<int, int>) == alignof(::std::multimap<int, int>), "multimap 对齐与 ::std 一致");
  static_assert(alignof(cxx14::unordered_set<int>) == alignof(::std::unordered_set<int>), "unordered_set 对齐与 ::std 一致");
  static_assert(alignof(cxx14::unordered_multiset<int>) == alignof(::std::unordered_multiset<int>), "unordered_multiset 对齐与 ::std 一致");
  static_assert(alignof(cxx14::unordered_map<int, int>) == alignof(::std::unordered_map<int, int>), "unordered_map 对齐与 ::std 一致");
  static_assert(alignof(cxx14::unordered_multimap<int, int>) == alignof(::std::unordered_multimap<int, int>), "unordered_multimap 对齐与 ::std 一致");

  static_assert(alignof(cxx14::stack<int>) == alignof(cxx14::deque<int>), "stack 对齐继承底层 deque");
  static_assert(alignof(cxx14::queue<int>) == alignof(cxx14::deque<int>), "queue 对齐继承底层 deque");
  static_assert(alignof(cxx14::priority_queue<int>) == alignof(cxx14::vector<int>), "priority_queue 对齐继承底层 vector");
  static_assert(alignof(cxx14::array<OverAligned<64>, 2>) == alignof(::std::array<OverAligned<64>, 2>), "array 对齐与 ::std 一致");
  static_assert(alignof(cxx14::array<OverAligned<64>, 2>) == 64, "array 对齐等于元素对齐");

  cxx14::array<OverAligned<64>, 2> __a;
  __a[0] = OverAligned<64>(1);
  __a[1] = OverAligned<64>(2);
  expect_aligned<64>(&__a[0], "array<OverAligned<64>>");
  EXPECT_EQ(&__a[1] - &__a[0], static_cast<std::ptrdiff_t>(1));
  EXPECT_EQ(__a[1].value, 2);
}

// CONTRACT: container-sequences:133
TEST(ContainerCxx14AlignAttrTls, AtOutOfRangeThrowsAndPublicSurfaceIsAttributeClean)
{
  // at() 的 noexcept 规格与 ::std 对拍；容器公开头无 [[noreturn]]/[[deprecated]]/
  // [[carries_dependency]] 消费点，本 TU 以 -Werror -Wall -Wextra -pedantic-errors
  // 编译即"零属性误用/零告警"的严格档证据。
  static_assert(noexcept(::std::declval<cxx14::vector<int>&>().at(0)) ==
                noexcept(::std::declval<::std::vector<int>&>().at(0)),
                "vector::at noexcept 规格与 ::std 一致");
  static_assert(noexcept(::std::declval<const cxx14::vector<int>&>().at(0)) ==
                noexcept(::std::declval<const ::std::vector<int>&>().at(0)),
                "const vector::at noexcept 规格与 ::std 一致");
  static_assert(noexcept(::std::declval<cxx14::deque<int>&>().at(0)) ==
                noexcept(::std::declval<::std::deque<int>&>().at(0)),
                "deque::at noexcept 规格与 ::std 一致");
  static_assert(noexcept(::std::declval<cxx14::array<int, 2>&>().at(0)) ==
                noexcept(::std::declval<::std::array<int, 2>&>().at(0)),
                "array::at noexcept 规格与 ::std 一致");
  static_assert(noexcept(::std::declval<cxx14::map<int, int>&>().at(0)) ==
                noexcept(::std::declval<::std::map<int, int>&>().at(0)),
                "map::at noexcept 规格与 ::std 一致");
  static_assert(noexcept(::std::declval<cxx14::unordered_map<int, int>&>().at(0)) ==
                noexcept(::std::declval<::std::unordered_map<int, int>&>().at(0)),
                "unordered_map::at noexcept 规格与 ::std 一致");

  cxx14::vector<int> __v;
  __v.push_back(10);
  __v.push_back(20);
  __v.at(0) = 15;
  EXPECT_EQ(__v.at(1), 20);
  EXPECT_THROW(__v.at(2), std::out_of_range);
  const cxx14::vector<int>& __cv = __v;
  EXPECT_EQ(__cv.at(0), 15);
  EXPECT_THROW(__cv.at(2), std::out_of_range);

  cxx14::deque<int> __d;
  __d.push_back(1);
  __d.push_back(2);
  __d.at(0) = 3;
  EXPECT_EQ(__d.at(0), 3);
  EXPECT_THROW(__d.at(2), std::out_of_range);
  const cxx14::deque<int>& __cd = __d;
  EXPECT_EQ(__cd.at(1), 2);
  EXPECT_THROW(__cd.at(2), std::out_of_range);

  cxx14::array<int, 2> __a = {{4, 5}};
  __a.at(1) = 6;
  EXPECT_EQ(__a.at(1), 6);
  EXPECT_THROW(__a.at(2), std::out_of_range);
  const cxx14::array<int, 2>& __ca = __a;
  EXPECT_EQ(__ca.at(0), 4);
  EXPECT_THROW(__ca.at(2), std::out_of_range);

  cxx14::map<int, int> __m;
  __m[1] = 11;
  __m[2] = 22;
  __m.at(1) = 12;
  EXPECT_EQ(__m.at(1), 12);
  EXPECT_EQ(__m.at(2), 22);
  EXPECT_THROW(__m.at(3), std::out_of_range);
  const cxx14::map<int, int>& __cm = __m;
  EXPECT_EQ(__cm.at(2), 22);
  EXPECT_THROW(__cm.at(3), std::out_of_range);

  cxx14::unordered_map<int, int> __um;
  __um[5] = 50;
  __um.at(5) = 51;
  EXPECT_EQ(__um.at(5), 51);
  EXPECT_THROW(__um.at(6), std::out_of_range);
  const cxx14::unordered_map<int, int>& __cum = __um;
  EXPECT_EQ(__cum.at(5), 51);
  EXPECT_THROW(__cum.at(6), std::out_of_range);
}

// CONTRACT: container-sequences:134
TEST(ContainerCxx14AlignAttrTls, UserThreadLocalContainersArePerThread)
{
  // 主线程先写入自己的 thread_local 容器状态。
  g_tls_vector.clear();
  g_tls_vector.push_back(7);
  g_tls_vector.push_back(11);
  g_tls_map.clear();
  g_tls_map[1] = 100;

  TlsSnapshot __a;
  TlsSnapshot __b;
  std::thread __t1([&__a]() { __a = tls_worker(10, 3); });
  std::thread __t2([&__b]() { __b = tls_worker(30, 5); });
  __t1.join();
  __t2.join();

  // 工作线程 1：vec={10,11,12}，map={10:100,11:101}，arr={10,11,12}
  EXPECT_EQ(__a.vec_size, static_cast<std::size_t>(3));
  EXPECT_EQ(__a.vec_sum, 10 + 11 + 12);
  EXPECT_EQ(__a.map_size, static_cast<std::size_t>(2));
  EXPECT_EQ(__a.map_first, 100);
  EXPECT_EQ(__a.arr_sum, 10 + 11 + 12);
  // 工作线程 2：vec={30..34}，map={30:300,31:301}，arr={30,31,32}
  EXPECT_EQ(__b.vec_size, static_cast<std::size_t>(5));
  EXPECT_EQ(__b.vec_sum, 30 + 31 + 32 + 33 + 34);
  EXPECT_EQ(__b.map_size, static_cast<std::size_t>(2));
  EXPECT_EQ(__b.map_first, 300);
  EXPECT_EQ(__b.arr_sum, 30 + 31 + 32);

  // 主线程对象保持原值：既未被工作线程清空，也未插入工作线程的键。
  EXPECT_EQ(g_tls_vector.size(), static_cast<std::size_t>(2));
  EXPECT_EQ(g_tls_vector[0], 7);
  EXPECT_EQ(g_tls_vector[1], 11);
  EXPECT_EQ(g_tls_map.size(), static_cast<std::size_t>(1));
  EXPECT_EQ(g_tls_map[1], 100);
  EXPECT_EQ(g_tls_map.count(10), static_cast<std::size_t>(0));
  EXPECT_EQ(g_tls_map.count(30), static_cast<std::size_t>(0));
}
