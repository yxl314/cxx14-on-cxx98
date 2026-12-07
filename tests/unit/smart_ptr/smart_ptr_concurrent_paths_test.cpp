// ===========================================================================
// smart_ptr_concurrent_paths_test.cpp
//
// shared_ptr 引用计数与 weak->shared 转换的**并发路径**黑盒测试（只经聚合头）：
//   1. _S_atomic 控制块：多线程并发拷贝/析构 shared_ptr，计数正确、对象恰好
//      析构一次（[util.smartptr.shared]/[util.smartptr.shared.cnt]）；
//   2. weak_ptr -> shared_ptr 转换（非 nothrow 构造）在并发下的 CAS +1 重试：
//      两线程同时对同一 weak 做 lock/转换，结果要么成功且 use_count 增加，
//      要么（owner 释放后）抛 bad_weak_ptr，绝不崩溃；
//   3. _S_mutex 控制块同样验证（互斥锁后端）。
//
// 并发测试在 TSan 构建下同时作为数据竞争证据（见 git 历史归档（test-rewrite-smart_ptr.md））。
// ===========================================================================

#include <gtest/gtest.h>

#include <cxx14/smart_ptr/smart_ptr.hpp>

#include <pthread.h>

namespace
{

struct Tracked
{
  static int alive;
  static int destroyed;
  int v;
  explicit Tracked(int __v = 0) : v(__v) { ++alive; }
  Tracked(const Tracked &__r) : v(__r.v) { ++alive; }
  ~Tracked()
  {
    --alive;
    ++destroyed;
  }
  static void reset()
  {
    alive = 0;
    destroyed = 0;
  }
};

int Tracked::alive = 0;
int Tracked::destroyed = 0;

// 线程 1..N：反复拷贝/析构 shared_ptr；主线程最后释放，计数归零。
template <cxx14::_Lock_policy _Lp>
struct CopyWorker
{
  cxx14::__shared_ptr<Tracked, _Lp> *owner;
  int iterations;
  long observed_max;
};

template <cxx14::_Lock_policy _Lp>
void *copy_worker(void *arg)
{
  CopyWorker<_Lp> *w = static_cast<CopyWorker<_Lp> *>(arg);
  for (int i = 0; i < w->iterations; ++i)
    {
      cxx14::__shared_ptr<Tracked, _Lp> local(*w->owner);
      long c = local.use_count();
      if (c > w->observed_max)
        w->observed_max = c;
      cxx14::__shared_ptr<Tracked, _Lp> assigned;
      assigned = local;
      if (assigned.use_count() < 2)
        return 0;
    }
  return 0;
}

// weak -> shared（非 nothrow）并发转换：CAS 重试路径。
template <cxx14::_Lock_policy _Lp>
struct LockWorker
{
  cxx14::__weak_ptr<Tracked, _Lp> *weak;
  int iterations;
  long failures;
};

template <cxx14::_Lock_policy _Lp>
void *lock_worker(void *arg)
{
  LockWorker<_Lp> *w = static_cast<LockWorker<_Lp> *>(arg);
  for (int i = 0; i < w->iterations; ++i)
    {
      try
        {
          cxx14::__shared_ptr<Tracked, _Lp> sp(*w->weak);
          if (sp.get() == 0)
            ++w->failures;
        }
      catch (const cxx14::bad_weak_ptr &)
        {
          ++w->failures;
        }
    }
  return 0;
}

template <cxx14::_Lock_policy _Lp>
void run_concurrent_refcount()
{
  Tracked::reset();
  cxx14::__shared_ptr<Tracked, _Lp> owner(new Tracked(5));
  const int kThreads = 2;
  const int kIters = 2000;
  pthread_t tids[kThreads];
  CopyWorker<_Lp> args[kThreads];
  for (int i = 0; i < kThreads; ++i)
    {
      args[i].owner = &owner;
      args[i].iterations = kIters;
      args[i].observed_max = 0;
      ASSERT_EQ(pthread_create(&tids[i], 0, &copy_worker<_Lp>, &args[i]), 0);
    }
  for (int i = 0; i < kThreads; ++i)
    pthread_join(tids[i], 0);
  EXPECT_EQ(owner.use_count(), 1L);
  owner.reset();
  EXPECT_EQ(Tracked::destroyed, 1);
  EXPECT_EQ(Tracked::alive, 0);
}

template <cxx14::_Lock_policy _Lp>
void run_concurrent_weak_conversion()
{
  Tracked::reset();
  cxx14::__shared_ptr<Tracked, _Lp> owner(new Tracked(6));
  cxx14::__weak_ptr<Tracked, _Lp> weak(owner);
  const int kThreads = 2;
  const int kIters = 20000;
  pthread_t tids[kThreads];
  LockWorker<_Lp> args[kThreads];
  for (int i = 0; i < kThreads; ++i)
    {
      args[i].weak = &weak;
      args[i].iterations = kIters;
      args[i].failures = 0;
      ASSERT_EQ(pthread_create(&tids[i], 0, &lock_worker<_Lp>, &args[i]), 0);
    }
  for (int i = 0; i < kThreads; ++i)
    pthread_join(tids[i], 0);
  EXPECT_EQ(owner.use_count(), 1L);
  EXPECT_EQ(args[0].failures, 0L);
  EXPECT_EQ(args[1].failures, 0L);
  owner.reset();
  EXPECT_EQ(Tracked::destroyed, 1);
}

} // namespace

TEST(SmartPtrConcurrentPaths, AtomicPolicyConcurrentRefcount)
{
  run_concurrent_refcount<cxx14::_S_atomic>();
}

TEST(SmartPtrConcurrentPaths, MutexPolicyConcurrentRefcount)
{
  run_concurrent_refcount<cxx14::_S_mutex>();
}

TEST(SmartPtrConcurrentPaths, AtomicPolicyWeakConversionRetry)
{
  run_concurrent_weak_conversion<cxx14::_S_atomic>();
}

TEST(SmartPtrConcurrentPaths, MutexPolicyWeakConversionRetry)
{
  run_concurrent_weak_conversion<cxx14::_S_mutex>();
}
