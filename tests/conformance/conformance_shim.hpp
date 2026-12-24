// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// 1.1.12 conformance shim（原型）
// 同一 case 源文件不写 #if；由 runner 以 CONFORMANCE_STD=1/0 选择 std oracle 或 cxx14 目标。
#ifndef CXX14_CONFORMANCE_SHIM_HPP
#define CXX14_CONFORMANCE_SHIM_HPP 1

#if CONFORMANCE_STD
#include <algorithm>
#include <atomic>
#include <bitset>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <deque>
#include <exception>
#include <functional>
#include <future>
#include <iterator>
#include <limits>
#include <list>
#include <map>
#include <memory>
#include <mutex>
#include <new>
#include <queue>
#include <ratio>
#include <set>
#include <sstream>
#include <stdexcept>
#include <stack>
#include <string>
#include <thread>
#include <tuple>
#include <type_traits>
#include <typeinfo>
#include <typeindex>
#include <utility>
#include <vector>
namespace cf = std;
#else
#include <cxx14/cxx14.hpp>
namespace cf = cxx14;
#endif

#include <iostream>

#endif
