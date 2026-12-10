/* variadic_bug_smart_ptr_test.cpp —— variadic 模块与 smart_ptr 的交叉测试：
   cxx14::variadic::construct<T, 类型表>::apply(...) 经 make_unique 使用，
   allocator_traits::construct(...) 经 make_shared/allocate_shared 使用，
   这里验证 5~8 元、const 引用实参、tag 非拷贝透传、函数指针实参、基础对齐，
   以及构造抛异常时的分配回收（alloc == dealloc）。
   make_shared 的 over-aligned 支持由独立 allocator 与对齐存储负责，属文档化边界
   （C++98 无 aligned new）。 */

#include <gtest/gtest.h>
#include <cxx14/cxx14.hpp>

#include <cstdio>
#include <cstddef>
#include <new>


namespace
{

int g_allocs = 0;
int g_deallocs = 0;

template <typename T>
struct CountingAlloc
{
  typedef T value_type;

  template <typename U>
  struct rebind
  {
    typedef CountingAlloc<U> other;
  };

  CountingAlloc() {}

  template <typename U>
  CountingAlloc(const CountingAlloc<U> &)
  {
  }

  T *
  allocate(std::size_t n)
  {
    ++g_allocs;
    return static_cast<T *>(::operator new(n * sizeof(T)));
  }

  void
  deallocate(T *p, std::size_t)
  {
    ++g_deallocs;
    ::operator delete(p);
  }
};

struct Eight
{
  int sum;
  Eight(int a1, int a2, int a3, int a4, int a5, int a6, int a7, int a8)
    : sum(a1 + a2 + a3 + a4 + a5 + a6 + a7 + a8)
  {
  }
};

struct Six
{
  int sum;
  Six(int a, int b, int c, int d, int e, int f) : sum(a + b + c + d + e + f) {}
};

struct Five
{
  int sum;
  Five(const int &a, const int &b, const char *s, double d, long l)
    : sum(a + b + (s != 0 ? 1 : 0) + static_cast<int>(d) + static_cast<int>(l))
  {
  }
};

struct MoveOnly
{
  int v;
  explicit MoveOnly(int x) : v(x) {}

private:
  MoveOnly(const MoveOnly &);
  MoveOnly &operator=(const MoveOnly &);
};

struct TagTarget5
{
  int sum;
  TagTarget5(int a, int b, int c, int d, const cxx14::tag<MoveOnly> &t)
    : sum(a + b + c + d + t.get().v)
  {
  }
};

struct FnTarget
{
  int (*f)(int, int);
  FnTarget(int, int, int, int, int, int (*g)(int, int)) : f(g) {}
};

int
add_fn(int a, int b)
{
  return a + b;
}

struct Thrower
{
  static int constructed;
  Thrower(int, int, int, int, int)
  {
    ++constructed;
    throw 3;
  }
};
int Thrower::constructed = 0;

/* 基础对齐（16）类型：扩展对齐（>16）由独立对齐存储与 allocator 分支覆盖，
   本用例只验证基础对齐 16 下 variadic 与 smart_ptr 的交互。 */
#if defined(_MSC_VER)
# define CXX14_TEST_ALIGNED16 __declspec(align(16))
#else
# define CXX14_TEST_ALIGNED16 __attribute__((aligned(16)))
#endif

struct CXX14_TEST_ALIGNED16 A16
{
  int x;
};

} // namespace


TEST(VariadicBugSmartPtr, main_cases)
{

  {
    cxx14::unique_ptr<Eight> p(
      cxx14::make_unique<Eight>(1, 2, 3, 4, 5, 6, 7, 8));
    EXPECT_TRUE(p.get() != 0 && p->sum == 36);
  }
  {
    cxx14::unique_ptr<Six> p(cxx14::make_unique<Six>(1, 2, 3, 4, 5, 6));
    EXPECT_TRUE(p.get() != 0 && p->sum == 21);
  }

  {
    MoveOnly m(9);
    cxx14::unique_ptr<TagTarget5> p(
      cxx14::make_unique<TagTarget5>(1, 2, 3, 4, cxx14::move(m)));
    EXPECT_TRUE(p.get() != 0 && p->sum == 19);
  }

  {
    cxx14::shared_ptr<Eight> p
      = cxx14::make_shared<Eight>(1, 2, 3, 4, 5, 6, 7, 8);
    EXPECT_TRUE(p && p->sum == 36 && p.use_count() == 1);
  }
  {
    cxx14::shared_ptr<Five> p = cxx14::make_shared<Five>(1, 2, "x", 3.0, 4L);
    EXPECT_TRUE(p && p->sum == 11);
  }

  {
    cxx14::shared_ptr<const Eight> p
      = cxx14::make_shared<const Eight>(1, 2, 3, 4, 5, 6, 7, 8);
    EXPECT_TRUE(p && p->sum == 36);
  }

  {
    g_allocs = 0;
    g_deallocs = 0;
    CountingAlloc<Eight> a;
    {
      cxx14::shared_ptr<Eight> p
        = cxx14::allocate_shared<Eight>(a, 1, 2, 3, 4, 5, 6, 7, 8);
      EXPECT_TRUE(p && p->sum == 36);
      EXPECT_TRUE(g_allocs == 1 && g_deallocs == 0);
    }
    EXPECT_TRUE(g_deallocs == 1);
  }

  {
    cxx14::shared_ptr<FnTarget> p
      = cxx14::make_shared<FnTarget>(1, 2, 3, 4, 5, add_fn);
    EXPECT_TRUE(p && p->f(2, 3) == 5);
  }

  {
    MoveOnly m(7);
    cxx14::shared_ptr<TagTarget5> p
      = cxx14::make_shared<TagTarget5>(1, 2, 3, 4, cxx14::move(m));
    EXPECT_TRUE(p && p->sum == 17);
  }

  /* 基础对齐：make_shared 的对象地址满足 __alignof__(T)（扩展对齐不在本库支持范围）。 */
  {
    cxx14::shared_ptr<A16> p16 = cxx14::make_shared<A16>();
    EXPECT_TRUE(reinterpret_cast<std::size_t>(p16.get()) % 16 == 0);
    p16->x = 7;
    EXPECT_TRUE(p16->x == 7);
  }

  {
    g_allocs = 0;
    g_deallocs = 0;
    CountingAlloc<Thrower> a;
    bool threw = false;
    try
      {
        (void)cxx14::allocate_shared<Thrower>(a, 1, 2, 3, 4, 5);
      }
    catch (int)
      {
        threw = true;
      }
    EXPECT_TRUE(threw && Thrower::constructed == 1);
    EXPECT_TRUE(g_allocs == 1 && g_deallocs == 1);
  }

  {
    cxx14::shared_ptr<Six> p = cxx14::make_shared<Six>(1, 2, 3, 4, 5, 6);
    cxx14::weak_ptr<Six> w(p);
    EXPECT_TRUE(p.use_count() == 1);
    cxx14::shared_ptr<Six> p2 = w.lock();
    EXPECT_TRUE(p2 && p2->sum == 21);
  }

  std::printf("variadic_bug_smart_ptr_test: all checks passed\n");

}
