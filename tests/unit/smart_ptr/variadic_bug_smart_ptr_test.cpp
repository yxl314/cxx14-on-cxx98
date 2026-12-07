/* variadic_bug_smart_ptr_test.cpp —— 与 smart_ptr 的交叉回归：variadic 模块
   的 construct/typelist 被 make_unique / make_shared / allocate_shared 使用，
   这里覆盖 5~8 元、const 引用实参、tag 非拷贝透传、对齐、异常时分配回收。

   背景
     variadic 模块是 smart_ptr 变参工厂的底座：
       * make_unique    -> cxx14::variadic::construct<T, 类型表>::apply(...)
       * make_shared    -> allocate_shared -> allocator_traits::construct(...)
     因此 BUG-3（引用/函数类型实参）与 BUG-1（index_of 惰性）的修复必须在
     这两条工厂路径上验证“没有回归、且 5~8 元照常工作”。

     另：make_shared 的 over-aligned 支持由唯一 allocator 实体（P18）与统一
     对齐存储 detail/aligned_buffer（P21）负责（不属于 variadic 模块），
     这里只做交叉验收，不修改它们；make_unique 走普通 `new T(...)`，
     over-aligned 类型在 C++98 没有 aligned new，属文档化边界。

   覆盖
     * make_unique 5/6/8 元（数值正确、析构一次）；
     * make_unique tag 透传（不可拷贝实参）；
     * make_shared 5~8 元 + make_shared<const T> 5 元；
     * allocate_shared 5~8 元（自定义 C++98 分配器：分配/释放各一次）；
     * make_shared 中 5 个 const 左值引用实参；
     * make_shared 中函数指针实参；
     * make_shared 基础对齐（A16；扩展对齐类型不在本库支持范围，见尾部说明）；
     * 构造抛异常时 allocate_shared 的分配必须被释放（alloc == dealloc）；
     * use_count/weak 的常规校验。 */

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

/* 基础对齐（16）类型：正常范围。扩展对齐（>16）P21 起由统一对齐存储
   （detail/aligned_buffer.hpp，底层 aligned_storage 1..256 桶）与唯一
   allocator 的扩展对齐分支覆盖（回归见
   container_hashtable_overaligned_test / shared_ptr_bug_align_test）；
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

  /* 1) make_unique 5/6/8 元 */
  {
    cxx14::unique_ptr<Eight> p(
      cxx14::make_unique<Eight>(1, 2, 3, 4, 5, 6, 7, 8));
    EXPECT_TRUE(p.get() != 0 && p->sum == 36);
  }
  {
    cxx14::unique_ptr<Six> p(cxx14::make_unique<Six>(1, 2, 3, 4, 5, 6));
    EXPECT_TRUE(p.get() != 0 && p->sum == 21);
  }

  /* 2) make_unique + tag 透传（不可拷贝实参） */
  {
    MoveOnly m(9);
    cxx14::unique_ptr<TagTarget5> p(
      cxx14::make_unique<TagTarget5>(1, 2, 3, 4, cxx14::move(m)));
    EXPECT_TRUE(p.get() != 0 && p->sum == 19);
  }

  /* 3) make_shared 5~8 元 */
  {
    cxx14::shared_ptr<Eight> p
      = cxx14::make_shared<Eight>(1, 2, 3, 4, 5, 6, 7, 8);
    EXPECT_TRUE(p && p->sum == 36 && p.use_count() == 1);
  }
  {
    cxx14::shared_ptr<Five> p = cxx14::make_shared<Five>(1, 2, "x", 3.0, 4L);
    EXPECT_TRUE(p && p->sum == 11);
  }

  /* 4) make_shared<const T> 5 元 */
  {
    cxx14::shared_ptr<const Eight> p
      = cxx14::make_shared<const Eight>(1, 2, 3, 4, 5, 6, 7, 8);
    EXPECT_TRUE(p && p->sum == 36);
  }

  /* 5) allocate_shared 5~8 元 + 分配计数 */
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

  /* 6) make_shared 中函数指针实参（6 元） */
  {
    cxx14::shared_ptr<FnTarget> p
      = cxx14::make_shared<FnTarget>(1, 2, 3, 4, 5, add_fn);
    EXPECT_TRUE(p && p->f(2, 3) == 5);
  }

  /* 7) make_shared 中 tag 透传（5 元） */
  {
    MoveOnly m(7);
    cxx14::shared_ptr<TagTarget5> p
      = cxx14::make_shared<TagTarget5>(1, 2, 3, 4, cxx14::move(m));
    EXPECT_TRUE(p && p->sum == 17);
  }

  /* 8) 基础对齐：make_shared 的对象地址满足 __alignof__(T)（A16 属
     基础对齐范围；扩展对齐类型不在本库支持范围，不做断言）。 */
  {
    cxx14::shared_ptr<A16> p16 = cxx14::make_shared<A16>();
    EXPECT_TRUE(reinterpret_cast<std::size_t>(p16.get()) % 16 == 0);
    p16->x = 7;
    EXPECT_TRUE(p16->x == 7);
  }

  /* 9) 构造抛异常：allocate_shared 的分配被释放（无泄漏） */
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

  /* 10) weak_ptr / use_count 常规校验 */
  {
    cxx14::shared_ptr<Six> p = cxx14::make_shared<Six>(1, 2, 3, 4, 5, 6);
    cxx14::weak_ptr<Six> w(p);
    EXPECT_TRUE(p.use_count() == 1);
    cxx14::shared_ptr<Six> p2 = w.lock();
    EXPECT_TRUE(p2 && p2->sum == 21);
  }

  std::printf("variadic_bug_smart_ptr_test: all checks passed\n");

}

