// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// algorithm 异常回退测试的分配器注入支撑（helper TU 共享声明）。
//
// 本头不属于 CTest 用例；它只声明「分配失败注入」状态访问器。operator
// new/delete 的替换与状态定义放在 exception_fallback_test_allocation.cpp
// （CMake 按 `<stem>_*.cpp` 自动链入 exception_fallback_test 目标）。
// 拆分理由：分配器替换若与测试体同 TU，GCC 14+ 在 -O1+ 会把替换版
// operator delete 内联到 `new` 调用点并误报 -Wmismatched-new-delete；
// 定义在独立 TU 后调用点无法内联，同时保持 new/delete 成对替换的标准形态。
#ifndef CXX14_TESTS_UNIT_ALGORITHM_EXCEPTION_FALLBACK_TEST_ALLOCATION_HPP
#define CXX14_TESTS_UNIT_ALGORITHM_EXCEPTION_FALLBACK_TEST_ALLOCATION_HPP 1

#include <cstddef>

namespace algorithm_test_allocation
{

// 是否让分配失败（守卫作用域内为 true）。
bool& failure_enabled();

// 0 = 所有分配都失败；否则只让 >= 该字节数的分配失败。
std::size_t& failure_min_bytes();

} // namespace algorithm_test_allocation

#endif // CXX14_TESTS_UNIT_ALGORITHM_EXCEPTION_FALLBACK_TEST_ALLOCATION_HPP
