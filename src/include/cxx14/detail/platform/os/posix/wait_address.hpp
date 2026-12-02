#ifndef _CXX14_DETAIL_PLATFORM_OS_POSIX_WAIT_ADDRESS_HPP
#define _CXX14_DETAIL_PLATFORM_OS_POSIX_WAIT_ADDRESS_HPP 1

// ===========================================================================
// cxx14/detail/platform/os/posix/wait_address.hpp —— POSIX 地址等待原语（P2a）
//
// 平台层 P2a：本文件实现 P1 占位接口 `platform::wait_address` 的 POSIX 后端。
// 接口约定见 /tmp/platform-team/INTERFACE.md §2（P2a/P2b/P5 共用）与
// detail/platform/os/clock.hpp 的文件头；P2b 在 os/win32/、os/single/ 下提供
// 同名结构，P5 合并后在 select/backend.hpp 补 platform_backend<id>::wait_address
// 的 typedef（P2a 不改该文件）。
//
// 语义（与 GCC 6.4 libstdc++ atomic_futex 的 _M_futex_wait_until 对齐，供
// P5 把 atomic_futex 从「自带 futex/condvar 分支」改为平台原语时零语义损失）：
//   wait(addr, expected, has_timeout, abs_sec, abs_nsec)
//       原子字以**完整 32 位值**比较（含 atomic_futex 的 waiter bit）；
//       返回 false 当且仅当在截止时间到达且值仍等于 expected（超时）；
//       值已变化 / EAGAIN / EINTR / 伪唤醒都返回 true，由调用方重读值判定。
//       超时是**绝对 CLOCK_REALTIME**（不是相对时长），与 GCC 的
//       FUTEX_WAIT_BITSET|FUTEX_CLOCK_REALTIME 口径一致。
//   notify_one(addr)  唤醒至少一个等待该地址的线程（POSIX 回退实现是 bucket 级
//                     broadcast，属于「更强」实现，合法且不会丢唤醒）；
//   notify_all(addr)  唤醒全部等待该地址的线程。
//   * notify 只把地址当哈希键，**不解引用**它，因此允许在对象销毁后 notify
//     （futex 语义；atomic_futex 的注释明确依赖这一点）。
//
// 两条实现路径（编译期二选一）：
//   1) Linux futex（CXX14_PLATFORM_HAS_FUTEX 且 SYS_futex 可见）：
//      syscall(SYS_futex, FUTEX_WAIT_BITSET|FUTEX_CLOCK_REALTIME|FUTEX_PRIVATE_FLAG,
//      expected, &abs_ts, 0, FUTEX_BITSET_MATCH_ANY)；
//      FUTEX_WAKE|FUTEX_PRIVATE_FLAG 用 INT_MAX/1 个唤醒。
//      可 -DCXX14_ATOMIC_FUTEX_NO_LINUX 强制关闭 futex 来验证回退路径（与
//      atomic_futex 的既有开关同一语义）。
//   2) 其它 POSIX（macOS/FreeBSD/Cygwin/MinGW winpthreads 或强制关闭 futex）：
//      32 个地址哈希桶，每桶 pthread_mutex_t + pthread_cond_t（静态
//      PTHREAD_*_INITIALIZER 初始化，无运行期构造/析构、无额外链接依赖）。
//      等待者在桶锁内「检查值 → cond_wait/timedwait」，唤醒方在同一桶锁内
//      broadcast，经典谓词-条件变量握手保证不丢唤醒；跨地址哈希冲突只会造成
//      伪唤醒（等待者重查后继续睡），不影响语义。
//
// 可移植性：仅在 GCC/Clang 系 POSIX 目标上使用（Linux/macOS/MinGW），非 GCC
// 编译器走 volatile 退化读取（后端轴允许内建，见方案 §规则）。
//
// 本目录是 OS 后端轴：允许系统头/原始平台宏/内建；业务头与 select/ 不得模仿。
// ===========================================================================

#include <cxx14/detail/platform/platform.hpp>

#include <cstddef>
#include <time.h>
#include <errno.h>

#if CXX14_PLATFORM_HAS_FUTEX
/* Linux futex 路径：sys/syscall.h 提供 SYS_futex，linux/futex.h 提供操作码。
 * 若该平台未定义 SYS_futex（极老内核头/裁剪环境），自动落到 condvar 回退。 */
# include <sys/syscall.h>
# include <unistd.h>
# include <linux/futex.h>
# if defined(SYS_futex)
#  define CXX14_DETAIL_POSIX_HAS_FUTEX 1
# endif
#endif

#if !defined(CXX14_DETAIL_POSIX_HAS_FUTEX)
# define CXX14_DETAIL_POSIX_HAS_FUTEX 0
/* 回退路径：地址哈希桶与 pthread 条件变量。 */
# include <pthread.h>
#endif

namespace cxx14
{
namespace detail
{
namespace platform
{
namespace posix
{

/* ======================================================================
 * 1. Linux futex 路径
 * ====================================================================== */
#if CXX14_DETAIL_POSIX_HAS_FUTEX

/// 地址等待原语；接口约定见 /tmp/platform-team/INTERFACE.md §2。
struct wait_address
{
	/// 等待 *addr 变为 != expected；false = 超时。
	static bool wait(const unsigned* __addr, unsigned __expected,
	                 bool __has_timeout, long __abs_sec, long __abs_nsec)
	{
		struct timespec __ts;
		if (__has_timeout)
		{
			__ts.tv_sec = (time_t)__abs_sec;
			__ts.tv_nsec = __abs_nsec;
		}
		/* FUTEX_WAIT_BITSET + FUTEX_CLOCK_REALTIME 的超时是**绝对**
		 * CLOCK_REALTIME 时间（与 GCC 6.4 system_clock 语义一致）；无超时时
		 * 传 0。EAGAIN（值已变）/EINTR（信号）都返回 true 交给调用方重读。 */
		int __ret = (int)::syscall((long)SYS_futex,
		                           const_cast<unsigned*>(__addr),
		                           FUTEX_WAIT_BITSET | FUTEX_CLOCK_REALTIME
		                               | FUTEX_PRIVATE_FLAG,
		                           __expected, __has_timeout ? &__ts : 0, 0,
		                           FUTEX_BITSET_MATCH_ANY);
		if (__ret == 0)
			return true;
		return errno != ETIMEDOUT;
	}

	/// 唤醒至少一个等待 *addr 的线程。
	static void notify_one(const unsigned* __addr)
	{
		(void)::syscall((long)SYS_futex, const_cast<unsigned*>(__addr),
		                FUTEX_WAKE | FUTEX_PRIVATE_FLAG, 1, 0, 0, 0);
	}

	/// 唤醒全部等待 *addr 的线程。
	static void notify_all(const unsigned* __addr)
	{
		(void)::syscall((long)SYS_futex, const_cast<unsigned*>(__addr),
		                FUTEX_WAKE | FUTEX_PRIVATE_FLAG, 0x7fffffff, 0, 0, 0);
	}
};

/* ======================================================================
 * 2. pthread mutex + condvar 回退路径
 *
 * 32 个哈希桶；每桶的 mutex/cond 用 PTHREAD_*_INITIALIZER 常量初始化（无
 * 运行期构造、无析构、无额外链接依赖）。函数内 static 数组在 inline 函数
 * 内是程序唯一实例（C++98 ODR 与 COMDAT 合并保证），不同 TU 的 wait/notify
 * 操作同一张桶表。
 * ====================================================================== */
#else

namespace waiter_pool
{

enum
{
	waiter_bucket_count = 32
};

struct bucket
{
	pthread_mutex_t mutex;
	pthread_cond_t cond;
};

#define CXX14_DETAIL_POSIX_WAITER_BUCKET_INIT \
	{ PTHREAD_MUTEX_INITIALIZER, PTHREAD_COND_INITIALIZER }

/// 对象销毁后仍可用（只把地址当哈希键，不解引用）。
inline bucket& bucket_for(const void* __addr)
{
	static bucket __buckets[waiter_bucket_count] = {
	    CXX14_DETAIL_POSIX_WAITER_BUCKET_INIT, CXX14_DETAIL_POSIX_WAITER_BUCKET_INIT,
	    CXX14_DETAIL_POSIX_WAITER_BUCKET_INIT, CXX14_DETAIL_POSIX_WAITER_BUCKET_INIT,
	    CXX14_DETAIL_POSIX_WAITER_BUCKET_INIT, CXX14_DETAIL_POSIX_WAITER_BUCKET_INIT,
	    CXX14_DETAIL_POSIX_WAITER_BUCKET_INIT, CXX14_DETAIL_POSIX_WAITER_BUCKET_INIT,
	    CXX14_DETAIL_POSIX_WAITER_BUCKET_INIT, CXX14_DETAIL_POSIX_WAITER_BUCKET_INIT,
	    CXX14_DETAIL_POSIX_WAITER_BUCKET_INIT, CXX14_DETAIL_POSIX_WAITER_BUCKET_INIT,
	    CXX14_DETAIL_POSIX_WAITER_BUCKET_INIT, CXX14_DETAIL_POSIX_WAITER_BUCKET_INIT,
	    CXX14_DETAIL_POSIX_WAITER_BUCKET_INIT, CXX14_DETAIL_POSIX_WAITER_BUCKET_INIT,
	    CXX14_DETAIL_POSIX_WAITER_BUCKET_INIT, CXX14_DETAIL_POSIX_WAITER_BUCKET_INIT,
	    CXX14_DETAIL_POSIX_WAITER_BUCKET_INIT, CXX14_DETAIL_POSIX_WAITER_BUCKET_INIT,
	    CXX14_DETAIL_POSIX_WAITER_BUCKET_INIT, CXX14_DETAIL_POSIX_WAITER_BUCKET_INIT,
	    CXX14_DETAIL_POSIX_WAITER_BUCKET_INIT, CXX14_DETAIL_POSIX_WAITER_BUCKET_INIT,
	    CXX14_DETAIL_POSIX_WAITER_BUCKET_INIT, CXX14_DETAIL_POSIX_WAITER_BUCKET_INIT,
	    CXX14_DETAIL_POSIX_WAITER_BUCKET_INIT, CXX14_DETAIL_POSIX_WAITER_BUCKET_INIT,
	    CXX14_DETAIL_POSIX_WAITER_BUCKET_INIT, CXX14_DETAIL_POSIX_WAITER_BUCKET_INIT,
	    CXX14_DETAIL_POSIX_WAITER_BUCKET_INIT, CXX14_DETAIL_POSIX_WAITER_BUCKET_INIT};
	::std::size_t __index
	    = (reinterpret_cast< ::std::size_t>(__addr) >> 2)
	      & (::std::size_t)(waiter_bucket_count - 1);
	return __buckets[__index];
}

#undef CXX14_DETAIL_POSIX_WAITER_BUCKET_INIT

/// 原子读 32 位字（等待谓词重查用；不依赖上层 atomic 头，避免循环依赖）。
inline unsigned load_word(const unsigned* __addr)
{
#if defined(__GNUC__) || defined(__clang__)
	/* GCC 4.1+/Clang 全系；CAS 写回同值 = 原子读 + 全栅栏（与上层 seq_cst
	 * 语义匹配，且 TSAN 可识别为原子访问）。 */
	return __sync_val_compare_and_swap(const_cast<unsigned*>(__addr), 0u, 0u);
#else
	return *reinterpret_cast<const volatile unsigned*>(__addr);
#endif
}

} // namespace waiter_pool

/// 地址等待原语（pthread 回退实现）；接口约定同 futex 路径。
struct wait_address
{
	static bool wait(const unsigned* __addr, unsigned __expected,
	                 bool __has_timeout, long __abs_sec, long __abs_nsec)
	{
		waiter_pool::bucket& __b = waiter_pool::bucket_for(__addr);
		::pthread_mutex_lock(&__b.mutex);
		for (;;)
		{
			if (waiter_pool::load_word(__addr) != __expected)
			{
				::pthread_mutex_unlock(&__b.mutex);
				return true;
			}
			if (!__has_timeout)
			{
				int __rc = ::pthread_cond_wait(&__b.cond, &__b.mutex);
				if (__rc != 0 && __rc != EINTR)
				{
					/* 错误按「可能已变化」返回 true（与 futex 路径对
					 * EAGAIN/EINTR 的口径一致，交给调用方重读判定）。 */
					::pthread_mutex_unlock(&__b.mutex);
					return true;
				}
			}
			else
			{
				struct timespec __ts;
				__ts.tv_sec = (time_t)__abs_sec;
				__ts.tv_nsec = __abs_nsec;
				int __rc = ::pthread_cond_timedwait(&__b.cond, &__b.mutex,
				                                    &__ts);
				if (__rc == ETIMEDOUT)
				{
					/* 截止时间到：只有值仍等于 expected 才算超时。 */
					const bool __changed
					    = waiter_pool::load_word(__addr) != __expected;
					::pthread_mutex_unlock(&__b.mutex);
					return __changed;
				}
				if (__rc != 0 && __rc != EINTR)
				{
					::pthread_mutex_unlock(&__b.mutex);
					return true;
				}
			}
			/* 唤醒/伪唤醒/被信号打断：回到循环重查谓词。 */
		}
	}

	/// 唤醒至少一个等待该地址的线程。
	/// 说明：实现为「桶级 broadcast」——比 notify_one 更强的合法实现；同一桶内
	/// 其它地址的等待者会被伪唤醒并重查谓词，不会丢唤醒。
	static void notify_one(const unsigned* __addr)
	{
		waiter_pool::bucket& __b = waiter_pool::bucket_for(__addr);
		::pthread_mutex_lock(&__b.mutex);
		::pthread_cond_broadcast(&__b.cond);
		::pthread_mutex_unlock(&__b.mutex);
	}

	/// 唤醒全部等待该地址的线程（桶级 broadcast，跨地址只会多唤醒）。
	static void notify_all(const unsigned* __addr)
	{
		waiter_pool::bucket& __b = waiter_pool::bucket_for(__addr);
		::pthread_mutex_lock(&__b.mutex);
		::pthread_cond_broadcast(&__b.cond);
		::pthread_mutex_unlock(&__b.mutex);
	}
};

#endif // CXX14_DETAIL_POSIX_HAS_FUTEX

} // namespace posix
} // namespace platform
} // namespace detail
} // namespace cxx14

#endif // _CXX14_DETAIL_PLATFORM_OS_POSIX_WAIT_ADDRESS_HPP
