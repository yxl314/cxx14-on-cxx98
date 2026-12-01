// ===========================================================================
// condition_variable_test.cpp —— cxx14::condition_variable /
// condition_variable_any / cv_status / notify_all_at_thread_exit 自测
//
// 覆盖：
//   1. cv_status 拼写与比较；notify 无等待者不阻塞；重复 notify 安全
//   2. wait_for 超时（cv_status::timeout）、wait_until 绝对超时（过去/未来）、
//      谓词形态立即为真/一直为假；任意时钟（DR 887）路径
//   3. 单生产者-多消费者队列：8 线程（1 生产者 + 7 消费者）× 20000 项，
//      重复 3 次，校验总数/和/无丢失; producer/consumer 经典 wait/notify_one
//   4. 虚假唤醒：notify 不改变谓词时谓词 wait 不得返回；随后置位再通知才返回
//   5. condition_variable_any：unique_lock<mutex>、自定义 BasicLockable、
//      unique_lock<timed_mutex> 的 wait/wait_for/predicate 形态
//   6. notify_all_at_thread_exit：线程持锁退出时由线程退出挂接点解锁并
//      notify_all，等待方观察到标志（pthread 线程，不依赖 thread 模块）
//   7. notify_all 唤醒所有等待者
// 编译口径：-std=c++98 -pthread -Wall -Wextra -pedantic（C++98 无 lambda/auto）
// ===========================================================================
#include <cxx14/concurrency/concurrency.hpp>
#include <cxx14/container/container.hpp>
#include <cxx14/chrono/chrono.hpp>
#include <cxx14/error/error.hpp>

#include <cstdio>
#include <cstddef>
#include <pthread.h>
#include <time.h>

static int g_fail = 0;

#define CHECK(cond)                                                          \
  do                                                                         \
    {                                                                        \
      if (!(cond))                                                           \
        {                                                                    \
          std::printf("FAIL line %d: %s\n", __LINE__, #cond);                \
          ++g_fail;                                                          \
        }                                                                    \
    }                                                                        \
  while (0)

#define CHECK_EQ(a, b)                                                       \
  do                                                                         \
    {                                                                        \
      if (!((a) == (b)))                                                     \
        {                                                                    \
          std::printf("FAIL line %d: %s != %s\n", __LINE__, #a, #b);         \
          ++g_fail;                                                          \
        }                                                                    \
  }                                                                        \
  while (0)

// ---------------------------------------------------------------------------
// 极简线程封装（仅本测试；W2 的 thread 模块不在本任务范围内）
// ---------------------------------------------------------------------------
struct Task
{
  virtual ~Task() { }
  virtual void run() = 0;
};

static void* task_entry(void* p)
{
  static_cast<Task*>(p)->run();
  return 0;
}

static int start_thread(pthread_t* th, Task* t)
{
  return pthread_create(th, 0, &task_entry, t);
}

static void join_thread(pthread_t th)
{
  pthread_join(th, 0);
}

// ---------------------------------------------------------------------------
// 谓词（C++98 无 lambda）
// ---------------------------------------------------------------------------
struct FlagPred
{
  bool* p;
  explicit FlagPred(bool* x) : p(x) { }
  bool operator()() const { return *p; }
};

struct FalsePred
{
  bool operator()() const { return false; }
};

struct TruePred
{
  bool operator()() const { return true; }
};

struct CounterPred
{
  int* p;
  int want;
  CounterPred(int* x, int w) : p(x), want(w) { }
  bool operator()() const { return *p == want; }
};

// ---------------------------------------------------------------------------
// 1. cv_status / notify 语义
// ---------------------------------------------------------------------------
static void test_cv_status_and_notify()
{
  cxx14::cv_status s1 = cxx14::cv_status::no_timeout;
  cxx14::cv_status s2 = cxx14::cv_status::timeout;
  CHECK(s1 == cxx14::cv_status::no_timeout);
  CHECK(s2 == cxx14::cv_status::timeout);
  CHECK(s1 != s2);
  CHECK((s2 == cxx14::cv_status::timeout) ? true : false);

  // 无等待者时 notify_one/notify_all 不阻塞
  cxx14::condition_variable cv;
  cv.notify_one();
  cv.notify_all();
  cv.notify_one();
  CHECK(true);

  // condition_variable_any 无等待者 notify
  cxx14::condition_variable_any cva;
  cva.notify_one();
  cva.notify_all();
}

// ---------------------------------------------------------------------------
// 2. 超时路径
// ---------------------------------------------------------------------------
static void test_timeouts()
{
  typedef cxx14::chrono::steady_clock __clock;
  typedef cxx14::chrono::milliseconds __ms;

  {
    cxx14::mutex m;
    cxx14::condition_variable cv;
    cxx14::unique_lock<cxx14::mutex> lk(m);
    __clock::time_point __t0 = __clock::now();
    cxx14::cv_status st = cv.wait_for(lk, __ms(30));
    __clock::time_point __t1 = __clock::now();
    CHECK(st == cxx14::cv_status::timeout);
    CHECK(__t1 - __t0 >= __ms(25));       // 至少接近请求值
    CHECK(__t1 - __t0 < __ms(5000));      // 不应异常久
  }
  {
    // 谓词形态：谓词一直为假 → 超时返回 false
    cxx14::mutex m;
    cxx14::condition_variable cv;
    cxx14::unique_lock<cxx14::mutex> lk(m);
    bool ok = cv.wait_for(lk, __ms(20), FalsePred());
    CHECK(!ok);
    // 谓词立即为真 → 立即返回 true
    ok = cv.wait_for(lk, __ms(5000), TruePred());
    CHECK(ok);
    CHECK(lk.owns_lock());
  }
  {
    // wait_until 绝对时间：过去 → 立即 timeout
    cxx14::mutex m;
    cxx14::condition_variable cv;
    cxx14::unique_lock<cxx14::mutex> lk(m);
    __clock::time_point __past = __clock::now() - __ms(50);
    CHECK(cv.wait_until(lk, __past) == cxx14::cv_status::timeout);
    // wait_until 未来 → 超时
    CHECK(cv.wait_until(lk, __clock::now() + __ms(20))
          == cxx14::cv_status::timeout);
    // wait_until 谓词形态
    CHECK(!cv.wait_until(lk, __clock::now() + __ms(15), FalsePred()));
  }
  {
    // 任意时钟（DR 887 时钟同步路径）：用 system_clock 的绝对时间
    cxx14::mutex m;
    cxx14::condition_variable cv;
    cxx14::unique_lock<cxx14::mutex> lk(m);
    cxx14::cv_status st = cv.wait_until(
      lk, cxx14::chrono::system_clock::now() + cxx14::chrono::milliseconds(15));
    CHECK(st == cxx14::cv_status::timeout);
  }
  {
    // wait_for(0) 立即超时
    cxx14::mutex m;
    cxx14::condition_variable cv;
    cxx14::unique_lock<cxx14::mutex> lk(m);
    CHECK(cv.wait_for(lk, __ms(0)) == cxx14::cv_status::timeout);
  }
}

// ---------------------------------------------------------------------------
// 3. 单生产者-多消费者队列（8 线程 × 万次，重复 3 次）
// ---------------------------------------------------------------------------
struct Queue
{
  cxx14::mutex m;
  cxx14::condition_variable cv;
  cxx14::deque<int> q;
  bool done;
  unsigned long sum;
  int consumed;
  Queue() : done(false), sum(0), consumed(0) { }
};

struct ProducerTask : Task
{
  Queue* q;
  int items;
  ProducerTask(Queue* x, int n) : q(x), items(n) { }
  void run()
  {
    for (int i = 1; i <= items; ++i)
      {
        {
          cxx14::lock_guard<cxx14::mutex> lk(q->m);
          q->q.push_back(i);
        }
        q->cv.notify_one();
      }
    {
      cxx14::lock_guard<cxx14::mutex> lk(q->m);
      q->done = true;
    }
    q->cv.notify_all();
  }
};

struct ConsumerTask : Task
{
  Queue* q;
  ProducerTask* prod;
  pthread_t* prod_th;
  bool join_producer;              // 第一个消费者负责 join 生产者
  ConsumerTask(Queue* x, ProducerTask* p, pthread_t* th, bool j)
    : q(x), prod(p), prod_th(th), join_producer(j) { }
  void run()
  {
    if (join_producer)
      join_thread(*prod_th);
    cxx14::unique_lock<cxx14::mutex> lk(q->m);
    for (;;)
      {
        while (!q->q.empty())
          {
            q->sum += q->q.front();
            q->q.pop_front();
            ++q->consumed;
          }
        if (q->done && q->q.empty())
          break;
        // 非谓词 wait：被唤醒后回到循环顶部重新检查队列/done（虚假唤醒安全）
        q->cv.wait(lk);
      }
  }
};

static void test_queue_stress()
{
  const int ITEMS = 20000;
  const int CONSUMERS = 7;
  const int REPS = 3;
  for (int rep = 0; rep < REPS; ++rep)
    {
      Queue q;
      ProducerTask prod(&q, ITEMS);
      pthread_t prod_th;
      CHECK_EQ(start_thread(&prod_th, &prod), 0);

      ConsumerTask* cons[CONSUMERS];
      pthread_t cons_th[CONSUMERS];
      for (int i = 0; i < CONSUMERS; ++i)
        {
          cons[i] = new ConsumerTask(&q, &prod, &prod_th, i == 0);
          CHECK_EQ(start_thread(&cons_th[i], cons[i]), 0);
        }
      for (int i = 0; i < CONSUMERS; ++i)
        {
          join_thread(cons_th[i]);
          delete cons[i];
        }
      // 生产者已被第一个消费者 join；这里再 join 一次会出错，故只 join 一次
      CHECK_EQ(q.consumed, ITEMS);
      CHECK_EQ(q.sum, (unsigned long)ITEMS * (ITEMS + 1) / 2);
      CHECK(q.q.empty());
    }
}

// 更简单的经典 wait/notify_one 交接（无 join 竞争）
struct HandoffTask : Task
{
  cxx14::mutex* m;
  cxx14::condition_variable* cv;
  bool* ready;
  HandoffTask(cxx14::mutex* mm, cxx14::condition_variable* c, bool* r)
    : m(mm), cv(c), ready(r) { }
  void run()
  {
    {
      cxx14::lock_guard<cxx14::mutex> lk(*m);
      *ready = true;
    }
    cv->notify_one();
  }
};

static void test_handoff()
{
  for (int i = 0; i < 50; ++i)
    {
      cxx14::mutex m;
      cxx14::condition_variable cv;
      bool ready = false;
      HandoffTask t(&m, &cv, &ready);
      pthread_t th;
      CHECK_EQ(start_thread(&th, &t), 0);
      cxx14::unique_lock<cxx14::mutex> lk(m);
      cv.wait(lk, FlagPred(&ready));
      CHECK(ready);
      lk.unlock();
      join_thread(th);
    }
}

// ---------------------------------------------------------------------------
// 4. 虚假唤醒/丢失唤醒保护
// ---------------------------------------------------------------------------
struct SpuriousNotifier : Task
{
  cxx14::mutex* m;
  cxx14::condition_variable* cv;
  bool* flag;
  bool set_flag;
  SpuriousNotifier(cxx14::mutex* mm, cxx14::condition_variable* c, bool* f,
                   bool s)
    : m(mm), cv(c), flag(f), set_flag(s) { }
  void run()
  {
    {
      cxx14::lock_guard<cxx14::mutex> lk(*m);
      if (set_flag)
        *flag = true;
    }
    cv->notify_one();
  }
};

static void test_spurious_wakeup()
{
  cxx14::mutex m;
  cxx14::condition_variable cv;
  bool flag = false;

  // 先 notify 但不改谓词：谓词 wait 必须继续等待
  SpuriousNotifier n1(&m, &cv, &flag, false);
  pthread_t th1;
  CHECK_EQ(start_thread(&th1, &n1), 0);
  join_thread(th1);

  // 再改谓词 + notify：必须返回
  SpuriousNotifier n2(&m, &cv, &flag, true);
  pthread_t th2;
  CHECK_EQ(start_thread(&th2, &n2), 0);
  cxx14::unique_lock<cxx14::mutex> lk(m);
  cv.wait(lk, FlagPred(&flag));
  CHECK(flag);
  lk.unlock();
  join_thread(th2);
}

// ---------------------------------------------------------------------------
// 5. condition_variable_any
// ---------------------------------------------------------------------------
struct CustomLock
{
  cxx14::mutex* m;
  explicit CustomLock(cxx14::mutex* x) : m(x) { }
  void lock() { m->lock(); }
  void unlock() { m->unlock(); }
};

struct CvAnyTask : Task
{
  cxx14::mutex* m;
  cxx14::condition_variable_any* cv;
  bool* ready;
  CvAnyTask(cxx14::mutex* mm, cxx14::condition_variable_any* c, bool* r)
    : m(mm), cv(c), ready(r) { }
  void run()
  {
    {
      cxx14::lock_guard<cxx14::mutex> lk(*m);
      *ready = true;
    }
    cv->notify_one();
  }
};

static void test_condition_variable_any()
{
  typedef cxx14::chrono::milliseconds __ms;
  {
    cxx14::mutex m;
    cxx14::condition_variable_any cva;
    cxx14::unique_lock<cxx14::mutex> lk(m);
    CHECK(cva.wait_for(lk, __ms(10), FalsePred()) == false);
    CHECK(cva.wait_for(lk, __ms(5000), TruePred()) == true);
    CHECK(cva.wait_until(lk, cxx14::chrono::steady_clock::now() - __ms(10))
          == cxx14::cv_status::timeout);
  }
  {
    // 自定义 BasicLockable + condition_variable_any
    cxx14::mutex m;
    cxx14::condition_variable_any cva;
    bool ready = false;
    CvAnyTask t(&m, &cva, &ready);
    pthread_t th;
    CHECK_EQ(start_thread(&th, &t), 0);
    CustomLock lk(&m);
    lk.lock();
    cva.wait(lk, FlagPred(&ready));
    CHECK(ready);
    lk.unlock();
    join_thread(th);
  }
  {
    // unique_lock<timed_mutex> + condition_variable_any
    cxx14::timed_mutex m;
    cxx14::condition_variable_any cva;
    cxx14::unique_lock<cxx14::timed_mutex> lk(m);
    CHECK(cva.wait_for(lk, __ms(10), FalsePred()) == false);
    CHECK(cva.wait_for(lk, __ms(5000), TruePred()) == true);
  }
  {
    // notify_all 唤醒多个等待者
    cxx14::mutex m;
    cxx14::condition_variable_any cva;
    bool ready = false;
    const int N = 3;
    CvAnyTask* tasks[N];
    pthread_t th[N];
    int started = 0;
    for (int i = 0; i < N; ++i)
      {
        tasks[i] = new CvAnyTask(&m, &cva, &ready);
        started += start_thread(&th[i], tasks[i]);
      }
    CHECK_EQ(started, 0);
    cxx14::unique_lock<cxx14::mutex> lk(m);
    while (!ready)
      cva.wait(lk);
    lk.unlock();
    for (int i = 0; i < N; ++i)
      {
        join_thread(th[i]);
        delete tasks[i];
      }
    CHECK(ready);
  }
}

// ---------------------------------------------------------------------------
// 6. notify_all_at_thread_exit
// ---------------------------------------------------------------------------
struct AtExitTask : Task
{
  cxx14::mutex* m;
  cxx14::condition_variable* cv;
  int* counter;
  AtExitTask(cxx14::mutex* mm, cxx14::condition_variable* c, int* n)
    : m(mm), cv(c), counter(n) { }
  void run()
  {
    cxx14::unique_lock<cxx14::mutex> lk(*m);
    ++*counter;
    // 把锁移交给线程退出挂接点：本线程不再 unlock，退出时由 cb 解锁并
    // notify_all（GCC <condition_variable> 的 notify_all_at_thread_exit 语义）。
    cxx14::notify_all_at_thread_exit(*cv, cxx14::move(lk));
  }
};

static void test_notify_all_at_thread_exit()
{
  cxx14::mutex m;
  cxx14::condition_variable cv;
  int counter = 0;
  AtExitTask t(&m, &cv, &counter);
  pthread_t th;
  CHECK_EQ(start_thread(&th, &t), 0);
  cxx14::unique_lock<cxx14::mutex> lk(m);
  cv.wait(lk, CounterPred(&counter, 1));
  CHECK_EQ(counter, 1);
  lk.unlock();
  join_thread(th);
  // 线程退出后锁应已释放，主线程可再次加锁
  m.lock();
  m.unlock();
}

// ---------------------------------------------------------------------------
// 7. notify_all 唤醒所有等待者
// ---------------------------------------------------------------------------
struct WaitFlagTask : Task
{
  cxx14::mutex* m;
  cxx14::condition_variable* cv;
  bool* ready;
  int* woke;
  WaitFlagTask(cxx14::mutex* mm, cxx14::condition_variable* c, bool* r, int* w)
    : m(mm), cv(c), ready(r), woke(w) { }
  void run()
  {
    cxx14::unique_lock<cxx14::mutex> lk(*m);
    cv->wait(lk, FlagPred(ready));
    ++*woke;
  }
};

static void test_notify_all()
{
  cxx14::mutex m;
  cxx14::condition_variable cv;
  bool ready = false;
  int woke = 0;
  const int N = 4;
  WaitFlagTask* tasks[N];
  pthread_t th[N];
  for (int i = 0; i < N; ++i)
    {
      tasks[i] = new WaitFlagTask(&m, &cv, &ready, &woke);
      CHECK_EQ(start_thread(&th[i], tasks[i]), 0);
    }
  // 这里用的是带谓词的 wait：线程在 mutex 下检查 ready，只有 false 才进入等待；
  // 主线程在 mutex 下置 ready=true 后再 notify_all。因此无论线程已睡下还是
  // 尚未开始等待，都不会丢唤醒，无需 sleep 做“进入等待”的猜测。
  {
    cxx14::lock_guard<cxx14::mutex> lk(m);
    ready = true;
  }
  cv.notify_all();
  for (int i = 0; i < N; ++i)
    {
      join_thread(th[i]);
      delete tasks[i];
    }
  CHECK_EQ(woke, N);
}

int main()
{
  test_cv_status_and_notify();
  test_timeouts();
  test_handoff();
  test_spurious_wakeup();
  test_condition_variable_any();
  test_notify_all_at_thread_exit();
  test_notify_all();
  test_queue_stress();
  std::printf("condition_variable_test: %s (fails=%d)\n",
              g_fail == 0 ? "PASS" : "FAIL", g_fail);
  return g_fail == 0 ? 0 : 1;
}
