// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// cxx14 伞头单头自足契约的共享声明（辅助 TU 机制）。
//
// 每个 selfsuff_test_<module>.cpp 辅助 TU 只包含一个模块聚合头
// <cxx14/<module>/<module>.hpp>，然后定义本文件声明的对应 probe。selfsuff_test.cpp
// 链接全部辅助 TU、逐个调用 probe；任一聚合头不自足（漏 include 前置模块），
// 对应辅助 TU 编译失败。这是编译期证据，不是运行期弱断言。
//
// 本头只声明普通函数，不包含任何 cxx14 头——保证辅助 TU 的 include 面
// 只有「自己那一个模块聚合头」。

#ifndef CXX14_TEST_UNIT_CXX14_SUPPORT_SELFSYFF_HPP
#define CXX14_TEST_UNIT_CXX14_SUPPORT_SELFSYFF_HPP

namespace cxx14_test_selfsuff
{

// 每个 probe 返回 1 表示该聚合头单独 include 后，本模块公开面可编译且
// 最小语义成立；返回 0 表示可观测量不符（运行期补齐编译期之外的语义）。
int algorithm_probe();
int atomic_probe();
int bitset_probe();
int chrono_probe();
int concurrency_probe();
int container_probe();
int error_probe();
int functional_probe();
int iterator_probe();
int memory_probe();
int move_probe();
int smart_ptr_probe();
int tuple_probe();
int typeindex_probe();
int type_traits_probe();
int utility_probe();
int variadic_probe();

} // namespace cxx14_test_selfsuff

#endif // CXX14_TEST_UNIT_CXX14_SUPPORT_SELFSYFF_HPP
