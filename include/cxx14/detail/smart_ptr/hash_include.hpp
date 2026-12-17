// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。
//
// 模块私有实现 detail：容器支撑层 cxx14::hash 的唯一实体转发点。
// 公共模块头只包含本模块私有实现细节，不直接包含其他模块 detail。注：跨模块
// detail 引用目前无机器门禁覆盖（已知覆盖缺口，见 Round2 验收报告缺口清单）。
// 本头位于顶层 detail/smart_ptr/
// （与 compare_ops.hpp / unwrap_ref.hpp 同层：smart_ptr 的模块私有实现），
// 本头自足、可单头编译。注意：不加 include guard（与
// smart_ptr/detail/*_include.hpp 适配头一致，跟随 support 头 include 语义）。
//
// cxx14::hash 的唯一实体（主模板 + 全部特化，含 hash<_Tp*> 指针偏特化）：
// 只包含 functional/container 等单模块聚合头时 hash<T*> 也必须可用，
// 故 unique_ptr.hpp 的 hash<unique_ptr<...>> 特化需要完整主模板。
#include <cxx14/detail/container/functional_hash.hpp>
