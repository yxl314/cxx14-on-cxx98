// ===========================================================================
// src/tests/unit/smart_ptr/shared_ptr_bug_align_test.cpp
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
// 修复（历史）：__aligned_buffer 抬高到 over-aligned；allocator 在
// __alignof__(_Tp) > 基础对齐时走 malloc + 手工对齐。
// P18/P21 后：ext_shim 的 _Sp_aligned_buffer 已收敛为统一
// detail/aligned_buffer（底层规范 aligned_storage 的 1..256 对齐桶），
// 控制块由唯一 allocator 实体的扩展对齐分支分配；本用例继续固化行为。
//
// 编译：g++ -std=c++98 -Wall -Wextra -pedantic -Werror -pthread
//           -I src/include src/tests/unit/smart_ptr/shared_ptr_bug_align_test.cpp -o /tmp/t
// ===========================================================================

#include <gtest/gtest.h>
#include <cstdio>
#include <cstddef>

#include <cxx14/smart_ptr/smart_ptr.hpp>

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

TEST(SharedPtrBugAlign, make_shared_overaligned)
{
  g_destroyed = 0;
  {
    cxx14::shared_ptr<Aligned64> p = cxx14::make_shared<Aligned64>(42);
    EXPECT_TRUE(p.get() != 0);
    EXPECT_TRUE(is_aligned_to(p.get(), 64));
    EXPECT_TRUE(p->v == 42);
    EXPECT_TRUE(p.use_count() == 1);

    cxx14::weak_ptr<Aligned64> w(p);
    cxx14::shared_ptr<Aligned64> q = w.lock();
    EXPECT_TRUE(q.get() == p.get());
    EXPECT_TRUE(q.use_count() == 2);
    EXPECT_TRUE(is_aligned_to(q.get(), 64));
  }
  EXPECT_TRUE(g_destroyed == 1);

  {
    cxx14::shared_ptr<Aligned32Many> p
      = cxx14::make_shared<Aligned32Many>(1, 2, 3, 4, 5);
    EXPECT_TRUE(p.get() != 0);
    EXPECT_TRUE(is_aligned_to(p.get(), 32));
    EXPECT_TRUE(p->a == 1 && p->e == 5);
  }
  EXPECT_TRUE(g_destroyed == 2);
}

TEST(SharedPtrBugAlign, allocate_shared_overaligned)
{
  g_destroyed = 0;
  {
    cxx14::shared_ptr<Aligned64> p
      = cxx14::allocate_shared<Aligned64>(cxx14::allocator<Aligned64>(), 7);
    EXPECT_TRUE(p.get() != 0);
    EXPECT_TRUE(is_aligned_to(p.get(), 64));
    EXPECT_TRUE(p->v == 7);

    cxx14::shared_ptr<Aligned32Many> q = cxx14::allocate_shared<Aligned32Many>(
      cxx14::allocator<Aligned32Many>(), 6, 7, 8, 9, 10);
    EXPECT_TRUE(q.get() != 0);
    EXPECT_TRUE(is_aligned_to(q.get(), 32));
    EXPECT_TRUE(q->a == 6 && q->e == 10);
  }
  EXPECT_TRUE(g_destroyed == 2);
}

TEST(SharedPtrBugAlign, normal_alignment_unchanged)
{
  cxx14::shared_ptr<Plain> p = cxx14::make_shared<Plain>();
  EXPECT_TRUE(p.get() != 0);
  EXPECT_TRUE(is_aligned_to(p.get(), CXX14_TEST_ALIGNOF(Plain)));
}
