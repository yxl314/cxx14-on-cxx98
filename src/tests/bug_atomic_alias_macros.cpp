// 回归测试：35 个类型别名 + 8 个 ATOMIC_*_LOCK_FREE 宏（C 类 atomic_char16_t/
// atomic_char32_t 及其两枚宏不提供，见 docs/cxx14差分-04 §6 / 模拟-04 §3）。
//
// 每个别名走一遍 load/fetch_add/++/--/+=/CAS 与 is_lock_free，核对 sizeof；
// 有 __GCC_ATOMIC_*_LOCK_FREE 时要求宏逐字一致（旧编译器回退值见文档；
// 强制 LOCK 后端时全部为 0，见 atomic.hpp「0b/B 边界」）。
#include <cxx14/atomic/atomic.hpp>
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
          std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond);          \
          ++g_fails;                                                           \
        }                                                                      \
    }                                                                          \
  while (0)

#define CHECK_ALIAS(T)                                                         \
  do                                                                           \
    {                                                                          \
      T a(1);                                                                  \
      CHECK(a.load() == static_cast<T::value_type>(1));                        \
      CHECK(a.fetch_add(1) == 1);                                              \
      CHECK(++a == 3);                                                         \
      CHECK(a-- == 3);                                                         \
      a += 2;                                                                  \
      CHECK(a.load() == 4);                                                    \
      T::value_type expected = 4;                                              \
      CHECK(a.compare_exchange_strong(expected, 4));                           \
      std::printf("%s sizeof=%d align=%d %s\n",                                \
                  #T,                                                          \
                  (int)sizeof(T),                                              \
                  (int)sizeof(T::value_type),                                  \
                  a.is_lock_free() ? "lockfree" : "locked");                   \
    }                                                                          \
  while (0)
} // namespace

int
main()
{
  // atomic_bool：无 fetch_* 与算子，单独走 load/store/exchange/CAS
  {
    cxx14::atomic_bool b(true);
    CHECK(b.load() == true);
    CHECK(b.exchange(false) == true);
    bool expected = false;
    CHECK(b.compare_exchange_strong(expected, true));
    CHECK(b.load());
    std::printf("atomic_bool sizeof=%d %s\n",
                (int)sizeof(b),
                b.is_lock_free() ? "lockfree" : "locked");
  }

  CHECK_ALIAS(cxx14::atomic_char);
  CHECK_ALIAS(cxx14::atomic_schar);
  CHECK_ALIAS(cxx14::atomic_uchar);
  CHECK_ALIAS(cxx14::atomic_short);
  CHECK_ALIAS(cxx14::atomic_ushort);
  CHECK_ALIAS(cxx14::atomic_int);
  CHECK_ALIAS(cxx14::atomic_uint);
  CHECK_ALIAS(cxx14::atomic_long);
  CHECK_ALIAS(cxx14::atomic_ulong);
  CHECK_ALIAS(cxx14::atomic_llong);
  CHECK_ALIAS(cxx14::atomic_ullong);
  CHECK_ALIAS(cxx14::atomic_wchar_t);
  CHECK_ALIAS(cxx14::atomic_int_least8_t);
  CHECK_ALIAS(cxx14::atomic_uint_least8_t);
  CHECK_ALIAS(cxx14::atomic_int_least16_t);
  CHECK_ALIAS(cxx14::atomic_uint_least16_t);
  CHECK_ALIAS(cxx14::atomic_int_least32_t);
  CHECK_ALIAS(cxx14::atomic_uint_least32_t);
  CHECK_ALIAS(cxx14::atomic_int_least64_t);
  CHECK_ALIAS(cxx14::atomic_uint_least64_t);
  CHECK_ALIAS(cxx14::atomic_int_fast8_t);
  CHECK_ALIAS(cxx14::atomic_uint_fast8_t);
  CHECK_ALIAS(cxx14::atomic_int_fast16_t);
  CHECK_ALIAS(cxx14::atomic_uint_fast16_t);
  CHECK_ALIAS(cxx14::atomic_int_fast32_t);
  CHECK_ALIAS(cxx14::atomic_uint_fast32_t);
  CHECK_ALIAS(cxx14::atomic_int_fast64_t);
  CHECK_ALIAS(cxx14::atomic_uint_fast64_t);
  CHECK_ALIAS(cxx14::atomic_intptr_t);
  CHECK_ALIAS(cxx14::atomic_uintptr_t);
  CHECK_ALIAS(cxx14::atomic_size_t);
  CHECK_ALIAS(cxx14::atomic_ptrdiff_t);
  CHECK_ALIAS(cxx14::atomic_intmax_t);
  CHECK_ALIAS(cxx14::atomic_uintmax_t);

  std::printf("macro bool=%d char=%d wchar=%d\n",
              ATOMIC_BOOL_LOCK_FREE,
              ATOMIC_CHAR_LOCK_FREE,
              ATOMIC_WCHAR_T_LOCK_FREE);
  std::printf("macro short=%d int=%d long=%d llong=%d ptr=%d\n",
              ATOMIC_SHORT_LOCK_FREE,
              ATOMIC_INT_LOCK_FREE,
              ATOMIC_LONG_LOCK_FREE,
              ATOMIC_LLONG_LOCK_FREE,
              ATOMIC_POINTER_LOCK_FREE);
  // B 边界（atomic.hpp「0b」节）：LOCK 后端一律 0（实现是自旋锁池，
  // 不用编译器 __GCC_ATOMIC_* 的答案）；其余后端与编译器权威值一致。
#if defined(__GCC_ATOMIC_BOOL_LOCK_FREE)
# if CXX14_ATOMIC_BACKEND == CXX14_ATOMIC_BACKEND_LOCK
  CHECK(ATOMIC_BOOL_LOCK_FREE == 0);
  CHECK(ATOMIC_CHAR_LOCK_FREE == 0);
  CHECK(ATOMIC_WCHAR_T_LOCK_FREE == 0);
  CHECK(ATOMIC_SHORT_LOCK_FREE == 0);
  CHECK(ATOMIC_INT_LOCK_FREE == 0);
  CHECK(ATOMIC_LONG_LOCK_FREE == 0);
  CHECK(ATOMIC_LLONG_LOCK_FREE == 0);
  CHECK(ATOMIC_POINTER_LOCK_FREE == 0);
# else
  CHECK(ATOMIC_BOOL_LOCK_FREE == __GCC_ATOMIC_BOOL_LOCK_FREE);
  CHECK(ATOMIC_CHAR_LOCK_FREE == __GCC_ATOMIC_CHAR_LOCK_FREE);
  CHECK(ATOMIC_WCHAR_T_LOCK_FREE == __GCC_ATOMIC_WCHAR_T_LOCK_FREE);
  CHECK(ATOMIC_SHORT_LOCK_FREE == __GCC_ATOMIC_SHORT_LOCK_FREE);
  CHECK(ATOMIC_INT_LOCK_FREE == __GCC_ATOMIC_INT_LOCK_FREE);
  CHECK(ATOMIC_LONG_LOCK_FREE == __GCC_ATOMIC_LONG_LOCK_FREE);
  CHECK(ATOMIC_LLONG_LOCK_FREE == __GCC_ATOMIC_LLONG_LOCK_FREE);
  CHECK(ATOMIC_POINTER_LOCK_FREE == __GCC_ATOMIC_POINTER_LOCK_FREE);
# endif
#endif
  std::printf("== bug_atomic_alias_macros: %d checks, %d failures ==\n",
              g_checks,
              g_fails);
  return g_fails ? 1 : 0;
}
