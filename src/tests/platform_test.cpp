// 回归测试：平台层隔离 + <stdint.h> 自包含（深度扫描 T3）。
//
// 覆盖：
//  1) detail/platform.hpp 的平台探测宏在“默认构建”下自洽（POSIX/Windows 互斥、
//     pthread/futex/clock_gettime 能力与后端选择一致）；
//  2) 线程后端选择：默认 = pthread 后端（POSIX/MinGW）；MSVC/Win32 = WIN32
//     真实线程后端（CXX14_GTHREAD_WIN32）；显式 -DCXX14_GTHREAD_SINGLE 时 =
//     单线程后端（本文件用 #if 分支同时适配三种编译方式，便于 smoke）；
//  3) detail/bitset/stdint.hpp 的定宽类型宽度正确（无论走编译器内建宏路径
//     还是 <stdint.h> 回退路径；CXX14_HAS_C99_STDINT 记录实际路径）；
//  4) chrono::system_clock::now() 在三种平台分支下都能返回非负、单调不倒退的
//     时间戳（非 POSIX 分支是秒级退化，仍应非负）；
//  5) 上述类型上的 atomic 基本操作可运行（stdint 类型与 atomic 别名族联动）。
//
// 注：本测试经伞头间接获得 CXX14_PLATFORM_* 宏（平台探测头是 detail 层，
// 消费者按 L5 纪律不直接包含）。
#include <cxx14/cxx14.hpp>

#include <cstddef>
#include <cstdio>

namespace
{
int g_checks = 0;
int g_fails = 0;

#define CHECK(cond)                                                            \
  do                                                                           \
    {                                                                          \
      ++g_checks;                                                              \
      if (!(cond))                                                             \
        {                                                                      \
          std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond);           \
          ++g_fails;                                                           \
        }                                                                      \
    }                                                                          \
  while (0)

void
test_platform_macros()
{
  // 平台族：POSIX 与 Windows 必须互斥（Cygwin 记为 POSIX）。
  CHECK(!(CXX14_PLATFORM_POSIX && CXX14_PLATFORM_WINDOWS));

#if defined(CXX14_PLATFORM_NO_POSIX)
  /* 用户强制“无 POSIX”模拟：即使编译机是 POSIX，探测也必须全 0。 */
  CHECK(!CXX14_PLATFORM_POSIX);
  CHECK(!CXX14_PLATFORM_WINDOWS);
#elif defined(_WIN32) && !defined(__CYGWIN__)
  CHECK(CXX14_PLATFORM_WINDOWS);
  CHECK(!CXX14_PLATFORM_POSIX);
#elif defined(__unix__) || defined(__linux__) || defined(__APPLE__) \
    || defined(__FreeBSD__) || defined(__CYGWIN__)
  CHECK(CXX14_PLATFORM_POSIX);
  CHECK(!CXX14_PLATFORM_WINDOWS);
#else
  CHECK(!CXX14_PLATFORM_POSIX);
  CHECK(!CXX14_PLATFORM_WINDOWS);
#endif

  // 能力宏取值合法（0/1 语义）。
  CHECK(CXX14_PLATFORM_HAS_PTHREAD == 0 || CXX14_PLATFORM_HAS_PTHREAD == 1);
  CHECK(CXX14_PLATFORM_HAS_FUTEX == 0 || CXX14_PLATFORM_HAS_FUTEX == 1);
  CHECK(CXX14_PLATFORM_HAS_CLOCK_GETTIME == 0
        || CXX14_PLATFORM_HAS_CLOCK_GETTIME == 1);
  CHECK(CXX14_PLATFORM_HAS_SYSCALL == 0 || CXX14_PLATFORM_HAS_SYSCALL == 1);

  // 依赖关系：futex 只在 linux 上有；syscall 只在 linux 上有。
#if defined(__linux__) && !defined(CXX14_PLATFORM_NO_POSIX) \
    && !defined(CXX14_ATOMIC_FUTEX_NO_LINUX)
  CHECK(CXX14_PLATFORM_HAS_FUTEX);
  CHECK(CXX14_PLATFORM_HAS_SYSCALL);
#else
  CHECK(!CXX14_PLATFORM_HAS_FUTEX);
#endif

  // 线程后端选择与 pthread 能力的自洽性由本文件末尾的编译期 #if 断言覆盖
  // （预处理器符号不能在表达式中用 defined()）。
}

} // namespace

// 线程后端选择的编译期断言：宏组合必须自洽（同一时刻至多一个后端）。
// 三个后端：pthread（POSIX/MinGW）、WIN32（MSVC 真实线程后端）、SINGLE（退化）。
#if defined(CXX14_GTHREAD_PTHREAD) && defined(CXX14_GTHREAD_SINGLE)
# error "CXX14_GTHREAD_PTHREAD 与 CXX14_GTHREAD_SINGLE 不能同时定义"
#endif
#if defined(CXX14_GTHREAD_WIN32) && defined(CXX14_GTHREAD_PTHREAD)
# error "CXX14_GTHREAD_WIN32 与 CXX14_GTHREAD_PTHREAD 不能同时定义"
#endif
#if defined(CXX14_GTHREAD_WIN32) && defined(CXX14_GTHREAD_SINGLE)
# error "CXX14_GTHREAD_WIN32 与 CXX14_GTHREAD_SINGLE 不能同时定义"
#endif
#if !defined(CXX14_GTHREAD_PTHREAD) && !defined(CXX14_GTHREAD_SINGLE) \
    && !defined(CXX14_GTHREAD_WIN32)
# error "必须选定一个 gthread 后端（PTHREAD / WIN32 / SINGLE）"
#endif
#if defined(CXX14_GTHREAD_PTHREAD) && !CXX14_PLATFORM_HAS_PTHREAD
# error "无 pthread 平台不得选 pthread 后端"
#endif
#if defined(CXX14_GTHREAD_WIN32) && !CXX14_PLATFORM_WINDOWS
# error "Win32 线程后端只能用于 Windows 平台"
#endif
#if defined(CXX14_GTHREAD_PTHREAD) && !defined(CXX14_GTHREADS)
# error "pthread 后端必须定义 CXX14_GTHREADS（与 GCC gthr-posix 的 __GTHREADS 语义一致）"
#endif
#if defined(CXX14_GTHREAD_WIN32) && (!defined(CXX14_GTHREADS) || !CXX14_GTHREADS)
# error "Win32 真实线程后端必须定义 CXX14_GTHREADS=1"
#endif

namespace
{

void
test_stdint_widths()
{
  // detail/bitset/stdint.hpp 的定宽类型宽度（用 atomic 的 value_type 间接取
  // 宽度，避免消费者直接包含 detail 头）。
  CHECK((sizeof(cxx14::atomic_int_least8_t::value_type) == 1));
  CHECK((sizeof(cxx14::atomic_int_least16_t::value_type) == 2));
  CHECK((sizeof(cxx14::atomic_int_least32_t::value_type) == 4));
  CHECK((sizeof(cxx14::atomic_int_least64_t::value_type) == 8));
  CHECK((sizeof(cxx14::atomic_uint_least8_t::value_type) == 1));
  CHECK((sizeof(cxx14::atomic_uint_least16_t::value_type) == 2));
  CHECK((sizeof(cxx14::atomic_uint_least32_t::value_type) == 4));
  CHECK((sizeof(cxx14::atomic_uint_least64_t::value_type) == 8));

  CHECK((sizeof(cxx14::atomic_int_fast8_t::value_type) >= 1));
  CHECK((sizeof(cxx14::atomic_int_fast16_t::value_type) >= 2));
  CHECK((sizeof(cxx14::atomic_int_fast32_t::value_type) >= 4));
  CHECK((sizeof(cxx14::atomic_int_fast64_t::value_type) == 8));
  CHECK((sizeof(cxx14::atomic_uint_fast8_t::value_type) >= 1));
  CHECK((sizeof(cxx14::atomic_uint_fast64_t::value_type) == 8));

  CHECK((sizeof(cxx14::atomic_intptr_t::value_type) == sizeof(void *)));
  CHECK((sizeof(cxx14::atomic_uintptr_t::value_type) == sizeof(void *)));
  CHECK((sizeof(cxx14::atomic_intmax_t::value_type) >= 8));
  CHECK((sizeof(cxx14::atomic_uintmax_t::value_type) >= 8));

  // 走的是哪条路：0 = 编译器内建宏（不依赖 <stdint.h>），1 = <stdint.h> 回退。
  CHECK(CXX14_HAS_C99_STDINT == 0 || CXX14_HAS_C99_STDINT == 1);
}

void
test_stdint_atomic_ops()
{
  cxx14::atomic_int_least32_t __a(1);
  CHECK(__a.load() == 1);
  CHECK(__a.fetch_add(2) == 1);
  CHECK(__a.load() == 3);
  CHECK(__a.exchange(7) == 3);
  cxx14::atomic_int_least32_t::value_type __e = 7;
  CHECK(__a.compare_exchange_strong(__e, 9));
  CHECK(__a.load() == 9);

  cxx14::atomic_uintptr_t __p(0);
  __p.store(0x10);
  CHECK(__p.load() == 0x10);
  CHECK(__p.fetch_add(4) == 0x10);
  CHECK(__p.load() == 0x14);
}

void
test_chrono_now()
{
  // 三种平台分支（Windows / POSIX / time() 退化）都应给出非负、不倒退的时间。
  cxx14::chrono::system_clock::time_point __t1
    = cxx14::chrono::system_clock::now();
  CHECK(__t1.time_since_epoch().count() >= 0);
  cxx14::chrono::system_clock::time_point __t2
    = cxx14::chrono::system_clock::now();
  CHECK(__t2 >= __t1);
  // steady_clock 只在有单调时钟源的平台提供（CXX14_CHRONO_HAS_STEADY_CLOCK；
  // 无单调时钟平台按 C 类诚实降级，不拿墙钟冒充）——退化构建必须仍然编译。
#if defined(CXX14_CHRONO_HAS_STEADY_CLOCK) && CXX14_CHRONO_HAS_STEADY_CLOCK
  CHECK(cxx14::chrono::steady_clock::is_steady);
  cxx14::chrono::steady_clock::time_point __s1
    = cxx14::chrono::steady_clock::now();
  cxx14::chrono::steady_clock::time_point __s2
    = cxx14::chrono::steady_clock::now();
  CHECK(__s2 >= __s1);
#else
  // 退化构建：steady_clock 类型不存在，这里只验证宏被正确置 0（编译期契约）。
  CHECK(CXX14_CHRONO_HAS_STEADY_CLOCK == 0);
#endif
}

} // namespace

int
main()
{
  test_platform_macros();
  test_stdint_widths();
  test_stdint_atomic_ops();
  test_chrono_now();
  std::printf("== platform_test: %d checks, %d fails (CXX14_HAS_C99_STDINT=%d, "
              "POSIX=%d WIN32=%d PTHREAD=%d FUTEX=%d) ==\n",
              g_checks, g_fails, (int)CXX14_HAS_C99_STDINT,
              (int)CXX14_PLATFORM_POSIX, (int)CXX14_PLATFORM_WINDOWS,
              (int)CXX14_PLATFORM_HAS_PTHREAD, (int)CXX14_PLATFORM_HAS_FUTEX);
  return g_fails ? 1 : 0;
}
