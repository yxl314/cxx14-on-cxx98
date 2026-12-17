// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。
//
#ifndef CXX14_DETAIL_PLATFORM_OS_POSIX_CLOCK_HPP
#define CXX14_DETAIL_PLATFORM_OS_POSIX_CLOCK_HPP 1

// cxx14/detail/platform/os/posix/clock.hpp —— POSIX 时钟原语后端
//
// 提供的原语（cxx14::detail::platform::posix::clock）：
//   now_realtime_ns()   绝对 CLOCK_REALTIME 纳秒 —— 等待超时口径（atomic_futex 的
//                       futex 绝对超时、pthread_cond_timedwait 的绝对 deadline
//                       都按这个时钟解释）；
//   now_monotonic_ns()  绝对 CLOCK_MONOTONIC 纳秒 —— 仅 has_monotonic==1 时有效；
//   now_wall_ns()       chrono system_clock 口径的墙钟纳秒。POSIX 既有实现用
//                       gettimeofday（微秒精度），这里刻意保持同一口径，避免改变
//                       chrono 的可观察精度/边界。
//
// 平台兼容：Linux 优先 syscall(/__NR_clock_gettime)，避免 el6（glibc 2.12）把
// clock_gettime 放在 librt 里导致额外链接依赖；其它有 clock_gettime 的 POSIX
// 直接调 libc 包装；两者都没有时 realtime 退化为 gettimeofday（单调时钟缺失 →
// has_monotonic=0，不拿墙钟冒充单调时钟）。
//
// clock::has_monotonic 是 enum 常量，供上层（chrono 的 steady_clock 提供与否）做
// 预处理选择；本头不实现 C++14 语义。
// 本目录是 OS 后端轴：允许系统头/原始平台宏/内建；业务头与 select/ 不得模仿。

#include <cxx14/detail/platform/compiler/types.hpp>
#include <cxx14/detail/platform/platform.hpp>

#include <time.h>
#include <sys/time.h>
#include <cstdlib>

#if CXX14_PLATFORM_HAS_SYSCALL
# include <sys/syscall.h>
# include <unistd.h>
#endif

/* POSIX 时钟源单值选择（唯一 owner：本头）。os/backend.hpp 把该 ID 映射为
 * 平台层的 CXX14_CLOCK_SOURCE_ID，并据此一次性派生
 * CXX14_CHRONO_HAS_MONOTONIC_CLOCK —— 不在两处重复推导。
 *   syscall(1) = Linux syscall(__NR_clock_gettime)（避免 el6 librt 链接依赖）；
 *   libc(2)    = libc clock_gettime；
 *   gettimeofday(0) = 无单调时钟源。
 * 测试钩子：-DCXX14_DETAIL_POSIX_CLOCK_FORCE_GETTIMEOFDAY 强制 gettimeofday 档；
 * 故障注入钩子：-DCXX14_DETAIL_POSIX_CLOCK_TEST_MONOTONIC_FAIL 让
 * posix_clock_monotonic() 恒失败（档位仍为 syscall/libc），用于验证
 * now_monotonic_ns() 的 fail-fast 语义（steady_clock 不会静默返回 0）。
 * 仅测试用，生产构建不要定义。 */
#define CXX14_DETAIL_POSIX_CLOCK_GETTIMEOFDAY 0
#define CXX14_DETAIL_POSIX_CLOCK_SYSCALL      1
#define CXX14_DETAIL_POSIX_CLOCK_LIBC         2

#if defined(CXX14_DETAIL_POSIX_CLOCK_FORCE_GETTIMEOFDAY)
# define CXX14_DETAIL_POSIX_CLOCK_SOURCE_ID CXX14_DETAIL_POSIX_CLOCK_GETTIMEOFDAY
#elif CXX14_PLATFORM_HAS_SYSCALL && defined(__NR_clock_gettime)
# define CXX14_DETAIL_POSIX_CLOCK_SOURCE_ID CXX14_DETAIL_POSIX_CLOCK_SYSCALL
#elif CXX14_PLATFORM_HAS_CLOCK_GETTIME
# define CXX14_DETAIL_POSIX_CLOCK_SOURCE_ID CXX14_DETAIL_POSIX_CLOCK_LIBC
#else
# define CXX14_DETAIL_POSIX_CLOCK_SOURCE_ID CXX14_DETAIL_POSIX_CLOCK_GETTIMEOFDAY
#endif

namespace cxx14
{
namespace detail
{
namespace platform
{
namespace posix
{

/* C++98 没有 `<cstdint>`/int64_t 保证；64 位扩展整型统一取
 * compiler/types.hpp 的 long_long（-Wlong-long 诊断抑制在平台层收口）。
 * 时钟计数统一用纳秒（与 chrono 的 duration<int64_t, nano> 一致；
 * int64 纳秒约 ±292 年）。 */
typedef ::cxx14::detail::platform::compiler::long_long clock_rep;

/// POSIX 时钟原语。
struct clock
{
	/* 是否有真正的单调时钟源（CLOCK_MONOTONIC 可经 syscall 或 libc 取得）。
	 * 0 时 now_monotonic_ns() 不存在（诚实降级，不拿墙钟冒充单调时钟）。 */
#if CXX14_DETAIL_POSIX_CLOCK_SOURCE_ID != CXX14_DETAIL_POSIX_CLOCK_GETTIMEOFDAY
	enum
	{
		has_monotonic = 1
	};
#else
	enum
	{
		has_monotonic = 0
	};
#endif

	/// 绝对 CLOCK_REALTIME 纳秒（等待超时口径；无 clock_gettime 时 gettimeofday）。
	static clock_rep now_realtime_ns()
	{
		struct timespec __ts;
		if (posix_clock_realtime(&__ts))
			return to_ns(__ts);
		struct timeval __tv;
		::gettimeofday(&__tv, 0);
		return clock_rep(__tv.tv_sec) * clock_rep(1000000000)
		       + clock_rep(__tv.tv_usec) * clock_rep(1000);
	}

#if CXX14_DETAIL_POSIX_CLOCK_SOURCE_ID != CXX14_DETAIL_POSIX_CLOCK_GETTIMEOFDAY
	/// 绝对 CLOCK_MONOTONIC 纳秒；仅在 has_monotonic==1 时可用。
	static clock_rep now_monotonic_ns()
	{
		struct timespec __ts;
		if (posix_clock_monotonic(&__ts))
			return to_ns(__ts);
		/* CLOCK_MONOTONIC 是 POSIX 强制要求的时钟，正常不会失败。若内核/运行
		 * 环境异常（seccomp 拒绝、ENOSYS、EINVAL 等），返回 0 会让 steady_clock
		 * 倒退到 epoch，违反 is_steady==true 的承诺，故选择 fail-fast：把「单调
		 * 时钟不可用」暴露成显式进程终止，而不是静默的错误时间。墙钟回退由
		 * CXX14_DETAIL_POSIX_CLOCK_FORCE_GETTIMEOFDAY 档在编译期处理（不拿
		 * 墙钟冒充单调时钟）。契约：docs/test-contract/chrono.md #36。
		 * 故障注入：CXX14_DETAIL_POSIX_CLOCK_TEST_MONOTONIC_FAIL。 */
		std::abort();
		return clock_rep(0); /* 不可达；仅为满足 -Wreturn-type。 */
	}
#endif

	/// chrono system_clock 口径的墙钟纳秒：POSIX 实现用 gettimeofday。
	static clock_rep now_wall_ns()
	{
		struct timeval __tv;
		::gettimeofday(&__tv, 0);
		return clock_rep(__tv.tv_sec) * clock_rep(1000000000)
		       + clock_rep(__tv.tv_usec) * clock_rep(1000);
	}

private:
	static clock_rep to_ns(const struct timespec& __ts)
	{
		return clock_rep(__ts.tv_sec) * clock_rep(1000000000)
		       + clock_rep(__ts.tv_nsec);
	}

	/// 绝对 CLOCK_REALTIME 到 timespec；成功返回 true。
	static bool posix_clock_realtime(struct timespec* __ts)
	{
#if CXX14_DETAIL_POSIX_CLOCK_SOURCE_ID == CXX14_DETAIL_POSIX_CLOCK_SYSCALL
		return ::syscall(__NR_clock_gettime, CLOCK_REALTIME, __ts) == 0;
#elif CXX14_DETAIL_POSIX_CLOCK_SOURCE_ID == CXX14_DETAIL_POSIX_CLOCK_LIBC
		return ::clock_gettime(CLOCK_REALTIME, __ts) == 0;
#else
		(void)__ts;
		return false;
#endif
	}

#if CXX14_DETAIL_POSIX_CLOCK_SOURCE_ID != CXX14_DETAIL_POSIX_CLOCK_GETTIMEOFDAY
	/// 绝对 CLOCK_MONOTONIC 到 timespec；成功返回 true。
	static bool posix_clock_monotonic(struct timespec* __ts)
	{
#if defined(CXX14_DETAIL_POSIX_CLOCK_TEST_MONOTONIC_FAIL)
		/* 故障注入：模拟内核拒绝 CLOCK_MONOTONIC（seccomp/ENOSYS 等）。 */
		(void)__ts;
		return false;
#elif CXX14_DETAIL_POSIX_CLOCK_SOURCE_ID == CXX14_DETAIL_POSIX_CLOCK_SYSCALL
		return ::syscall(__NR_clock_gettime, CLOCK_MONOTONIC, __ts) == 0;
#else
		return ::clock_gettime(CLOCK_MONOTONIC, __ts) == 0;
#endif
	}
#endif
};

} // namespace posix
} // namespace platform
} // namespace detail
} // namespace cxx14

#endif // CXX14_DETAIL_PLATFORM_OS_POSIX_CLOCK_HPP
