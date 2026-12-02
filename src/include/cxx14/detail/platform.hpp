#ifndef _CXX14_DETAIL_PLATFORM_HPP
#define _CXX14_DETAIL_PLATFORM_HPP 1

// ===========================================================================
// cxx14/detail/platform.hpp —— 平台探测内部头（深度扫描 T3）
//
// 背景：本库要在 el6（CentOS 6 / glibc 2.12 / g++ 4.4.7）、现代 Linux、
// MinGW(winpthreads)、以及**无 POSIX 线程**的平台上都能编译。此前各模块
// 在文件顶部**无条件**包含 <pthread.h>/<sys/time.h>/<sched.h> 等系统头，
// 后端选择宏却在其后判断 —— 这是真实的移植缺陷（无 pthread 平台上即使想用
// 单线程退化也编不过）。
//
// 本头只做“探测 + 给出宏”，不包含任何系统头（保持可被任何实现头安全包含）。
// 各实现头按这里的宏条件化自己的 include 与后端选择：
//
//   CXX14_PLATFORM_POSIX              1 = POSIX（unix/linux/apple/freebsd/cygwin）
//   CXX14_PLATFORM_WINDOWS            1 = Windows（_WIN32 且非 Cygwin）
//   CXX14_PLATFORM_HAS_PTHREAD        1 = 有 POSIX pthread（POSIX 或 MinGW
//                                     winpthreads）
//   CXX14_PLATFORM_HAS_FUTEX          1 = 有 Linux futex（linux 且未禁用）
//   CXX14_PLATFORM_HAS_CLOCK_GETTIME  1 = 有 clock_gettime（POSIX 计时器/
//                                     Linux syscall/Apple/FreeBSD/MinGW）
//   CXX14_PLATFORM_HAS_SYSCALL        1 = 有 Linux syscall(SYS_*)（而非 libc 包装）
//
// 线程后端选择（沿用本库既有公开宏，T1 只重命名 __GTHREAD_* 宏，不动它们）：
//   CXX14_GTHREAD_PTHREAD             1 = pthread 后端
//   CXX14_GTHREAD_WIN32               1 = Win32 线程后端（MSVC 等无 pthread 的
//                                         Windows 工具链；实现见
//                                         detail/concurrency/win32_thread.hpp）
//   CXX14_GTHREAD_SINGLE              1 = 单线程退化（不包含任何线程系统头）
//
// 用户覆盖：
//   -DCXX14_GTHREAD_SINGLE        强制单线程后端（无论平台是否有 pthread）
//   -DCXX14_PLATFORM_NO_POSIX     强制“无 POSIX”退化分支（用于在 POSIX 机器上
//                                 验证非 POSIX 路径；此时 POSIX/HAS_PTHREAD/
//                                 HAS_FUTEX/HAS_CLOCK_GETTIME 全为 0）
//   -DCXX14_ATOMIC_FUTEX_NO_LINUX 既有开关：禁用 Linux futex（atomic_futex）
//   -DCXX14_PLATFORM_NO_SYSCALL   禁用 syscall(SYS_*) 形式（走 libc 包装）
//
// 该头是 detail 内部实现，不承诺 ABI/接口兼容；只允许库头包含（check_layout
// L5），消费者经伞头/模块聚合头间接使用。
// ===========================================================================

/* ---------------------------------------------------------------------------
 * 1. 平台族
 * ------------------------------------------------------------------------- */
#if defined(_WIN32) && !defined(__CYGWIN__)
# define CXX14_PLATFORM_WINDOWS 1
#else
# define CXX14_PLATFORM_WINDOWS 0
#endif

#if defined(CXX14_PLATFORM_NO_POSIX)
/* 用户强制“无 POSIX”退化：用于在 POSIX 机器上验证其它分支。 */
# define CXX14_PLATFORM_POSIX 0
#elif defined(__unix__) || defined(__linux__) || defined(__APPLE__) \
    || defined(__FreeBSD__) || defined(__CYGWIN__)
# define CXX14_PLATFORM_POSIX 1
#else
# define CXX14_PLATFORM_POSIX 0
#endif

/* ---------------------------------------------------------------------------
 * 2. 线程/系统接口能力
 * ------------------------------------------------------------------------- */
#if defined(CXX14_PLATFORM_NO_POSIX)
/* 强制无 POSIX 时，即使平台本身有 pthread 也当作没有（模拟无 POSIX 平台）。 */
# define CXX14_PLATFORM_HAS_PTHREAD 0
#elif CXX14_PLATFORM_POSIX || defined(__MINGW32__)
/* MinGW 本身不是 POSIX（chrono 走 Windows 分支），但 winpthreads 提供
 * <pthread.h>，gthread 后端可用。 */
# define CXX14_PLATFORM_HAS_PTHREAD 1
#else
# define CXX14_PLATFORM_HAS_PTHREAD 0
#endif

#if defined(CXX14_PLATFORM_NO_POSIX) || !defined(__linux__) \
    || defined(CXX14_ATOMIC_FUTEX_NO_LINUX)
# define CXX14_PLATFORM_HAS_FUTEX 0
#else
# define CXX14_PLATFORM_HAS_FUTEX 1
#endif

#if defined(CXX14_PLATFORM_NO_POSIX) || defined(CXX14_PLATFORM_NO_SYSCALL)
# define CXX14_PLATFORM_HAS_SYSCALL 0
#elif defined(__linux__)
# define CXX14_PLATFORM_HAS_SYSCALL 1
#else
# define CXX14_PLATFORM_HAS_SYSCALL 0
#endif

#if defined(CXX14_PLATFORM_NO_POSIX)
# define CXX14_PLATFORM_HAS_CLOCK_GETTIME 0
#elif defined(__linux__) || defined(__APPLE__) || defined(__FreeBSD__) \
    || defined(__MINGW32__) || (defined(_POSIX_TIMERS) && _POSIX_TIMERS > 0)
# define CXX14_PLATFORM_HAS_CLOCK_GETTIME 1
#else
# define CXX14_PLATFORM_HAS_CLOCK_GETTIME 0
#endif

/* ---------------------------------------------------------------------------
 * 3. gthread 后端选择（GCC: bits/gthr.h 末尾 #include <bits/gthr-default.h>）
 *
 * 语义：
 *   * 用户显式 -DCXX14_GTHREAD_SINGLE → 单线程（不包含线程系统头）；
 *   * 否则平台有 pthread → CXX14_GTHREAD_PTHREAD=1；
 *   * 否则 MSVC（_MSC_VER，无 <pthread.h>）→ CXX14_GTHREAD_WIN32=1
 *     （Win32 API 真实线程后端，实现见 detail/concurrency/win32_thread.hpp）；
 *   * 否则自动视为单线程并补定义 CXX14_GTHREAD_SINGLE（让依赖该宏的
 *     thread::id 等退化分支一致生效）。
 * 注：CXX14_GTHREAD_PTHREAD 是本库既有公开选择宏（gthread 注释中有记），
 * 这里只是把“选择”从 gthread.hpp 的 include 之后提前到 include 之前；
 * CXX14_GTHREAD_WIN32 是同一选择位上的第三个后端（语义 = 真实线程后端，
 * 公共头里与 CXX14_GTHREAD_PTHREAD 一起条件化“需要平台初始化/销毁”的路径）。
 * ------------------------------------------------------------------------- */
#if defined(CXX14_GTHREAD_SINGLE)
# ifdef CXX14_GTHREAD_PTHREAD
#  undef CXX14_GTHREAD_PTHREAD
# endif
# ifdef CXX14_GTHREAD_WIN32
#  undef CXX14_GTHREAD_WIN32
# endif
#elif CXX14_PLATFORM_HAS_PTHREAD && !defined(CXX14_GTHREAD_PTHREAD)
# define CXX14_GTHREAD_PTHREAD 1
#elif CXX14_PLATFORM_WINDOWS && defined(_MSC_VER) \
      && !defined(CXX14_GTHREAD_WIN32)
# define CXX14_GTHREAD_WIN32 1
#endif

#if !defined(CXX14_GTHREAD_PTHREAD) && !defined(CXX14_GTHREAD_SINGLE) \
    && !defined(CXX14_GTHREAD_WIN32)
# define CXX14_GTHREAD_SINGLE 1
#endif

#endif // _CXX14_DETAIL_PLATFORM_HPP
