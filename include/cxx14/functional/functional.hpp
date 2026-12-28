// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#ifndef CXX14_FUNCTIONAL_FUNCTIONAL_HPP
#define CXX14_FUNCTIONAL_FUNCTIONAL_HPP 1


#include <cxx14/functional/function_objects.hpp>
#include <cxx14/functional/result_of.hpp>
#include <cxx14/functional/invoke.hpp>
#include <cxx14/functional/reference_wrapper.hpp>
#include <cxx14/functional/mem_fn.hpp>
#include <cxx14/functional/bind.hpp>
#include <cxx14/functional/function.hpp>

namespace cxx14
{

using detail::functional::result_of;

namespace functional_contract
{

using detail::functional::result_of;
using detail::functional::_Weak_has;

}
}

#endif
