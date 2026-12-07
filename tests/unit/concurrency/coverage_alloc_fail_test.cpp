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

/* 全局 operator new 里的计数/注入点必须是真原子操作（三后端并集，task-136）：
 *   1) GCC >= 4.7 / Clang：__atomic_* 内建（__ATOMIC_SEQ_CST 存在）；
 *   2) 老 GCC/Clang（centos6 g++ 4.4.7 等）：退化为 __sync_*（GCC 4.1+）；
 *   3) MSVC：无 __atomic_* 或 __sync_* 内建（C3861 实测）→ _Interlocked* 等价实现。
 * 语义：add_fetch 返回**新值**（ExchangeAdd 返回旧值，故 +v）。
 * 注意：不能按 `defined(__ATOMIC_SEQ_CST)` 探测——cxx14 自己的
 * detail/platform/support/pre47_compat.hpp 会为老编译器补齐 __ATOMIC_* 宏，
 * 且 MSVC 19.5x 的 <atomic> 也定义该宏但 cl 没有内建；必须先按编译器身份判。 */
#if defined(_MSC_VER)
# include <intrin.h>
namespace test_atomic
{
inline long add_fetch(long *p, long v)
{
  return static_cast<long>(_InterlockedExchangeAdd(p, v)) + v;
}
inline long load(long *p) { return static_cast<long>(_InterlockedCompareExchange(p, 0, 0)); }
inline void store(long *p, long v) { _InterlockedExchange(p, v); }
} // namespace test_atomic
# define CXX14_TEST_ATOMIC_ADD_FETCH(ptr, val) ::test_atomic::add_fetch((ptr), (val))
# define CXX14_TEST_ATOMIC_LOAD(ptr) ::test_atomic::load((ptr))
# define CXX14_TEST_ATOMIC_STORE(ptr, val) ::test_atomic::store((ptr), (val))
#elif defined(__clang__) || \
    (defined(__GNUC__) && (__GNUC__ > 4 || \
     (__GNUC__ == 4 && __GNUC_MINOR__ >= 7)))
# define CXX14_TEST_ATOMIC_ADD_FETCH(ptr, val) \
  __atomic_add_fetch((ptr), (val), __ATOMIC_SEQ_CST)
# define CXX14_TEST_ATOMIC_LOAD(ptr) __atomic_load_n((ptr), __ATOMIC_SEQ_CST)
# define CXX14_TEST_ATOMIC_STORE(ptr, val) \
  __atomic_store_n((ptr), (val), __ATOMIC_SEQ_CST)
#elif defined(__GNUC__) || defined(__clang__)
# define CXX14_TEST_ATOMIC_ADD_FETCH(ptr, val) __sync_add_and_fetch((ptr), (val))
# define CXX14_TEST_ATOMIC_LOAD(ptr) \
  __sync_val_compare_and_swap((ptr), 0L, 0L)
# define CXX14_TEST_ATOMIC_STORE(ptr, val) __sync_lock_test_and_set((ptr), (val))
#else
# error "coverage_alloc_fail_test: 需要 __atomic_*/__sync_* 内建或 MSVC _Interlocked* 后端"
#endif

static long g_allocs = 0;
static long g_fail_at = -1;

/* 全局 operator new/delete 计数（本 TU 单独成二进制，gtest 运行时也走这里）。
 * C++98：全局 operator new/new[] 隐含 throw(std::bad_alloc)，替换函数的异常
 * 规范必须一致（g++4.4.7 严格检查，报 "throws different exceptions"；
 * 新 g++ 宽松不报）。delete 对应 throw()。 */
// 测试刻意覆写全局 operator new/delete 注入分配失败；内部 malloc/free 配对是
// 测试基建约定（非库代码）——抑制该配对告警（g++ 专用；clang 不报）。
/* -Wmismatched-new-delete 是 GCC 11+ 诊断项；更老 GCC（g++4.4.7/5.4）既不
 * 需要该抑制，也不支持该 diagnostic pragma 选项（-Wpragmas 告警），故按版本
 * 门控（HUNT-CONCURRENCY-003）。 */
#if defined(__GNUC__) && !defined(__clang__) && (__GNUC__ >= 11)
# pragma GCC diagnostic push
# pragma GCC diagnostic ignored "-Wmismatched-new-delete"
#endif

void *operator new(std::size_t n) throw(std::bad_alloc)
{
  long seq = CXX14_TEST_ATOMIC_ADD_FETCH(&g_allocs, 1);
  if (seq == CXX14_TEST_ATOMIC_LOAD(&g_fail_at))
    throw std::bad_alloc();
  void *p = std::malloc(n ? n : 1);
  if (!p)
    throw std::bad_alloc();
  return p;
}

void *operator new[](std::size_t n) throw(std::bad_alloc)
{
  long seq = CXX14_TEST_ATOMIC_ADD_FETCH(&g_allocs, 1);
  if (seq == CXX14_TEST_ATOMIC_LOAD(&g_fail_at))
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

/* HUNT-CONCURRENCY-002：与自定义 operator new/operator new[]（内部 std::malloc）
 * 配对的全局 operator delete；缺失时 new 出来的对象由默认 operator delete 释放，
 * 跨分配器释放属未定义/不可移植行为，ASan 报 alloc-dealloc-mismatch。 */
void operator delete(void *p) throw()
{
  std::free(p);
}
#if defined(__GNUC__) && !defined(__clang__) && (__GNUC__ >= 11)
# pragma GCC diagnostic pop
#endif

namespace
{

/* 在一次操作内依次让第 1..N 次分配失败；每次失败后重新执行直到成功。
 * 用“失败点相对当前分配计数的偏移”避免依赖全局绝对次数。 */
template <typename Op>
void inject_alloc_failures()
{
  for (int i = 1; i <= 24; ++i)
    {
      long base = CXX14_TEST_ATOMIC_LOAD(&g_allocs);
      CXX14_TEST_ATOMIC_STORE(&g_fail_at, base + i);
      bool threw = false;
      try
        {
          Op::run();
        }
      catch (const std::bad_alloc &)
        {
          threw = true;
        }
#if defined(_MSC_VER)
      catch (const cxx14::system_error &)
        {
          /* task-154（D 类平台边界）：线程创建的分配失败注入在 Win32 后端
           * 走 `new (std::nothrow)` 记录结构 → 失败映射为
           * cxx14::system_error(EAGAIN)（与 pthread_create 资源不足语义
           * 一致），而不是 bad_alloc。两种都算覆盖到 new-表达式 EH 边。 */
          threw = true;
        }
#endif
      CXX14_TEST_ATOMIC_STORE(&g_fail_at, -1L);
      if (!threw)
        break; /* 操作分配点少于 i：已全部覆盖 */
    }
  CXX14_TEST_ATOMIC_STORE(&g_fail_at, -1L);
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
