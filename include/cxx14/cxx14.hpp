// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。
//
#ifndef CXX14_CXX14_HPP
#define CXX14_CXX14_HPP 1

// cxx14/cxx14.hpp —— 伞头（唯一推荐的包含入口）
//
// 本库按模块组织（两级公开面）：使用者包含伞头或某个**模块聚合头**
// （<cxx14/<module>/<module>.hpp>）；不要直接包含细头或 detail/ 下的实现
// 细节——它们不承诺兼容。该纪律由 tools/check_layout.py 机器校验（ctest 里的
// layout_guard 用例）。

// 宏纪律：
//   跨头使用的内部实现宏统一收敛到 CXX14_DETAIL_ 前缀（如 CXX14_DETAIL_PP_*、
//   CXX14_DETAIL_ABI_* 等），属于实现细节、不承诺兼容；仅在本头内展开的
//   宏在该头末尾 #undef。公开能力宏的完整白名单（CXX14_VERSION* / CXX14_HAS_* /
//   CXX14_COMPILER_* / CXX14_ATOMIC_* / ATOMIC_* / CXX14_TYPELIST* /
//   CXX14_STATIC_ASSERT* 等）与内部宏边界见 docs/test-contract/cxx14.md
//   §1 #7、§7 B-8。
#include <cxx14/version.hpp>
// 定宽整型 / 尺寸·对齐类型（B13 公开面补齐）：C++98 没有 <cstdint>，max_align_t
// 也是 C++11 才加入 <cstddef> 的类型；这两个公开头提供 cxx14::int8_t …
// cxx14::uint64_t / cxx14::size_t / cxx14::max_align_t 等，消费方不再被迫整组
// 保留宿主 <cstdint>/<cstddef>。放在模块聚合头之前：定宽整型是基础类型别名，
// 各模块（atomic/chrono 等）的公开面依赖它们。
#include <cxx14/cstddef.hpp>
#include <cxx14/cstdint.hpp>
#include <cxx14/type_traits/type_traits.hpp>
#include <cxx14/move/move.hpp>
#include <cxx14/variadic/variadic.hpp>
#include <cxx14/atomic/atomic.hpp>
#include <cxx14/error/error.hpp>
#include <cxx14/tuple/tuple.hpp>
#include <cxx14/utility/utility.hpp>
#include <cxx14/functional/functional.hpp>
#include <cxx14/bitset/bitset.hpp>
#include <cxx14/typeindex/typeindex.hpp>
#include <cxx14/chrono/chrono.hpp>
#include <cxx14/concurrency/concurrency.hpp>
// 容器聚合头位于 smart_ptr 之前（仅为阅读顺序一致，不构成依赖）：cxx14::hash 的
// 唯一实体在 detail/container/functional_hash.hpp，由 smart_ptr 的模块私有 adapter
// 自行引入；17 个模块聚合头均单头自足，伞头 include 顺序不影响正确性
// （见 docs/test-contract/cxx14.md 契约 #2/#3）。
#include <cxx14/iterator/iterator.hpp>
#include <cxx14/container/container.hpp>
#include <cxx14/smart_ptr/smart_ptr.hpp>
#include <cxx14/memory/memory.hpp>
#include <cxx14/algorithm/algorithm.hpp>

#endif // CXX14_CXX14_HPP
