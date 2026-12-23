// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。
//
// [C++14 迁移] concurrency · C++14 标准模式测试（1.1.6 常量表达式轮）：
// constexpr 常量求值、载体（enum 模拟 struct）取值与公开返回类型对拍。
//
// 参考口径：本库在 C++14 档用 `CXX14_DETAIL_CONSTEXPR` 恢复本地第三方参考
// GCC 6.4 源码（third_party/gcc-6.4/include/c++/6/{mutex,future,
// condition_variable,shared_mutex} 与 bits/std_mutex.h 的 C++14 分支）中可
// 常量求值的并发公共接口。**本地 GCC 6.4 源码是唯一统一基准**；宿主 ::std
// 只用于标准强制可观察语义（返回类型、标准类型关系等）的补充对照，枚举数值/
// 实现定义表示一律锁 GCC 6.4 常量，不把宿主 std 当基准：
//   - 锁标签（[thread.lock] 30.4.2）：`defer_lock_t`/`try_to_lock_t`/
//     `adopt_lock_t` 默认构造为 constexpr（GCC 6.4 bits/std_mutex.h）、
//     `defer_lock`/`try_to_lock`/`adopt_lock` 对象为 constexpr；
//   - mutex/once_flag（[thread.mutex.class] 30.4.1.2.1 /
//     [thread.once.onceflag] 30.4.4.1）：C++14 默认构造为 constexpr，走静态
//     初始化 + 平凡析构（对齐 GCC 6.4 `__GTHREAD_MUTEX_INIT`/
//     `__GTHREAD_ONCE_INIT` 路径，1.1.6 task-130；契约 #31 已解决）；
//   - 枚举载体（C++98 无 scoped enum，本库以 struct + `_enum` 模拟）：
//     `cv_status`、`future_errc`、`future_status`、`launch` 的构造/转换与
//     `launch` 的 `& | ^ ~`（含 `_enum` 混合重载）在 C++14 可按常量表达式求值，
//     取值锁本地 GCC 6.4 基准（cv_status 0/1；future_errc 1/2/3/4；
//     future_status 0/1/2；launch async=1/deferred=2，any=3 为本库扩展，
//     `~` 为 int 取反 -2/-3/-4）；`&= |= ^=` 与 GCC 6.4 一致保持非 constexpr；
//   - 返回类型：`future`/`shared_future` 的 `get()` 三形态、`share()`、
//     `wait_for/wait_until`、`valid()`、`future_error::code()`/`what()`、
//     `future_category()`/`make_error_code()`、`launch` 运算、锁/线程/条件变量
//     代表性成员的 `decltype` 与 std 对拍。
//
// B 类边界（1.1.6 登记，契约 #31）：
//   - `mutex()`/`once_flag()` 的 `constexpr` 由 C++14 [thread.mutex.class] /
//     [thread.once.onceflag] 要求；C++14 档已按 GCC 6.4 先例改为静态初始化 +
//     平凡析构 + constexpr 默认构造（task-130），本档已可常量求值；C++98/
//     C++11 仍走运行期 init/destroy（无 constexpr，行为不变）；
//   - `future()`/`shared_future()` 的 GCC 6.4 constexpr 依赖其 shared_ptr
//     默认构造 constexpr；C++14 标准未要求其 constexpr，且二者析构非平凡
//     （::std 同样不可声明 `constexpr future` 变量），故不标 constexpr；
//   - C++11 档 `CXX14_DETAIL_CONSTEXPR` 为空，常量求值不可承诺。
//
// 编译标准：-std=c++14（tests/CMakeLists.txt 源文件级 COMPILE_FLAGS）；只经
// 公开聚合头；无平台/编译器/标准探测分支。

#include <cxx14/concurrency/concurrency.hpp>

#include <gtest/gtest.h>

#include <chrono>
#include <condition_variable>
#include <future>
#include <mutex>
#include <shared_mutex>
#include <thread>
#include <type_traits>
#include <utility>

namespace
{

// ---------------------------------------------------------------------------
// 1. 锁标签：字面类型与常量表达式
// ---------------------------------------------------------------------------
constexpr cxx14::defer_lock_t  c_defer_default;
constexpr cxx14::try_to_lock_t c_try_default;
constexpr cxx14::adopt_lock_t  c_adopt_default;
constexpr cxx14::defer_lock_t  c_defer_copy(cxx14::defer_lock);
constexpr cxx14::try_to_lock_t c_try_copy(cxx14::try_to_lock);
constexpr cxx14::adopt_lock_t  c_adopt_copy(cxx14::adopt_lock);

static_assert(::std::is_literal_type<cxx14::defer_lock_t>::value, "defer_lock_t 应为字面类型");
static_assert(::std::is_literal_type<cxx14::try_to_lock_t>::value, "try_to_lock_t 应为字面类型");
static_assert(::std::is_literal_type<cxx14::adopt_lock_t>::value, "adopt_lock_t 应为字面类型");
static_assert(::std::is_literal_type<cxx14::defer_lock_t>::value ==
                  ::std::is_literal_type<::std::defer_lock_t>::value,
              "defer_lock_t 字面类型与 std 不一致");
static_assert(::std::is_literal_type<cxx14::try_to_lock_t>::value ==
                  ::std::is_literal_type<::std::try_to_lock_t>::value,
              "try_to_lock_t 字面类型与 std 不一致");
static_assert(::std::is_literal_type<cxx14::adopt_lock_t>::value ==
                  ::std::is_literal_type<::std::adopt_lock_t>::value,
              "adopt_lock_t 字面类型与 std 不一致");
static_assert(::std::is_same<decltype(cxx14::defer_lock), const cxx14::defer_lock_t>::value,
              "defer_lock 类型/const 限定与 std 不一致");
static_assert(::std::is_same<decltype(cxx14::try_to_lock), const cxx14::try_to_lock_t>::value,
              "try_to_lock 类型/const 限定与 std 不一致");
static_assert(::std::is_same<decltype(cxx14::adopt_lock), const cxx14::adopt_lock_t>::value,
              "adopt_lock 类型/const 限定与 std 不一致");
static_assert(::std::is_same<decltype(cxx14::defer_lock), const cxx14::defer_lock_t>::value ==
                  ::std::is_same<decltype(::std::defer_lock), const ::std::defer_lock_t>::value,
              "defer_lock const 限定与 std 不一致");
static_assert(::std::is_same<decltype(cxx14::try_to_lock), const cxx14::try_to_lock_t>::value ==
                  ::std::is_same<decltype(::std::try_to_lock), const ::std::try_to_lock_t>::value,
              "try_to_lock const 限定与 std 不一致");
static_assert(::std::is_same<decltype(cxx14::adopt_lock), const cxx14::adopt_lock_t>::value ==
                  ::std::is_same<decltype(::std::adopt_lock), const ::std::adopt_lock_t>::value,
              "adopt_lock const 限定与 std 不一致");

// 拷贝自 constexpr 标签对象仍为常量表达式；标签对象不可隐式转换为 int/bool。
static_assert(::std::is_constructible<cxx14::defer_lock_t, cxx14::defer_lock_t>::value, "");
static_assert(::std::is_constructible<cxx14::try_to_lock_t, cxx14::try_to_lock_t>::value, "");
static_assert(::std::is_constructible<cxx14::adopt_lock_t, cxx14::adopt_lock_t>::value, "");
static_assert(!::std::is_convertible<cxx14::defer_lock_t, bool>::value, "defer_lock_t 不应可转 bool");
static_assert(!::std::is_convertible<cxx14::try_to_lock_t, bool>::value, "try_to_lock_t 不应可转 bool");
static_assert(!::std::is_convertible<cxx14::adopt_lock_t, bool>::value, "adopt_lock_t 不应可转 bool");
static_assert(::std::is_convertible<cxx14::defer_lock_t, bool>::value ==
                  ::std::is_convertible<::std::defer_lock_t, bool>::value,
              "defer_lock_t 到 bool 的转换关系与 std 不一致");
static_assert(::std::is_convertible<cxx14::try_to_lock_t, bool>::value ==
                  ::std::is_convertible<::std::try_to_lock_t, bool>::value,
              "try_to_lock_t 到 bool 的转换关系与 std 不一致");
static_assert(::std::is_convertible<cxx14::adopt_lock_t, bool>::value ==
                  ::std::is_convertible<::std::adopt_lock_t, bool>::value,
              "adopt_lock_t 到 bool 的转换关系与 std 不一致");

// ---------------------------------------------------------------------------
// 2. cv_status：字面类型、默认值（参考本地 GCC 6.4
//    third_party/gcc-6.4/include/c++/6/condition_variable:62：no_timeout=0, timeout=1）
// ---------------------------------------------------------------------------
constexpr cxx14::cv_status c_cv_default;
constexpr cxx14::cv_status c_cv_nt(cxx14::cv_status::no_timeout);
constexpr cxx14::cv_status c_cv_to(cxx14::cv_status::timeout);
constexpr cxx14::cv_status::_enum c_cv_e_nt = c_cv_nt;
constexpr cxx14::cv_status::_enum c_cv_e_to = c_cv_to;

static_assert(::std::is_literal_type<cxx14::cv_status>::value, "cv_status 应为字面类型");
static_assert(static_cast<int>(c_cv_default) == static_cast<int>(c_cv_nt), "cv_status 默认值应为 no_timeout");
static_assert(static_cast<int>(c_cv_nt) == 0,
              "cv_status::no_timeout 取值与本地 GCC 6.4 参考不一致（应为 0）");
static_assert(static_cast<int>(c_cv_to) == 1,
              "cv_status::timeout 取值与本地 GCC 6.4 参考不一致（应为 1）");
static_assert(static_cast<int>(c_cv_to) == static_cast<int>(c_cv_nt) + 1, "cv_status 枚举顺序与本地 GCC 6.4 参考不一致");
static_assert(c_cv_e_nt == cxx14::cv_status::no_timeout, "cv_status 到 _enum 的常量转换失败");
static_assert(c_cv_e_to == cxx14::cv_status::timeout, "cv_status 到 _enum 的常量转换失败");

// ---------------------------------------------------------------------------
// 3. future_errc：字面类型、默认值（参考本地 GCC 6.4
//    third_party/gcc-6.4/include/c++/6/future:65-71：future_already_retrieved=1,
//    promise_already_satisfied=2, no_state=3, broken_promise=4）
// ---------------------------------------------------------------------------
constexpr cxx14::future_errc c_fe_default;
constexpr cxx14::future_errc c_fe_far(cxx14::future_errc::future_already_retrieved);
constexpr cxx14::future_errc c_fe_pas(cxx14::future_errc::promise_already_satisfied);
constexpr cxx14::future_errc c_fe_ns(cxx14::future_errc::no_state);
constexpr cxx14::future_errc c_fe_bp(cxx14::future_errc::broken_promise);
constexpr cxx14::future_errc::_enum c_fe_e_far = c_fe_far;
constexpr cxx14::future_errc::_enum c_fe_e_bp = c_fe_bp;

static_assert(::std::is_literal_type<cxx14::future_errc>::value, "future_errc 应为字面类型");
// 1.1.9 P0（task-219）：C++14 enum class 的值初始化/默认初始化在 GCC 6.4 为 0
// （枚举无默认成员初始化器；`future_errc()` 值初始化为零），不是首枚举值 1。
static_assert(static_cast<int>(c_fe_default) == 0,
              "future_errc 默认值应为 0（GCC 6.4 enum class 值初始化口径）");
static_assert(static_cast<int>(c_fe_far) == 1,
              "future_errc::future_already_retrieved 与本地 GCC 6.4 参考不一致（应为 1）");
static_assert(static_cast<int>(c_fe_pas) == 2,
              "future_errc::promise_already_satisfied 与本地 GCC 6.4 参考不一致（应为 2）");
static_assert(static_cast<int>(c_fe_ns) == 3,
              "future_errc::no_state 与本地 GCC 6.4 参考不一致（应为 3）");
static_assert(static_cast<int>(c_fe_bp) == 4,
              "future_errc::broken_promise 与本地 GCC 6.4 参考不一致（应为 4）");
static_assert(c_fe_e_far == cxx14::future_errc::future_already_retrieved,
              "future_errc 到 _enum 的常量转换失败");
static_assert(c_fe_e_bp == cxx14::future_errc::broken_promise, "future_errc 到 _enum 的常量转换失败");

// ---------------------------------------------------------------------------
// 4. future_status：字面类型、默认值（参考本地 GCC 6.4
//    third_party/gcc-6.4/include/c++/6/future:164-169：ready=0, timeout=1, deferred=2）
// ---------------------------------------------------------------------------
constexpr cxx14::future_status c_fs_default;
constexpr cxx14::future_status c_fs_ready(cxx14::future_status::ready);
constexpr cxx14::future_status c_fs_timeout(cxx14::future_status::timeout);
constexpr cxx14::future_status c_fs_deferred(cxx14::future_status::deferred);
constexpr cxx14::future_status::_enum c_fs_e_deferred = c_fs_deferred;

static_assert(::std::is_literal_type<cxx14::future_status>::value, "future_status 应为字面类型");
static_assert(static_cast<int>(c_fs_default) == static_cast<int>(c_fs_ready), "future_status 默认值应为 ready");
static_assert(static_cast<int>(c_fs_ready) == 0,
              "future_status::ready 与本地 GCC 6.4 参考不一致（应为 0）");
static_assert(static_cast<int>(c_fs_timeout) == 1,
              "future_status::timeout 与本地 GCC 6.4 参考不一致（应为 1）");
static_assert(static_cast<int>(c_fs_deferred) == 2,
              "future_status::deferred 与本地 GCC 6.4 参考不一致（应为 2）");
static_assert(static_cast<int>(c_fs_timeout) == static_cast<int>(c_fs_ready) + 1, "future_status 顺序与本地 GCC 6.4 参考不一致");
static_assert(static_cast<int>(c_fs_deferred) == static_cast<int>(c_fs_ready) + 2, "future_status 顺序与本地 GCC 6.4 参考不一致");
static_assert(c_fs_e_deferred == cxx14::future_status::deferred, "future_status 到 _enum 的常量转换失败");

// ---------------------------------------------------------------------------
// 5. launch：字面类型、默认值、位运算（含 _enum 混合重载）。参考本地 GCC 6.4
//    third_party/gcc-6.4/include/c++/6/future:127-152：async=1, deferred=2，
//    &/|/^/~ 为 constexpr，~ 为 int 按位取反（~async=-2, ~deferred=-3）。
//    launch::any=3 是本库 C++98 兼容层扩展，GCC 6.4 的 enum class launch 只有
//    async/deferred；~any=-4 由 int 取反得到。跨平台测试只锁本地 GCC 6.4 口径，
//    不把宿主 ::std 的 launch 底层表示当基准。
// ---------------------------------------------------------------------------
constexpr cxx14::launch c_l_default;
constexpr cxx14::launch c_l_async(cxx14::launch::async);
constexpr cxx14::launch c_l_deferred(cxx14::launch::deferred);
constexpr cxx14::launch c_l_any(cxx14::launch::any);
constexpr cxx14::launch::_enum c_l_e_async = c_l_async;
constexpr cxx14::launch::_enum c_l_e_any = c_l_any;

static_assert(::std::is_literal_type<cxx14::launch>::value, "launch 应为字面类型");
// 1.1.9 P0（task-219）：同 future_errc，`launch()` 值初始化为 0，不是 async=1。
static_assert(static_cast<int>(c_l_default) == 0,
              "launch 默认值应为 0（GCC 6.4 enum class 值初始化口径）");
static_assert(static_cast<int>(c_l_async) == 1,
              "launch::async 与本地 GCC 6.4 参考不一致（应为 1）");
static_assert(static_cast<int>(c_l_deferred) == 2,
              "launch::deferred 与本地 GCC 6.4 参考不一致（应为 2）");
static_assert(static_cast<int>(c_l_any) == 3,
              "launch::any 应等于 async|deferred=3");
static_assert(c_l_e_async == cxx14::launch::async, "launch 到 _enum 的常量转换失败");
static_assert(c_l_e_any == cxx14::launch::any, "launch 到 _enum 的常量转换失败");

// 位运算（launch,launch）与（_enum,_enum）：
constexpr cxx14::launch c_l_or = c_l_async | c_l_deferred;
constexpr cxx14::launch c_l_and = c_l_or & c_l_async;
constexpr cxx14::launch c_l_xor = c_l_or ^ c_l_async;
constexpr cxx14::launch c_l_not_async = ~c_l_async;
constexpr cxx14::launch c_l_not_deferred = ~c_l_deferred;
constexpr cxx14::launch c_l_not_any = ~c_l_any;
constexpr cxx14::launch c_l_enum_or = cxx14::launch::async | cxx14::launch::deferred;
constexpr cxx14::launch c_l_enum_xor = cxx14::launch::async ^ cxx14::launch::deferred;
constexpr cxx14::launch c_l_enum_and = cxx14::launch::any & cxx14::launch::async;
constexpr cxx14::launch c_l_enum_not = ~cxx14::launch::async;

static_assert(static_cast<int>(c_l_or) == 3,
              "launch operator| 常量结果与本地 GCC 6.4 口径不一致（应为 3）");
static_assert(static_cast<int>(c_l_and) == 1,
              "launch operator& 常量结果与本地 GCC 6.4 口径不一致（应为 1）");
static_assert(static_cast<int>(c_l_xor) == 2,
              "launch operator^ 常量结果与本地 GCC 6.4 口径不一致（3 ^ 1 = 2）");
static_assert(static_cast<int>(c_l_not_async) == -2, "~async 应为 -2（GCC 6.4 future:151-152 的 int 按位取反）");
static_assert(static_cast<int>(c_l_not_deferred) == -3, "~deferred 应为 -3（GCC 6.4 future:151-152 的 int 按位取反）");
static_assert(static_cast<int>(c_l_not_any) == -4, "~any 应为 -4（3 的按位取反）");
static_assert(static_cast<int>(c_l_not_async) == static_cast<int>(~c_l_async),
              "launch operator~ 与 _enum 取反一致（async）");
static_assert(static_cast<int>(c_l_not_deferred) == static_cast<int>(~c_l_deferred),
              "launch operator~ 与 _enum 取反一致（deferred）");
static_assert(static_cast<int>(c_l_enum_or) == static_cast<int>(c_l_or), "（_enum,_enum）operator| 结果不一致");
static_assert(static_cast<int>(c_l_enum_xor) == (static_cast<int>(c_l_async) ^ static_cast<int>(c_l_deferred)),
              "（_enum,_enum）operator^ 结果不一致");
static_assert(static_cast<int>(c_l_enum_and) == static_cast<int>(c_l_async), "（_enum,_enum）operator& 结果不一致");
static_assert(static_cast<int>(c_l_enum_not) == static_cast<int>(c_l_not_async), "operator~(_enum) 结果不一致");

// 混合重载（launch,_enum）/（_enum,launch）：
constexpr cxx14::launch c_l_mix_or = c_l_any | cxx14::launch::deferred;
constexpr cxx14::launch c_l_mix_and = c_l_any & cxx14::launch::async;
constexpr cxx14::launch c_l_mix_xor = cxx14::launch::deferred ^ c_l_or;
constexpr cxx14::launch c_l_mix_eor = cxx14::launch::any | c_l_any;
constexpr cxx14::launch c_l_mix_eand = cxx14::launch::any & c_l_async;

static_assert(static_cast<int>(c_l_mix_or) == 3, "（launch,_enum）operator| 结果不一致");
static_assert(static_cast<int>(c_l_mix_and) == 1, "（launch,_enum）operator& 结果不一致");
static_assert(static_cast<int>(c_l_mix_xor) == (static_cast<int>(c_l_deferred) ^ static_cast<int>(c_l_or)),
              "（_enum,launch）operator^ 结果不一致");
static_assert(static_cast<int>(c_l_mix_eor) == 3, "（_enum,launch）operator| 结果不一致");
static_assert(static_cast<int>(c_l_mix_eand) == 1, "（_enum,launch）operator& 结果不一致");
static_assert(static_cast<int>(c_l_mix_or | c_l_mix_and) == 3, "launch 常量位或链失败");

// 非 constexpr（与 GCC 6.4 一致，C++14 不得把复合赋值误标为 constexpr）：
static_assert(!::std::is_literal_type<cxx14::unique_lock<cxx14::mutex> >::value,
              "unique_lock 依赖 mutex 运行期状态，非字面类型");

// mutex / once_flag（[thread.mutex.class] 30.4.1.2.1 / [thread.once.onceflag]
// 30.4.4.1）：C++14 静态初始化 + 平凡析构 + constexpr 默认构造，可作字面类型
// 并参与常量求值（契约 #31，1.1.6 task-130 已解决）。
constexpr cxx14::mutex c_m_default{};
constexpr cxx14::once_flag c_of_default{};

static_assert(::std::is_literal_type<cxx14::mutex>::value,
              "C++14 下 mutex 应为字面类型（静态初始化 + 平凡析构，契约 #31）");
static_assert(::std::is_literal_type<cxx14::once_flag>::value,
              "C++14 下 once_flag 应为字面类型（静态初始化 + 平凡析构，契约 #31）");
static_assert(::std::is_trivially_destructible<cxx14::mutex>::value,
              "C++14 下 mutex 析构应平凡（静态初始化路径不销毁资源）");
static_assert(::std::is_trivially_destructible<cxx14::once_flag>::value,
              "C++14 下 once_flag 析构应平凡");
static_assert(noexcept(cxx14::mutex()), "cxx14::mutex() 应 noexcept");
static_assert(noexcept(cxx14::once_flag()), "cxx14::once_flag() 应 noexcept");
static_assert(noexcept(cxx14::mutex()) == noexcept(::std::mutex()),
              "mutex 构造 noexcept 应与 std 一致");
static_assert(noexcept(cxx14::once_flag()) == noexcept(::std::once_flag()),
              "once_flag 构造 noexcept 应与 std 一致");

static_assert(!::std::is_literal_type<cxx14::future<int> >::value,
              "future 析构非平凡，非字面类型（B #31，std 同）");
static_assert(!::std::is_literal_type<cxx14::shared_future<int> >::value,
              "shared_future 析构非平凡，非字面类型（B #31，std 同）");
static_assert(!::std::is_literal_type<::std::future<int> >::value, "std::future 非字面类型（对拍）");
static_assert(!::std::is_literal_type<::std::shared_future<int> >::value, "std::shared_future 非字面类型（对拍）");

// ---------------------------------------------------------------------------
// 6. 返回类型对拍（constexpr / auto / 返回类型轮）
// ---------------------------------------------------------------------------
// future::get 三形态
static_assert(::std::is_same<decltype(::std::declval<cxx14::future<int> &>().get()), int>::value,
              "cxx14::future<T>::get() 应返回 T");
static_assert(::std::is_same<decltype(::std::declval<::std::future<int> &>().get()), int>::value,
              "std::future<T>::get() 返回 T（对拍）");
static_assert(::std::is_same<decltype(::std::declval<cxx14::future<int &> &>().get()), int &>::value,
              "cxx14::future<T&>::get() 应返回 T&");
static_assert(::std::is_same<decltype(::std::declval<::std::future<int &> &>().get()), int &>::value,
              "std::future<T&>::get() 返回 T&（对拍）");
static_assert(::std::is_same<decltype(::std::declval<cxx14::future<void> &>().get()), void>::value,
              "cxx14::future<void>::get() 应返回 void");
static_assert(::std::is_same<decltype(::std::declval<::std::future<void> &>().get()), void>::value,
              "std::future<void>::get() 返回 void（对拍）");

// shared_future::get 三形态
static_assert(::std::is_same<decltype(::std::declval<const cxx14::shared_future<int> &>().get()), const int &>::value,
              "cxx14::shared_future<T>::get() 应返回 const T&");
static_assert(::std::is_same<decltype(::std::declval<const ::std::shared_future<int> &>().get()), const int &>::value,
              "std::shared_future<T>::get() 返回 const T&（对拍）");
static_assert(::std::is_same<decltype(::std::declval<const cxx14::shared_future<int &> &>().get()), int &>::value,
              "cxx14::shared_future<T&>::get() 应返回 T&");
static_assert(::std::is_same<decltype(::std::declval<const ::std::shared_future<int &> &>().get()), int &>::value,
              "std::shared_future<T&>::get() 返回 T&（对拍）");
static_assert(::std::is_same<decltype(::std::declval<const cxx14::shared_future<void> &>().get()), void>::value,
              "cxx14::shared_future<void>::get() 应返回 void");
static_assert(::std::is_same<decltype(::std::declval<const ::std::shared_future<void> &>().get()), void>::value,
              "std::shared_future<void>::get() 返回 void（对拍）");

// share / valid / wait_for / wait_until
static_assert(::std::is_same<decltype(::std::declval<cxx14::future<int> &>().share()),
                             cxx14::shared_future<int> >::value,
              "cxx14::future<T>::share() 应返回 shared_future<T>");
static_assert(::std::is_same<decltype(::std::declval<::std::future<int> &>().share()),
                             ::std::shared_future<int> >::value,
              "std::future<T>::share() 返回 shared_future<T>（对拍）");
static_assert(::std::is_same<decltype(::std::declval<cxx14::future<int &> &>().share()),
                             cxx14::shared_future<int &> >::value,
              "cxx14::future<T&>::share() 应返回 shared_future<T&>");
static_assert(::std::is_same<decltype(::std::declval<cxx14::future<void> &>().share()),
                             cxx14::shared_future<void> >::value,
              "cxx14::future<void>::share() 应返回 shared_future<void>");
static_assert(::std::is_same<decltype(::std::declval<const cxx14::future<int> &>().valid()), bool>::value,
              "cxx14::future::valid() 应返回 bool");
static_assert(::std::is_same<decltype(::std::declval<const cxx14::shared_future<int> &>().valid()), bool>::value,
              "cxx14::shared_future::valid() 应返回 bool");
static_assert(::std::is_same<decltype(::std::declval<const cxx14::future<int> &>().wait_for(
                                 ::std::declval<cxx14::chrono::milliseconds>())),
                             cxx14::future_status>::value,
              "cxx14::future::wait_for 应返回 future_status");
static_assert(::std::is_same<decltype(::std::declval<const ::std::future<int> &>().wait_for(
                                 ::std::declval<::std::chrono::milliseconds>())),
                             ::std::future_status>::value,
              "std::future::wait_for 返回 future_status（对拍）");
static_assert(::std::is_same<decltype(::std::declval<const cxx14::shared_future<int> &>().wait_for(
                                 ::std::declval<cxx14::chrono::milliseconds>())),
                             cxx14::future_status>::value,
              "cxx14::shared_future::wait_for 应返回 future_status");
static_assert(::std::is_same<decltype(::std::declval<const cxx14::future<int> &>().wait_until(
                                 ::std::declval<cxx14::chrono::system_clock::time_point>())),
                             cxx14::future_status>::value,
              "cxx14::future::wait_until 应返回 future_status");
static_assert(::std::is_same<decltype(::std::declval<const ::std::future<int> &>().wait_until(
                                 ::std::declval<::std::chrono::system_clock::time_point>())),
                             ::std::future_status>::value,
              "std::future::wait_until 返回 future_status（对拍）");
static_assert(::std::is_same<decltype(::std::declval<const cxx14::shared_future<int> &>().wait_until(
                                 ::std::declval<cxx14::chrono::system_clock::time_point>())),
                             cxx14::future_status>::value,
              "cxx14::shared_future::wait_until 应返回 future_status");

// 错误码/异常接口
static_assert(::std::is_same<decltype(cxx14::future_category()), const cxx14::error_category &>::value,
              "cxx14::future_category() 应返回 const error_category&");
static_assert(::std::is_same<decltype(::std::future_category()), const ::std::error_category &>::value,
              "std::future_category() 返回 const error_category&（对拍）");
static_assert(::std::is_same<decltype(cxx14::make_error_code(cxx14::future_errc::broken_promise)),
                             cxx14::error_code>::value,
              "cxx14::make_error_code(future_errc) 应返回 error_code");
static_assert(::std::is_same<decltype(::std::make_error_code(::std::future_errc::broken_promise)),
                             ::std::error_code>::value,
              "std::make_error_code(future_errc) 返回 error_code（对拍）");
static_assert(::std::is_same<decltype(::std::declval<const cxx14::future_error &>().code()),
                             const cxx14::error_code &>::value,
              "cxx14::future_error::code() 应返回 const error_code&");
static_assert(::std::is_same<decltype(::std::declval<const ::std::future_error &>().code()),
                             const ::std::error_code &>::value,
              "std::future_error::code() 返回 const error_code&（对拍）");
static_assert(::std::is_same<decltype(::std::declval<const cxx14::future_error &>().what()), const char *>::value,
              "cxx14::future_error::what() 应返回 const char*");
static_assert(::std::is_same<decltype(::std::declval<const ::std::future_error &>().what()), const char *>::value,
              "std::future_error::what() 返回 const char*（对拍）");

// launch 运算返回类型
static_assert(::std::is_same<decltype(::std::declval<cxx14::launch>() & ::std::declval<cxx14::launch>()),
                             cxx14::launch>::value,
              "cxx14 launch operator& 应返回 launch");
static_assert(::std::is_same<decltype(::std::declval<::std::launch>() & ::std::declval<::std::launch>()),
                             ::std::launch>::value,
              "std launch operator& 返回 launch（对拍）");
static_assert(::std::is_same<decltype(::std::declval<cxx14::launch>() | ::std::declval<cxx14::launch>()),
                             cxx14::launch>::value,
              "cxx14 launch operator| 应返回 launch");
static_assert(::std::is_same<decltype(::std::declval<cxx14::launch>() ^ ::std::declval<cxx14::launch>()),
                             cxx14::launch>::value,
              "cxx14 launch operator^ 应返回 launch");
static_assert(::std::is_same<decltype(~::std::declval<cxx14::launch>()), cxx14::launch>::value,
              "cxx14 launch operator~ 应返回 launch");
static_assert(::std::is_same<decltype(::std::declval<::std::launch>() | ::std::declval<::std::launch>()),
                             ::std::launch>::value,
              "std launch operator| 返回 launch（对拍）");
static_assert(::std::is_same<decltype(::std::declval<cxx14::launch &>() &= ::std::declval<cxx14::launch>()),
                             cxx14::launch &>::value,
              "cxx14 launch operator&= 应返回 launch&");
static_assert(::std::is_same<decltype(::std::declval<::std::launch &>() &= ::std::declval<::std::launch>()),
                             ::std::launch &>::value,
              "std launch operator&= 返回 launch&（对拍）");
static_assert(::std::is_same<decltype(::std::declval<cxx14::launch &>() |= ::std::declval<cxx14::launch>()),
                             cxx14::launch &>::value,
              "cxx14 launch operator|= 应返回 launch&");
static_assert(::std::is_same<decltype(::std::declval<cxx14::launch &>() ^= ::std::declval<cxx14::launch>()),
                             cxx14::launch &>::value,
              "cxx14 launch operator^= 应返回 launch&");

// 锁/线程/条件变量代表性返回类型
static_assert(::std::is_same<decltype(::std::declval<cxx14::mutex &>().try_lock()), bool>::value,
              "cxx14::mutex::try_lock() 应返回 bool");
static_assert(::std::is_same<decltype(::std::declval<::std::mutex &>().try_lock()), bool>::value,
              "std::mutex::try_lock() 返回 bool（对拍）");
static_assert(::std::is_same<decltype(::std::declval<cxx14::unique_lock<cxx14::mutex> &>().owns_lock()), bool>::value,
              "cxx14::unique_lock::owns_lock() 应返回 bool");
static_assert(::std::is_same<decltype(::std::declval<::std::unique_lock<::std::mutex> &>().owns_lock()), bool>::value,
              "std::unique_lock::owns_lock() 返回 bool（对拍）");
static_assert(::std::is_same<decltype(::std::declval<cxx14::unique_lock<cxx14::mutex> &>().mutex()),
                             cxx14::mutex *>::value,
              "cxx14::unique_lock::mutex() 应返回 mutex_type*");
static_assert(::std::is_same<decltype(::std::declval<::std::unique_lock<::std::mutex> &>().mutex()),
                             ::std::mutex *>::value,
              "std::unique_lock::mutex() 返回 mutex_type*（对拍）");
static_assert(::std::is_same<decltype(::std::declval<cxx14::unique_lock<cxx14::mutex> &>().release()),
                             cxx14::mutex *>::value,
              "cxx14::unique_lock::release() 应返回 mutex_type*");
static_assert(::std::is_same<decltype(::std::declval<::std::unique_lock<::std::mutex> &>().release()),
                             ::std::mutex *>::value,
              "std::unique_lock::release() 返回 mutex_type*（对拍）");
static_assert(::std::is_same<decltype(::std::declval<cxx14::unique_lock<cxx14::mutex> &>().lock()), void>::value,
              "cxx14::unique_lock::lock() 应返回 void");
static_assert(::std::is_same<decltype(::std::declval<cxx14::shared_lock<cxx14::shared_timed_mutex> &>().owns_lock()),
                             bool>::value,
              "cxx14::shared_lock::owns_lock() 应返回 bool");
static_assert(::std::is_same<decltype(::std::declval<::std::shared_lock<::std::shared_timed_mutex> &>().owns_lock()),
                             bool>::value,
              "std::shared_lock::owns_lock() 返回 bool（对拍）");
static_assert(::std::is_same<decltype(::std::declval<cxx14::shared_timed_mutex &>().try_lock_shared()), bool>::value,
              "cxx14::shared_timed_mutex::try_lock_shared() 应返回 bool");
static_assert(::std::is_same<decltype(::std::declval<::std::shared_timed_mutex &>().try_lock_shared()), bool>::value,
              "std::shared_timed_mutex::try_lock_shared() 返回 bool（对拍）");
static_assert(::std::is_same<decltype(::std::declval<cxx14::thread &>().joinable()), bool>::value,
              "cxx14::thread::joinable() 应返回 bool");
static_assert(::std::is_same<decltype(::std::declval<::std::thread &>().joinable()), bool>::value,
              "std::thread::joinable() 返回 bool（对拍）");
static_assert(::std::is_same<decltype(::std::declval<cxx14::thread &>().get_id()), cxx14::thread::id>::value,
              "cxx14::thread::get_id() 应返回 thread::id");
static_assert(::std::is_same<decltype(::std::declval<::std::thread &>().get_id()), ::std::thread::id>::value,
              "std::thread::get_id() 返回 thread::id（对拍）");
static_assert(::std::is_same<decltype(cxx14::thread::hardware_concurrency()), unsigned>::value,
              "cxx14::thread::hardware_concurrency() 应返回 unsigned");
static_assert(::std::is_same<decltype(::std::thread::hardware_concurrency()), unsigned>::value,
              "std::thread::hardware_concurrency() 返回 unsigned（对拍）");
static_assert(::std::is_same<decltype(::std::declval<cxx14::condition_variable &>().wait(
                                 ::std::declval<cxx14::unique_lock<cxx14::mutex> &>())),
                             void>::value,
              "cxx14::condition_variable::wait(lock) 应返回 void");
static_assert(::std::is_same<decltype(::std::declval<cxx14::condition_variable &>().wait_for(
                                 ::std::declval<cxx14::unique_lock<cxx14::mutex> &>(),
                                 ::std::declval<cxx14::chrono::milliseconds>())),
                             cxx14::cv_status>::value,
              "cxx14::condition_variable::wait_for 应返回 cv_status");
static_assert(::std::is_same<decltype(::std::declval<::std::condition_variable &>().wait_for(
                                 ::std::declval<::std::unique_lock<::std::mutex> &>(),
                                 ::std::declval<::std::chrono::milliseconds>())),
                             ::std::cv_status>::value,
              "std::condition_variable::wait_for 返回 cv_status（对拍）");
static_assert(::std::is_same<decltype(::std::declval<cxx14::condition_variable &>().wait_until(
                                 ::std::declval<cxx14::unique_lock<cxx14::mutex> &>(),
                                 ::std::declval<cxx14::chrono::system_clock::time_point>())),
                             cxx14::cv_status>::value,
              "cxx14::condition_variable::wait_until 应返回 cv_status");
static_assert(::std::is_same<decltype(::std::declval<cxx14::condition_variable &>().notify_one()), void>::value,
              "cxx14::condition_variable::notify_one() 应返回 void");
static_assert(::std::is_same<decltype(::std::declval<::std::condition_variable &>().notify_one()), void>::value,
              "std::condition_variable::notify_one() 返回 void（对拍）");

// ---------------------------------------------------------------------------
// 7. 运行期语义：constexpr 对象真实可用，且载体取值与本地 GCC 6.4 基准一致
// ---------------------------------------------------------------------------
// CONTRACT: concurrency:31
TEST(ConcurrencyConstexpr, ConstexprTagsDriveScopedLocks)
{
  cxx14::mutex m;
  {
    cxx14::unique_lock<cxx14::mutex> lk(m, c_defer_default);
    EXPECT_FALSE(lk.owns_lock());
    lk.lock();
    EXPECT_TRUE(lk.owns_lock());
    lk.unlock();
    EXPECT_FALSE(lk.owns_lock());
  }
  {
    cxx14::unique_lock<cxx14::mutex> lk(m, c_try_default);
    EXPECT_TRUE(lk.owns_lock());
    lk.unlock();
    EXPECT_FALSE(lk.owns_lock());
  }
  m.lock();
  {
    cxx14::unique_lock<cxx14::mutex> lk(m, c_adopt_default);
    EXPECT_TRUE(lk.owns_lock());
  }
  {
    cxx14::unique_lock<cxx14::mutex> lk(m, c_defer_copy);
    EXPECT_FALSE(lk.owns_lock());
  }
  {
    cxx14::unique_lock<cxx14::mutex> lk(m, c_try_copy);
    EXPECT_TRUE(lk.owns_lock());
    lk.unlock();
    EXPECT_FALSE(lk.owns_lock());
  }
  m.lock();
  {
    cxx14::unique_lock<cxx14::mutex> lk(m, c_adopt_copy);
    EXPECT_TRUE(lk.owns_lock());
  }
  EXPECT_TRUE(m.try_lock());
  m.unlock();
}

TEST(ConcurrencyConstexpr, CarrierValuesMatchGcc64Reference)
{
  // 取值基准统一为本地 GCC 6.4 源码（third_party/gcc-6.4/include/c++/6/）：
  //   condition_variable:62 cv_status{no_timeout=0, timeout=1}
  //   future:65-71 future_errc{future_already_retrieved=1, promise_already_satisfied=2,
  //                            no_state=3, broken_promise=4}
  //   future:164-169 future_status{ready=0, timeout=1, deferred=2}
  //   future:127-152 launch{async=1, deferred=2}，~ 为 int 取反；any=3 为本库扩展
  // 不把宿主 ::std 的底层枚举表示当基准（不同标准库实现可能不同）。
  EXPECT_EQ(static_cast<int>(c_cv_nt), 0);
  EXPECT_EQ(static_cast<int>(c_cv_to), 1);
  EXPECT_EQ(static_cast<int>(c_fe_far), 1);
  EXPECT_EQ(static_cast<int>(c_fe_pas), 2);
  EXPECT_EQ(static_cast<int>(c_fe_ns), 3);
  EXPECT_EQ(static_cast<int>(c_fe_bp), 4);
  EXPECT_EQ(static_cast<int>(c_fs_ready), 0);
  EXPECT_EQ(static_cast<int>(c_fs_timeout), 1);
  EXPECT_EQ(static_cast<int>(c_fs_deferred), 2);
  EXPECT_EQ(static_cast<int>(c_l_async), 1);
  EXPECT_EQ(static_cast<int>(c_l_deferred), 2);
  EXPECT_EQ(static_cast<int>(c_l_any), 3);
  EXPECT_EQ(static_cast<int>(c_l_not_async), -2);
  EXPECT_EQ(static_cast<int>(c_l_not_deferred), -3);
  EXPECT_EQ(static_cast<int>(c_l_not_any), -4);

  cxx14::launch l = c_l_any;
  l &= c_l_async;
  EXPECT_EQ(static_cast<int>(l), 1);
  l |= c_l_deferred;
  EXPECT_EQ(static_cast<int>(l), 3);
  l ^= c_l_deferred;
  EXPECT_EQ(static_cast<int>(l), 1);
}

TEST(ConcurrencyConstexpr, FutureStatusInObservableWait)
{
  cxx14::promise<int> p;
  cxx14::future<int> f = p.get_future();
  EXPECT_TRUE(f.valid());
  EXPECT_EQ(static_cast<int>(f.wait_for(cxx14::chrono::milliseconds(0))),
            static_cast<int>(cxx14::future_status::timeout));
  p.set_value(7);
  EXPECT_EQ(static_cast<int>(f.wait_for(cxx14::chrono::milliseconds(0))),
            static_cast<int>(cxx14::future_status::ready));
  EXPECT_EQ(f.get(), 7);
  EXPECT_FALSE(f.valid());
}

TEST(ConcurrencyConstexpr, FutureErrcValuesInObservableError)
{
  // 基准：本地 GCC 6.4 future:65-71（1/2/3/4）；不依赖宿主 ::std 的枚举数值。
  EXPECT_EQ(cxx14::make_error_code(cxx14::future_errc::future_already_retrieved).value(), 1);
  EXPECT_EQ(cxx14::make_error_code(cxx14::future_errc::promise_already_satisfied).value(), 2);
  EXPECT_EQ(cxx14::make_error_code(cxx14::future_errc::no_state).value(), 3);
  EXPECT_EQ(cxx14::make_error_code(cxx14::future_errc::broken_promise).value(), 4);

  cxx14::future<int> f;
  {
    cxx14::promise<int> p;
    cxx14::future<int> tmp = p.get_future();
    f = cxx14::move(tmp);
  }
  try
    {
      (void)f.get();
      FAIL() << "promise 未赋值即析构，future::get() 应抛出 future_error";
    }
  catch (const cxx14::future_error &e)
    {
      EXPECT_EQ(e.code().value(), 4);
      EXPECT_TRUE(e.code() == cxx14::future_errc::broken_promise);
      EXPECT_NE(static_cast<const char *>(0), e.what());
    }
}

// ---------------------------------------------------------------------------
// 8. mutex / once_flag：C++14 静态初始化路径下的运行期语义（契约 #31）
// ---------------------------------------------------------------------------
struct OnceCounter
{
  int *calls;
  void operator()() const { ++*calls; }
};

TEST(ConcurrencyConstexpr, MutexAndOnceFlagConstexprObjectsUsableAtRuntime)
{
  // constexpr 构造的字面类型对象（静态初始化路径；析构平凡，不销毁运行期资源）。
  const void *pm = &c_m_default;
  const void *pf = &c_of_default;
  EXPECT_NE(static_cast<const void *>(0), pm);
  EXPECT_NE(static_cast<const void *>(0), pf);

  // 运行期 mutex：lock/try_lock/unlock 语义与既有运行期路径一致。
  cxx14::mutex m;
  m.lock();
  EXPECT_FALSE(m.try_lock());
  m.unlock();
  EXPECT_TRUE(m.try_lock());
  m.unlock();

  // 运行期 once_flag：call_once 仍只执行一次。
  cxx14::once_flag flag;
  int calls = 0;
  OnceCounter body;
  body.calls = &calls;
  cxx14::call_once(flag, body);
  cxx14::call_once(flag, body);
  EXPECT_EQ(calls, 1);
}

} // namespace
