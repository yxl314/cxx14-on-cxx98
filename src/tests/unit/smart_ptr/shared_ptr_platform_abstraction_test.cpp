// ===========================================================================
// src/tests/unit/smart_ptr/shared_ptr_platform_abstraction_test.cpp
//
// task-109 回归：shared_ptr_base 的控制块/计数/锁已从 libstdc++ 内部
// `__gnu_cxx` 设施替换为项目自身的 atomic（spinlock/atomic_ref_*/作用域锁）
// 与 platform support（aligned_buffer）抽象。本 TU 固化替换后的公开行为：
//
//   * `_S_single / _S_mutex / _S_atomic` 三档控制块均可构造/拷贝/析构；
//   * weak_ptr 计数与过期（含 weak 存活时控制块仍计数、expired/lock 语义）；
//   * make_shared（三档控制块 + 公开 API）构造/析构恰好一次；
//   * 并发引用计数基本路径（_S_atomic 与 _S_mutex 两档 + 公开 shared_ptr）。
//
// 只断言公开可观察行为（计数、值、析构次数、lock 结果），不依赖控制块
// 大小/布局/地址或具体锁实现。
// ===========================================================================

#include <gtest/gtest.h>

#include <pthread.h>

#include <cxx14/smart_ptr/smart_ptr.hpp>

namespace
{

struct Tracked
{
  static int alive;
  static int constructed;
  static int destroyed;

  int value;

  explicit Tracked(int __v = 0) : value(__v)
  {
    ++alive;
    ++constructed;
  }

  Tracked(const Tracked& __r) : value(__r.value)
  {
    ++alive;
    ++constructed;
  }

  ~Tracked()
  {
    --alive;
    ++destroyed;
  }

  static void reset()
  {
    alive = 0;
    constructed = 0;
    destroyed = 0;
  }
};

int Tracked::alive = 0;
int Tracked::constructed = 0;
int Tracked::destroyed = 0;

// 三档控制块：构造、拷贝、weak 计数/过期/lock、reset 后析构恰好一次。
template <cxx14::_Lock_policy _Lp>
void check_control_block()
{
  Tracked::reset();

  {
    cxx14::__shared_ptr<Tracked, _Lp> p(new Tracked(7));
    EXPECT_TRUE(p.get() != 0);
    EXPECT_EQ(p.use_count(), 1L);

    {
      cxx14::__shared_ptr<Tracked, _Lp> q(p);
      EXPECT_EQ(q.use_count(), 2L);
      EXPECT_EQ(q.get()->value, 7);

      cxx14::__weak_ptr<Tracked, _Lp> w(p);
      EXPECT_EQ(w.use_count(), 2L);
      EXPECT_FALSE(w.expired());

      cxx14::__shared_ptr<Tracked, _Lp> locked = w.lock();
      EXPECT_TRUE(locked.get() == p.get());
      EXPECT_EQ(p.use_count(), 3L);
    }

    EXPECT_EQ(p.use_count(), 1L);

    cxx14::__weak_ptr<Tracked, _Lp> w(p);
    EXPECT_FALSE(w.expired());
    EXPECT_EQ(w.use_count(), 1L);

    p.reset();
    EXPECT_TRUE(w.expired());
    EXPECT_EQ(w.use_count(), 0L);
    EXPECT_TRUE(w.lock().get() == 0);
  }

  // 构造一次、析构一次；weak 不额外持有对象。
  EXPECT_EQ(Tracked::constructed, 1);
  EXPECT_EQ(Tracked::destroyed, 1);
  EXPECT_EQ(Tracked::alive, 0);
}

TEST(SharedPtrPlatformAbstraction, three_lock_policies_control_block)
{
  check_control_block<cxx14::_S_single>();
  check_control_block<cxx14::_S_mutex>();
  check_control_block<cxx14::_S_atomic>();
}

// 三档控制块的 make_shared：值正确、计数正确、析构恰好一次（weak 过期）。
template <cxx14::_Lock_policy _Lp>
void check_make_shared_policy()
{
  Tracked::reset();

  {
    cxx14::__shared_ptr<Tracked, _Lp> p
        = cxx14::__make_shared<Tracked, _Lp>(42);
    EXPECT_TRUE(p.get() != 0);
    EXPECT_EQ(p.get()->value, 42);
    EXPECT_EQ(p.use_count(), 1L);

    cxx14::__weak_ptr<Tracked, _Lp> w(p);
    EXPECT_FALSE(w.expired());

    p.reset();
    EXPECT_TRUE(w.expired());
  }

  EXPECT_EQ(Tracked::constructed, 1);
  EXPECT_EQ(Tracked::destroyed, 1);
  EXPECT_EQ(Tracked::alive, 0);
}

TEST(SharedPtrPlatformAbstraction, make_shared_all_lock_policies)
{
  check_make_shared_policy<cxx14::_S_single>();
  check_make_shared_policy<cxx14::_S_mutex>();
  check_make_shared_policy<cxx14::_S_atomic>();

  // 公开 make_shared：构造/值/计数/析构。
  Tracked::reset();
  {
    cxx14::shared_ptr<Tracked> p = cxx14::make_shared<Tracked>(9);
    EXPECT_TRUE(p.get() != 0);
    EXPECT_EQ(p->value, 9);
    EXPECT_EQ(p.use_count(), 1L);
  }
  EXPECT_EQ(Tracked::constructed, 1);
  EXPECT_EQ(Tracked::destroyed, 1);
  EXPECT_EQ(Tracked::alive, 0);
}

// ---------------------------------------------------------------------------
// 并发引用计数基本路径：多线程反复拷贝/赋值/weak lock，结束后计数回到 1、
// 对象析构恰好一次。只对线程安全的 _S_atomic / _S_mutex 两档执行。
// ---------------------------------------------------------------------------
template <cxx14::_Lock_policy _Lp>
struct ThreadArg
{
  cxx14::__shared_ptr<Tracked, _Lp>* owner;
  int iters;
  int errors;
};

template <cxx14::_Lock_policy _Lp>
void* thread_worker(void* __arg)
{
  ThreadArg<_Lp>* a = static_cast<ThreadArg<_Lp>*>(__arg);

  for (int i = 0; i < a->iters; ++i)
    {
      cxx14::__shared_ptr<Tracked, _Lp> local(*a->owner);
      cxx14::__shared_ptr<Tracked, _Lp> assigned;
      assigned = local;

      cxx14::__weak_ptr<Tracked, _Lp> w(local);
      cxx14::__shared_ptr<Tracked, _Lp> from_weak = w.lock();

      if (from_weak.get() != a->owner->get())
        ++a->errors;
      if (local.use_count() < 3L)
        ++a->errors;
    }

  return 0;
}

template <cxx14::_Lock_policy _Lp>
void check_concurrent_refcount()
{
  Tracked::reset();

  {
    cxx14::__shared_ptr<Tracked, _Lp> owner(new Tracked(11));

    enum
    {
      THREADS = 4,
      ITERS = 300
    };

    pthread_t tids[THREADS];
    ThreadArg<_Lp> args[THREADS];

    for (int i = 0; i < THREADS; ++i)
      {
        args[i].owner = &owner;
        args[i].iters = ITERS;
        args[i].errors = 0;
        int rc = pthread_create(&tids[i], 0, &thread_worker<_Lp>, &args[i]);
        EXPECT_TRUE(rc == 0);
      }

    for (int i = 0; i < THREADS; ++i)
      {
        pthread_join(tids[i], 0);
        EXPECT_EQ(args[i].errors, 0);
      }

    EXPECT_EQ(owner.use_count(), 1L);
    EXPECT_EQ(Tracked::alive, 1);
  }

  EXPECT_EQ(Tracked::destroyed, 1);
  EXPECT_EQ(Tracked::alive, 0);
}

TEST(SharedPtrPlatformAbstraction, concurrent_refcount_atomic_mutex)
{
  check_concurrent_refcount<cxx14::_S_atomic>();
  check_concurrent_refcount<cxx14::_S_mutex>();
}

// 公开 shared_ptr 的并发拷贝/析构（默认锁策略）。
struct PublicThreadArg
{
  cxx14::shared_ptr<Tracked>* owner;
  int iters;
  int errors;
};

void* public_thread_worker(void* __arg)
{
  PublicThreadArg* a = static_cast<PublicThreadArg*>(__arg);

  for (int i = 0; i < a->iters; ++i)
    {
      cxx14::shared_ptr<Tracked> local(*a->owner);
      cxx14::shared_ptr<Tracked> assigned(local);
      cxx14::weak_ptr<Tracked> w(local);
      cxx14::shared_ptr<Tracked> from_weak = w.lock();
      if (from_weak.get() != a->owner->get())
        ++a->errors;
      if (local.use_count() < 2L)
        ++a->errors;
    }

  return 0;
}

TEST(SharedPtrPlatformAbstraction, concurrent_refcount_public_api)
{
  Tracked::reset();

  {
    cxx14::shared_ptr<Tracked> owner(new Tracked(13));

    enum
    {
      THREADS = 4,
      ITERS = 300
    };

    pthread_t tids[THREADS];
    PublicThreadArg args[THREADS];

    for (int i = 0; i < THREADS; ++i)
      {
        args[i].owner = &owner;
        args[i].iters = ITERS;
        args[i].errors = 0;
        int rc = pthread_create(&tids[i], 0, public_thread_worker, &args[i]);
        EXPECT_TRUE(rc == 0);
      }

    for (int i = 0; i < THREADS; ++i)
      {
        pthread_join(tids[i], 0);
        EXPECT_EQ(args[i].errors, 0);
      }

    EXPECT_EQ(owner.use_count(), 1L);
  }

  EXPECT_EQ(Tracked::destroyed, 1);
  EXPECT_EQ(Tracked::alive, 0);
}

} // namespace
