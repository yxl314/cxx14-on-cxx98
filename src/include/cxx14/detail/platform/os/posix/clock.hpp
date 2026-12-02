#ifndef _CXX14_DETAIL_PLATFORM_OS_POSIX_CLOCK_HPP
#define _CXX14_DETAIL_PLATFORM_OS_POSIX_CLOCK_HPP 1

// ===========================================================================
// cxx14/detail/platform/os/posix/clock.hpp —— POSIX 时钟原语后端（P2a）
//
// 平台层 P2a：本文件实现 P1 占位接口 `platform::clock` 的 POSIX 后端。
// 接口约定见 /tmp/platform-team/INTERFACE.md（P2a/P2b/P5 共用）与
// detail/platform/os/clock.hpp 的文件头；P2b 在 os/win32/、os/single/ 下提供
// 同名结构，P5 合并后再在 select/backend.hpp 补 platform_backend<id>::clock
// typedef（P2a 不改该文件）。
//
// 提供的原语（`cxx14::detail::platform::posix::clock`）：
//   now_realtime_ns()   绝对 CLOCK_REALTIME 纳秒 —— 等待超时口径
//                       （atomic_futex 的 futex 绝对超时、pthread_cond_timedwait
//                        的绝对 deadline 都按这个时钟解释）；
//   now_monotonic_ns()  绝对 CLOCK_MONOTONIC 纳秒 —— 仅 has_monotonic==1 时有效；
//   now_wall_ns()       chrono system_clock 口径的墙钟纳秒。POSIX 既有实现用的是
//                       gettimeofday（微秒精度），这里**刻意保持同一口径**，避免
//                       P3/P6 接线时改变 chrono 的可观察精度/边界。
//
// 平台兼容口径（对齐既有 chrono/atomic_futex/gthread 的既有实现，保语义不变）：
//   * Linux：优先 syscall(SYS_clock_gettime)/syscall(__NR_clock_gettime)，避免
//     el6（glibc 2.12）把 clock_gettime 放在 librt 里导致额外链接依赖；
//   * 其它有 clock_gettime 的 POSIX（macOS/FreeBSD/MinGW 等）：直接调 libc 包装；
//   * 既无 syscall 形式也无 clock_gettime 的 POSIX：realtime 退化为 gettimeofday
//     （**单调时钟缺失** → has_monotonic=0，不拿墙钟冒充单调时钟）。
//
// 编译期能力：clock::has_monotonic 是 enum 常量，供上层（chrono 的
// steady_clock 提供与否）做预处理选择；本头不实现 C++14 语义。
//
// 本目录是 OS 后端轴：允许系统头/原始平台宏/内建；业务头与 select/ 不得模仿。
// ===========================================================================

#include <cxx14/detail/platform/platform.hpp>

#include <time.h>
#include <sys/time.h>

#if CXX14_PLATFORM_HAS_SYSCALL
# include <sys/syscall.h>
# include <unistd.h>
#endif

/* 时钟源选择（后端内部实现细节；对外只暴露 clock::has_monotonic 与三个函数）：
 *   1 = Linux syscall(__NR_clock_gettime) 形式（避免 el6 的 librt 链接依赖）；
 *   2 = libc clock_gettime；
 *   0 = 只有 gettimeofday（无单调时钟源）。
 * 测试钩子：-DCXX14_DETAIL_POSIX_CLOCK_FORCE_GETTIMEOFDAY 强制 0 路径，用于在
 * 现代 Linux 上真实验证 gettimeofday 兼容分支（生产构建不要定义）。 */
#if defined(CXX14_DETAIL_POSIX_CLOCK_FORCE_GETTIMEOFDAY)
# define CXX14_DETAIL_POSIX_CLOCK_MODE 0
#elif CXX14_PLATFORM_HAS_SYSCALL && defined(__NR_clock_gettime)
# define CXX14_DETAIL_POSIX_CLOCK_MODE 1
#elif CXX14_PLATFORM_HAS_CLOCK_GETTIME
# define CXX14_DETAIL_POSIX_CLOCK_MODE 2
#else
# define CXX14_DETAIL_POSIX_CLOCK_MODE 0
#endif

namespace cxx14
{
namespace detail
{
namespace platform
{
namespace posix
{

/* C++98 没有 `<cstdint>`/int64_t 保证；本库统一用 `long long` 的 __extension__
 * 别名。时钟计数统一用纳秒（与 chrono 的 duration<int64_t, nano> 一致；
 * int64 纳秒约 ±292 年）。GCC 老版本对 `__extension__ typedef` 仍会报
 * -Wlong-long，故照 atomic.hpp 的既有做法在 GCC>=4.6 上定点屏蔽该告警。 */
# if defined(__GNUC__) && !defined(__clang__) \
     && (((__GNUC__ * 100) + __GNUC_MINOR__) >= 406)
#  pragma GCC diagnostic push
#  pragma GCC diagnostic ignored "-Wlong-long"
# endif
__extension__ typedef long long clock_rep;
# if defined(__GNUC__) && !defined(__clang__) \
     && (((__GNUC__ * 100) + __GNUC_MINOR__) >= 406)
#  pragma GCC diagnostic pop
# endif

/// POSIX 时钟原语；接口约定见 /tmp/platform-team/INTERFACE.md §3。
struct clock
{
	/* 是否有真正的单调时钟源（CLOCK_MONOTONIC 可经 syscall 或 libc 取得）。
	 * 0 时 now_monotonic_ns() 不存在（诚实降级，不拿墙钟冒充单调时钟）。 */
#if CXX14_DETAIL_POSIX_CLOCK_MODE != 0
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

#if CXX14_DETAIL_POSIX_CLOCK_MODE != 0
	/// 绝对 CLOCK_MONOTONIC 纳秒；仅在 has_monotonic==1 时可用。
	static clock_rep now_monotonic_ns()
	{
		struct timespec __ts;
		if (posix_clock_monotonic(&__ts))
			return to_ns(__ts);
		/* CLOCK_MONOTONIC 是 POSIX 强制要求的时钟，正常不会失败；若内核/运行
		 * 环境异常则不拿墙钟冒充单调时钟，返回 0 让上层看到退化（文档化）。 */
		return 0;
	}
#endif

	/// chrono system_clock 口径的墙钟纳秒：POSIX 既有实现一直是 gettimeofday。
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
#if CXX14_DETAIL_POSIX_CLOCK_MODE == 1
		return ::syscall(__NR_clock_gettime, CLOCK_REALTIME, __ts) == 0;
#elif CXX14_DETAIL_POSIX_CLOCK_MODE == 2
		return ::clock_gettime(CLOCK_REALTIME, __ts) == 0;
#else
		(void)__ts;
		return false;
#endif
	}

#if CXX14_DETAIL_POSIX_CLOCK_MODE != 0
	/// 绝对 CLOCK_MONOTONIC 到 timespec；成功返回 true。
	static bool posix_clock_monotonic(struct timespec* __ts)
	{
#if CXX14_DETAIL_POSIX_CLOCK_MODE == 1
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

#undef CXX14_DETAIL_POSIX_CLOCK_MODE

#endif // _CXX14_DETAIL_PLATFORM_OS_POSIX_CLOCK_HPP
