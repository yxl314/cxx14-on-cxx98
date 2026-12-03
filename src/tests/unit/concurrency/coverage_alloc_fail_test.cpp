/* 覆盖率续补 TU 3（task-112）：分配失败注入（全局 operator new 计数 + 定点抛
 * bad_alloc）覆盖 future/promise/packaged_task/thread/cv 的 new-表达式 EH 边；
 * 以及“结果对象拷贝构造抛异常”的 setter catch 路径。
 * 说明：坏分配注入只用于覆盖异常清理边，每个操作在 finally 式恢复 fail_at 后
 * 必须仍成功执行一次（断言正常路径正确）。 */
#include <cxx14/concurrency/concurrency.hpp>

#include <gtest/gtest.h>

#include <cstdlib>
#include <new>
#include <stdexcept>

static long g_allocs = 0;
static long g_fail_at = -1;

/* 全局 operator new/delete 计数（本 TU 单独成二进制，gtest 运行时也走这里） */
void *operator new(std::size_t n)
{
  long seq = __atomic_add_fetch(&g_allocs, 1, __ATOMIC_SEQ_CST);
  if (seq == __atomic_load_n(&g_fail_at, __ATOMIC_SEQ_CST))
    throw std::bad_alloc();
  void *p = std::malloc(n ? n : 1);
  if (!p)
    throw std::bad_alloc();
  return p;
}

void operator delete(void *p) throw()
{
  std::free(p);
}

void *operator new[](std::size_t n)
{
  long seq = __atomic_add_fetch(&g_allocs, 1, __ATOMIC_SEQ_CST);
  if (seq == __atomic_load_n(&g_fail_at, __ATOMIC_SEQ_CST))
    throw std::bad_alloc();
  void *p = std::malloc(n ? n : 1);
  if (!p)
    throw std::bad_alloc();
  return p;
}

void operator delete[](void *p) throw()
{
  std::free(p);
}

namespace
{

/* 在一次操作内依次让第 1..N 次分配失败；每次失败后重新执行直到成功。
 * 用“失败点相对当前分配计数的偏移”避免依赖全局绝对次数。 */
template <typename Op>
void inject_alloc_failures()
{
  for (int i = 1; i <= 24; ++i)
    {
      long base = __atomic_load_n(&g_allocs, __ATOMIC_SEQ_CST);
      __atomic_store_n(&g_fail_at, base + i, __ATOMIC_SEQ_CST);
      bool threw = false;
      try
        {
          Op::run();
        }
      catch (const std::bad_alloc &)
        {
          threw = true;
        }
      __atomic_store_n(&g_fail_at, -1L, __ATOMIC_SEQ_CST);
      if (!threw)
        break; /* 操作分配点少于 i：已全部覆盖 */
    }
  __atomic_store_n(&g_fail_at, -1L, __ATOMIC_SEQ_CST);
}

struct PromiseIntOp
{
  static void run()
  {
    cxx14::promise<int> p;
    cxx14::future<int> f = p.get_future();
    p.set_value(1);
    EXPECT_EQ(1, f.get());
  }
};

struct PromiseRefOp
{
  static void run()
  {
    int x = 2;
    cxx14::promise<int &> p;
    cxx14::future<int &> f = p.get_future();
    p.set_value(x);
    EXPECT_EQ(2, f.get());
  }
};

struct PromiseVoidOp
{
  static void run()
  {
    cxx14::promise<void> p;
    cxx14::future<void> f = p.get_future();
    p.set_value();
    EXPECT_NO_THROW(f.get());
  }
};

struct PackageTaskOp
{
  static void run()
  {
    cxx14::packaged_task<int()> t;
    cxx14::packaged_task<int()> t2((Sum()));
    cxx14::future<int> f = t2.get_future();
    t2();
    EXPECT_EQ(0, f.get());
    t2.reset();
    cxx14::future<int> f2 = t2.get_future();
    t2();
    EXPECT_EQ(0, f2.get());
  }
  struct Sum
  {
    typedef int result_type;
    int operator()() const { return 0; }
  };
};

struct AsyncDeferredOp
{
  struct Zero
  {
    typedef int result_type;
    int operator()() const { return 3; }
  };
  static void run()
  {
    cxx14::future<int> f = cxx14::async(cxx14::launch::deferred, Zero());
    EXPECT_EQ(3, f.get());
  }
};

struct ThreadOp
{
  static void run()
  {
    cxx14::thread t((noop_fn));
    t.join();
  }
  static void noop_fn() { }
};

struct AsyncWaitThenDestroyOp
{
  struct Zero
  {
    typedef int result_type;
    int operator()() const { return 4; }
  };
  static void run()
  {
    cxx14::future<int> f = cxx14::async(cxx14::launch::async, Zero());
    f.wait(); /* _M_complete_async 先 join；随后析构走 joinable()==false 分支 */
    EXPECT_EQ(4, f.get());
  }
};

} // namespace

TEST(CoverageAllocFail, PromiseAndPackagedTaskNewEdges)
{
  inject_alloc_failures<PromiseIntOp>();
  inject_alloc_failures<PromiseRefOp>();
  inject_alloc_failures<PromiseVoidOp>();
  inject_alloc_failures<PackageTaskOp>();
}

TEST(CoverageAllocFail, AsyncAndThreadNewEdges)
{
  inject_alloc_failures<AsyncDeferredOp>();
  inject_alloc_failures<ThreadOp>();
  inject_alloc_failures<AsyncWaitThenDestroyOp>();
}

/* ---------------- 结果对象拷贝/移动抛异常（setter catch 路径） ---------------- */

namespace
{

struct ThrowCopy
{
  int v;
  ThrowCopy() : v(0) { }
  explicit ThrowCopy(int x) : v(x) { }
  ThrowCopy(const ThrowCopy &) { throw std::runtime_error("result copy"); }
};

struct ThrowCopyTask
{
  typedef ThrowCopy result_type;
  ThrowCopy operator()() const { return ThrowCopy(1); }
};

struct ThrowCopyZero
{
  typedef ThrowCopy result_type;
  ThrowCopy operator()() const { return ThrowCopy(2); }
};

} // namespace

TEST(CoverageAllocFail, TaskResultCopyThrowStoredAsException)
{
  {
    cxx14::packaged_task<ThrowCopy()> t((ThrowCopyTask()));
    cxx14::future<ThrowCopy> f = t.get_future();
    t();
    EXPECT_THROW(f.get(), std::runtime_error);
  }
  {
    cxx14::future<ThrowCopy> f =
        cxx14::async(cxx14::launch::async, ThrowCopyZero());
    EXPECT_THROW(f.get(), std::runtime_error);
  }
  {
    cxx14::future<ThrowCopy> fd =
        cxx14::async(cxx14::launch::deferred, ThrowCopyZero());
    EXPECT_THROW(fd.get(), std::runtime_error);
  }
}

TEST(CoverageAllocFail, NormalPathsStillWork)
{
  /* 失败注入未泄漏到后续操作 */
  cxx14::promise<int> p;
  cxx14::future<int> f = p.get_future();
  p.set_value(11);
  EXPECT_EQ(11, f.get());
  cxx14::thread t((ThreadOp::noop_fn));
  t.join();
}

/* ---------- 模板实例化矩阵：各元数 ctor/reset/async 状态的 new EH 边 ---------- */

namespace
{
struct SumN
{
  typedef int result_type;
  int operator()() const { return 0; }
  int operator()(int a0) const { return a0; }
  int operator()(int a0, int a1) const { return a0+a1; }
  int operator()(int a0, int a1, int a2) const { return a0+a1+a2; }
  int operator()(int a0, int a1, int a2, int a3) const { return a0+a1+a2+a3; }
  int operator()(int a0, int a1, int a2, int a3, int a4) const { return a0+a1+a2+a3+a4; }
  int operator()(int a0, int a1, int a2, int a3, int a4, int a5) const { return a0+a1+a2+a3+a4+a5; }
  int operator()(int a0, int a1, int a2, int a3, int a4, int a5, int a6) const { return a0+a1+a2+a3+a4+a5+a6; }
};

struct PackageTaskOp1
{
  static void run()
  {
    cxx14::packaged_task<int(int)> t((SumN()));
    cxx14::future<int> f = t.get_future();
    t(0);
    EXPECT_EQ(0, f.get());
    t.reset();
  }
};
struct AsyncDeferredOp1
{
  static void run()
  {
    cxx14::future<int> f = cxx14::async(cxx14::launch::deferred, SumN(), 0);
    EXPECT_EQ(0, f.get());
  }
};
struct AsyncAsyncOp1
{
  static void run()
  {
    cxx14::future<int> f = cxx14::async(cxx14::launch::async, SumN(), 0);
    EXPECT_EQ(0, f.get());
  }
};
struct PackageTaskOp2
{
  static void run()
  {
    cxx14::packaged_task<int(int, int)> t((SumN()));
    cxx14::future<int> f = t.get_future();
    t(0, 0);
    EXPECT_EQ(0, f.get());
    t.reset();
  }
};
struct AsyncDeferredOp2
{
  static void run()
  {
    cxx14::future<int> f = cxx14::async(cxx14::launch::deferred, SumN(), 0, 0);
    EXPECT_EQ(0, f.get());
  }
};
struct AsyncAsyncOp2
{
  static void run()
  {
    cxx14::future<int> f = cxx14::async(cxx14::launch::async, SumN(), 0, 0);
    EXPECT_EQ(0, f.get());
  }
};
struct PackageTaskOp3
{
  static void run()
  {
    cxx14::packaged_task<int(int, int, int)> t((SumN()));
    cxx14::future<int> f = t.get_future();
    t(0, 0, 0);
    EXPECT_EQ(0, f.get());
    t.reset();
  }
};
struct AsyncDeferredOp3
{
  static void run()
  {
    cxx14::future<int> f = cxx14::async(cxx14::launch::deferred, SumN(), 0, 0, 0);
    EXPECT_EQ(0, f.get());
  }
};
struct AsyncAsyncOp3
{
  static void run()
  {
    cxx14::future<int> f = cxx14::async(cxx14::launch::async, SumN(), 0, 0, 0);
    EXPECT_EQ(0, f.get());
  }
};
struct PackageTaskOp4
{
  static void run()
  {
    cxx14::packaged_task<int(int, int, int, int)> t((SumN()));
    cxx14::future<int> f = t.get_future();
    t(0, 0, 0, 0);
    EXPECT_EQ(0, f.get());
    t.reset();
  }
};
struct AsyncDeferredOp4
{
  static void run()
  {
    cxx14::future<int> f = cxx14::async(cxx14::launch::deferred, SumN(), 0, 0, 0, 0);
    EXPECT_EQ(0, f.get());
  }
};
struct AsyncAsyncOp4
{
  static void run()
  {
    cxx14::future<int> f = cxx14::async(cxx14::launch::async, SumN(), 0, 0, 0, 0);
    EXPECT_EQ(0, f.get());
  }
};
struct PackageTaskOp5
{
  static void run()
  {
    cxx14::packaged_task<int(int, int, int, int, int)> t((SumN()));
    cxx14::future<int> f = t.get_future();
    t(0, 0, 0, 0, 0);
    EXPECT_EQ(0, f.get());
    t.reset();
  }
};
struct AsyncDeferredOp5
{
  static void run()
  {
    cxx14::future<int> f = cxx14::async(cxx14::launch::deferred, SumN(), 0, 0, 0, 0, 0);
    EXPECT_EQ(0, f.get());
  }
};
struct AsyncAsyncOp5
{
  static void run()
  {
    cxx14::future<int> f = cxx14::async(cxx14::launch::async, SumN(), 0, 0, 0, 0, 0);
    EXPECT_EQ(0, f.get());
  }
};
struct PackageTaskOp6
{
  static void run()
  {
    cxx14::packaged_task<int(int, int, int, int, int, int)> t((SumN()));
    cxx14::future<int> f = t.get_future();
    t(0, 0, 0, 0, 0, 0);
    EXPECT_EQ(0, f.get());
    t.reset();
  }
};
struct AsyncDeferredOp6
{
  static void run()
  {
    cxx14::future<int> f = cxx14::async(cxx14::launch::deferred, SumN(), 0, 0, 0, 0, 0, 0);
    EXPECT_EQ(0, f.get());
  }
};
struct AsyncAsyncOp6
{
  static void run()
  {
    cxx14::future<int> f = cxx14::async(cxx14::launch::async, SumN(), 0, 0, 0, 0, 0, 0);
    EXPECT_EQ(0, f.get());
  }
};
struct PackageTaskOp7
{
  static void run()
  {
    cxx14::packaged_task<int(int, int, int, int, int, int, int)> t((SumN()));
    cxx14::future<int> f = t.get_future();
    t(0, 0, 0, 0, 0, 0, 0);
    EXPECT_EQ(0, f.get());
    t.reset();
  }
};
struct AsyncDeferredOp7
{
  static void run()
  {
    cxx14::future<int> f = cxx14::async(cxx14::launch::deferred, SumN(), 0, 0, 0, 0, 0, 0, 0);
    EXPECT_EQ(0, f.get());
  }
};
struct AsyncAsyncOp7
{
  static void run()
  {
    cxx14::future<int> f = cxx14::async(cxx14::launch::async, SumN(), 0, 0, 0, 0, 0, 0, 0);
    EXPECT_EQ(0, f.get());
  }
};

} // namespace

TEST(CoverageAllocFail, ArityMatrixNewEdges)
{
  inject_alloc_failures<PackageTaskOp1>();
  inject_alloc_failures<AsyncDeferredOp1>();
  inject_alloc_failures<AsyncAsyncOp1>();
  inject_alloc_failures<PackageTaskOp2>();
  inject_alloc_failures<AsyncDeferredOp2>();
  inject_alloc_failures<AsyncAsyncOp2>();
  inject_alloc_failures<PackageTaskOp3>();
  inject_alloc_failures<AsyncDeferredOp3>();
  inject_alloc_failures<AsyncAsyncOp3>();
  inject_alloc_failures<PackageTaskOp4>();
  inject_alloc_failures<AsyncDeferredOp4>();
  inject_alloc_failures<AsyncAsyncOp4>();
  inject_alloc_failures<PackageTaskOp5>();
  inject_alloc_failures<AsyncDeferredOp5>();
  inject_alloc_failures<AsyncAsyncOp5>();
  inject_alloc_failures<PackageTaskOp6>();
  inject_alloc_failures<AsyncDeferredOp6>();
  inject_alloc_failures<AsyncAsyncOp6>();
  inject_alloc_failures<PackageTaskOp7>();
  inject_alloc_failures<AsyncDeferredOp7>();
  inject_alloc_failures<AsyncAsyncOp7>();
}
