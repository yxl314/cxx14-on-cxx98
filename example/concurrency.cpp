// ===========================================================================
// ③ 并发套件（thread / mutex / condition_variable / future / atomic /
//    shared_timed_mutex）示例
//
// 依据：docs/cxx14差分-04-并发套件.md、docs/cxx14模拟-04-并发套件.md 与
//       <cxx14/concurrency/concurrency.hpp> 头注释。
//
// 本域的教学重点：
//   * thread：创建/join/detach/joinable/get_id、this_thread（yield/get_id/
//     sleep_for）、tag 移动（cxx14::move，不伪造 T&&）；
//   * mutex 族（mutex/recursive_mutex/timed_mutex 代表）+ lock_guard/unique_lock
//     + 通用加锁 lock()/try_lock()；
//   * condition_variable：**用谓词 wait/notify 做线程间信号**，不靠 sleep
//     猜时序（本示例全部线程都 join，同步点只有 cv / future / join）；
//   * once_flag/call_once：一次性初始化；
//   * future 族：promise/future/shared_future、packaged_task、async
//     （launch::async 与 launch::deferred）、future_status；
//   * atomic：只有**单一 seq_cst** 语义——没有 memory_order 形参、没有
//     *_explicit、没有 fence、没有 volatile 原子操作（C 类边界，代码里不出现）；
//   * shared_timed_mutex/shared_lock（C++14 <shared_mutex>）：读者并行、写者排他。
//
// 诚实边界（注释与代码都遵守）：
//   * 不提供 C++17 的 shared_mutex（无超时版本，C++17 才进入标准）；
//   * 不提供泛型 atomic<T>（无法判定 trivially-copyable，只提供整型/指针/bool
//     特化与 atomic_flag，C 类）；不提供 *_at_thread_exit（C 类）；
//   * 带超时接口的相对超时在“有单调时钟源”的平台用 steady_clock 计算，
//     无单调时钟平台退化为 system_clock 墙钟（B 类文件级平台前提）。
//
// 输出确定性：只打印最终计数/布尔关系，不打印线程 id 数值、时间戳、耗时。
// ===========================================================================

#include "examples.hpp"

#include <cxx14/cxx14.hpp>

#include <cstdio>

namespace
{

// ---------------------------------------------------------------------------
// 全程共享的原子计数（只用于演示，不作为程序控制流）
// ---------------------------------------------------------------------------
cxx14::atomic<int> g_atomic_counter(0);

// 一次性初始化演示：call_once 保证只执行一次。
cxx14::once_flag g_once_flag;
int g_once_count = 0;

void
once_init(int *count)
{
  ++*count;
}

// async 演示用函数（前置声明：演示段在前、定义在后）。
int add_one(int x);
int count_and_add(cxx14::atomic<int> *calls, int value);

// ---------------------------------------------------------------------------
// 1. thread：创建/join/joinable/get_id、this_thread、tag 移动
//    演示什么：函数指针/函数对象两种 callable 形态、join 语义、thread::id
//               比较、this_thread::get_id/yield、thread 的 tag 移动。
//    为什么：C++11 线程模型是并发套件的基础；C++14 的 std::thread 只可移动，
//               C++98 用 cxx14::move + tag 载体表达同一语义。
//    边界与坑：
//      * thread 析构时若仍 joinable 会 std::terminate（标准语义）——本示例
//        保证每个 thread 都 join 或用 tag 移交给接收者；
//      * detach 后线程独立运行，不再能 join；本示例主线不依赖 detach 的完成
//        时刻，避免不可控时序；
//      * thread::id 的有序比较/哈希由库提供；示例不打印 id 数值（不确定）。
// ---------------------------------------------------------------------------
struct SetValue
{
  int *out;
  int value;
  void operator()() const { *out = value; }
};

struct RecordId
{
  cxx14::thread::id *out;
  void operator()() const { *out = cxx14::this_thread::get_id(); }
};

void
increment_atomic(cxx14::atomic<int> *target, int n)
{
  for (int i = 0; i < n; ++i)
    target->fetch_add(1);
}

void
demo_thread()
{
  std::printf("1. thread：创建/join/get_id/this_thread/tag 移动\n");
  int worker_result = 0;
  SetValue work;
  work.out = &worker_result;
  work.value = 7;

  cxx14::thread t(work); // 函数对象作为 callable
  std::printf("  thread 创建后 joinable = %s；工作线程 id != 主线程 id = %s\n",
              t.joinable() ? "是" : "否",
              t.get_id() != cxx14::this_thread::get_id() ? "是" : "否");
  t.join();
  std::printf("  join 后 joinable = %s，工作线程写入结果 = %d\n",
              t.joinable() ? "是" : "否", worker_result);

  // 记录工作线程 id：与主线程比较（不打印 id 数值）。
  cxx14::thread::id worker_id;
  RecordId recorder;
  recorder.out = &worker_id;
  cxx14::thread tr(recorder);
  tr.join();
  std::printf("  this_thread::get_id 记录成功，与主线程 id 不同 = %s\n",
              worker_id != cxx14::this_thread::get_id() ? "是" : "否");

  // tag 移动：C++14 的 thread(thread&&) 在 C++98 是 thread(const tag<thread>&)。
  int moved_result = 0;
  SetValue moved_work;
  moved_work.out = &moved_result;
  moved_work.value = 9;
  cxx14::thread source(moved_work);
  cxx14::thread target(cxx14::move(source));
  std::printf("  thread(cxx14::move(source))：source.joinable = %s，"
              "target.joinable = %s\n",
              source.joinable() ? "是" : "否",
              target.joinable() ? "是" : "否");
  target.join();
  std::printf("  移动后的线程 join 完成，写入 = %d\n", moved_result);

  // this_thread::yield：让出时间片（不保证任何时序）。
  cxx14::this_thread::yield();
  std::printf("  this_thread::yield() 返回；hardware_concurrency 可获取 = %s"
              "（数值随机器变化，不打印）\n",
              cxx14::thread::hardware_concurrency() > 0 ? "是" : "否（0=不可判定）");
}

// ---------------------------------------------------------------------------
// 2. mutex / recursive_mutex / lock_guard / unique_lock
//    演示什么：多线程用 mutex + lock_guard 保护普通计数（无数据竞争）；
//               recursive_mutex 递归加锁；unique_lock 的 defer_lock/adopt_lock/
//               owns_lock/unlock。
//    为什么：mutex 是最基础的互斥原语；lock_guard 是最小 RAII 包装，
//               unique_lock 支持延迟加锁/提前解锁/移交所有权。
//    边界与坑：
//      * 必须保证**所有**线程 join，否则程序可能提前退出丢掉更新；
//      * lock_guard 不提供 unlock()（作用域内一直持有）——需要提前解锁用
//        unique_lock；
//      * 递归加锁只能用 recursive_mutex（普通 mutex 递归 lock 是未定义行为）。
// ---------------------------------------------------------------------------
struct MutexWork
{
  cxx14::mutex *m;
  int *value;
  int loops;
};

void
mutex_worker(MutexWork *arg)
{
  for (int i = 0; i < arg->loops; ++i)
    {
      cxx14::lock_guard<cxx14::mutex> lock(*arg->m);
      ++*arg->value;
    }
}

void
demo_mutex()
{
  std::printf("2. mutex / recursive_mutex / lock_guard / unique_lock\n");

  // 4 线程 × 250 次受保护自增：不加锁会丢更新，加锁后结果确定。
  cxx14::mutex m;
  int shared_value = 0;
  MutexWork arg;
  arg.m = &m;
  arg.value = &shared_value;
  arg.loops = 250;
  cxx14::thread t1(mutex_worker, &arg);
  cxx14::thread t2(mutex_worker, &arg);
  cxx14::thread t3(mutex_worker, &arg);
  cxx14::thread t4(mutex_worker, &arg);
  t1.join();
  t2.join();
  t3.join();
  t4.join();
  std::printf("  4 线程 × 250 次 lock_guard 保护自增后 value = %d（期望 1000）\n",
              shared_value);

  // recursive_mutex：同一线程可重复加锁（普通 mutex 不允许）。
  cxx14::recursive_mutex rm;
  rm.lock();
  rm.lock();
  rm.unlock();
  rm.unlock();
  std::printf("  recursive_mutex 同线程加锁两次后解锁完成\n");

  // unique_lock：defer_lock / lock / unlock / adopt_lock。
  cxx14::mutex mu;
  cxx14::unique_lock<cxx14::mutex> lk(mu, cxx14::defer_lock);
  std::printf("  unique_lock(defer_lock)：初始 owns_lock = %s\n",
              lk.owns_lock() ? "是" : "否");
  lk.lock();
  std::printf("  lk.lock() 后 owns_lock = %s\n", lk.owns_lock() ? "是" : "否");
  lk.unlock();
  std::printf("  lk.unlock() 后 owns_lock = %s\n", lk.owns_lock() ? "是" : "否");

  mu.lock();
  {
    cxx14::unique_lock<cxx14::mutex> adopted(mu, cxx14::adopt_lock);
    std::printf("  unique_lock(adopt_lock) 接管已加锁的 mutex：owns_lock = %s\n",
                adopted.owns_lock() ? "是" : "否");
  } // 析构时自动 unlock
  std::printf("  adopt_lock 的 unique_lock 析构后 mutex 已解锁（未再手工 unlock）\n");

  // timed_mutex：无竞争时 try_lock_for 立即成功（有竞争时按超时语义等待）。
  cxx14::timed_mutex tm;
  bool locked = tm.try_lock_for(cxx14::chrono::milliseconds(10));
  std::printf("  timed_mutex::try_lock_for(10ms)（无竞争）= %s\n",
              locked ? "成功" : "超时");
  if (locked)
    tm.unlock();

  // 通用加锁函数：lock() 一次锁多个互斥量（内部 try_lock 退避，避免两个线程
  // 交叉加锁造成死锁）；try_lock() 多锁版本返回 -1 表示全部成功。
  cxx14::mutex mx;
  cxx14::mutex my;
  cxx14::lock(mx, my);
  std::printf("  cxx14::lock(m1, m2)：同时锁住两个 mutex（死锁避免算法）\n");
  mx.unlock();
  my.unlock();
  int try_result = cxx14::try_lock(mx, my);
  std::printf("  cxx14::try_lock(m1, m2) 返回 = %d（-1 表示全部成功）\n",
              try_result);
  mx.unlock();
  my.unlock();
}

// ---------------------------------------------------------------------------
// 3. condition_variable：用谓词 wait / notify 做信号（不靠 sleep 猜时序）
//    演示什么：生产者-消费者一次交接：
//               工作线程 wait 谓词 ready → 收到后写 value、置 processed →
//               notify；主线程置 ready、notify，然后 wait 谓词 processed。
//    为什么：condition_variable 是“等待某个状态成立”的标准手段；谓词版本
//               的 wait 能正确处理虚假唤醒（spurious wakeup）。
//    边界与坑：
//      * wait 必须持有 unique_lock<mutex>；
//      * 修改共享状态必须在持锁时进行，notify 可在解锁后调用；
//      * 绝不能用 sleep 猜“另一线程应该已完成”（本示例零 sleep 同步）。
// ---------------------------------------------------------------------------
struct CvState
{
  cxx14::mutex m;
  cxx14::condition_variable cv;
  bool ready;
  bool processed;
  int value;
  CvState() : m(), cv(), ready(false), processed(false), value(0) {}
};

struct ReadyPred
{
  CvState *state;
  bool operator()() const { return state->ready; }
};

struct ProcessedPred
{
  CvState *state;
  bool operator()() const { return state->processed; }
};

void
cv_worker(CvState *state)
{
  cxx14::unique_lock<cxx14::mutex> lock(state->m);
  ReadyPred ready;
  ready.state = state;
  state->cv.wait(lock, ready); // 等待 ready 谓词成立（自动释放/重取锁）
  state->value = 42;
  state->processed = true;
  state->cv.notify_one();
}

void
demo_condition_variable()
{
  std::printf("3. condition_variable：谓词 wait / notify 信号交接\n");
  CvState state;
  cxx14::thread worker(cv_worker, &state);

  {
    cxx14::unique_lock<cxx14::mutex> lock(state.m);
    state.ready = true;
  }
  state.cv.notify_one();

  {
    cxx14::unique_lock<cxx14::mutex> lock(state.m);
    ProcessedPred processed;
    processed.state = &state;
    state.cv.wait(lock, processed); // 主线程等待工作线程处理完成
  }
  worker.join();
  std::printf("  cv 交接完成：value = %d，processed = %s"
              "（全程无 sleep 同步）\n",
              state.value, state.processed ? "是" : "否");
}

// ---------------------------------------------------------------------------
// 4. once_flag / call_once：一次性初始化
//    演示什么：4 个线程竞争 call_once，初始化函数只执行一次；全部线程
//               在 call_once 返回后才继续（内部同步）。
//    为什么：替代“静态局部变量 + 双重检查锁”的标准设施；异常后允许重试。
//    边界：call_once 的实参按**非 const 左值引用**传递（C++98 无完美转发），
//          调用点要先准备左值变量（本例 thread 内构造局部指针变量）。
// ---------------------------------------------------------------------------
struct OnceWork
{
  cxx14::once_flag *flag;
  int *count;
  void operator()() const
  {
    int *arg = count; // call_once 的实参须为左值
    cxx14::call_once(*flag, once_init, arg);
  }
};

void
demo_call_once()
{
  std::printf("4. once_flag / call_once：一次性初始化\n");
  OnceWork work;
  work.flag = &g_once_flag;
  work.count = &g_once_count;
  cxx14::thread t1(work);
  cxx14::thread t2(work);
  cxx14::thread t3(work);
  cxx14::thread t4(work);
  t1.join();
  t2.join();
  t3.join();
  t4.join();
  std::printf("  4 线程 call_once 同一初始化函数：执行次数 = %d（期望 1）\n",
              g_once_count);
}

// ---------------------------------------------------------------------------
// 5. future 族：promise / future / shared_future / 异常传播
//    演示什么：promise 在工作线程 set_value、主线程 future.get()；
//               promise 被销毁未设值时 future.get() 抛 future_error
//               （broken_promise）；shared_future 被多个线程共享读取。
//    为什么：future 是异步结果的“一次性通道”；shared_future 可多消费者。
//    边界与坑：
//      * future 的 get() 只能调用一次（调用后 valid() 变 false）；
//      * promise/future 的移动用 cxx14::move + tag（C++98 无 T&&）；
//      * broken_promise 是标准错误码 cxx14::future_errc::broken_promise。
// ---------------------------------------------------------------------------
void
promise_setter(cxx14::promise<int> *p)
{
  p->set_value(123);
}

struct SharedFutureReader
{
  cxx14::shared_future<int> sf;
  cxx14::atomic<int> *sum;
  void operator()() const { sum->fetch_add(sf.get()); }
};

void
demo_future()
{
  std::printf("5. future：promise / future / shared_future / broken_promise\n");

  // 工作线程通过 promise 交付结果，主线程 future.get() 阻塞取回。
  cxx14::promise<int> p;
  cxx14::future<int> f = p.get_future();
  cxx14::thread producer(promise_setter, &p);
  int value = f.get();
  producer.join();
  std::printf("  promise.set_value(123) → future.get() = %d\n", value);

  // broken_promise：promise 销毁前没有 set_value，future.get() 抛异常。
  cxx14::future<int> broken;
  {
    cxx14::promise<int> p2;
    broken = p2.get_future(); // future 的拷贝/赋值按“转移状态”语义（库文档化差异）
  } // p2 销毁且未设置值
  try
    {
      (void)broken.get();
      std::printf("  broken_promise 未抛异常（不应发生）\n");
    }
  catch (const cxx14::future_error &e)
    {
      std::printf("  promise 未设值即销毁：future_error 错误码为 broken_promise "
                  "= %s\n",
                  e.code()
                          == cxx14::make_error_code(
                              cxx14::future_errc::broken_promise)
                      ? "是"
                      : "否");
    }

  // shared_future：一次结果、多个消费者（每个消费者都能 get）。
  cxx14::promise<int> sp;
  cxx14::shared_future<int> shared = sp.get_future().share();
  sp.set_value(7);
  cxx14::atomic<int> sum(0);
  SharedFutureReader reader;
  reader.sf = shared;
  reader.sum = &sum;
  cxx14::thread r1(reader);
  cxx14::thread r2(reader);
  cxx14::thread r3(reader);
  r1.join();
  r2.join();
  r3.join();
  std::printf("  3 个线程共享 shared_future(7) 求和 = %d（期望 21）\n",
              sum.load());
}

// ---------------------------------------------------------------------------
// 6. packaged_task / async：把可调用对象包装成异步任务
//    演示什么：packaged_task 在工作线程执行、主线程 get_future().get()；
//               async(launch::async) 立刻在后台执行；async(launch::deferred)
//               惰性执行（首次 get/wait 才运行），wait_for 返回 deferred 状态。
//    为什么：packaged_task 把“任务 + 结果通道”打包；async 是“启动即得
//               future”的高层接口。
//    边界与坑：
//      * future_status::deferred 只在 deferred 任务上出现；
//      * 对 deferred future 调 get() 会在**调用线程**执行函数；
//      * async 的默认策略是 async|deferred 由实现选择，示例显式指定策略。
// ---------------------------------------------------------------------------
struct Adder
{
  // packaged_task 内部用 result_of 推导任务返回类型；C++98 没有 decltype，
  // 函数对象需提供嵌套 typedef result_type（或改用函数指针）。
  typedef int result_type;
  int operator()(int a, int b) const { return a + b; }
};

struct TaskRunner
{
  cxx14::packaged_task<int(int, int)> *task;
  void operator()() const { (*task)(20, 22); }
};

void
demo_task_and_async()
{
  std::printf("6. packaged_task / async\n");

  // packaged_task：任务在独立线程执行，结果经 future 取回。
  Adder adder;
  cxx14::packaged_task<int(int, int)> task(adder);
  cxx14::future<int> task_result = task.get_future();
  TaskRunner runner;
  runner.task = &task;
  cxx14::thread task_thread(runner);
  task_thread.join();
  std::printf("  packaged_task(adder)(20,22) → future.get() = %d\n",
              task_result.get());

  // launch::async：在后台线程执行。
  cxx14::future<int> async_result =
      cxx14::async(cxx14::launch::async, add_one, 41);
  std::printf("  async(launch::async, add_one, 41).get() = %d\n",
              async_result.get());

  // launch::deferred：惰性执行——wait_for 返回 deferred 状态，get 才运行。
  cxx14::atomic<int> calls(0);
  cxx14::future<int> deferred_result =
      cxx14::async(cxx14::launch::deferred, count_and_add, &calls, 5);
  cxx14::future_status status =
      deferred_result.wait_for(cxx14::chrono::milliseconds(0));
  std::printf("  deferred 任务：wait_for(0ms) 返回 deferred = %s，"
              "尚未执行（调用计数 = %d）\n",
              status == cxx14::future_status::deferred ? "是" : "否",
              calls.load());
  std::printf("  deferred 任务首次 get() 触发执行，结果 = %d\n",
              deferred_result.get());
  std::printf("  执行后调用计数 = %d\n", calls.load());
}

int
add_one(int x)
{
  return x + 1;
}

int
count_and_add(cxx14::atomic<int> *calls, int value)
{
  calls->fetch_add(1);
  return value + 1;
}

// ---------------------------------------------------------------------------
// 7. atomic：单一 seq_cst 语义的原子操作
//    演示什么：atomic<int> 的 load/store/exchange/fetch_add/++/--/
//               compare_exchange_strong、atomic<bool>、atomic<T*> 指针算术、
//               atomic_flag、4 线程无锁自增。
//    为什么：atomic 是不用 mutex 的无数据竞争计数/标志设施。
//    边界与坑（C 类边界，代码中绝不出现）：
//      * 只有 seq_cst：没有 memory_order 类型/形参、没有 *_explicit 变体、
//        没有 atomic_thread_fence/atomic_signal_fence、没有 volatile 原子操作；
//      * 不提供泛型 atomic<T>（只提供整型/指针/bool 特化）；
//      * compare_exchange 失败时会把最新值写回 expected 实参（标准语义）。
// ---------------------------------------------------------------------------
void
demo_atomic()
{
  std::printf("7. atomic：单一 seq_cst 语义\n");
  cxx14::atomic<int> ai(0);
  // 注意：printf 实参求值顺序在 C++98 是未指定的；同一表达式里既有 load 又有
  // fetch_add 会读到不确定的顺序。示例把每个副作用拆到独立语句里，保证输出
  // 确定、且教学上"旧值/新值"分别可读。
  int initial = ai.load();
  int old_add = ai.fetch_add(5);
  int after_add = ai.load();
  std::printf("  atomic<int> 初始 = %d；fetch_add(5) 返回旧值 = %d，新值 = %d\n",
              initial, old_add, after_add);
  int previous = ai.exchange(10);
  ++ai;
  std::printf("  exchange(10) 返回旧值 = %d，++ 后 = %d\n", previous,
              ai.load());

  int expected = 11;
  bool cas_ok = ai.compare_exchange_strong(expected, 20);
  std::printf("  compare_exchange_strong(expected=11, 20) = %s，ai = %d\n",
              cas_ok ? "成功" : "失败", ai.load());

  // CAS 失败：expected 被更新为实际值（标准语义）。
  expected = 11;
  bool cas_fail = ai.compare_exchange_strong(expected, 30);
  std::printf("  再次 CAS(expected=11) 失败 = %s，expected 被更新为 = %d，"
              "ai 保持 = %d\n",
              cas_fail ? "否" : "是", expected, ai.load());

  // atomic<bool> / atomic_flag。
  cxx14::atomic<bool> flag_bool(false);
  flag_bool.store(true);
  std::printf("  atomic<bool> store/load = %s\n",
              flag_bool.load() ? "true" : "false");
  cxx14::atomic_flag flag;
  flag.clear();
  bool first = flag.test_and_set();
  bool second = flag.test_and_set();
  flag.clear();
  std::printf("  atomic_flag：test_and_set 首次 = %s，再次 = %s，clear 后复位\n",
              first ? "true" : "false", second ? "true" : "false");

  // atomic<T*>：指针的 fetch_add 按元素大小移动。
  int array[3] = {10, 20, 30};
  cxx14::atomic<int *> pointer(array);
  int *old = pointer.fetch_add(1);
  std::printf("  atomic<int*>：fetch_add(1) 前 *old = %d，之后 *pointer.load() = %d\n",
              *old, *pointer.load());

  // 4 线程无锁自增：seq_cst 保证计数准确。
  cxx14::atomic<int> counter(0);
  cxx14::thread t1(increment_atomic, &counter, 500);
  cxx14::thread t2(increment_atomic, &counter, 500);
  cxx14::thread t3(increment_atomic, &counter, 500);
  cxx14::thread t4(increment_atomic, &counter, 500);
  t1.join();
  t2.join();
  t3.join();
  t4.join();
  std::printf("  4 线程 × 500 次 fetch_add 后 = %d（期望 2000）；"
              "is_lock_free 与自由函数一致 = %s\n",
              counter.load(),
              counter.is_lock_free() == cxx14::atomic_is_lock_free(&counter)
                  ? "是"
                  : "否");
}

// ---------------------------------------------------------------------------
// 8. shared_timed_mutex / shared_lock：读写锁（C++14 <shared_mutex>）
//    演示什么：3 个读者线程可并行持共享锁；写者用独占锁排他地修改数据。
//    为什么：读多写少场景用读写锁提高并发度；shared_lock 是共享锁的 RAII
//               包装（独占侧复用 lock_guard/unique_lock）。
//    边界与坑：
//      * C++14 只有 shared_timed_mutex；C++17 的 shared_mutex（无超时版本）
//        按“C++17 及以后排除”口径**不提供**；
//      * 公平性由平台 rwlock 决定（标准不要求读者/写者优先级），示例不假设；
//      * 单线程退化平台（无线程后端）上加锁是无并发语义的诚实退化。
// ---------------------------------------------------------------------------
struct ReaderWork
{
  cxx14::shared_timed_mutex *rw;
  cxx14::atomic<int> *reads;
  int *value;
  void operator()() const
  {
    cxx14::shared_lock<cxx14::shared_timed_mutex> lock(*rw); // 共享锁
    reads->fetch_add(1);
    (void)*value; // 读者可以并发读
  }
};

void
demo_shared_mutex()
{
  std::printf("8. shared_timed_mutex / shared_lock：读者并行、写者排他\n");
  cxx14::shared_timed_mutex rw;
  cxx14::atomic<int> reads(0);
  int shared_value = 0;

  // 读者：3 个线程并行持有共享锁。
  ReaderWork reader;
  reader.rw = &rw;
  reader.reads = &reads;
  reader.value = &shared_value;
  cxx14::thread r1(reader);
  cxx14::thread r2(reader);
  cxx14::thread r3(reader);
  r1.join();
  r2.join();
  r3.join();
  std::printf("  3 个读者线程共享锁读取完成，读次数 = %d\n", reads.load());

  // 写者：主线程用独占锁修改数据（排他）。
  {
    cxx14::lock_guard<cxx14::shared_timed_mutex> lock(rw);
    shared_value = 99;
  }
  std::printf("  写者独占锁写入 shared_value = %d\n", shared_value);

  // shared_lock 的 defer_lock/owns_lock/lock/unlock 用法。
  cxx14::shared_lock<cxx14::shared_timed_mutex> sl(rw, cxx14::defer_lock);
  std::printf("  shared_lock(defer_lock)：owns_lock = %s\n",
              sl.owns_lock() ? "是" : "否");
  sl.lock();
  std::printf("  sl.lock() 后 owns_lock = %s\n", sl.owns_lock() ? "是" : "否");
  sl.unlock();
  std::printf("  shared_lock 边界：本库只提供 C++14 的 shared_timed_mutex，"
              "不提供 C++17 的 shared_mutex。\n");
}

// ---------------------------------------------------------------------------
// 9. this_thread：yield / get_id / sleep_for
//    演示什么：sleep_for 按请求时长阻塞；yield 让出时间片；get_id 区分线程。
//    边界与坑：
//      * sleep_for 依赖时钟：本库在无单调时钟平台退化为墙钟（B 类平台前提）；
//      * sleep 不保证精确时长（调度/时钟粒度），**不能**用 sleep 做线程同步；
//      * 睡眠时长取毫秒级小值，保证示例总运行时间 < 2 秒。
// ---------------------------------------------------------------------------
void
demo_this_thread()
{
  std::printf("9. this_thread：yield / get_id / sleep_for\n");
  cxx14::this_thread::yield();
  cxx14::this_thread::sleep_for(cxx14::chrono::milliseconds(1));
  std::printf("  sleep_for(1ms) 返回；get_id 与默认构造的 id 不同 = %s\n",
              cxx14::this_thread::get_id() != cxx14::thread::id() ? "是" : "否");
  std::printf("  sleep_for 只用于等待，不用于线程间同步（同步用 cv/future/join）。\n");
}

} // namespace

void
example_concurrency()
{
  demo_thread();
  demo_mutex();
  demo_condition_variable();
  demo_call_once();
  demo_future();
  demo_task_and_async();
  demo_atomic();
  demo_shared_mutex();
  demo_this_thread();
  std::printf("③ 并发套件示例结束。\n");
}
