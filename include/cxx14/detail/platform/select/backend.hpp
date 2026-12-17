// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。
//
#ifndef CXX14_DETAIL_PLATFORM_SELECT_BACKEND_HPP
#define CXX14_DETAIL_PLATFORM_SELECT_BACKEND_HPP 1

// cxx14/detail/platform/select/backend.hpp —— platform_backend<id> 后端类型选择
//
// 把「哪个 OS 后端」做成编译期选择（非类型模板参数 + 全特化）。本头只做
// tag/typedef 与前向声明，不定义存储、不改公开类型布局；不出现原始宏/系统头/
// 裸属性，只消费 ID/能力值；TMP 只做选择/适配，层级不超过两层。
// 前向声明的完整定义由 detail/platform/os/backend.hpp 按归一化 gthread 宏
// include 一个后端提供。

#include <cxx14/detail/platform/select/platform_id.hpp>

namespace cxx14
{
namespace detail
{
namespace platform
{

/* OS 后端标签：并发原语与公开类型适配都从这里取「当前是哪个 OS 后端」，
 * 不用再看原始宏。 */
struct os_posix_backend_tag
{
};

struct os_win32_backend_tag
{
};

struct os_single_backend_tag
{
};

/* 并发后端胶水：实现/定义在 detail/concurrency/concurrency_backend.hpp；
 * os/backend.hpp 与它都经 platform_backend<id> 取后端类型，选择规则只在本文件一份。 */
struct concurrency_ops;

/* 三个 OS 后端的 clock / wait_address 类型前向声明（完整定义在
 * detail/platform/os/<name>/{clock,wait_address}.hpp，由 os/backend.hpp 按
 * CXX14_GTHREAD_* 选择 include 一个）。上层需要完整接口时改走
 * platform::backend_clock / platform::backend_wait_address。 */
namespace posix
{
struct clock;
struct wait_address;
} // namespace posix

namespace win32
{
struct clock;
struct wait_address;
} // namespace win32

namespace single
{
struct clock;
struct wait_address;
} // namespace single

/* 主模板不定义：未特化 ID 是编译期错误。 */
template<platform_id P>
struct platform_backend;

template<>
struct platform_backend<id_posix>
{
  typedef os_posix_backend_tag os_tag;
  typedef concurrency_ops concurrency;
  typedef posix::clock clock;
  typedef posix::wait_address wait_address;
  enum
  {
    available = 1
  };
};

/* Win32 后端。 */
template<>
struct platform_backend<id_win32>
{
  typedef os_win32_backend_tag os_tag;
  typedef concurrency_ops concurrency;
  typedef win32::clock clock;
  typedef win32::wait_address wait_address;
  enum
  {
    available = 1
  };
};

/* 单线程退化后端：等待为显式忙等，能力见 platform_traits。 */
template<>
struct platform_backend<id_single>
{
  typedef os_single_backend_tag os_tag;
  typedef concurrency_ops concurrency;
  typedef single::clock clock;
  typedef single::wait_address wait_address;
  enum
  {
    available = 1
  };
};

/* 便捷别名：当前平台（CXX14_PLATFORM_ID 由 detect.hpp 给出）的 OS 后端标签。 */
template<platform_id P>
struct platform_os_tag
{
  typedef typename platform_backend<P>::os_tag type;
};

} // namespace platform
} // namespace detail
} // namespace cxx14

#endif // CXX14_DETAIL_PLATFORM_SELECT_BACKEND_HPP
