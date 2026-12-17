// 版权与许可 —— 本文件改造自 GCC 6.4 libstdc++ <system_error>、<exception>（third_party 只读参考），
// 属 GNU ISO C++ Library 的衍生作品，版权与许可随原文件：
//
// Copyright (C) 2001-2016 Free Software Foundation, Inc.
//
// This file is part of the GNU ISO C++ Library.  This library is free
// software; you can redistribute it and/or modify it under the terms of the
// GNU General Public License as published by the Free Software Foundation;
// either version 3, or (at your option) any later version.
//
// This library is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
// GNU General Public License for more details.
//
// Under Section 7 of GPL version 3, you are granted additional permissions
// described in the GCC Runtime Library Exception, version 3.1, as published
// by the Free Software Foundation.
//
// You should have received a copy of the GNU General Public License and
// a copy of the GCC Runtime Library Exception along with this program;
// see the files COPYING3 and COPYING.RUNTIME respectively.  If not, see
// <http://www.gnu.org/licenses/>.
//
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
//
// -*- C++ -*-
// cxx14/error/error.hpp —— 错误/异常模块聚合头。
// 来源：GCC 6.4 libstdc++ `<system_error>` / `<exception>` 的 C++14 分支，
// 纯 C++98 改造（详见各细头注释与 docs/cxx14差分-02-STL.md）。

#ifndef CXX14_ERROR_ERROR_HPP
#define CXX14_ERROR_ERROR_HPP 1

#include <cxx14/error/exception.hpp>
#include <cxx14/error/system_error.hpp>
// 跨模块共享的 __throw_* 助手（owner=error；消费者经本聚合头取得）
#include <cxx14/detail/error/throw_helpers.hpp>

#endif // CXX14_ERROR_ERROR_HPP
