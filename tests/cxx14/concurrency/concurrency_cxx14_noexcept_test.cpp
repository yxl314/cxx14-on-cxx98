// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// concurrency 模块 1.1.5（noexcept / throw / 异常规范）C++14 标准模式对拍测试。
//
// 标准依据：C++14 [futures.*]/[futures.errors]/[thread.*]/[thread.lock]/
// [thread.once]/[thread.condition]；参考面 GCC 6.4 头（vendored）与 host std
// （GCC 13）双列对拍。参考漂移（GCC 6.4 与 GCC 13 不一致、按 1.1.4 口径以
// GCC 6.4 为准的项：condition_variable::wait、mutex::native_handle、
// unique_lock/lock_guard adopt 构造、future::share 等）只在 docs/验证/1.1.5/
// concurrency.md 登记，本测试不断言会随参考升级而翻转的值。
//
// 覆盖：
//   1) 载体枚举/错误码族（future_errc/launch/future_status/cv_status/
//      future_error/make_error_code/make_error_condition）的无条件 noexcept
//      与 std 对拍（1.1.5 P0 修复面：launch 位运算与 4 个枚举载体构造/转换）；
//   2) 阻塞/可抛面保持 potentially-throwing（负向：不得被误标 throw()/noexcept）；
//   3) 移动/析构/交换异常规范与 std 对拍（tag 载体直接初始化，避开
//      cxx14::move 自身的 noexcept 缺口——move 模块 1.1.5 范围）；
//   4) 运行期异常传播语义（不 terminate）：
//      - condition_variable_any::wait/wait_for 的“解锁→等待→重取用户锁”路径
//        中 unlock()/lock() 抛出时异常向外传播（1.1.5 P0；旧实现在 C++14 档
//        因 ~_Unlock 隐式 noexcept(true) 直接 terminate）；
//      - promise::set_value 的用户拷贝抛出传播且 promise 可重试；
//      - packaged_task/async 的用户异常经 future::get 重抛；
//      - call_once 用户异常传播且可重试、成功后不再调用；
//      - unique_lock 违约操作（未持锁 unlock、已持锁 try_lock）抛 system_error。

#include <cxx14/concurrency/concurrency.hpp>
#include "support/cxx14_std14_checks.hpp"

#include <gtest/gtest.h>

#include <chrono>
#include <condition_variable>
#include <cstddef>
#include <future>
#include <memory>
#include <mutex>
#include <shared_mutex>
#include <stdexcept>
#include <system_error>
#include <thread>
#include <type_traits>
#include <utility>

namespace
{

/* ------------------------------------------------------------------------- *
 * 编译期：载体枚举/错误码族无条件 noexcept（正向）
 * ------------------------------------------------------------------------- */

static_assert(noexcept(cxx14::future_category()),
              "future_category() 应为无条件 noexcept");
static_assert(noexcept(cxx14::make_error_code(cxx14::future_errc::no_state)),
              "make_error_code(future_errc) 应为无条件 noexcept");
static_assert(noexcept(cxx14::make_error_condition(cxx14::future_errc::no_state)),
              "make_error_condition(future_errc) 应为无条件 noexcept");
static_assert(
    noexcept(cxx14::make_error_code(cxx14::future_errc::no_state))
        == noexcept(std::make_error_code(std::future_errc::no_state)),
    "make_error_code(future_errc) 的 noexcept 应与 std 一致");

static_assert(noexcept(std::declval<cxx14::future_error&>().~future_error()),
              "future_error 析构应为无条件 noexcept");
static_assert(noexcept(std::declval<const cxx14::future_error&>().what()),
              "future_error::what 应为无条件 noexcept");
static_assert(noexcept(std::declval<const cxx14::future_error&>().code()),
              "future_error::code 应为无条件 noexcept");
static_assert(
    noexcept(std::declval<const cxx14::future_error&>().what())
        == noexcept(std::declval<const std::future_error&>().what()),
    "future_error::what 的 noexcept 应与 std 一致");
static_assert(
    noexcept(std::declval<const cxx14::future_error&>().code())
        == noexcept(std::declval<const std::future_error&>().code()),
    "future_error::code 的 noexcept 应与 std 一致");

/* future_errc 载体：构造与 _enum 转换 */
static_assert(noexcept(cxx14::future_errc(cxx14::future_errc::no_state)),
              "future_errc(_enum) 应为无条件 noexcept");
static_assert(noexcept(static_cast<int>(std::declval<const cxx14::future_errc&>())),
              "future_errc::operator _enum 应为无条件 noexcept");

/* launch 载体：构造、转换、位运算与比较（1.1.5 P0 修复面） */
static_assert(noexcept(cxx14::launch(cxx14::launch::async)),
              "launch(_enum) 应为无条件 noexcept");
static_assert(noexcept(static_cast<int>(std::declval<const cxx14::launch&>())),
              "launch::operator _enum 应为无条件 noexcept");
static_assert(noexcept(cxx14::launch::async | cxx14::launch::deferred),
              "launch::_enum | _enum 应为无条件 noexcept");
static_assert(noexcept(cxx14::launch::async & cxx14::launch::deferred),
              "launch::_enum & _enum 应为无条件 noexcept");
static_assert(noexcept(cxx14::launch::async ^ cxx14::launch::deferred),
              "launch::_enum ^ _enum 应为无条件 noexcept");
static_assert(noexcept(~cxx14::launch::async),
              "~launch::_enum 应为无条件 noexcept");
static_assert(noexcept(std::declval<cxx14::launch&>() |= cxx14::launch::async),
              "launch |= _enum 应为无条件 noexcept");
static_assert(noexcept(std::declval<cxx14::launch&>() &= cxx14::launch::async),
              "launch &= _enum 应为无条件 noexcept");
static_assert(noexcept(std::declval<cxx14::launch&>() ^= cxx14::launch::async),
              "launch ^= _enum 应为无条件 noexcept");
static_assert(
    noexcept(cxx14::launch::async | std::declval<const cxx14::launch&>()),
    "launch::_enum | launch 应为无条件 noexcept");
static_assert(
    noexcept(std::declval<const cxx14::launch&>() | cxx14::launch::async),
    "launch | launch::_enum 应为无条件 noexcept");
static_assert(noexcept(cxx14::launch::async == std::declval<const cxx14::launch&>()),
              "launch::_enum == launch 应为无条件 noexcept");
/* 宿主 std 漂移（五机验证登记）：std::launch 位运算的 noexcept 随标准库实现
   变化——GCC 6.4 libstdc++ 原文与 Apple libc++（macOS AppleClang 17，C++14 档）
   未标，libstdc++ 13/15 已标；本库统一以 throw() 强化，不随宿主漂移，故只做
   cxx14 侧直接断言，不与宿主 std 比较。 */
static_assert(noexcept(cxx14::launch::async | cxx14::launch::deferred),
              "launch 位运算应为无条件 noexcept（不随宿主 std 漂移）");
static_assert(noexcept(~cxx14::launch::async),
              "~launch 应为无条件 noexcept（不随宿主 std 漂移）");

/* future_status 载体 */
static_assert(noexcept(cxx14::future_status(cxx14::future_status::ready)),
              "future_status(_enum) 应为无条件 noexcept");
static_assert(noexcept(static_cast<int>(std::declval<const cxx14::future_status&>())),
              "future_status::operator _enum 应为无条件 noexcept");
static_assert(
    noexcept(std::declval<const cxx14::future_status&>()
             == cxx14::future_status::ready),
    "future_status::_enum == future_status 应为无条件 noexcept");
static_assert(
    noexcept(std::declval<const cxx14::future_status&>()
             == cxx14::future_status::ready)
        == noexcept(std::declval<const std::future_status&>()
                    == std::future_status::ready),
    "future_status 比较的 noexcept 应与 std 一致");

/* cv_status 载体 */
static_assert(noexcept(cxx14::cv_status(cxx14::cv_status::timeout)),
              "cv_status(_enum) 应为无条件 noexcept");
static_assert(noexcept(static_cast<int>(std::declval<const cxx14::cv_status&>())),
              "cv_status::operator _enum 应为无条件 noexcept");
static_assert(
    noexcept(std::declval<const cxx14::cv_status&>() == cxx14::cv_status::timeout),
    "cv_status::_enum == cv_status 应为无条件 noexcept");
static_assert(
    noexcept(std::declval<const cxx14::cv_status&>() == cxx14::cv_status::timeout)
        == noexcept(std::declval<const std::cv_status&>() == std::cv_status::timeout),
    "cv_status 比较的 noexcept 应与 std 一致");

/* ------------------------------------------------------------------------- *
 * 编译期：可抛/阻塞面保持 potentially-throwing（负向）
 * ------------------------------------------------------------------------- */

static_assert(!noexcept(cxx14::future_error(cxx14::make_error_code(
                  cxx14::future_errc::no_state))),
              "future_error 构造涉及字符串拼接，不得标为 noexcept");
static_assert(!noexcept(std::declval<cxx14::future<int>&>().get()),
              "future::get 可抛 future_error，不得标为 noexcept");
static_assert(!noexcept(std::declval<cxx14::future<int>&>().wait()),
              "future::wait 可抛 future_error，不得标为 noexcept");
static_assert(!noexcept(std::declval<cxx14::future<int>&>().wait_for(
                  std::declval<const cxx14::chrono::milliseconds&>())),
              "future::wait_for 可抛，不得标为 noexcept");
static_assert(!noexcept(std::declval<cxx14::promise<int>&>().set_value(1)),
              "promise::set_value 拷贝用户值可抛，不得标为 noexcept");
static_assert(!noexcept(std::declval<cxx14::promise<int>&>().set_exception(
                  std::declval<cxx14::exception_ptr&>())),
              "promise::set_exception 可抛 future_error，不得标为 noexcept");
static_assert(!noexcept(std::declval<cxx14::packaged_task<int()>&>()()),
              "packaged_task::operator() 可抛，不得标为 noexcept");
static_assert(!noexcept(std::declval<cxx14::thread&>().join()),
              "thread::join 可抛 system_error，不得标为 noexcept");
static_assert(!noexcept(std::declval<cxx14::thread&>().detach()),
              "thread::detach 可抛 system_error，不得标为 noexcept");
static_assert(!noexcept(std::declval<cxx14::mutex&>().lock()),
              "mutex::lock 可抛 system_error，不得标为 noexcept");
static_assert(!noexcept(std::declval<cxx14::mutex&>().unlock()),
              "mutex::unlock 可抛 system_error，不得标为 noexcept");
static_assert(!noexcept(std::declval<cxx14::timed_mutex&>().try_lock_for(
                  std::declval<const cxx14::chrono::milliseconds&>())),
              "timed_mutex::try_lock_for 可抛，不得标为 noexcept");
static_assert(!noexcept(std::declval<cxx14::shared_timed_mutex&>().lock()),
              "shared_timed_mutex::lock 可抛，不得标为 noexcept");
static_assert(!noexcept(std::declval<cxx14::shared_timed_mutex&>().try_lock()),
              "shared_timed_mutex::try_lock 可抛，不得标为 noexcept");
static_assert(!noexcept(std::declval<cxx14::unique_lock<cxx14::mutex>&>().lock()),
              "unique_lock::lock 可抛，不得标为 noexcept");
static_assert(!noexcept(std::declval<cxx14::unique_lock<cxx14::mutex>&>().unlock()),
              "unique_lock::unlock 可抛，不得标为 noexcept");
static_assert(!noexcept(std::declval<cxx14::condition_variable&>().wait_for(
                  std::declval<cxx14::unique_lock<cxx14::mutex>&>(),
                  std::declval<const cxx14::chrono::milliseconds&>())),
              "condition_variable::wait_for 可抛，不得标为 noexcept");
static_assert(!noexcept(std::declval<cxx14::condition_variable_any&>().wait_for(
                  std::declval<cxx14::unique_lock<cxx14::mutex>&>(),
                  std::declval<const cxx14::chrono::milliseconds&>())),
              "condition_variable_any::wait_for 可抛，不得标为 noexcept");

/* ------------------------------------------------------------------------- *
 * 编译期：移动/析构/交换异常规范与 std 对拍（tag 载体直接初始化）
 * ------------------------------------------------------------------------- */

static_assert(
    noexcept(cxx14::future<int>(std::declval<const cxx14::tag<cxx14::future<int> >&>()))
        == noexcept(std::future<int>(std::declval<std::future<int>&&>())),
    "future 移动构造的 noexcept 应与 std 一致");
static_assert(
    noexcept(cxx14::future<int>(std::declval<const cxx14::tag<cxx14::future<int> >&>())),
    "future(tag<future>) 应为无条件 noexcept（shared_ptr 接管不抛）");
static_assert(
    noexcept(cxx14::shared_future<int>(
                 std::declval<const cxx14::tag<cxx14::shared_future<int> >&>()))
        == noexcept(std::shared_future<int>(
                        std::declval<std::shared_future<int>&&>())),
    "shared_future 移动构造的 noexcept 应与 std 一致");
static_assert(
    noexcept(cxx14::shared_future<int>(
                 std::declval<const cxx14::shared_future<int>&>())),
    "shared_future 拷贝构造（引用计数递增）应为无条件 noexcept");
static_assert(
    noexcept(cxx14::promise<int>(std::declval<const cxx14::tag<cxx14::promise<int> >&>()))
        == noexcept(std::promise<int>(std::declval<std::promise<int>&&>())),
    "promise 移动构造的 noexcept 应与 std 一致");
static_assert(
    noexcept(std::declval<cxx14::promise<int>&>().swap(
                 std::declval<cxx14::promise<int>&>()))
        == noexcept(std::declval<std::promise<int>&>().swap(
                        std::declval<std::promise<int>&>())),
    "promise::swap 的 noexcept 应与 std 一致");
static_assert(
    noexcept(cxx14::packaged_task<int()>(
                 std::declval<const cxx14::tag<cxx14::packaged_task<int()> >&>()))
        == noexcept(std::packaged_task<int()>(
                        std::declval<std::packaged_task<int()>&&>())),
    "packaged_task 移动构造的 noexcept 应与 std 一致");
static_assert(
    noexcept(std::declval<cxx14::packaged_task<int()>&>().swap(
                 std::declval<cxx14::packaged_task<int()>&>()))
        == noexcept(std::declval<std::packaged_task<int()>&>().swap(
                        std::declval<std::packaged_task<int()>&>())),
    "packaged_task::swap 的 noexcept 应与 std 一致");

static_assert(
    noexcept(cxx14::thread(std::declval<const cxx14::tag<cxx14::thread>&>()))
        == noexcept(std::thread(std::declval<std::thread&&>())),
    "thread 移动构造的 noexcept 应与 std 一致");
static_assert(
    noexcept(std::declval<cxx14::thread&>().swap(std::declval<cxx14::thread&>()))
        == noexcept(std::declval<std::thread&>().swap(std::declval<std::thread&>())),
    "thread::swap 的 noexcept 应与 std 一致");
static_assert(noexcept(std::declval<cxx14::thread&>().joinable())
                  == noexcept(std::declval<std::thread&>().joinable()),
              "thread::joinable 的 noexcept 应与 std 一致");
static_assert(noexcept(std::declval<cxx14::thread&>().get_id())
                  == noexcept(std::declval<std::thread&>().get_id()),
              "thread::get_id 的 noexcept 应与 std 一致");
static_assert(noexcept(cxx14::thread::hardware_concurrency())
                  == noexcept(std::thread::hardware_concurrency()),
              "thread::hardware_concurrency 的 noexcept 应与 std 一致");
static_assert(noexcept(cxx14::thread::id())
                  == noexcept(std::thread::id()),
              "thread::id 默认构造的 noexcept 应与 std 一致");
static_assert(noexcept(std::declval<const cxx14::thread::id&>()
                       == std::declval<const cxx14::thread::id&>())
                  == noexcept(std::declval<const std::thread::id&>()
                              == std::declval<const std::thread::id&>()),
              "thread::id 比较的 noexcept 应与 std 一致");
static_assert(noexcept(cxx14::this_thread::get_id())
                  == noexcept(std::this_thread::get_id()),
              "this_thread::get_id 的 noexcept 应与 std 一致");
static_assert(noexcept(cxx14::this_thread::yield())
                  == noexcept(std::this_thread::yield()),
              "this_thread::yield 的 noexcept 应与 std 一致");
static_assert(!noexcept(cxx14::this_thread::sleep_for(
                  std::declval<const cxx14::chrono::milliseconds&>())),
              "this_thread::sleep_for 可抛，不得标为 noexcept");

static_assert(noexcept(cxx14::mutex())
                  == noexcept(std::mutex()),
              "mutex 构造的 noexcept 应与 std 一致");
static_assert(noexcept(std::declval<cxx14::mutex&>().try_lock())
                  == noexcept(std::declval<std::mutex&>().try_lock()),
              "mutex::try_lock 的 noexcept 应与 std 一致");
static_assert(noexcept(std::declval<cxx14::recursive_mutex&>().try_lock())
                  == noexcept(std::declval<std::recursive_mutex&>().try_lock()),
              "recursive_mutex::try_lock 的 noexcept 应与 std 一致");
/* 宿主 std 漂移（五机验证登记）：libstdc++ 14 的 timed_mutex::try_lock /
   recursive_timed_mutex::try_lock 未标 noexcept（GCC 13/15 与 libc++ 已标，
   GCC 6.4 原文亦未标）；本库统一以 throw() 强化，不随宿主漂移，故只做 cxx14
   侧直接断言，不与宿主 std 比较。 */
static_assert(noexcept(std::declval<cxx14::timed_mutex&>().try_lock()),
              "timed_mutex::try_lock 应为 noexcept（本库强化，不随宿主 std 漂移）");
static_assert(noexcept(std::declval<cxx14::recursive_timed_mutex&>().try_lock()),
              "recursive_timed_mutex::try_lock 应为 noexcept（本库强化，不随宿主 std 漂移）");

static_assert(
    noexcept(cxx14::unique_lock<cxx14::mutex>(
                 std::declval<cxx14::mutex&>(), cxx14::defer_lock))
        == noexcept(std::unique_lock<std::mutex>(
                        std::declval<std::mutex&>(), std::defer_lock)),
    "unique_lock(m, defer_lock) 的 noexcept 应与 std 一致");
// 参考漂移：GCC 6.4 的 adopt_lock 构造无 noexcept 规范（潜在可抛，本库同形），
// GCC 13 已补 noexcept；按 1.1.4 口径以 GCC 6.4/C++14 原文为准，登记漂移。
static_assert(!noexcept(cxx14::unique_lock<cxx14::mutex>(
                   std::declval<cxx14::mutex&>(), cxx14::adopt_lock)),
              "unique_lock(m, adopt_lock) 按 GCC 6.4 无 noexcept 规范（GCC 13 已补）");
static_assert(
    noexcept(cxx14::unique_lock<cxx14::mutex>(
                 std::declval<const cxx14::tag<cxx14::unique_lock<cxx14::mutex> >&>()))
        == noexcept(std::unique_lock<std::mutex>(
                        std::declval<std::unique_lock<std::mutex>&&>())),
    "unique_lock 移动构造的 noexcept 应与 std 一致");
static_assert(
    noexcept(std::declval<cxx14::unique_lock<cxx14::mutex>&>().swap(
                 std::declval<cxx14::unique_lock<cxx14::mutex>&>()))
        == noexcept(std::declval<std::unique_lock<std::mutex>&>().swap(
                        std::declval<std::unique_lock<std::mutex>&>())),
    "unique_lock::swap 的 noexcept 应与 std 一致");
static_assert(
    noexcept(std::declval<cxx14::unique_lock<cxx14::mutex>&>().release())
        == noexcept(std::declval<std::unique_lock<std::mutex>&>().release()),
    "unique_lock::release 的 noexcept 应与 std 一致");
static_assert(
    noexcept(std::declval<cxx14::lock_guard<cxx14::mutex>&>().~lock_guard())
        == noexcept(std::declval<std::lock_guard<std::mutex>&>().~lock_guard()),
    "lock_guard 析构的 noexcept 应与 std 一致");
// 参考漂移：GCC 6.4 的 adopt_lock 构造无 noexcept 规范（潜在可抛，本库同形），
// GCC 13 已补 noexcept；按 1.1.4 口径以 GCC 6.4/C++14 原文为准，登记漂移。
static_assert(!noexcept(cxx14::lock_guard<cxx14::mutex>(
                   std::declval<cxx14::mutex&>(), cxx14::adopt_lock)),
              "lock_guard(m, adopt_lock) 按 GCC 6.4 无 noexcept 规范（GCC 13 已补）");

static_assert(
    noexcept(cxx14::shared_lock<cxx14::shared_timed_mutex>(
                 std::declval<cxx14::shared_timed_mutex&>(), cxx14::defer_lock))
        == noexcept(std::shared_lock<std::shared_timed_mutex>(
                        std::declval<std::shared_timed_mutex&>(), std::defer_lock)),
    "shared_lock(m, defer_lock) 的 noexcept 应与 std 一致");
// C++14 原文/GCC 6.4 的 shared_lock(m, adopt_lock) 无 noexcept 规范（本库同形）；
// MSVC STL 标 noexcept（宿主漂移）→ 只断言本库侧为 false，不与 std 对拍。
static_assert(!noexcept(cxx14::shared_lock<cxx14::shared_timed_mutex>(
                   std::declval<cxx14::shared_timed_mutex&>(), cxx14::adopt_lock)),
              "shared_lock(m, adopt_lock) 按 C++14/GCC 6.4 无 noexcept 规范（MSVC std 标）");
static_assert(
    noexcept(cxx14::shared_lock<cxx14::shared_timed_mutex>(
                 std::declval<const cxx14::tag<
                     cxx14::shared_lock<cxx14::shared_timed_mutex> >&>()))
        == noexcept(std::shared_lock<std::shared_timed_mutex>(
                        std::declval<std::shared_lock<std::shared_timed_mutex>&&>())),
    "shared_lock 移动构造的 noexcept 应与 std 一致");

static_assert(noexcept(cxx14::condition_variable())
                  == noexcept(std::condition_variable()),
              "condition_variable 构造的 noexcept 应与 std 一致");
static_assert(noexcept(std::declval<cxx14::condition_variable&>().notify_one())
                  == noexcept(std::declval<std::condition_variable&>().notify_one()),
              "condition_variable::notify_one 的 noexcept 应与 std 一致");
static_assert(noexcept(std::declval<cxx14::condition_variable&>().notify_all())
                  == noexcept(std::declval<std::condition_variable&>().notify_all()),
              "condition_variable::notify_all 的 noexcept 应与 std 一致");
static_assert(
    noexcept(std::declval<cxx14::condition_variable&>().wait_for(
                 std::declval<cxx14::unique_lock<cxx14::mutex>&>(),
                 std::declval<const cxx14::chrono::milliseconds&>()))
        == noexcept(std::declval<std::condition_variable&>().wait_for(
                        std::declval<std::unique_lock<std::mutex>&>(),
                        std::declval<const std::chrono::milliseconds&>())),
    "condition_variable::wait_for 的 noexcept 应与 std 一致");
static_assert(noexcept(std::declval<cxx14::condition_variable_any&>().notify_one())
                  == noexcept(std::declval<std::condition_variable_any&>().notify_one()),
              "condition_variable_any::notify_one 的 noexcept 应与 std 一致");
static_assert(noexcept(std::declval<cxx14::condition_variable_any&>().notify_all())
                  == noexcept(std::declval<std::condition_variable_any&>().notify_all()),
              "condition_variable_any::notify_all 的 noexcept 应与 std 一致");
static_assert(!noexcept(std::declval<cxx14::condition_variable_any&>().wait(
                  std::declval<cxx14::unique_lock<cxx14::mutex>&>())),
              "condition_variable_any::wait 可抛，不得标为 noexcept");

static_assert(noexcept(cxx14::once_flag())
                  == noexcept(std::once_flag()),
              "once_flag 构造的 noexcept 应与 std 一致");

struct Nop
{
  void operator()() const { }
};

static_assert(!noexcept(cxx14::call_once(std::declval<cxx14::once_flag&>(),
                                         std::declval<Nop&>())),
              "call_once 可传播用户异常，不得标为 noexcept");
// 参考漂移：GCC 6.4 的 wait(unique_lock&) 为无条件 noexcept（本库 throw()），
// GCC 13 已移除 noexcept；按 1.1.4 口径以 GCC 6.4/C++14 原文为准，登记漂移。
static_assert(noexcept(std::declval<cxx14::condition_variable&>().wait(
                  std::declval<cxx14::unique_lock<cxx14::mutex>&>())),
              "condition_variable::wait 按 GCC 6.4 为无条件 noexcept（GCC 13 已移除）");

/* ------------------------------------------------------------------------- *
 * 运行期：condition_variable_any 用户锁重取/解锁抛出的异常传播（1.1.5 P0）
 * ------------------------------------------------------------------------- */

// 计数锁：lock()/unlock() 在第 N 次调用时抛出；用于确定性地驱动
// condition_variable_any 的“unlock(用户锁) → 内部条件变量等待 → lock(用户锁)”
// 路径，验证抛出传播而不 terminate（旧 ~_Unlock 在 C++14 档 terminate）。
struct RelockThrowLock
{
  int locks;
  int unlocks;
  int fail_lock_at;    // >0：第 fail_lock_at 次 lock() 抛出
  int fail_unlock_at;  // >0：第 fail_unlock_at 次 unlock() 抛出

  RelockThrowLock(int fail_lock, int fail_unlock)
    : locks(0), unlocks(0), fail_lock_at(fail_lock), fail_unlock_at(fail_unlock)
  { }

  void lock()
  {
    ++locks;
    if (fail_lock_at > 0 && locks == fail_lock_at)
      throw std::runtime_error("lock");
  }

  bool try_lock()
  {
    lock();
    return true;
  }

  void unlock()
  {
    ++unlocks;
    if (fail_unlock_at > 0 && unlocks == fail_unlock_at)
      throw std::runtime_error("unlock");
  }
};

} // namespace

// 用户锁 unlock() 抛出：进入等待前传播（不 terminate），且不遗留内部互斥量持有。
TEST(ConcurrencyCxx14Noexcept, CvaWaitUnlockThrowPropagates)
{
  cxx14::condition_variable_any cv;
  RelockThrowLock lk(0, 1);
  cxx14::unique_lock<RelockThrowLock> guard(lk, cxx14::defer_lock);
  guard.lock(); // locks == 1

  bool caught = false;
  std::string what;
  try
    {
      cv.wait_for(guard, cxx14::chrono::milliseconds(1));
    }
  catch (const std::runtime_error& e)
    {
      caught = true;
      what = e.what();
    }
  EXPECT_TRUE(caught);
  EXPECT_EQ(what, "unlock");
  EXPECT_EQ(lk.locks, 1);   // 未进入重取阶段
  EXPECT_EQ(lk.unlocks, 1);
}

// 用户锁重取（lock）抛出：等待返回/超时后传播（不 terminate）。
TEST(ConcurrencyCxx14Noexcept, CvaWaitRelockThrowPropagates)
{
  cxx14::condition_variable_any cv;
  RelockThrowLock lk(2, 0); // 第 1 次 lock 为初始加锁，第 2 次为重取
  cxx14::unique_lock<RelockThrowLock> guard(lk, cxx14::defer_lock);
  guard.lock(); // locks == 1

  bool caught = false;
  std::string what;
  try
    {
      cv.wait_for(guard, cxx14::chrono::milliseconds(1));
    }
  catch (const std::runtime_error& e)
    {
      caught = true;
      what = e.what();
    }
  EXPECT_TRUE(caught);
  EXPECT_EQ(what, "lock");
  EXPECT_EQ(lk.locks, 2);
  EXPECT_EQ(lk.unlocks, 1);
}

// 正常路径：超时返回 timeout 时用户锁已被重新持有，无异常/无 terminate。
TEST(ConcurrencyCxx14Noexcept, CvaWaitForTimeoutRelocksUserLock)
{
  cxx14::condition_variable_any cv;
  RelockThrowLock lk(0, 0);
  cxx14::unique_lock<RelockThrowLock> guard(lk, cxx14::defer_lock);
  guard.lock();

  cxx14::cv_status status = cxx14::cv_status::no_timeout;
  EXPECT_NO_THROW(status = cv.wait_for(guard, cxx14::chrono::milliseconds(1)));
  EXPECT_EQ(cxx14::cv_status::timeout, status);
  EXPECT_TRUE(guard.owns_lock());
  EXPECT_EQ(lk.locks, 2);   // 初始 lock + 重取
  EXPECT_EQ(lk.unlocks, 1); // 等待前 unlock
}

namespace
{

// 通知线程：持有用户锁置位后 notify_one（与 cva 的“持内部互斥量再释放用户锁”
// 次序配合，确定性唤醒，无丢失唤醒窗口、无 sleep 竞态）。
struct ReadyNotifier
{
  cxx14::mutex* m;
  cxx14::condition_variable_any* cv;
  bool* ready;

  void operator()() const
  {
    cxx14::unique_lock<cxx14::mutex> lk(*m);
    *ready = true;
    cv->notify_one();
  }
};

// 异常传播用可拷贝类型：set_value 拷贝时按计数抛出。
struct CopyThrow
{
  static int copies_before_throw;
  int v;

  explicit CopyThrow(int x = 0) : v(x) { }

  CopyThrow(const CopyThrow& other) : v(other.v)
  {
    if (copies_before_throw > 0)
      {
        --copies_before_throw;
        throw std::runtime_error("copy");
      }
  }
};

int CopyThrow::copies_before_throw = 0;

struct ThrowingCallable
{
  typedef int result_type; // 弱结果类型推导所需（C++14 档同用 _Weak_has）
  int operator()() const { throw std::runtime_error("user"); }
};

struct OnceThrow
{
  int* calls;
  void operator()() const
  {
    ++*calls;
    throw std::runtime_error("once");
  }
};

struct OnceOk
{
  int* calls;
  void operator()() const { ++*calls; }
};

} // namespace

// 真实唤醒路径：wait 正常返回、谓词成立后用户锁仍持有。
TEST(ConcurrencyCxx14Noexcept, CvaWaitPredicateWakesNormally)
{
  cxx14::mutex m;
  cxx14::condition_variable_any cv;
  bool ready = false;
  ReadyNotifier notifier;
  notifier.m = &m;
  notifier.cv = &cv;
  notifier.ready = &ready;

  cxx14::unique_lock<cxx14::mutex> lk(m);
  cxx14::thread helper(notifier);
  while (!ready)
    cv.wait(lk);
  helper.join();

  EXPECT_TRUE(ready);
  EXPECT_TRUE(lk.owns_lock());
}

// promise::set_value 的用户拷贝抛出：异常传播且不置就绪；之后可重试成功。
TEST(ConcurrencyCxx14Noexcept, PromiseSetValueCopyThrowPropagatesAndRetries)
{
  cxx14::promise<CopyThrow> p;
  cxx14::future<CopyThrow> f = p.get_future();
  CopyThrow src(7);

  CopyThrow::copies_before_throw = 1;
  EXPECT_THROW(p.set_value(src), std::runtime_error);
  EXPECT_EQ(cxx14::future_status::timeout,
            f.wait_for(cxx14::chrono::milliseconds(0)));

  // 异常后 once 状态回滚、promise 仍可满足；重试成功并可 get。
  EXPECT_NO_THROW(p.set_value(src));
  EXPECT_EQ(f.get().v, 7);
  CopyThrow::copies_before_throw = 0;
}

// packaged_task：用户异常被存入共享状态（operator() 不重抛），future::get 重抛。
TEST(ConcurrencyCxx14Noexcept, PackagedTaskUserThrowRethrownByFutureGet)
{
  ThrowingCallable fn;
  cxx14::packaged_task<int()> task(fn);
  cxx14::future<int> f = task.get_future();
  EXPECT_NO_THROW(task());
  EXPECT_THROW(f.get(), std::runtime_error);
}

// async：async 与 deferred 策略下用户异常均经 future::get 重抛。
TEST(ConcurrencyCxx14Noexcept, AsyncUserThrowRethrownByFutureGet)
{
  ThrowingCallable fn;
  cxx14::future<int> fa = cxx14::async(cxx14::launch::async, fn);
  EXPECT_THROW(fa.get(), std::runtime_error);
  cxx14::future<int> fd = cxx14::async(cxx14::launch::deferred, fn);
  EXPECT_THROW(fd.get(), std::runtime_error);
}

// call_once：用户异常传播且状态回滚允许重试；成功后不再调用。
TEST(ConcurrencyCxx14Noexcept, CallOnceThrowPropagatesAndRetries)
{
  cxx14::once_flag flag;
  int calls = 0;
  OnceThrow bad;
  bad.calls = &calls;
  EXPECT_THROW(cxx14::call_once(flag, bad), std::runtime_error);
  EXPECT_EQ(calls, 1);
  EXPECT_THROW(cxx14::call_once(flag, bad), std::runtime_error);
  EXPECT_EQ(calls, 2);

  OnceOk ok;
  ok.calls = &calls;
  EXPECT_NO_THROW(cxx14::call_once(flag, ok));
  EXPECT_EQ(calls, 3);
  EXPECT_NO_THROW(cxx14::call_once(flag, ok));
  EXPECT_EQ(calls, 3);
}

// unique_lock 违约操作：未持锁 unlock、已持锁 try_lock 抛 system_error（非 noexcept 面）。
TEST(ConcurrencyCxx14Noexcept, UniqueLockContractViolationThrowsSystemError)
{
  cxx14::mutex m;
  cxx14::unique_lock<cxx14::mutex> guard(m, cxx14::defer_lock);

  bool caught = false;
  try
    {
      guard.unlock();
    }
  catch (const cxx14::system_error& e)
    {
      caught = true;
      EXPECT_EQ(e.code().value(),
                static_cast<int>(cxx14::errc::operation_not_permitted));
    }
  EXPECT_TRUE(caught);

  guard.lock();
  caught = false;
  try
    {
      guard.try_lock();
    }
  catch (const cxx14::system_error& e)
    {
      caught = true;
      EXPECT_EQ(e.code().value(),
                static_cast<int>(cxx14::errc::resource_deadlock_would_occur));
    }
  EXPECT_TRUE(caught);
  guard.unlock();
}
