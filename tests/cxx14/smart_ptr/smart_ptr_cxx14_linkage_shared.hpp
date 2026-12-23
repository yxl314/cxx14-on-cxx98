// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// smart_ptr 1.1.9 声明 / 链接 / ODR 跨 TU 用例共享声明（本地 helper，仅被
// smart_ptr_cxx14_linkage_test.cpp 与 smart_ptr_cxx14_linkage_test_tu2.cpp
// 包含；tests/CMakeLists.txt 按 <stem>_test_*.cpp 自动把 tu2 链入同一目标）。
//
// 覆盖（契约 §1 L 组 #L1–#L6）：
// - L1：公开 inline/模板实体与成员函数跨 TU 同一实体（hash/less 的
//   operator()、成员模板比较运算符、swap、pointer_cast、make_shared/
//   make_unique、atomic_is_lock_free、shared_ptr::get/use_count、
//   unique_ptr::get/release；连同 P0-2 后继承自基类的 owner_before）；
// - L2：P0-1 hash<unique_ptr> 的 C++14 Hash 嵌套 typedef 与哈希值；
// - L3：P0-2 shared_ptr::owner_before 继承基类 __shared_ptr/__weak_ptr 重载；
// - L4：P0-3 unique_ptr → shared_ptr / __shared_ptr 接管构造约束（LWG 2399）；
// - L5：默认实参/模板默认实参跨 TU（make_shared/make_unique 0 元/1 元/数组，
//   unique_ptr<T> 的 _Dp = default_delete<T>，shared_ptr<T> 的默认锁策略）；
// - L6：using 声明、无隐藏友元依赖与跨 TU 调用（cxx14::memory::make_unique、
//   非成员比较运算符模板、swap 的 using）。

#ifndef CXX14_TEST_SMART_PTR_CXX14_LINKAGE_SHARED_HPP
#define CXX14_TEST_SMART_PTR_CXX14_LINKAGE_SHARED_HPP 1

#include <cxx14/smart_ptr/smart_ptr.hpp>

#include <cstddef>
#include <functional>

namespace smart_ptr_linkage_test
{

// 公开 inline/模板实体与公开成员函数的精确地址表。
// 所有函数指针/成员指针类型均只由公开聚合头与《接口属性审查范围》允许的
// 1.1.9 复核对象（__shared_ptr/__weak_ptr 基类重载）构成。
struct AddressTable
{
  // 工厂与转换模板（inline 函数模板）。
  cxx14::shared_ptr<int> (*make_shared_int)();
  cxx14::shared_ptr<int> (*make_shared_int_arg)(const int&);
  cxx14::rvalue<cxx14::unique_ptr<int> > (*make_unique_int)();
  cxx14::rvalue<cxx14::unique_ptr<int> > (*make_unique_int_arg)(const int&);
  cxx14::rvalue<cxx14::unique_ptr<int[]> > (*make_unique_array)(std::size_t);
  cxx14::shared_ptr<int> (*static_pointer_cast_int)(
      const cxx14::shared_ptr<void>&);
  cxx14::shared_ptr<const int> (*const_pointer_cast_const)(
      const cxx14::shared_ptr<int>&);
  // [util.smartptr.atomic] 自由函数模板。
  bool (*atomic_is_lock_free_int)(const cxx14::shared_ptr<int>*);
  // swap 非成员函数模板（shared/weak/unique）。
  void (*swap_shared_int)(cxx14::shared_ptr<int>&, cxx14::shared_ptr<int>&);
  void (*swap_weak_int)(cxx14::weak_ptr<int>&, cxx14::weak_ptr<int>&);
  void (*swap_unique_int)(cxx14::unique_ptr<int>&, cxx14::unique_ptr<int>&);
  // 非成员比较运算符模板（命名空间作用域 inline 函数模板，无隐藏友元）。
  bool (*eq_shared_int)(const cxx14::shared_ptr<int>&,
                        const cxx14::shared_ptr<int>&);
  bool (*lt_shared_int)(const cxx14::shared_ptr<int>&,
                        const cxx14::shared_ptr<int>&);
  bool (*eq_unique_int)(const cxx14::unique_ptr<int>&,
                        const cxx14::unique_ptr<int>&);
  bool (*lt_unique_int)(const cxx14::unique_ptr<int>&,
                        const cxx14::unique_ptr<int>&);
  // P0-2：shared_ptr 不再自有声明，owner_before 两重载直接继承自
  // __shared_ptr 基类（GCC 6.4 shared_ptr.h 同形；基类声明见
  // shared_ptr_base.h:1447/1452）。此处以基类成员指针类型取址，
  // 修复前（自有转发器遮蔽基类）无法解析到此类型。
  bool (cxx14::__shared_ptr<int>::*owner_before_shared_base)(
      const cxx14::__shared_ptr<int>&) const;
  bool (cxx14::__shared_ptr<int>::*owner_before_weak_base)(
      const cxx14::__weak_ptr<int>&) const;
  // 特化库设施：hash / less / owner_less 的成员 operator()。
  decltype(&cxx14::hash<cxx14::shared_ptr<int> >::operator()) hash_shared_int;
  decltype(&cxx14::hash<cxx14::unique_ptr<int> >::operator()) hash_unique_int;
  decltype(&cxx14::less<cxx14::shared_ptr<int> >::operator()) less_shared_int;
  // 公开成员函数（模板类成员；取同一特化成员地址）。
  decltype(&cxx14::shared_ptr<int>::get) shared_get;
  decltype(&cxx14::shared_ptr<int>::use_count) shared_use_count;
  decltype(&cxx14::unique_ptr<int>::get) unique_get;
  decltype(&cxx14::unique_ptr<int>::release) unique_release;
};

// 主 TU 侧取地址表（定义在主测试 TU，与 tu2 的 tu2_addresses() 逐项比较）。
AddressTable main_addresses();

// 辅助 TU 侧取地址表（定义在 tu2 TU）。
const AddressTable& tu2_addresses();

// 辅助 TU 侧默认实参/模板默认实参跨 TU 调用点。
void tu2_transfer_unique(cxx14::unique_ptr<int>& __dst,
                         cxx14::unique_ptr<int>& __src);
cxx14::shared_ptr<int> tu2_make_shared_int(int __v);
cxx14::shared_ptr<int> tu2_share_from_unique(int __v);
cxx14::shared_ptr<int[]> tu2_share_array_from_unique(int __n);
void tu2_swap_shared(cxx14::shared_ptr<int>& __a, cxx14::shared_ptr<int>& __b);
bool tu2_owner_before(const cxx14::shared_ptr<int>& __a,
                      const cxx14::shared_ptr<int>& __b);

} // namespace smart_ptr_linkage_test

#endif // CXX14_TEST_SMART_PTR_CXX14_LINKAGE_SHARED_HPP
