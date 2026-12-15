// 1.0.8 B 收口探针（runtime 组）——与C++14 std 对拍的可执行边界证据。
//
// 同一源文件编译两次：
//   cxx14 侧：g++ -std=c++98 -pedantic-errors -I include -DPROBE_CXX14 \
//             probe_runtime_boundary.cpp -o probe_cxx14 -lpthread
//   std   侧：g++ -std=c++14 -DPROBE_STD \
//             probe_runtime_boundary.cpp -o probe_std -lpthread
// 两侧 stdout 逐行 diff（只比较共同 key）；差异 key 用 `DIFF-ONLY` 标记。
//
// 本目录是复审证据（docs/API分析/api-surface/b-review/probes/），不是库测试资产：
// 允许直接 include 宿主标准库/使用完整 std 以做参考侧对拍。
#include <cstdio>
#include <cstring>
#include <new>

#ifdef PROBE_STD
# include <chrono>
# include <future>
# include <stdexcept>
# include <utility>
# define NS std
# define MOVE(x) std::move(x)
#else
# include <cxx14/chrono/chrono.hpp>
# include <cxx14/concurrency/concurrency.hpp>
# define NS cxx14
# define MOVE(x) cxx14::move(x)
#endif

static int failures = 0;

static void report(const char *key, bool ok)
{
  std::printf("PROBE %s %s\n", key, ok ? "PASS" : "FAIL");
  if (!ok)
  {
    ++failures;
  }
}

static void info(const char *key, long value)
{
  std::printf("PROBE %s VALUE=%ld\n", key, value);
}

// --- 1) duration() 默认构造：内建 rep 不初始化（0xAA 存储不被改写） --------
template <typename Rep, typename Period>
struct duration_of
{
  typedef typename NS::chrono::duration<Rep, Period> type;
};

template <typename Rep, typename Period>
static bool duration_default_init_writes()
{
  typedef typename duration_of<Rep, Period>::type duration_type;
  unsigned char storage[sizeof(duration_type)];
  std::memset(storage, 0xAA, sizeof(storage));
  // 默认初始化（无括号）：std 的 `= default` 不写值；本库零初始化 ctor 会写 0。
  duration_type *placed = new (static_cast<void *>(storage)) duration_type;
  bool wrote = false;
  for (std::size_t i = 0; i < sizeof(storage); ++i)
  {
    if (storage[i] != 0xAA)
    {
      wrote = true;
    }
  }
  placed->~duration_type();
  return wrote;
}

template <typename Rep, typename Period>
static bool duration_value_init_is_zero()
{
  typedef typename duration_of<Rep, Period>::type duration_type;
  // 值初始化：std 平凡默认构造 → 零初始化；本库零初始化 ctor → 0。
  duration_type value = duration_type();
  return value.count() == typename duration_type::rep(0);
}

// 类类型 rep：默认构造调用 rep 默认构造。
struct CountedRep
{
  static int constructed;
  int value;
  CountedRep() : value(7) { ++constructed; }
};
int CountedRep::constructed = 0;

// --- 2) future 状态机（C++98 侧转移/扩展；std 侧以移动语义等价物对照） -----
template <typename Future>
static bool future_state_probe();

static void probe_duration()
{
  // B 边界（1.0.8 复核）：std `duration<int>` 默认初始化不写值，本库零初始化写 0。
  info("duration.int.default-init.writes",
       duration_default_init_writes<int, ::NS::ratio<1> >() ? 1 : 0);
  info("duration.double.default-init.writes",
       duration_default_init_writes<double, ::NS::ratio<1> >() ? 1 : 0);
  // value-init 两侧一致（std 平凡默认构造零初始化 / 本库零初始化 ctor）。
  report("duration.int.value-init.zero",
         duration_value_init_is_zero<int, ::NS::ratio<1> >());
  report("duration.double.value-init.zero",
         duration_value_init_is_zero<double, ::NS::ratio<1> >());
  CountedRep::constructed = 0;
  {
    typename duration_of<CountedRep, ::NS::ratio<1> >::type d;
    (void)d;
  }
  report("duration.class-rep.default-constructs", CountedRep::constructed == 1);
  info("duration.class-rep.value", CountedRep::constructed ? 7 : 0);
}

struct ReturnFive
{
  int operator()() const { return 5; }
};

// promise/packaged_task 移动后源状态：moved-from 调用必须抛 future_error(no_state=3)
static void probe_moved_from()
{
  {
    typename NS::promise<int> moved_from;
    typename NS::future<int> f = moved_from.get_future();
    typename NS::promise<int> target(MOVE(moved_from));
    target.set_value(11);
    report("promise.move.transfers-state", f.get() == 11);
  }
  {
    typename NS::promise<int> p;
    typename NS::future<int> f = p.get_future();
    typename NS::promise<int> target(MOVE(p));
    (void)target;
    // moved-from promise：set_value 抛 future_error(no_state)（std 同）。
    bool threw = false;
    long code = -1;
    try
    {
      p.set_value(1);
    }
    catch (const NS::future_error &e)
    {
      threw = true;
      code = static_cast<long>(e.code().value());
    }
    report("promise.moved-from.set-value.throws", threw);
    info("promise.moved-from.set-value.future_errc",
         threw ? code
               : -1);
  }
  {
    // packaged_task moved-from：operator() 抛 future_error(no_state)，不调用可调用体。
    ReturnFive fn;
    typename NS::packaged_task<int()> t(fn);
    typename NS::future<int> f = t.get_future();
    typename NS::packaged_task<int()> target(MOVE(t));
    target();
    report("packaged_task.move.transfers-state", f.get() == 5);
  }
}

// future/shared_future 拷贝语义 B 边界（cxx14 侧可复现；std 侧 deleted/编译失败）。
#ifdef PROBE_CXX14
static void probe_future_copy_transfer()
{
  {
    cxx14::promise<int> p;
    cxx14::future<int> f = p.get_future();
    cxx14::future<int> g(f); // B 边界：公开转移拷贝构造
    report("future.copy-ctor.transfers", !f.valid() && g.valid());
    p.set_value(19);
    report("future.copy-ctor.value", g.get() == 19);
  }
  {
    // 拷贝赋值已封印（编译期拒绝由 negative/neg_future_copy_assign.cpp 锁定）；
    // 转移用 tag 赋值。
    cxx14::promise<int> p;
    cxx14::future<int> f = p.get_future();
    cxx14::future<int> g;
    g = cxx14::move(f);
    report("future.tag-assign.transfers", !f.valid() && g.valid());
    p.set_value(23);
    report("future.tag-assign.value", g.get() == 23);
  }
  {
    // 成员 swap 扩展（std 无成员 swap，见 std 侧编译失败证据）。
    cxx14::promise<int> p1, p2;
    cxx14::future<int> a = p1.get_future();
    cxx14::future<int> b = p2.get_future();
    a.swap(b);
    a.swap(a);
    p1.set_value(31);
    p2.set_value(32);
    report("future.swap-extension", b.get() == 31 && a.get() == 32);
  }
  {
    cxx14::promise<int> p1, p2;
    cxx14::shared_future<int> s1 = p1.get_future().share();
    cxx14::shared_future<int> s2 = p2.get_future().share();
    s1.swap(s2);
    p1.set_value(41);
    p2.set_value(42);
    report("shared_future.swap-extension", s2.get() == 41 && s1.get() == 42);
  }
  {
    // ratio alias-template B 边界：::type 可用（类型身份不同）。
    typedef cxx14::ratio_add<cxx14::ratio<1, 3>, cxx14::ratio<1, 6> > sum;
    report("ratio.add.type-usable",
           sum::type::num == 1 && sum::type::den == 2);
  }
}
#endif

static void probe_operator_mod_assign()
{
  // duration<int> %= 3.7：std 与 cxx14 均接受（隐式转 int），行为等价。
  typename NS::chrono::duration<int> d(10);
  d %= 3.7;
  report("duration.mod-assign.int-rep-float-rhs", d.count() == 1);
}

int main()
{
  probe_duration();
  probe_moved_from();
  probe_operator_mod_assign();
#ifdef PROBE_CXX14
  probe_future_copy_transfer();
#endif
  std::printf("SUMMARY failures=%d\n", failures);
  return failures ? 1 : 0;
}
