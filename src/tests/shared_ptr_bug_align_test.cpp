// ===========================================================================
// src/tests/shared_ptr_bug_align_test.cpp
//
// 【缺陷回归】make_shared / allocate_shared 对扩展对齐（over-aligned）用户
// 类型返回错位对象（UBSan -fsanitize=alignment 可检出）。
//
// 根因：
//   1) detail/ext_shim.hpp 的 __aligned_buffer 只用 long double/double/指针
//      把 union 对齐抬到 max_align_t 级别，未按 __alignof__(_Tp) 强制对齐，
//      于是控制块内 _M_storage 的偏移只保证基础对齐；
//   2) detail/ext_shim.hpp 的 _Sp_default_allocator 用 ::operator new 分配
//      控制块，C++98（以及 C++11/14）的 operator new 只保证基础对齐，对齐
//      要求更高的类型会拿到未对齐地址。
// 修复：__aligned_buffer 用 aligned(__alignof__(_Tp)) 的 marker 抬高 union
// 对齐；_Sp_default_allocator 在 __alignof__(_Tp) > 基础对齐时走
// malloc + 手工对齐（deallocate 对称 free）。
//
// 编译：g++ -std=c++98 -Wall -Wextra -pedantic -Werror -pthread
//           -I src/include src/tests/shared_ptr_bug_align_test.cpp -o /tmp/t
// ===========================================================================

#include <cstdio>
#include <cstddef>

#include <cxx14/smart_ptr/smart_ptr.hpp>

static int g_checks = 0;
static int g_failures = 0;

static void
check_impl(bool __ok, const char *__what, int __line)
{
  ++g_checks;
  if (!__ok)
    {
      ++g_failures;
      std::printf("FAIL line %d: %s\n", __line, __what);
    }
}

#define CHECK(expr) check_impl((expr), #expr, __LINE__)

// 扩展对齐（over-aligned）类型的可移植写法：GCC/Clang 用 __attribute__，
// MSVC 用 __declspec(align(...))。
#if defined(_MSC_VER)
# define CXX14_TEST_ALIGNED(n) __declspec(align(n))
# define CXX14_TEST_ALIGNOF(T) __alignof(T)
#else
# define CXX14_TEST_ALIGNED(n) __attribute__((aligned(n)))
# define CXX14_TEST_ALIGNOF(T) __alignof__(T)
#endif

static int g_destroyed = 0;

// 64 字节扩展对齐：超过 long double / malloc 的基础对齐（x86-64 为 16）。
struct CXX14_TEST_ALIGNED(64) Aligned64
{
  int v;
  Aligned64() : v(0) {}
  explicit Aligned64(int __x) : v(__x) {}
  ~Aligned64() { ++g_destroyed; }
};

// 32 字节扩展对齐 + 5 元构造（同时覆盖 make_shared 的 5~8 元档）。
struct CXX14_TEST_ALIGNED(32) Aligned32Many
{
  int a, b, c, d, e;
  Aligned32Many(int __a, int __b, int __c, int __d, int __e)
    : a(__a), b(__b), c(__c), d(__d), e(__e)
  {
  }
  ~Aligned32Many() { ++g_destroyed; }
};

// 普通类型做对照，确认修复没有改变常规路径。
struct Plain
{
  double d;
  void *p;
  Plain() : d(0.0), p(0) {}
  ~Plain() { ++g_destroyed; }
};

static bool
is_aligned_to(const void *__p, std::size_t __align)
{
  return reinterpret_cast<std::size_t>(__p) % __align == 0;
}

static void
test_make_shared_overaligned()
{
  {
    cxx14::shared_ptr<Aligned64> p = cxx14::make_shared<Aligned64>(42);
    CHECK(p.get() != 0);
    CHECK(is_aligned_to(p.get(), 64));
    CHECK(p->v == 42);
    CHECK(p.use_count() == 1);

    cxx14::weak_ptr<Aligned64> w(p);
    cxx14::shared_ptr<Aligned64> q = w.lock();
    CHECK(q.get() == p.get());
    CHECK(q.use_count() == 2);
    CHECK(is_aligned_to(q.get(), 64));
  }
  CHECK(g_destroyed == 1);

  {
    cxx14::shared_ptr<Aligned32Many> p
      = cxx14::make_shared<Aligned32Many>(1, 2, 3, 4, 5);
    CHECK(p.get() != 0);
    CHECK(is_aligned_to(p.get(), 32));
    CHECK(p->a == 1 && p->e == 5);
  }
  CHECK(g_destroyed == 2);
}

static void
test_allocate_shared_overaligned()
{
  {
    cxx14::shared_ptr<Aligned64> p
      = cxx14::allocate_shared<Aligned64>(cxx14::allocator<Aligned64>(), 7);
    CHECK(p.get() != 0);
    CHECK(is_aligned_to(p.get(), 64));
    CHECK(p->v == 7);

    cxx14::shared_ptr<Aligned32Many> q = cxx14::allocate_shared<Aligned32Many>(
      cxx14::allocator<Aligned32Many>(), 6, 7, 8, 9, 10);
    CHECK(q.get() != 0);
    CHECK(is_aligned_to(q.get(), 32));
    CHECK(q->a == 6 && q->e == 10);
  }
  CHECK(g_destroyed == 4);
}

static void
test_normal_alignment_unchanged()
{
  cxx14::shared_ptr<Plain> p = cxx14::make_shared<Plain>();
  CHECK(p.get() != 0);
  CHECK(is_aligned_to(p.get(), CXX14_TEST_ALIGNOF(Plain)));
}

int
main()
{
  test_make_shared_overaligned();
  test_allocate_shared_overaligned();
  test_normal_alignment_unchanged();

  std::printf("shared_ptr_bug_align_test: %d checks, %d failures\n",
              g_checks,
              g_failures);
  return g_failures == 0 ? 0 : 1;
}
