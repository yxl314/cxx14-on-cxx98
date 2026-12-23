// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// container 1.1.9 跨 TU 链接/ODR 与默认比较器/默认实参用例的第二翻译单元。
// 本地 helper，仅与 container_cxx14_linkage_test.cpp 链接为同一测试可执行文件
// （tests/CMakeLists.txt 按 <stem>_test_*.cpp 自动收拢）。

#include "container_cxx14_linkage_shared.hpp"

#include <cxx14/type_traits/type_traits.hpp>

namespace container_linkage_test
{

// 与主 TU 相同的公开特化取地址表；若某个实体不是 inline 或未跨 TU 合并为
// 单一实体，跨 TU 地址比较会失败（或在链接期出现重复强符号）。
const AddressTable& tu2_addresses()
{
  static const AddressTable __t = {
      static_cast<bool (*)(const cxx14::array<int, 3>&,
                           const cxx14::array<int, 3>&)>(&cxx14::operator==),
      static_cast<bool (*)(const cxx14::array<int, 3>&,
                           const cxx14::array<int, 3>&)>(&cxx14::operator<),
      static_cast<bool (*)(const cxx14::vector<int>&,
                           const cxx14::vector<int>&)>(&cxx14::operator==),
      static_cast<bool (*)(const cxx14::vector<int>&,
                           const cxx14::vector<int>&)>(&cxx14::operator<),
      static_cast<bool (*)(const cxx14::deque<int>&,
                           const cxx14::deque<int>&)>(&cxx14::operator==),
      static_cast<bool (*)(const cxx14::list<int>&,
                           const cxx14::list<int>&)>(&cxx14::operator==),
      static_cast<bool (*)(const cxx14::forward_list<int>&,
                           const cxx14::forward_list<int>&)>(&cxx14::operator==),
      static_cast<bool (*)(const cxx14::map<int, int>&,
                           const cxx14::map<int, int>&)>(&cxx14::operator==),
      static_cast<bool (*)(const cxx14::map<int, int>&,
                           const cxx14::map<int, int>&)>(&cxx14::operator<),
      static_cast<bool (*)(const cxx14::set<int>&, const cxx14::set<int>&)>(
          &cxx14::operator<),
      static_cast<bool (*)(const cxx14::unordered_map<int, int>&,
                           const cxx14::unordered_map<int, int>&)>(
          &cxx14::operator==),
      static_cast<bool (*)(const cxx14::unordered_set<int>&,
                           const cxx14::unordered_set<int>&)>(
          &cxx14::operator==),
      static_cast<void (*)(cxx14::array<int, 3>&, cxx14::array<int, 3>&)>(
          &cxx14::swap),
      static_cast<void (*)(cxx14::vector<int>&, cxx14::vector<int>&)>(
          &cxx14::swap),
      static_cast<void (*)(cxx14::deque<int>&, cxx14::deque<int>&)>(
          &cxx14::swap),
      static_cast<void (*)(cxx14::list<int>&, cxx14::list<int>&)>(
          &cxx14::swap),
      static_cast<void (*)(cxx14::forward_list<int>&,
                           cxx14::forward_list<int>&)>(&cxx14::swap),
      static_cast<void (*)(cxx14::map<int, int>&, cxx14::map<int, int>&)>(
          &cxx14::swap),
      static_cast<void (*)(cxx14::set<int>&, cxx14::set<int>&)>(&cxx14::swap),
      static_cast<void (*)(cxx14::unordered_map<int, int>&,
                           cxx14::unordered_map<int, int>&)>(&cxx14::swap),
      static_cast<void (*)(cxx14::unordered_set<int>&,
                           cxx14::unordered_set<int>&)>(&cxx14::swap),
      static_cast<void (*)(cxx14::queue<int>&, cxx14::queue<int>&)>(
          &cxx14::swap),
      static_cast<void (*)(cxx14::stack<int>&, cxx14::stack<int>&)>(
          &cxx14::swap),
      static_cast<void (*)(cxx14::priority_queue<int>&,
                           cxx14::priority_queue<int>&)>(&cxx14::swap),
      static_cast<int& (*)(cxx14::array<int, 3>&)>(&cxx14::get<0, int, 3>),
      &cxx14::less<int>::operator(),
      static_cast<void (cxx14::vector<int>::*)(const int&)>(
          &cxx14::vector<int>::push_back),
      static_cast<cxx14::vector<int>::size_type (cxx14::vector<int>::*)()
                      const>(&cxx14::vector<int>::size),
      static_cast<void (cxx14::priority_queue<int>::*)(const int&)>(
          &cxx14::priority_queue<int>::push),
      static_cast<const int& (cxx14::priority_queue<int>::*)() const>(
          &cxx14::priority_queue<int>::top),
      static_cast<void (cxx14::priority_queue<int>::*)(
          cxx14::priority_queue<int>&)>(&cxx14::priority_queue<int>::swap),
  };
  return __t;
}

bool tu2_less_orders(int __a, int __b)
{
  cxx14::less<int> __cmp;
  return __cmp(__a, __b);
}

bool tu2_map_with_public_less_orders_keys()
{
  cxx14::less<int> __cmp;
  cxx14::map<int, int> __m(__cmp);
  __m[5] = 50;
  __m[1] = 10;
  __m[3] = 30;
  cxx14::map<int, int>::const_iterator __it = __m.begin();
  if (__m.size() != 3u || __it == __m.end() || __it->first != 1)
    return false;
  ++__it;
  if (__it == __m.end() || __it->first != 3)
    return false;
  ++__it;
  if (__it == __m.end() || __it->first != 5)
    return false;
  ++__it;
  return __it == __m.end();
}

bool tu2_set_with_public_less_orders_keys()
{
  cxx14::less<int> __cmp;
  cxx14::set<int> __s(__cmp);
  __s.insert(8);
  __s.insert(2);
  __s.insert(5);
  cxx14::set<int>::const_iterator __it = __s.begin();
  if (__s.size() != 3u || __it == __s.end() || *__it != 2)
    return false;
  ++__it;
  if (__it == __s.end() || *__it != 5)
    return false;
  ++__it;
  if (__it == __s.end() || *__it != 8)
    return false;
  ++__it;
  return __it == __s.end();
}

cxx14::map<int, int> tu2_make_map_with_public_less()
{
  cxx14::less<int> __cmp;
  cxx14::map<int, int> __m(__cmp);
  __m[4] = 40;
  __m[2] = 20;
  return __m;
}

void tu2_swap_vectors(cxx14::vector<int>& __a, cxx14::vector<int>& __b)
{
  cxx14::swap(__a, __b);
}

void tu2_swap_maps(cxx14::map<int, int>& __a, cxx14::map<int, int>& __b)
{
  cxx14::swap(__a, __b);
}

void tu2_swap_pqs(cxx14::priority_queue<int>& __a,
                  cxx14::priority_queue<int>& __b)
{
  cxx14::swap(__a, __b);
}

void tu2_swap_queues(cxx14::queue<int>& __a, cxx14::queue<int>& __b)
{
  cxx14::swap(__a, __b);
}

std::size_t tu2_unordered_bucket_count(
    const cxx14::unordered_map<int, int>& __m)
{
  return __m.bucket_count();
}

bool tu2_unordered_lookup(const cxx14::unordered_map<int, int>& __m, int __key,
                          int* __output)
{
  cxx14::unordered_map<int, int>::const_iterator __it = __m.find(__key);
  if (__it == __m.end())
    return false;
  *__output = __it->second;
  return true;
}

bool tu2_unordered_set_contains(int __count, int __probe)
{
  cxx14::unordered_set<int> __s;
  for (int __i = 0; __i < __count; ++__i)
    __s.insert(__i * 7 + 1);
  return __s.size() == static_cast<std::size_t>(__count)
         && __s.find(__probe) != __s.end();
}

int tu2_default_arg_vector_value()
{
  cxx14::vector<int> __v(4);
  return __v[0] * 100 + static_cast<int>(__v.size());
}

int tu2_default_arg_deque_value()
{
  cxx14::deque<int> __d;
  __d.resize(3);
  return __d[0] * 100 + __d[2] * 10 + static_cast<int>(__d.size());
}

bool tu2_emplace_arities()
{
  cxx14::vector<Eight> __v;
  __v.emplace_back();
  __v.emplace_back(1, 2, 3, 4, 5, 6, 7, 8);

  cxx14::deque<Eight> __d;
  __d.emplace_back(1, 2, 3, 4, 5, 6, 7, 8);
  __d.emplace_front();

  cxx14::list<Eight> __l;
  __l.emplace_back(1, 2, 3, 4, 5, 6, 7, 8);
  __l.emplace(__l.begin());

  cxx14::forward_list<Eight> __f;
  __f.emplace_front(1, 2, 3, 4, 5, 6, 7, 8);
  __f.emplace_after(__f.before_begin());

  cxx14::map<int, int> __m;
  __m.emplace(1, 10);
  __m.emplace(2, 20);

  cxx14::set<int> __s;
  __s.emplace(7);

  return __v.size() == 2u && __v[0].sum == 0 && __v[1].sum == 36
         && __d.size() == 2u && __d[0].sum == 0 && __d[1].sum == 36
         && __l.size() == 2u && __l.front().sum == 0 && __l.back().sum == 36
         && !__f.empty() && __f.front().sum == 0
         && __m.size() == 2u && __m[1] == 10 && __m[2] == 20
         && __s.size() == 1u && __s.count(7) == 1u;
}

} // namespace container_linkage_test
