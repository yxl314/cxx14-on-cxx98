// 第三轮 Wave-3 B 类修复：补 3 组「round2 存活变异」测试缺口。
//
// 覆盖的存活变异（probe/round2/mutation/summary.json）：
//   1) future.hpp:592/614/621 `_M_initialized` 布尔翻转 —— 共享状态中存储值的
//      析构依赖该标志；翻转后析构次数错误（漏调/多调）。
//   2) mutex.hpp:252 `__rel <= __rel.zero()` 关系翻转 —— 零/负相对超时必须在
//      一次 try_lock 后立即返回（不阻塞、不睡）。
//   3) thread.hpp:208/367/371/375 比较翻转 —— 相等 thread::id 的
//      <,<=,>,>= 必须满足全序（自反/反对称/传递的可观察特例）。
//
// 说明：本 TU 只依赖公开头；不引入实现细节（不 include detail/）。
#include <gtest/gtest.h>
#include <cxx14/concurrency/concurrency.hpp>

#include <cstdio>

namespace
{

// ---- 1) future 存储值析构计数 -------------------------------------------
struct dtor_tracked
{
  static int s_live;   // 存活实例数（构造 +1 / 析构 -1；拷贝次数无关）
  int _M_value;

  dtor_tracked() : _M_value(0) { ++s_live; }
  explicit dtor_tracked(int __v) : _M_value(__v) { ++s_live; }
  dtor_tracked(const dtor_tracked &__o) : _M_value(__o._M_value) { ++s_live; }
  ~dtor_tracked() { --s_live; }
};

int dtor_tracked::s_live = 0;

// 线程 id 采集器（必须文件作用域：C++98 不允许局部类作模板实参）
struct id_holder
{
  cxx14::thread::id *_M_out;
  void operator()() { *_M_out = cxx14::this_thread::get_id(); }
};

} // namespace

// `_M_initialized` 翻转变异下：_M_set 不置位 → 共享状态析构时存储副本不析构，
// 计数为 1（临时量）而非 2；或 ctor 置位为 true → 未构造即析构（UB/多调）。
TEST(MutationGap, future_result_stored_value_destructed_once)
{
  // 判据：共享状态析构必须**恰好**销毁其存储值（_M_initialized 语义）。
  // 用「存活实例数」而不是「析构次数」，与实现内部拷贝次数无关：
  //   * _M_set 不置位（变异 false）→ 存储值析构被跳过 → 离开作用域后 s_live>0；
  //   * 构造器置位（变异 true）→ 对未构造存储调析构 → s_live<0。
  dtor_tracked::s_live = 0;
  {
    cxx14::promise<dtor_tracked> __p;
    cxx14::future<dtor_tracked> __f = __p.get_future();
    __p.set_value(dtor_tracked(7));
    EXPECT_EQ(__f.get()._M_value, 7);
  }
  EXPECT_EQ(dtor_tracked::s_live, 0)
      << "共享状态必须析构存储值（_M_initialized 语义）";
  // set_value(tag) 路径（move_if_noexcept）：同样必须析构存储值一次。
  dtor_tracked::s_live = 0;
  {
    cxx14::promise<dtor_tracked> __p;
    cxx14::future<dtor_tracked> __f = __p.get_future();
    dtor_tracked __v(9);
    __p.set_value(cxx14::move(__v));
    EXPECT_EQ(__f.get()._M_value, 9);
  }
  EXPECT_EQ(dtor_tracked::s_live, 0)
      << "set_value(tag) 路径必须析构存储值（_M_initialized 语义）";
  // broken promise（未 set）时存储从未构造，不得析构。
  dtor_tracked::s_live = 0;
  {
    cxx14::future<dtor_tracked> __f;
    {
      cxx14::promise<dtor_tracked> __p;
      cxx14::future<dtor_tracked> __tmp = __p.get_future();
      __f = cxx14::move(__tmp);
    }
    EXPECT_THROW((void)__f.get(), cxx14::future_error);
  }
  EXPECT_EQ(dtor_tracked::s_live, 0)
      << "未 set 的共享状态不得析构未构造的存储值";
}

// ---- 2) mutex 零/负相对超时 ---------------------------------------------
TEST(MutationGap, mutex_try_lock_for_zero_and_negative)
{
  cxx14::timed_mutex __m;

  // 空闲：零/负超时也必须成功（一次 try_lock）
  EXPECT_TRUE(__m.try_lock_for(cxx14::chrono::nanoseconds(0)));
  __m.unlock();
  EXPECT_TRUE(__m.try_lock_for(cxx14::chrono::milliseconds(-5)));
  __m.unlock();
  EXPECT_TRUE(__m.try_lock_until(cxx14::chrono::steady_clock::now()));
  __m.unlock();
  EXPECT_TRUE(__m.try_lock_until(cxx14::chrono::steady_clock::now() -
                                 cxx14::chrono::seconds(1)));
  __m.unlock();

  // 被占用：零/负相对超时必须立即返回 false（只 try_lock 一次）。
  // `<=`→`<` 变异会让零相对量进入 timedlock（等到 now+0 的截止时间），
  // 负相对量则变成过去截止时间；正常路径两者都应远快于正超时。
  __m.lock();
  cxx14::chrono::steady_clock::time_point __t0 = cxx14::chrono::steady_clock::now();
  bool __got_zero = __m.try_lock_for(cxx14::chrono::nanoseconds(0));
  bool __got_neg  = __m.try_lock_for(cxx14::chrono::milliseconds(-50));
  bool __got_until = __m.try_lock_until(cxx14::chrono::steady_clock::now());
  cxx14::chrono::nanoseconds __el =
      cxx14::chrono::duration_cast<cxx14::chrono::nanoseconds>(
          cxx14::chrono::steady_clock::now() - __t0);
  __m.unlock();
  EXPECT_FALSE(__got_zero);
  EXPECT_FALSE(__got_neg);
  EXPECT_FALSE(__got_until);
  // 允许调度抖动，但必须远小于任何真实等待（1s 量级）。
  EXPECT_LT(__el.count(), 500000000L)
      << "零/负相对超时不得阻塞等待（应只 try_lock 一次）";
}

// ---- 3) thread::id 相等与全序 -------------------------------------------
TEST(MutationGap, thread_id_equal_ordering)
{
  const cxx14::thread::id __a;
  const cxx14::thread::id __b;                  // 两个默认 id（相等）
  const cxx14::thread::id __a_copy(__a);        // 拷贝也相等

  EXPECT_TRUE(__a == __b);
  EXPECT_TRUE(__a == __a_copy);
  EXPECT_FALSE(__a != __b);

  // 相等 id 的全序特例：<= 与 >= 为真，< 与 > 为假。
  EXPECT_FALSE(__a < __b);
  EXPECT_TRUE(__a <= __b);
  EXPECT_FALSE(__a > __b);
  EXPECT_TRUE(__a >= __b);

  // 不同线程的 id 必须可比较且全序（不相等）。
  cxx14::thread::id __id1;
  cxx14::thread::id __id2;
  id_holder __h1; __h1._M_out = &__id1;
  id_holder __h2; __h2._M_out = &__id2;
  cxx14::thread __t1(__h1);
  cxx14::thread __t2(__h2);
  __t1.join();
  __t2.join();
  EXPECT_TRUE(__id1 != __id2);
  const bool __lt = __id1 < __id2;
  const bool __gt = __id2 < __id1;
  EXPECT_TRUE(__lt != __gt) << "不同线程 id 必须满足严格弱序";
  EXPECT_TRUE((__id1 <= __id2) == (__lt || __id1 == __id2));
  EXPECT_TRUE((__id1 >= __id2) == (__gt || __id1 == __id2));
}
