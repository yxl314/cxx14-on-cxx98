// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// smart_ptr 1.1.9 跨 TU 链接/ODR 用例（第二翻译单元）：
// - 对公开 inline 函数模板/运算符模板/成员函数取同一特化地址，与主 TU
//   比较，验证多个 TU 中地址一致（单一实体，无内部链接副本）；
// - 在第二 TU 以默认实参/模板默认实参调用公开 API，验证声明跨 TU 可见且
//   与主 TU 解析到同一实体；
// - 以基类成员指针取 owner_before，验证 P0-2 后其继承自 __shared_ptr
//   基类的两个重载（GCC 6.4 shared_ptr.h 同形）。

#include "smart_ptr_cxx14_linkage_shared.hpp"

#include <cstddef>
#include <functional>

namespace smart_ptr_linkage_test
{

const AddressTable& tu2_addresses()
{
  static const AddressTable table = {
      &cxx14::make_shared<int>,
      &cxx14::make_shared<int, int>,
      &cxx14::make_unique<int>,
      &cxx14::make_unique<int, int>,
      &cxx14::make_unique<int[]>,
      &cxx14::static_pointer_cast<int, void>,
      &cxx14::const_pointer_cast<const int, int>,
      &cxx14::atomic_is_lock_free<int>,
      &cxx14::swap<int>,
      &cxx14::swap<int>,
      &cxx14::swap<int, cxx14::default_delete<int> >,
      &cxx14::operator==<int, int>,
      &cxx14::operator< <int, int>,
      &cxx14::operator==<int, cxx14::default_delete<int>, int,
                         cxx14::default_delete<int> >,
      &cxx14::operator< <int, cxx14::default_delete<int>, int,
                        cxx14::default_delete<int> >,
      static_cast<bool (cxx14::__shared_ptr<int>::*)(
          const cxx14::__shared_ptr<int>&) const>(
          &cxx14::shared_ptr<int>::owner_before<int>),
      static_cast<bool (cxx14::__shared_ptr<int>::*)(
          const cxx14::__weak_ptr<int>&) const>(
          &cxx14::shared_ptr<int>::owner_before<int>),
      &cxx14::hash<cxx14::shared_ptr<int> >::operator(),
      &cxx14::hash<cxx14::unique_ptr<int> >::operator(),
      &cxx14::less<cxx14::shared_ptr<int> >::operator(),
      &cxx14::shared_ptr<int>::get,
      &cxx14::shared_ptr<int>::use_count,
      &cxx14::unique_ptr<int>::get,
      &cxx14::unique_ptr<int>::release,
  };
  return table;
}

void tu2_transfer_unique(cxx14::unique_ptr<int>& __dst,
                         cxx14::unique_ptr<int>& __src)
{
  __dst = cxx14::move(__src);
}

cxx14::shared_ptr<int> tu2_make_shared_int(int __v)
{
  return cxx14::make_shared<int>(__v);
}

cxx14::shared_ptr<int> tu2_share_from_unique(int __v)
{
  cxx14::unique_ptr<int> __u(new int(__v));
  return cxx14::shared_ptr<int>(cxx14::move(__u));
}

cxx14::shared_ptr<int[]> tu2_share_array_from_unique(int __n)
{
  cxx14::unique_ptr<int[]> __u(new int[__n]());
  __u[0] = 17;
  return cxx14::shared_ptr<int[]>(cxx14::move(__u));
}

void tu2_swap_shared(cxx14::shared_ptr<int>& __a, cxx14::shared_ptr<int>& __b)
{
  cxx14::swap(__a, __b);
}

bool tu2_owner_before(const cxx14::shared_ptr<int>& __a,
                      const cxx14::shared_ptr<int>& __b)
{
  return __a.owner_before(__b);
}

} // namespace smart_ptr_linkage_test
