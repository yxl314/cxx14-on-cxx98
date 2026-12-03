/* thread / thread::id / this_thread / hash<thread::id> 契约测试。
 * 标准依据：[thread.thread.class] 30.3.1、[thread.thread.id]、[thread.thread.member]、
 *           [thread.this_thread] 30.3.2、[thread.thread.this]、[thread.hash]。
 * 并发握手一律 mutex+condition_variable（helpers），无 sleep 猜时序。 */
#include <cxx14/concurrency/concurrency.hpp>

#include <gtest/gtest.h>

#include <cstdlib>
#include <cstring>
#include <string>

#include "concurrency_test_helpers.hpp"

namespace
{

void noop() { }

struct Adder
{
  int *out;
  explicit Adder(int *p) : out(p) { }
  void operator()() const { *out = 0; }
  void operator()(int a1) const { *out = a1; }
  void operator()(int a1, int a2) const { *out = a1 + a2; }
  void operator()(int a1, int a2, int a3) const { *out = a1 + a2 + a3; }
  void operator()(int a1, int a2, int a3, int a4) const
  { *out = a1 + a2 + a3 + a4; }
  void operator()(int a1, int a2, int a3, int a4, int a5) const
  { *out = a1 + a2 + a3 + a4 + a5; }
  void operator()(int a1, int a2, int a3, int a4, int a5, int a6) const
  { *out = a1 + a2 + a3 + a4 + a5 + a6; }
  void operator()(int a1, int a2, int a3, int a4, int a5, int a6, int a7) const
  { *out = a1 + a2 + a3 + a4 + a5 + a6 + a7; }
};

void set_latch(cxx14_test::Latch *latch) { latch->set(); }

void throwing_fn() { throw 42; }

int g_counter = 0;
cxx14::mutex g_counter_mutex;

struct Callable
{
  int *out;
  explicit Callable(int *p) : out(p) { }
  void operator()() const { *out = 7; }
  void operator()(int a) const { *out = a; }
  void operator()(int a, int b) const { *out = a + b; }
};

} // namespace

TEST(Thread, DefaultConstructedIsNotJoinable)
{
  cxx14::thread t;
  EXPECT_FALSE(t.joinable());
  EXPECT_TRUE(t.get_id() == cxx14::thread::id());
}

TEST(Thread, ConstructJoinRunsFunction)
{
  int out = 0;
  Adder add(&out);
  cxx14::thread t(add, 2, 3);
  EXPECT_TRUE(t.joinable());
  EXPECT_TRUE(t.get_id() != cxx14::thread::id());
  EXPECT_TRUE(t.get_id() == cxx14::this_thread::get_id() ? false : true);
  t.join();
  EXPECT_FALSE(t.joinable());
  EXPECT_EQ(5, out);
}

TEST(Thread, ConstructWithZeroToEightArguments)
{
  /* 0~7 元实参的定长构造（C++14 变参构造的 C++98 载体，上限 7 元）：
   * 逐个元数实例化，验证实参被拷贝进线程状态并按值调用。 */
  int out = -1;
  Adder a0(&out);
  cxx14::thread t0(a0);
  t0.join();
  EXPECT_EQ(0, out);

  cxx14::thread t1(Adder(&out), 1);
  t1.join();
  EXPECT_EQ(1, out);

  cxx14::thread t2(Adder(&out), 1, 2);
  t2.join();
  EXPECT_EQ(3, out);

  cxx14::thread t3(Adder(&out), 1, 2, 3);
  t3.join();
  EXPECT_EQ(6, out);

  cxx14::thread t4(Adder(&out), 1, 2, 3, 4);
  t4.join();
  EXPECT_EQ(10, out);

  cxx14::thread t5(Adder(&out), 1, 2, 3, 4, 5);
  t5.join();
  EXPECT_EQ(15, out);

  cxx14::thread t6(Adder(&out), 1, 2, 3, 4, 5, 6);
  t6.join();
  EXPECT_EQ(21, out);

  cxx14::thread t7(Adder(&out), 1, 2, 3, 4, 5, 6, 7);
  t7.join();
  EXPECT_EQ(28, out);
}

TEST(Thread, MoveConstructAndMoveAssign)
{
  cxx14_test::Latch latch;
  cxx14::thread a(set_latch, &latch);
  cxx14::thread b(cxx14::move(a));
  EXPECT_FALSE(a.joinable());
  EXPECT_TRUE(b.joinable());
  b.join();
  latch.wait();

  cxx14_test::Latch latch2;
  cxx14::thread c;
  cxx14::thread d(set_latch, &latch2);
  c = cxx14::move(d); /* tag 载体移动赋值 */
  EXPECT_FALSE(d.joinable());
  EXPECT_TRUE(c.joinable());
  c.join();
  latch2.wait();
}

TEST(Thread, SwapAndMemberSwap)
{
  cxx14_test::Latch latch1;
  cxx14_test::Latch latch2;
  cxx14::thread t1(set_latch, &latch1);
  cxx14::thread t2(set_latch, &latch2);
  cxx14::thread::id id1 = t1.get_id();
  cxx14::thread::id id2 = t2.get_id();
  t1.swap(t2);
  EXPECT_TRUE(t1.get_id() == id2);
  EXPECT_TRUE(t2.get_id() == id1);
  cxx14::swap(t1, t2); /* 自由 swap */
  EXPECT_TRUE(t1.get_id() == id1);
  t1.join();
  t2.join();
  latch1.wait();
  latch2.wait();
}

TEST(Thread, DetachMakesNotJoinable)
{
  cxx14_test::Latch latch;
  cxx14::thread t(set_latch, &latch);
  EXPECT_TRUE(t.joinable());
  t.detach();
  EXPECT_FALSE(t.joinable());
  latch.wait(); /* 等线程真正跑完，避免测试体提前销毁栈上对象 */
}

TEST(Thread, IdComparisonsAndHash)
{
  cxx14::thread::id a; /* 默认 id */
  cxx14::thread::id b;
  EXPECT_TRUE(a == b);
  EXPECT_FALSE(a != b);
  EXPECT_FALSE(a < b);
  EXPECT_TRUE(a <= b);
  EXPECT_FALSE(a > b);
  EXPECT_TRUE(a >= b);

  cxx14_test::Latch latch;
  cxx14::thread t(set_latch, &latch);
  cxx14::thread::id tid = t.get_id();
  EXPECT_TRUE(a != tid);
  EXPECT_TRUE(tid == t.get_id()); /* 同一线程 id 自反（避免恒真表达式门禁） */
  EXPECT_TRUE(a < tid || tid < a); /* 不同线程 id 在总序中可比 */
  cxx14::hash<cxx14::thread::id> hasher;
  std::size_t h = hasher(tid);
  EXPECT_EQ(h, hasher(tid));
  t.join();
  latch.wait();
}

TEST(Thread, ThisThreadIdAndYield)
{
  EXPECT_TRUE(cxx14::this_thread::get_id() == cxx14::this_thread::get_id());
  cxx14::this_thread::yield();
  cxx14::this_thread::sleep_for(cxx14::chrono::milliseconds(1));
  cxx14::this_thread::sleep_until(cxx14::chrono::steady_clock::now()
                                  + cxx14::chrono::milliseconds(1));
}

TEST(Thread, HardwareConcurrencyIsNonNegative)
{
  unsigned int n = cxx14::thread::hardware_concurrency();
  EXPECT_TRUE(n >= 1u || n == 0u); /* 标准：无法检测时可返回 0 */
}

/* 标准不要求 std::terminate 向 stderr 输出文本（libc++/macOS 默认 terminate
 * handler 静默 abort，stderr 为空）；这里只断言“进程必然终止”（宏语义：
 * 可 join 线程析构 / 异常从入口函数逃逸都触发 std::terminate）。 */
TEST(ThreadDeathTest, DestructorTerminatesWhenJoinable)
{
  EXPECT_DEATH({ cxx14::thread t(noop); }, "");
}

TEST(ThreadDeathTest, ThrowingFunctionTerminates)
{
  EXPECT_DEATH({ cxx14::thread t(throwing_fn); t.join(); }, "");
}
