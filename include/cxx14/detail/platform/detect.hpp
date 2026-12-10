#ifndef CXX14_DETAIL_PLATFORM_DETECT_HPP
#define CXX14_DETAIL_PLATFORM_DETECT_HPP 1

// cxx14/detail/platform/detect.hpp —— 平台探测与能力宏（唯一原始宏边界）。
//
// 本文件是 detail/platform/ 内唯一允许出现原始平台宏（_WIN32/__linux__/__GNUC__/
// _MSC_VER/__i386__ ...）的探测头，只做「探测 + 翻译成归一化宏/平台 ID」，不含任何
// 系统头；可被任意实现头安全包含，不会把 <pthread.h>/<windows.h> 带进公共 TU。
// 目录职责：detect.hpp 唯一探测边界；platform.hpp 总伞头（detect + select/*）；
//   select/ 局部 TMP 分发（只消费归一化宏/ID）；compiler/ os/ arch/ abi/ 各轴后端。
//
// 产出 1（旧宏，语义/取值不变）：CXX14_PLATFORM_POSIX/WINDOWS/HAS_PTHREAD/HAS_FUTEX/
//   HAS_CLOCK_GETTIME/HAS_SYSCALL、CXX14_GTHREAD_PTHREAD/_WIN32/_SINGLE。
// 产出 2（归一化宏，业务头只依赖这些）：CXX14_PLATFORM_SINGLE、CXX14_COMPILER_GNU/
//   _CLANG/_MSVC、CXX14_ARCH_X86/_X86_64/_ARM/_ARM64/_GENERIC、CXX14_ABI_ITANIUM/_MSVC、
//   CXX14_PLATFORM_ID/CXX14_COMPILER_ID/CXX14_ARCH_ID/CXX14_ABI_ID（枚举值 token）。
// 注意：_ID 宏展开为 select/platform_id.hpp 的枚举常量，使用点必须已包含该头；单独包含
// 本头时只应使用能力宏。
// 用户覆盖（与旧配置一致）：-DCXX14_GTHREAD_SINGLE、-DCXX14_PLATFORM_NO_POSIX、
//   -DCXX14_ATOMIC_FUTEX_NO_LINUX、-DCXX14_PLATFORM_NO_SYSCALL。
// 该头是 detail 内部实现，只允许库头包含（check_layout L5）。

/* ---------------------------------------------------------------------------
 * 1. 平台族
 * ------------------------------------------------------------------------- */
#if defined(_WIN32) && !defined(__CYGWIN__)
# define CXX14_PLATFORM_WINDOWS 1
#else
# define CXX14_PLATFORM_WINDOWS 0
#endif

#if defined(CXX14_PLATFORM_NO_POSIX)
/* 用户强制「无 POSIX」退化：用于在 POSIX 机器上验证其它分支。 */
# define CXX14_PLATFORM_POSIX 0
#elif defined(__unix__) || defined(__linux__) || defined(__APPLE__) \
    || defined(__FreeBSD__) || defined(__CYGWIN__)
# define CXX14_PLATFORM_POSIX 1
#else
# define CXX14_PLATFORM_POSIX 0
#endif

/* ---------------------------------------------------------------------------
 * 2. 线程/系统接口能力（旧宏，语义保持不变）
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
 * 3. gthread 后端选择（旧宏，语义保持不变）
 *
 * 语义：
 *   * 用户显式 -DCXX14_GTHREAD_SINGLE → 单线程（不包含线程系统头）；
 *   * 否则平台有 pthread → CXX14_GTHREAD_PTHREAD=1；
 *   * 否则 MSVC（_MSC_VER，无 <pthread.h>）→ CXX14_GTHREAD_WIN32=1
 *     （Win32 API 真实线程后端，P1 起实现位于
 *     detail/platform/os/win32/gthread.hpp）；
 *   * 否则自动视为单线程并补定义 CXX14_GTHREAD_SINGLE（让依赖该宏的
 *     thread::id 等退化分支一致生效）。
 * 注：CXX14_GTHREAD_PTHREAD / WIN32 / SINGLE 是本库既有公开选择宏，
 * 这里只是把「选择」从 gthread.hpp 的 include 之后提前到 include 之前；
 * 三个后端对公共头是同一套 __gthread_* API（见 os/<name>/gthread.hpp）。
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

/* 归一化：本次构建是否选中单线程后端（P3/P6 后用 trait 代替；P1 保留宏供旧分支使用）。 */
#if defined(CXX14_GTHREAD_SINGLE)
# define CXX14_PLATFORM_SINGLE 1
#else
# define CXX14_PLATFORM_SINGLE 0
#endif

/* ---------------------------------------------------------------------------
 * 4. 编译器族（归一化）
 *
 * 顺序有意：Clang 同时定义 __clang__ 与 __GNUC__（Clang-cl 还会定义 _MSC_VER），
 * 先判 _MSC_VER（Clang-cl 按 MSVC 工具链对待），再 clang，最后 GNU。
 * ------------------------------------------------------------------------- */
#if defined(_MSC_VER)
# define CXX14_COMPILER_MSVC 1
# define CXX14_COMPILER_CLANG 0
# define CXX14_COMPILER_GNU 0
# define CXX14_COMPILER_OTHER 0
#elif defined(__clang__)
# define CXX14_COMPILER_MSVC 0
# define CXX14_COMPILER_CLANG 1
# define CXX14_COMPILER_GNU 0
# define CXX14_COMPILER_OTHER 0
#elif defined(__GNUC__)
# define CXX14_COMPILER_MSVC 0
# define CXX14_COMPILER_CLANG 0
# define CXX14_COMPILER_GNU 1
# define CXX14_COMPILER_OTHER 0
#else
# define CXX14_COMPILER_MSVC 0
# define CXX14_COMPILER_CLANG 0
# define CXX14_COMPILER_GNU 0
# define CXX14_COMPILER_OTHER 1
#endif

/* ---------------------------------------------------------------------------
 * 5. 架构族（归一化）
 * ------------------------------------------------------------------------- */
#if defined(__x86_64__) || defined(_M_X64)
# define CXX14_ARCH_X86_64 1
# define CXX14_ARCH_X86 0
# define CXX14_ARCH_ARM 0
# define CXX14_ARCH_ARM64 0
# define CXX14_ARCH_GENERIC 0
#elif defined(__i386__) || defined(_M_IX86)
# define CXX14_ARCH_X86_64 0
# define CXX14_ARCH_X86 1
# define CXX14_ARCH_ARM 0
# define CXX14_ARCH_ARM64 0
# define CXX14_ARCH_GENERIC 0
#elif defined(__aarch64__) || defined(_M_ARM64)
# define CXX14_ARCH_X86_64 0
# define CXX14_ARCH_X86 0
# define CXX14_ARCH_ARM 0
# define CXX14_ARCH_ARM64 1
# define CXX14_ARCH_GENERIC 0
#elif defined(__arm__) || defined(_M_ARM)
# define CXX14_ARCH_X86_64 0
# define CXX14_ARCH_X86 0
# define CXX14_ARCH_ARM 1
# define CXX14_ARCH_ARM64 0
# define CXX14_ARCH_GENERIC 0
#else
# define CXX14_ARCH_X86_64 0
# define CXX14_ARCH_X86 0
# define CXX14_ARCH_ARM 0
# define CXX14_ARCH_ARM64 0
# define CXX14_ARCH_GENERIC 1
#endif

/* ---------------------------------------------------------------------------
 * 6. 异常 ABI 族（归一化）
 *
 * MSVC 工具链（含 clang-cl）走 MSVC EH；GNU/Clang（含 MinGW）走 Itanium EH。
 * 具体符号/入口收进 detail/platform/abi/。
 * ------------------------------------------------------------------------- */
#if defined(_MSC_VER)
# define CXX14_ABI_MSVC 1
# define CXX14_ABI_ITANIUM 0
#elif defined(__GNUC__)
# define CXX14_ABI_MSVC 0
# define CXX14_ABI_ITANIUM 1
#else
# define CXX14_ABI_MSVC 0
# define CXX14_ABI_ITANIUM 0
#endif

/* ---------------------------------------------------------------------------
 * 7. 平台 ID（枚举值 token；枚举本体在 select/platform_id.hpp）
 *
 * 平台 ID 对应「本次选中的 OS 后端」而不是编译宿主：-DCXX14_GTHREAD_SINGLE 时
 * 即使宿主是 Linux 也取 id_single。三套 OS 后端与三个 ID 一一对应，业务头不再看原始宏。
 * ------------------------------------------------------------------------- */
#if defined(CXX14_GTHREAD_WIN32)
# define CXX14_PLATFORM_ID ::cxx14::detail::platform::id_win32
#elif defined(CXX14_GTHREAD_PTHREAD)
# define CXX14_PLATFORM_ID ::cxx14::detail::platform::id_posix
#else
# define CXX14_PLATFORM_ID ::cxx14::detail::platform::id_single
#endif

#if CXX14_COMPILER_MSVC
# define CXX14_COMPILER_ID ::cxx14::detail::platform::compiler_msvc
#elif CXX14_COMPILER_CLANG
# define CXX14_COMPILER_ID ::cxx14::detail::platform::compiler_clang
#elif CXX14_COMPILER_GNU
# define CXX14_COMPILER_ID ::cxx14::detail::platform::compiler_gnu
#else
# define CXX14_COMPILER_ID ::cxx14::detail::platform::compiler_other
#endif

#if CXX14_ARCH_X86_64
# define CXX14_ARCH_ID ::cxx14::detail::platform::arch_x86_64
#elif CXX14_ARCH_X86
# define CXX14_ARCH_ID ::cxx14::detail::platform::arch_x86
#elif CXX14_ARCH_ARM64
# define CXX14_ARCH_ID ::cxx14::detail::platform::arch_arm64
#elif CXX14_ARCH_ARM
# define CXX14_ARCH_ID ::cxx14::detail::platform::arch_arm
#else
# define CXX14_ARCH_ID ::cxx14::detail::platform::arch_generic
#endif

#if CXX14_ABI_MSVC
# define CXX14_ABI_ID ::cxx14::detail::platform::abi_msvc
#elif CXX14_ABI_ITANIUM
# define CXX14_ABI_ID ::cxx14::detail::platform::abi_itanium
#else
# define CXX14_ABI_ID ::cxx14::detail::platform::abi_unknown
#endif

#endif // CXX14_DETAIL_PLATFORM_DETECT_HPP
