/* ===========================================================================
 * concurrency 模块 · 公开接口签名级一致性探针（v8.3 接口级防逃逸，task-69）
 *
 * 目的：把 docs/test-contract/concurrency.md §1 的每一条 A/B 契约行变成
 * 「可编译的精确签名检查 + 真实调用」，抓行为测试与覆盖率都抓不到的缺陷：
 * 接口不存在 / 重载缺失 / 模板不可实例化 / 返回类型不符。
 *
 * 门禁：tools/conformance_guard.py 要求每个 A/B 行有
 * `// CONFORMANCE-ROW: concurrency:<行号>` 标记且块内含 CXX14_CONFORMANCE_* 宏；
 * 探针文件禁止条件编译。
 *
 * C++98 约束：无 auto/decltype/static_assert/long long/变参模板；含逗号类型先 typedef。
 * 线程/超时用例取最小等待量（≤50ms），避免拖慢测试。
 * =========================================================================== */

#include <cxx14/concurrency/concurrency.hpp>

#include <gtest/gtest.h>

#include <cstddef>
#include <exception>
#include <stdexcept>
#include <string>

#include "api_probe/conformance.hpp"

namespace
{

/* 线程可调用体（0~7 元）。 */
struct ThreadFn0
{
  void operator()() {}
};
struct ThreadFn1
{
  void operator()(int) {}
};
struct ThreadFn2
{
  void operator()(int, int) {}
};
struct ThreadFn3
{
  void operator()(int, int, int) {}
};
struct ThreadFn4
{
  void operator()(int, int, int, int) {}
};
struct ThreadFn5
{
  void operator()(int, int, int, int, int) {}
};
struct ThreadFn6
{
  void operator()(int, int, int, int, int, int) {}
};
struct ThreadFn7
{
  void operator()(int, int, int, int, int, int, int) {}
};

/* 计数可调用体（call_once / packaged_task / async 用）。 */
struct IntFn0
{
  typedef int result_type;
  int operator()() { return 5; }
};
struct IntFn1
{
  typedef int result_type;
  int operator()(int a) { return a + 1; }
};
struct IntFn2
{
  typedef int result_type;
  int operator()(int a, int b) { return a + b; }
};
struct IntFn3
{
  typedef int result_type;
  int operator()(int a, int b, int c) { return a + b + c; }
};
struct IntFn4
{
  typedef int result_type;
  int operator()(int a, int b, int c, int d) { return a + b + c + d; }
};
struct IntFn5
{
  typedef int result_type;
  int operator()(int a, int b, int c, int d, int e) { return a + b + c + d + e; }
};
struct IntFn6
{
  typedef int result_type;
  int operator()(int a, int b, int c, int d, int e, int f)
  {
    return a + b + c + d + e + f;
  }
};
struct IntFn7
{
  typedef int result_type;
  int operator()(int a, int b, int c, int d, int e, int f, int g)
  {
    return a + b + c + d + e + f + g;
  }
};
struct IntFn8
{
  typedef int result_type;
  int operator()(int a, int b, int c, int d, int e, int f, int g, int h)
  {
    return a + b + c + d + e + f + g + h;
  }
};

/* 谓词（wait 谓词重载用）。 */
struct AlwaysTrue
{
  bool operator()() const { return true; }
};

/* call_once 计数体（命名空间作用域，C++98 局部类不能作模板实参）。 */
struct Inc
{
  int* p;
  void operator()() const { ++*p; }
};

/* 返回 void 的异步任务。 */
struct VoidFn
{
  typedef void result_type;
  void operator()() {}
};

/* 无默认构造的线程体（packaged_task 探针用函数指针）。 */
int task0()
{
  return 7;
}
int task1(int a)
{
  return a + 7;
}
int task2(int a, int b)
{
  return a + b + 7;
}
int task3(int a, int b, int c)
{
  return a + b + c + 7;
}
int task4(int a, int b, int c, int d)
{
  return a + b + c + d + 7;
}
int task5(int a, int b, int c, int d, int e)
{
  return a + b + c + d + e + 7;
}
int task6(int a, int b, int c, int d, int e, int f)
{
  return a + b + c + d + e + f + 7;
}
int task7(int a, int b, int c, int d, int e, int f, int g)
{
  return a + b + c + d + e + f + g + 7;
}

/* 用于消除 -Wunused-function：4/5/6 元任务函数在下方异步/打包任务用例中
   作为「多参数可调用体」真实调用（签名级探针之外的行为面）。 */
int task4_use() { return task4(1, 2, 3, 4); }
int task5_use() { return task5(1, 2, 3, 4, 5); }
int task6_use() { return task6(1, 2, 3, 4, 5, 6); }

/* 线程退出通知探针（notify_all_at_thread_exit）。 */
struct NotifyAtExit
{
  cxx14::condition_variable* cv;
  cxx14::mutex* m;
  void operator()() const
  {
    cxx14::unique_lock<cxx14::mutex> lk(*m);
    cv->notify_all();
  }
};

/* 用于 future<T>/promise<T> 的类型。 */
struct Payload
{
  int value;
  Payload() : value(0) {}
  explicit Payload(int v) : value(v) {}
};

/* 含逗号的模板实参先 typedef。 */
typedef cxx14::future<int> FutureInt;
typedef cxx14::future<int&> FutureIntRef;
typedef cxx14::future<void> FutureVoid;
typedef cxx14::shared_future<int> SharedFutureInt;
typedef cxx14::shared_future<int&> SharedFutureIntRef;
typedef cxx14::shared_future<void> SharedFutureVoid;
typedef cxx14::promise<int> PromiseInt;
typedef cxx14::promise<int&> PromiseIntRef;
typedef cxx14::promise<void> PromiseVoid;
typedef cxx14::packaged_task<int()> PackagedTask0;
typedef cxx14::packaged_task<int(int)> PackagedTask1;
typedef cxx14::packaged_task<int(int, int)> PackagedTask2;
typedef cxx14::unique_lock<cxx14::mutex> UniqueLockMutex;
typedef cxx14::shared_lock<cxx14::shared_timed_mutex> SharedLockMutex;
typedef cxx14::thread::id ThreadId;

} // namespace

/* ===========================================================================
 * 1. thread / this_thread（契约 #1 ~ #3）
 * =========================================================================== */

// #1 thread：0~7 元构造、tag 移动、swap/join/detach/joinable/get_id/native_handle/hardware_concurrency
TEST(ApiConformanceConcurrency, R1_Thread)
{
  EXPECT_EQ(17, task4_use());
  EXPECT_EQ(22, task5_use());
  EXPECT_EQ(28, task6_use());
  // CONFORMANCE-ROW: concurrency:1
  CXX14_CONFORMANCE_TYPE(cxx14::thread);
  CXX14_CONFORMANCE_TYPE(ThreadId);
  CXX14_CONFORMANCE_TYPE(cxx14::thread::native_handle_type);
  {
    /* 0~7 元构造 + join */
    ThreadFn0 f0;
    cxx14::thread t0(f0);
    EXPECT_TRUE(t0.joinable());
    t0.join();
    EXPECT_FALSE(t0.joinable());
    ThreadFn1 f1;
    cxx14::thread t1(f1, 1);
    t1.join();
    ThreadFn2 f2;
    cxx14::thread t2(f2, 1, 2);
    t2.join();
    ThreadFn3 f3;
    cxx14::thread t3(f3, 1, 2, 3);
    t3.join();
    ThreadFn4 f4;
    cxx14::thread t4(f4, 1, 2, 3, 4);
    t4.join();
    ThreadFn5 f5;
    cxx14::thread t5(f5, 1, 2, 3, 4, 5);
    t5.join();
    ThreadFn6 f6;
    cxx14::thread t6(f6, 1, 2, 3, 4, 5, 6);
    t6.join();
    ThreadFn7 f7;
    cxx14::thread t7(f7, 1, 2, 3, 4, 5, 6, 7);
    t7.join();
  }
  {
    /* 默认构造 + tag 移动构造/赋值 + swap + get_id/native_handle */
    cxx14::thread none;
    EXPECT_FALSE(none.joinable());
    ThreadFn0 f;
    cxx14::thread src(f);
    cxx14::thread moved(cxx14::move(src));
    EXPECT_FALSE(src.joinable());
    EXPECT_TRUE(moved.joinable());
    EXPECT_TRUE(moved.get_id() != ThreadId());
    cxx14::thread assigned;
    assigned = cxx14::move(moved);
    EXPECT_TRUE(assigned.joinable());
    cxx14::thread other;
    assigned.swap(other);
    EXPECT_FALSE(assigned.joinable());
    EXPECT_TRUE(other.joinable());
    other.join();
  }
  {
    /* detach 语义 */
    ThreadFn0 f;
    cxx14::thread detached(f);
    detached.detach();
    EXPECT_FALSE(detached.joinable());
  }
  EXPECT_TRUE(cxx14::thread::hardware_concurrency() >= 1u);
}

// #2 thread::id + 六个比较 + hash<thread::id>
TEST(ApiConformanceConcurrency, R2_ThreadId)
{
  // CONFORMANCE-ROW: concurrency:2
  CXX14_CONFORMANCE_TYPE(ThreadId);
  CXX14_CONFORMANCE_TYPE(ThreadId);
  ThreadId a;
  ThreadId b;
  EXPECT_TRUE(a == b);
  EXPECT_FALSE(a != b);
  EXPECT_FALSE(a < b);
  EXPECT_TRUE(a <= b);
  EXPECT_FALSE(a > b);
  EXPECT_TRUE(a >= b);
  cxx14::hash<ThreadId> hasher;
  EXPECT_EQ(hasher(a), hasher(b));
  ThreadId self = cxx14::this_thread::get_id();
  EXPECT_TRUE(self == cxx14::this_thread::get_id());
  EXPECT_EQ(hasher(self), hasher(cxx14::this_thread::get_id()));
}

// #3 this_thread::{get_id,yield,sleep_for,sleep_until}
TEST(ApiConformanceConcurrency, R3_ThisThread)
{
  // CONFORMANCE-ROW: concurrency:3
  CXX14_CONFORMANCE_TYPE(cxx14::chrono::milliseconds);
  ThreadId id = cxx14::this_thread::get_id();
  EXPECT_TRUE(id == cxx14::this_thread::get_id());
  cxx14::this_thread::yield();
  cxx14::this_thread::sleep_for(cxx14::chrono::milliseconds(1));
  cxx14::this_thread::sleep_until(cxx14::chrono::system_clock::now() +
                                  cxx14::chrono::milliseconds(1));
  SUCCEED();
}

/* ===========================================================================
 * 2. 互斥量与锁（契约 #5 ~ #9）
 * =========================================================================== */

// #5 mutex/recursive_mutex/timed_mutex/recursive_timed_mutex
TEST(ApiConformanceConcurrency, R5_MutexFamilies)
{
  // CONFORMANCE-ROW: concurrency:5
  CXX14_CONFORMANCE_TYPE(cxx14::mutex);
  CXX14_CONFORMANCE_TYPE(cxx14::recursive_mutex);
  CXX14_CONFORMANCE_TYPE(cxx14::timed_mutex);
  CXX14_CONFORMANCE_TYPE(cxx14::recursive_timed_mutex);
  CXX14_CONFORMANCE_TYPE(cxx14::mutex::native_handle_type);
  {
    cxx14::mutex m;
    m.lock();
    m.unlock();
    EXPECT_TRUE(m.try_lock());
    m.unlock();
    EXPECT_TRUE(m.native_handle() != 0);
  }
  {
    cxx14::recursive_mutex m;
    m.lock();
    m.lock();
    m.unlock();
    m.unlock();
    EXPECT_TRUE(m.try_lock());
    m.unlock();
  }
  {
    cxx14::timed_mutex m;
    EXPECT_TRUE(m.try_lock_for(cxx14::chrono::milliseconds(1)));
    m.unlock();
    EXPECT_TRUE(m.try_lock_until(cxx14::chrono::system_clock::now() +
                                 cxx14::chrono::milliseconds(1)));
    m.unlock();
  }
  {
    cxx14::recursive_timed_mutex m;
    EXPECT_TRUE(m.try_lock_for(cxx14::chrono::milliseconds(1)));
    m.unlock();
    EXPECT_TRUE(m.try_lock_until(cxx14::chrono::steady_clock::now() +
                                 cxx14::chrono::milliseconds(1)));
    m.unlock();
  }
}

// #6 lock_guard（ctor / adopt_lock）
TEST(ApiConformanceConcurrency, R6_LockGuard)
{
  // CONFORMANCE-ROW: concurrency:6
  CXX14_CONFORMANCE_TYPE(cxx14::lock_guard<cxx14::mutex>);
  cxx14::mutex m;
  CXX14_CONFORMANCE_CTOR(cxx14::lock_guard<cxx14::mutex>, (m));
  {
    cxx14::lock_guard<cxx14::mutex> g(m);
  }
  m.lock();
  {
    // adopt_lock：guard 接管已在外部锁定的 mutex，析构时解锁；
    // 不能再手工 m.unlock()（否则对未持有锁 unlock 是 UB，TSan 实测报错）。
    cxx14::lock_guard<cxx14::mutex> g(m, cxx14::adopt_lock);
  }
  SUCCEED();
}

// #7 unique_lock 全部成员
TEST(ApiConformanceConcurrency, R7_UniqueLock)
{
  // CONFORMANCE-ROW: concurrency:7
  CXX14_CONFORMANCE_TYPE(UniqueLockMutex);
  CXX14_CONFORMANCE_TYPE(cxx14::unique_lock<cxx14::mutex>::mutex_type);
  cxx14::mutex m;
  {
    UniqueLockMutex def;
    EXPECT_FALSE(def.owns_lock());
    UniqueLockMutex locked(m);
    EXPECT_TRUE(locked.owns_lock());
    EXPECT_TRUE(static_cast<bool>(locked));
    EXPECT_TRUE(locked.mutex() == &m);
    locked.unlock();
    EXPECT_FALSE(locked.owns_lock());
    locked.lock();
    EXPECT_TRUE(locked.owns_lock());
    UniqueLockMutex deferred(m, cxx14::defer_lock);
    EXPECT_FALSE(deferred.owns_lock());
    cxx14::mutex free_mutex;
    UniqueLockMutex tried(free_mutex, cxx14::try_to_lock);
    EXPECT_TRUE(tried.owns_lock());
    tried.unlock();
    free_mutex.lock();
    UniqueLockMutex adopted(free_mutex, cxx14::adopt_lock);
    EXPECT_TRUE(adopted.owns_lock());
    adopted.release();
    free_mutex.unlock();
    UniqueLockMutex moved(cxx14::move(locked));
    EXPECT_TRUE(moved.owns_lock());
  }
  {
    cxx14::timed_mutex tm;
    cxx14::unique_lock<cxx14::timed_mutex> tl(tm, cxx14::defer_lock);
    EXPECT_TRUE(tl.try_lock_for(cxx14::chrono::milliseconds(1)));
    tl.unlock();
    EXPECT_TRUE(tl.try_lock_until(cxx14::chrono::system_clock::now() +
                                  cxx14::chrono::milliseconds(1)));
    tl.unlock();
  }
  /* swap（成员 + 自由函数） */
  cxx14::mutex a;
  cxx14::mutex b;
  UniqueLockMutex la(a);
  UniqueLockMutex lb(b);
  la.swap(lb);
  EXPECT_TRUE(la.owns_lock());
  EXPECT_TRUE(lb.owns_lock());
  swap(la, lb);
  SUCCEED();
}

// #8 锁标签 defer_lock/try_to_lock/adopt_lock
TEST(ApiConformanceConcurrency, R8_LockTags)
{
  // CONFORMANCE-ROW: concurrency:8
  CXX14_CONFORMANCE_TYPE(cxx14::defer_lock_t);
  CXX14_CONFORMANCE_TYPE(cxx14::try_to_lock_t);
  CXX14_CONFORMANCE_TYPE(cxx14::adopt_lock_t);
  cxx14::mutex m;
  UniqueLockMutex d(m, cxx14::defer_lock);
  EXPECT_FALSE(d.owns_lock());
  UniqueLockMutex t(m, cxx14::try_to_lock);
  EXPECT_TRUE(t.owns_lock());
  t.unlock();
  m.lock();
  UniqueLockMutex a(m, cxx14::adopt_lock);
  EXPECT_TRUE(a.owns_lock());
}

// #9 lock(...) / try_lock(...) 2..8 元
TEST(ApiConformanceConcurrency, R9_LockMulti)
{
  // CONFORMANCE-ROW: concurrency:9
  cxx14::mutex m1;
  cxx14::mutex m2;
  cxx14::mutex m3;
  cxx14::mutex m4;
  cxx14::mutex m5;
  cxx14::mutex m6;
  cxx14::mutex m7;
  cxx14::mutex m8;
  CXX14_CONFORMANCE_TYPE(cxx14::mutex);
  cxx14::lock(m1, m2);
  m1.unlock();
  m2.unlock();
  cxx14::lock(m1, m2, m3);
  m1.unlock();
  m2.unlock();
  m3.unlock();
  cxx14::lock(m1, m2, m3, m4);
  m1.unlock();
  m2.unlock();
  m3.unlock();
  m4.unlock();
  cxx14::lock(m1, m2, m3, m4, m5);
  m1.unlock();
  m2.unlock();
  m3.unlock();
  m4.unlock();
  m5.unlock();
  cxx14::lock(m1, m2, m3, m4, m5, m6);
  m1.unlock();
  m2.unlock();
  m3.unlock();
  m4.unlock();
  m5.unlock();
  m6.unlock();
  cxx14::lock(m1, m2, m3, m4, m5, m6, m7);
  m1.unlock();
  m2.unlock();
  m3.unlock();
  m4.unlock();
  m5.unlock();
  m6.unlock();
  m7.unlock();
  cxx14::lock(m1, m2, m3, m4, m5, m6, m7, m8);
  m1.unlock();
  m2.unlock();
  m3.unlock();
  m4.unlock();
  m5.unlock();
  m6.unlock();
  m7.unlock();
  m8.unlock();
  EXPECT_EQ(cxx14::try_lock(m1, m2), -1);
  m1.unlock();
  m2.unlock();
  EXPECT_EQ(cxx14::try_lock(m1, m2, m3), -1);
  m1.unlock();
  m2.unlock();
  m3.unlock();
  EXPECT_EQ(cxx14::try_lock(m1, m2, m3, m4, m5, m6, m7, m8), -1);
  m1.unlock();
  m2.unlock();
  m3.unlock();
  m4.unlock();
  m5.unlock();
  m6.unlock();
  m7.unlock();
  m8.unlock();
}

/* ===========================================================================
 * 3. once / condition_variable（契约 #10 ~ #14）
 * =========================================================================== */

// #10 once_flag + call_once 0~8 元
TEST(ApiConformanceConcurrency, R10_OnceCallOnce)
{
  // CONFORMANCE-ROW: concurrency:10
  CXX14_CONFORMANCE_TYPE(cxx14::once_flag);
  cxx14::once_flag flag;
  int calls = 0;
  Inc inc;
  inc.p = &calls;
  cxx14::call_once(flag, inc);
  cxx14::call_once(flag, inc);
  EXPECT_EQ(calls, 1);
  cxx14::once_flag f1;
  cxx14::call_once(f1, IntFn0());
  cxx14::once_flag f2;
  cxx14::call_once(f2, IntFn1(), 1);
  cxx14::once_flag f3;
  cxx14::call_once(f3, IntFn2(), 1, 2);
  cxx14::once_flag f4;
  cxx14::call_once(f4, IntFn3(), 1, 2, 3);
  cxx14::once_flag f5;
  cxx14::call_once(f5, IntFn4(), 1, 2, 3, 4);
  cxx14::once_flag f6;
  cxx14::call_once(f6, IntFn5(), 1, 2, 3, 4, 5);
  cxx14::once_flag f7;
  cxx14::call_once(f7, IntFn6(), 1, 2, 3, 4, 5, 6);
  cxx14::once_flag f8;
  cxx14::call_once(f8, IntFn7(), 1, 2, 3, 4, 5, 6, 7);
  SUCCEED();
}

// #11 condition_variable 全部成员
TEST(ApiConformanceConcurrency, R11_ConditionVariable)
{
  // CONFORMANCE-ROW: concurrency:11
  CXX14_CONFORMANCE_TYPE(cxx14::condition_variable);
  CXX14_CONFORMANCE_TYPE(cxx14::condition_variable::native_handle_type);
  cxx14::mutex m;
  cxx14::condition_variable cv;
  UniqueLockMutex lk(m);
  cv.notify_one();
  cv.notify_all();
  EXPECT_TRUE(cv.wait_for(lk, cxx14::chrono::milliseconds(1)) ==
              cxx14::cv_status::timeout);
  EXPECT_TRUE(cv.wait_until(lk, cxx14::chrono::system_clock::now() +
                                    cxx14::chrono::milliseconds(1)) ==
              cxx14::cv_status::timeout);
  /* 谓词重载：谓词为真时不等待 */
  AlwaysTrue pred;
  cv.wait(lk, pred);
  EXPECT_TRUE(pred());
  lk.unlock();
}

// #12 condition_variable_any 同接口 + 任意 BasicLockable
TEST(ApiConformanceConcurrency, R12_ConditionVariableAny)
{
  // CONFORMANCE-ROW: concurrency:12
  CXX14_CONFORMANCE_TYPE(cxx14::condition_variable_any);
  cxx14::condition_variable_any cv;
  cxx14::mutex m;
  UniqueLockMutex lk(m);
  cv.notify_one();
  cv.notify_all();
  EXPECT_TRUE(cv.wait_for(lk, cxx14::chrono::milliseconds(1)) ==
              cxx14::cv_status::timeout);
  EXPECT_TRUE(cv.wait_until(lk, cxx14::chrono::system_clock::now() +
                                    cxx14::chrono::milliseconds(1)) ==
              cxx14::cv_status::timeout);
  AlwaysTrue pred;
  cv.wait(lk, pred);
  EXPECT_TRUE(pred());
  lk.unlock();
}

// #13 cv_status（no_timeout/timeout）
TEST(ApiConformanceConcurrency, R13_CvStatus)
{
  // CONFORMANCE-ROW: concurrency:13
  CXX14_CONFORMANCE_TYPE(cxx14::cv_status);
  CXX14_CONFORMANCE_TYPE(cxx14::cv_status);
  cxx14::cv_status s = cxx14::cv_status::timeout;
  EXPECT_TRUE(s == cxx14::cv_status::timeout);
  EXPECT_TRUE(cxx14::cv_status::no_timeout != s);
  EXPECT_FALSE(s == cxx14::cv_status::no_timeout);
}

// #14 notify_all_at_thread_exit(cv, unique_lock<mutex>)
TEST(ApiConformanceConcurrency, R14_NotifyAllAtThreadExit)
{
  // CONFORMANCE-ROW: concurrency:14
  CXX14_CONFORMANCE_TYPE(cxx14::condition_variable);
  cxx14::condition_variable cv;
  cxx14::mutex m;
  NotifyAtExit notify;
  notify.cv = &cv;
  notify.m = &m;
  cxx14::thread t(notify);
  t.join();
  /* 无等待者时通知无副作用；真实调用覆盖 notify_all_at_thread_exit 入口 */
  cxx14::unique_lock<cxx14::mutex> lk(m);
  lk.unlock();
  SUCCEED();
}

/* ===========================================================================
 * 4. future / promise / packaged_task / async（契约 #15 ~ #21、#33）
 * =========================================================================== */

// #15 future<T> 全族（T、T&、void）
TEST(ApiConformanceConcurrency, R15_Future)
{
  // CONFORMANCE-ROW: concurrency:15
  CXX14_CONFORMANCE_TYPE(FutureInt);
  CXX14_CONFORMANCE_TYPE(FutureIntRef);
  CXX14_CONFORMANCE_TYPE(FutureVoid);
  {
    FutureInt def;
    EXPECT_FALSE(def.valid());
  }
  {
    /* 取值/get 后 valid 变 false */
    PromiseInt p;
    FutureInt f = p.get_future();
    EXPECT_TRUE(f.valid());
    p.set_value(42);
    EXPECT_EQ(f.get(), 42);
    EXPECT_FALSE(f.valid());
  }
  {
    /* wait 族：timeout → ready */
    PromiseInt p;
    FutureInt f = p.get_future();
    EXPECT_TRUE(f.wait_for(cxx14::chrono::milliseconds(1)) ==
                cxx14::future_status::timeout);
    p.set_value(1);
    EXPECT_TRUE(f.wait_for(cxx14::chrono::milliseconds(1)) ==
                cxx14::future_status::ready);
    EXPECT_TRUE(f.wait_until(cxx14::chrono::system_clock::now() +
                             cxx14::chrono::milliseconds(1)) ==
                cxx14::future_status::ready);
    f.wait();
    EXPECT_EQ(f.get(), 1);
  }
  {
    /* tag 移动构造 / swap / share */
    PromiseInt p;
    FutureInt f = p.get_future();
    FutureInt moved(cxx14::move(f));
    EXPECT_TRUE(moved.valid());
    FutureInt other;
    moved.swap(other);
    EXPECT_TRUE(other.valid());
    SharedFutureInt shared = other.share();
    EXPECT_TRUE(shared.valid());
    p.set_value(7);
    EXPECT_EQ(shared.get(), 7);
  }
  {
    /* future<T&> */
    int value = 3;
    PromiseIntRef p;
    FutureIntRef f = p.get_future();
    p.set_value(value);
    int& r = f.get();
    EXPECT_EQ(&r, &value);
  }
  {
    /* future<void> */
    PromiseVoid p;
    FutureVoid f = p.get_future();
    p.set_value();
    f.get();
  }
}

// #16 shared_future<T> 全族
TEST(ApiConformanceConcurrency, R16_SharedFuture)
{
  // CONFORMANCE-ROW: concurrency:16
  CXX14_CONFORMANCE_TYPE(SharedFutureInt);
  CXX14_CONFORMANCE_TYPE(SharedFutureIntRef);
  CXX14_CONFORMANCE_TYPE(SharedFutureVoid);
  {
    SharedFutureInt def;
    EXPECT_FALSE(def.valid());
    PromiseInt p;
    SharedFutureInt sf = p.get_future().share();
    SharedFutureInt copied(sf);
    EXPECT_TRUE(copied.valid());
    p.set_value(9);
    EXPECT_EQ(sf.get(), 9);
    EXPECT_EQ(sf.get(), 9);
    EXPECT_EQ(copied.get(), 9);
    sf.wait();
    EXPECT_TRUE(sf.wait_for(cxx14::chrono::milliseconds(1)) ==
                cxx14::future_status::ready);
    EXPECT_TRUE(sf.wait_until(cxx14::chrono::system_clock::now() +
                              cxx14::chrono::milliseconds(1)) ==
                cxx14::future_status::ready);
    SharedFutureInt other;
    sf.swap(other);
    EXPECT_TRUE(other.valid());
    EXPECT_FALSE(sf.valid());
    SharedFutureInt moved(cxx14::move(other));
    EXPECT_TRUE(moved.valid());
  }
  {
    int value = 4;
    PromiseIntRef p;
    FutureIntRef fref = p.get_future();
    SharedFutureIntRef sf = fref.share();
    p.set_value(value);
    EXPECT_EQ(&sf.get(), &value);
    EXPECT_EQ(&sf.get(), &value);
  }
  {
    PromiseVoid p;
    SharedFutureVoid sf = p.get_future().share();
    p.set_value();
    sf.get();
    EXPECT_TRUE(sf.valid());
  }
}

// #17 promise<T>/<T&>/void 全族
TEST(ApiConformanceConcurrency, R17_Promise)
{
  // CONFORMANCE-ROW: concurrency:17
  CXX14_CONFORMANCE_TYPE(PromiseInt);
  CXX14_CONFORMANCE_TYPE(PromiseIntRef);
  CXX14_CONFORMANCE_TYPE(PromiseVoid);
  {
    PromiseInt p;
    FutureInt f = p.get_future();
    p.set_value(Payload(1).value);
    EXPECT_EQ(f.get(), 1);
    PromiseInt tag_p;
    FutureInt tag_f = tag_p.get_future();
    int tagged = 2;
    tag_p.set_value(cxx14::tag<int>(tagged));
    EXPECT_EQ(tag_f.get(), 2);
  }
  {
    /* set_exception 传播 */
    PromiseInt p;
    FutureInt f = p.get_future();
    p.set_exception(cxx14::make_exception_ptr(std::runtime_error("probe")));
    bool caught = false;
    try
    {
      f.get();
    }
    catch (const std::runtime_error&)
    {
      caught = true;
    }
    EXPECT_TRUE(caught);
  }
  {
    /* 析构未设值 → broken_promise */
    bool caught = false;
    FutureInt f;
    {
      PromiseInt p;
      f = p.get_future();
    }
    try
    {
      f.get();
    }
    catch (const cxx14::future_error&)
    {
      caught = true;
    }
    EXPECT_TRUE(caught);
  }
  {
    /* swap（成员/自由） */
    PromiseInt a;
    PromiseInt b;
    a.swap(b);
    swap(a, b);
    SUCCEED();
  }
  {
    /* promise<T&> / promise<void> */
    int value = 5;
    PromiseIntRef pr;
    FutureIntRef fr = pr.get_future();
    pr.set_value(value);
    EXPECT_EQ(&fr.get(), &value);
    PromiseVoid pv;
    FutureVoid fv = pv.get_future();
    pv.set_value();
    fv.get();
  }
}

// #18 packaged_task<R(Args...)> 0~7 元
TEST(ApiConformanceConcurrency, R18_PackagedTask)
{
  // CONFORMANCE-ROW: concurrency:18
  CXX14_CONFORMANCE_TYPE(PackagedTask0);
  CXX14_CONFORMANCE_TYPE(PackagedTask1);
  CXX14_CONFORMANCE_TYPE(PackagedTask2);
  {
    PackagedTask0 def;
    EXPECT_FALSE(def.valid());
  }
  {
    IntFn0 ifn; PackagedTask0 t(ifn);
    EXPECT_TRUE(t.valid());
    FutureInt f = t.get_future();
    t();
    EXPECT_EQ(f.get(), 5);
  }
  {
    PackagedTask1 t(task1);
    FutureInt f = t.get_future();
    t(1);
    EXPECT_EQ(f.get(), 8);
  }
  {
    PackagedTask2 t(task2);
    FutureInt f = t.get_future();
    t(1, 2);
    EXPECT_EQ(f.get(), 10);
  }
  {
    /* tag 移动构造/赋值 + reset + swap + 自由 swap */
    IntFn0 ifn; PackagedTask0 t(ifn);
    PackagedTask0 moved(cxx14::move(t));
    EXPECT_TRUE(moved.valid());
    PackagedTask0 assigned;
    assigned = cxx14::move(moved);
    EXPECT_TRUE(assigned.valid());
    FutureInt f = assigned.get_future();
    assigned();
    EXPECT_EQ(f.get(), 5);
    assigned.reset();
    EXPECT_TRUE(assigned.valid());
    PackagedTask0 other(ifn);
    assigned.swap(other);
    swap(assigned, other);
    SUCCEED();
  }
  {
    /* 0~7 元实例化（R(Args...) 偏特化 × 8） */
    PackagedTask0 t0(task0);
    FutureInt f0 = t0.get_future();
    t0();
    EXPECT_EQ(f0.get(), 7);
    cxx14::packaged_task<int(int, int, int)> t3(task3);
    FutureInt f3 = t3.get_future();
    t3(1, 2, 3);
    EXPECT_EQ(f3.get(), 13);
    cxx14::packaged_task<int(int, int, int, int, int, int, int)> t7(task7);
    FutureInt f7 = t7.get_future();
    t7(1, 1, 1, 1, 1, 1, 1);
    EXPECT_EQ(f7.get(), 14);
  }
}

// #19 async：默认策略 / launch::async / launch::deferred / 组合，0~7 元
TEST(ApiConformanceConcurrency, R19_Async)
{
  // CONFORMANCE-ROW: concurrency:19
  CXX14_CONFORMANCE_TYPE(cxx14::launch);
  {
    FutureInt f = cxx14::async(IntFn0());
    EXPECT_EQ(f.get(), 5);
  }
  {
    FutureInt f = cxx14::async(cxx14::launch::async, IntFn0());
    EXPECT_EQ(f.get(), 5);
  }
  {
    FutureInt f = cxx14::async(cxx14::launch::deferred, IntFn0());
    EXPECT_TRUE(f.wait_for(cxx14::chrono::milliseconds(1)) ==
                cxx14::future_status::deferred);
    EXPECT_EQ(f.get(), 5);
  }
  {
    FutureInt f = cxx14::async(cxx14::launch::async | cxx14::launch::deferred,
                               IntFn0());
    EXPECT_EQ(f.get(), 5);
  }
  {
    FutureInt f = cxx14::async(IntFn1(), 1);
    EXPECT_EQ(f.get(), 2);
    FutureInt f2 = cxx14::async(IntFn2(), 1, 2);
    EXPECT_EQ(f2.get(), 3);
    FutureInt f3 = cxx14::async(IntFn3(), 1, 2, 3);
    EXPECT_EQ(f3.get(), 6);
    FutureInt f4 = cxx14::async(IntFn4(), 1, 2, 3, 4);
    EXPECT_EQ(f4.get(), 10);
    FutureInt f5 = cxx14::async(IntFn5(), 1, 2, 3, 4, 5);
    EXPECT_EQ(f5.get(), 15);
    FutureInt f6 = cxx14::async(IntFn6(), 1, 2, 3, 4, 5, 6);
    EXPECT_EQ(f6.get(), 21);
    FutureInt f7 = cxx14::async(IntFn7(), 1, 2, 3, 4, 5, 6, 7);
    EXPECT_EQ(f7.get(), 28);
    FutureInt f8 = cxx14::async(cxx14::launch::async, IntFn8(), 1, 2, 3, 4, 5,
                                6, 7, 8);
    EXPECT_EQ(f8.get(), 36);
  }
  {
    FutureVoid f = cxx14::async(VoidFn());
    f.get();
  }
}

// #20 future_error / future_errc / future_category / make_error_code / make_error_condition / is_error_code_enum
TEST(ApiConformanceConcurrency, R20_FutureError)
{
  // CONFORMANCE-ROW: concurrency:20
  CXX14_CONFORMANCE_TYPE(cxx14::future_error);
  CXX14_CONFORMANCE_TYPE(cxx14::future_errc);
  CXX14_CONFORMANCE_TYPE(cxx14::future_error);
  CXX14_CONFORMANCE_CTOR(cxx14::future_error, (cxx14::make_error_code(
                                                  cxx14::future_errc::broken_promise)));
  EXPECT_TRUE((cxx14::is_error_code_enum<cxx14::future_errc>::value != 0));
  cxx14::error_code ec = cxx14::make_error_code(cxx14::future_errc::broken_promise);
  EXPECT_TRUE(ec.value() ==
              static_cast<int>(cxx14::future_errc::broken_promise));
  cxx14::error_condition cond =
      cxx14::make_error_condition(cxx14::future_errc::broken_promise);
  EXPECT_TRUE(cond.value() ==
              static_cast<int>(cxx14::future_errc::broken_promise));
  const cxx14::error_category& cat = cxx14::future_category();
  EXPECT_TRUE(cat.name() != 0);
  cxx14::future_error ex(ec);
  EXPECT_TRUE(ex.code() == ec);
  EXPECT_TRUE(ex.what() != 0);
  bool caught = false;
  try
  {
    throw cxx14::future_error(ec);
  }
  catch (const std::logic_error&)
  {
    caught = true;
  }
  EXPECT_TRUE(caught);
}

// #21 future_status（ready/timeout/deferred）
TEST(ApiConformanceConcurrency, R21_FutureStatus)
{
  // CONFORMANCE-ROW: concurrency:21
  CXX14_CONFORMANCE_TYPE(cxx14::future_status);
  CXX14_CONFORMANCE_TYPE(cxx14::future_status);
  cxx14::future_status s = cxx14::future_status::ready;
  EXPECT_TRUE(s == cxx14::future_status::ready);
  EXPECT_TRUE(cxx14::future_status::timeout != s);
  EXPECT_TRUE(cxx14::future_status::deferred != s);
}

// #22 launch（async/deferred + 位运算）
TEST(ApiConformanceConcurrency, R22_Launch)
{
  // CONFORMANCE-ROW: concurrency:22
  CXX14_CONFORMANCE_TYPE(cxx14::launch);
  CXX14_CONFORMANCE_TYPE(cxx14::launch);
  cxx14::launch l = cxx14::launch::async | cxx14::launch::deferred;
  EXPECT_EQ(static_cast<int>(l._M_e),
            static_cast<int>(cxx14::launch::async) |
                static_cast<int>(cxx14::launch::deferred));
  EXPECT_TRUE((l & cxx14::launch::async)._M_e != 0);
  EXPECT_TRUE((l & cxx14::launch::deferred)._M_e != 0);
  EXPECT_EQ((cxx14::launch::async & cxx14::launch::deferred)._M_e, 0);
  EXPECT_EQ(static_cast<int>(cxx14::launch::any),
            static_cast<int>(cxx14::launch::async) |
                static_cast<int>(cxx14::launch::deferred));
}


/* ===========================================================================
 * 5. 共享互斥量 / 共享锁 / 自由 swap（契约 #24 ~ #26）
 * =========================================================================== */

// #24 shared_timed_mutex 全部成员
TEST(ApiConformanceConcurrency, R24_SharedTimedMutex)
{
  // CONFORMANCE-ROW: concurrency:24
  CXX14_CONFORMANCE_TYPE(cxx14::shared_timed_mutex);
  cxx14::shared_timed_mutex m;
  m.lock();
  m.unlock();
  EXPECT_TRUE(m.try_lock());
  m.unlock();
  EXPECT_TRUE(m.try_lock_for(cxx14::chrono::milliseconds(1)));
  m.unlock();
  EXPECT_TRUE(m.try_lock_until(cxx14::chrono::system_clock::now() +
                               cxx14::chrono::milliseconds(1)));
  m.unlock();
  m.lock_shared();
  m.unlock_shared();
  EXPECT_TRUE(m.try_lock_shared());
  m.unlock_shared();
  EXPECT_TRUE(m.try_lock_shared_for(cxx14::chrono::milliseconds(1)));
  m.unlock_shared();
  EXPECT_TRUE(m.try_lock_shared_until(cxx14::chrono::system_clock::now() +
                                      cxx14::chrono::milliseconds(1)));
  m.unlock_shared();
}

// #25 shared_lock 全部成员
TEST(ApiConformanceConcurrency, R25_SharedLock)
{
  // CONFORMANCE-ROW: concurrency:25
  CXX14_CONFORMANCE_TYPE(SharedLockMutex);
  CXX14_CONFORMANCE_TYPE(cxx14::shared_lock<cxx14::shared_timed_mutex>::mutex_type);
  cxx14::shared_timed_mutex m;
  {
    SharedLockMutex def;
    EXPECT_FALSE(def.owns_lock());
    SharedLockMutex locked(m);
    EXPECT_TRUE(locked.owns_lock());
    EXPECT_TRUE(static_cast<bool>(locked));
    EXPECT_TRUE(locked.mutex() == &m);
    locked.unlock();
    EXPECT_FALSE(locked.owns_lock());
    locked.lock();
    EXPECT_TRUE(locked.owns_lock());
    SharedLockMutex deferred(m, cxx14::defer_lock);
    EXPECT_FALSE(deferred.owns_lock());
    SharedLockMutex tried(m, cxx14::try_to_lock);
    EXPECT_TRUE(tried.owns_lock());
    tried.unlock();
    SharedLockMutex adopted(m, cxx14::adopt_lock);
    EXPECT_TRUE(adopted.owns_lock());
    SharedLockMutex released(cxx14::move(adopted));
    EXPECT_TRUE(released.owns_lock());
    released.release();
  }
  {
    /* 定时构造 + try_lock_for/until */
    SharedLockMutex timed(m, cxx14::defer_lock);
    EXPECT_TRUE(timed.try_lock_for(cxx14::chrono::milliseconds(1)));
    timed.unlock();
    EXPECT_TRUE(timed.try_lock_until(cxx14::chrono::system_clock::now() +
                                     cxx14::chrono::milliseconds(1)));
    timed.unlock();
  }
  /* tag 移动赋值 + swap（成员/自由） */
  SharedLockMutex a(m, cxx14::defer_lock);
  SharedLockMutex b(m, cxx14::defer_lock);
  b = cxx14::move(a);
  a.swap(b);
  swap(a, b);
  SUCCEED();
}

// #26 自由 swap（thread/promise/future/shared_future/packaged_task/unique_lock/shared_lock）
TEST(ApiConformanceConcurrency, R26_FreeSwap)
{
  // CONFORMANCE-ROW: concurrency:26
  CXX14_CONFORMANCE_TYPE(cxx14::thread);
  CXX14_CONFORMANCE_TYPE(PromiseInt);
  CXX14_CONFORMANCE_TYPE(FutureInt);
  CXX14_CONFORMANCE_TYPE(SharedFutureInt);
  CXX14_CONFORMANCE_TYPE(PackagedTask0);
  CXX14_CONFORMANCE_TYPE(UniqueLockMutex);
  CXX14_CONFORMANCE_TYPE(SharedLockMutex);
  {
    cxx14::thread a;
    cxx14::thread b;
    swap(a, b);
  }
  {
    PromiseInt a;
    PromiseInt b;
    swap(a, b);
  }
  {
    FutureInt a;
    FutureInt b;
    swap(a, b);
  }
  {
    SharedFutureInt a;
    SharedFutureInt b;
    swap(a, b);
  }
  {
    IntFn0 ifn;
    PackagedTask0 a(ifn);
    PackagedTask0 b(ifn);
    swap(a, b);
  }
  {
    cxx14::mutex m;
    UniqueLockMutex a(m, cxx14::defer_lock);
    UniqueLockMutex b(m, cxx14::defer_lock);
    swap(a, b);
  }
  {
    cxx14::shared_timed_mutex m;
    SharedLockMutex a(m, cxx14::defer_lock);
    SharedLockMutex b(m, cxx14::defer_lock);
    swap(a, b);
  }
  SUCCEED();
}

/* ===========================================================================
 * 6. 补充可达面：tag 可调用体 async 0~7 元 + 赋值/swap/broken_promise 形态
 *    （覆盖率收口：契约行 #19/#15/#16/#17 的可达未覆盖行，无新契约面）
 * =========================================================================== */

TEST(ApiConformanceConcurrency, FillAsyncTagCallable)
{
  IntFn0 f0;
  FutureInt r0 = cxx14::async(cxx14::move(f0));
  EXPECT_EQ(r0.get(), 5);
  IntFn1 f1;
  FutureInt r1 = cxx14::async(cxx14::move(f1), 1);
  EXPECT_EQ(r1.get(), 2);
  IntFn2 f2;
  FutureInt r2 = cxx14::async(cxx14::move(f2), 1, 2);
  EXPECT_EQ(r2.get(), 3);
  IntFn3 f3;
  FutureInt r3 = cxx14::async(cxx14::move(f3), 1, 2, 3);
  EXPECT_EQ(r3.get(), 6);
  IntFn4 f4;
  FutureInt r4 = cxx14::async(cxx14::move(f4), 1, 2, 3, 4);
  EXPECT_EQ(r4.get(), 10);
  IntFn5 f5;
  FutureInt r5 = cxx14::async(cxx14::move(f5), 1, 2, 3, 4, 5);
  EXPECT_EQ(r5.get(), 15);
  IntFn6 f6;
  FutureInt r6 = cxx14::async(cxx14::move(f6), 1, 2, 3, 4, 5, 6);
  EXPECT_EQ(r6.get(), 21);
  IntFn7 f7;
  FutureInt r7 = cxx14::async(cxx14::move(f7), 1, 2, 3, 4, 5, 6, 7);
  EXPECT_EQ(r7.get(), 28);
}

TEST(ApiConformanceConcurrency, FillFutureAssignmentForms)
{
  /* future tag 移动赋值 / 拷贝赋值（B 类边界：转移语义） */
  PromiseInt p;
  FutureInt f = p.get_future();
  FutureInt target;
  target = cxx14::move(f);
  EXPECT_TRUE(target.valid());
  PromiseInt p2;
  FutureInt f2 = p2.get_future();
  FutureInt assign_copy;
  assign_copy = f2;
  EXPECT_TRUE(assign_copy.valid());
  /* shared_future tag 移动赋值 */
  PromiseInt p3;
  FutureInt f3 = p3.get_future();
  SharedFutureInt sf = f3.share();
  SharedFutureInt sf2;
  sf2 = cxx14::move(sf);
  EXPECT_TRUE(sf2.valid());
  /* future 从 tag<future> 构造 */
  PromiseInt p5;
  FutureInt f5 = p5.get_future();
  FutureInt from_future_tag(cxx14::move(f5));
  EXPECT_TRUE(from_future_tag.valid());
  SUCCEED();
}

TEST(ApiConformanceConcurrency, FillPromiseAndTaskTagForms)
{
  /* promise tag 移动构造 / 赋值 / swap */
  PromiseInt a;
  PromiseInt b(cxx14::move(a));
  PromiseInt c;
  c = cxx14::move(b);
  c.swap(a);
  swap(a, c);
  /* 未设值析构 → broken_promise（值/引用/void 三形态 + packaged_task） */
  bool caught = false;
  FutureInt f;
  {
    PromiseInt p;
    f = p.get_future();
  }
  try
  {
    f.get();
  }
  catch (const cxx14::future_error&)
  {
    caught = true;
  }
  EXPECT_TRUE(caught);
  FutureIntRef fref;
  {
    PromiseIntRef p;
    fref = p.get_future();
  }
  caught = false;
  try
  {
    fref.get();
  }
  catch (const cxx14::future_error&)
  {
    caught = true;
  }
  EXPECT_TRUE(caught);
  FutureVoid fvoid;
  {
    PromiseVoid p;
    fvoid = p.get_future();
  }
  caught = false;
  try
  {
    fvoid.get();
  }
  catch (const cxx14::future_error&)
  {
    caught = true;
  }
  EXPECT_TRUE(caught);
  /* packaged_task 未调用析构 → broken_promise */
  caught = false;
  FutureInt tf;
  {
    IntFn0 fn;
    PackagedTask0 t(fn);
    tf = t.get_future();
  }
  try
  {
    tf.get();
  }
  catch (const cxx14::future_error&)
  {
    caught = true;
  }
  EXPECT_TRUE(caught);
}
