// exc_invariants.cpp —— tuple 异常注入不变量：构造/赋值/swap/tuple_cat/make_tuple/
// tie 在元素拷贝/移动/比较抛出时的活对象计数与容器可用性（无泄漏/无 double-free）。
// C++98 无 lambda：用宏 + 辅助函数展开。
#include <cstdio>
#include <cstddef>
#include <stdexcept>

#ifdef REF_SIDE
#include <tuple>
#include <utility>
namespace NS = std;
#define MOVE(x) std::move(x)
#define CXX14_TAG_CTOR 0
#else
#include <cxx14/cxx14.hpp>
namespace NS = cxx14;
#define MOVE(x) cxx14::move(x)
#define CXX14_TAG_CTOR 1
#endif

static int g_fail = 0;
static void chk(const char *__tag, bool __ok)
{
  if (!__ok) ++g_fail;
  printf("%-40s %s\n", __tag, __ok ? "OK" : "FAIL");
}

struct Throw
{
  static int live;
  static int copied;
  static int throw_at;
  int v;

  static void reset(int __throw_at)
  {
    // 注意：不清零 live（此时可能已有活对象；清零会让析构计数变负）。
    copied = 0;
    throw_at = __throw_at;
  }
  static void maybe_throw()
  {
    if (throw_at > 0 && copied + 1 == throw_at)
    {
      ++copied;
      throw std::runtime_error("copy");
    }
    ++copied;
  }

  Throw(int x = 0) : v(x) { ++live; }
  Throw(const Throw &o) : v(o.v)
  {
    maybe_throw();
    ++live;
  }
#if CXX14_TAG_CTOR
  Throw(const NS::tag<Throw> &o) : v(o.get().v)
  {
    maybe_throw();
    ++live;
  }
#else
  Throw(Throw &&o) : v(o.v)
  {
    maybe_throw();
    ++live;
  }
#endif
  Throw &operator=(const Throw &o)
  {
    maybe_throw();
    v = o.v;
    return *this;
  }
  ~Throw()
  {
    --live;
    v = -999;
  }
};
int Throw::live = 0;
int Throw::copied = 0;
int Throw::throw_at = 0;

struct CmpThrow
{
  int v;
  CmpThrow(int x = 0) : v(x) {}
};
static bool operator<(const CmpThrow &a, const CmpThrow &b)
{
  (void)a;
  (void)b;
  throw std::runtime_error("cmp");
}

#define BEGIN_TRY bool threw = false; try {
#define END_TRY } catch (const std::exception &) { threw = true; }

int main()
{
  // 1) 构造：第 k 个元素拷贝抛出（k=1..3）
  for (int k = 1; k <= 3; ++k)
  {
    Throw a(1), b(2), c(3);
    const int base = Throw::live;
    Throw::reset(k);
    {
      BEGIN_TRY
      NS::tuple<Throw, Throw, Throw> t(a, b, c);
      (void)t;
      END_TRY
      chk("ctor-throw", threw);
    }
    chk("ctor-live", Throw::live == base);
  }
  // 2) tag 移动构造抛出
  {
    Throw a(1);
    const int base = Throw::live;
    Throw::reset(1);
    {
      BEGIN_TRY
      NS::tuple<Throw> t(MOVE(a));
      (void)t;
      END_TRY
      chk("tagmove-throw", threw);
    }
    chk("tagmove-live", Throw::live == base);
  }
  // 3) 拷贝赋值抛出（第 k 个元素）
  for (int k = 1; k <= 3; ++k)
  {
    Throw a(1), b(2), c(3);
    NS::tuple<Throw, Throw, Throw> dst(a, b, c);
    NS::tuple<Throw, Throw, Throw> src(7, 8, 9);
    const int base = Throw::live;
    Throw::reset(k);
    BEGIN_TRY
    dst = src;
    END_TRY
    chk("copy-assign-throw", threw);
    chk("copy-assign-live", Throw::live == base);
  }
  // 4) swap 抛出
  {
    Throw a(1), b(2);
    NS::tuple<Throw, Throw> x(a, b), y(b, a);
    const int base = Throw::live;
    Throw::reset(1);
    BEGIN_TRY
    x.swap(y);
    END_TRY
    chk("swap-throw", threw);
    chk("swap-live", Throw::live == base);
  }
  // 5) tuple_cat 抛出
  {
    Throw a(1), b(2);
    NS::tuple<Throw> x(a), y(b);
    const int base = Throw::live;
    Throw::reset(1);
    BEGIN_TRY
    NS::tuple<Throw, Throw> z = NS::tuple_cat(x, y);
    (void)z;
    END_TRY
    chk("cat-throw", threw);
    chk("cat-live", Throw::live == base);
  }
  // 6) make_tuple 抛出
  {
    Throw a(1), b(2);
    const int base = Throw::live;
    Throw::reset(1);
    BEGIN_TRY
    NS::tuple<Throw, Throw> t = NS::make_tuple(a, b);
    (void)t;
    END_TRY
    chk("make-throw", threw);
    chk("make-live", Throw::live == base);
  }
  // 7) tie 赋值抛出（第 2 个元素）
  {
    Throw a(0), b(0);
    NS::tuple<Throw, Throw> src(5, 6);
    const int base = Throw::live;
    Throw::reset(2);
    BEGIN_TRY
    NS::tie(a, b) = src;
    END_TRY
    chk("tie-throw", threw);
    chk("tie-live", Throw::live == base);
  }
  // 8) 比较抛出：异常透传
  {
    NS::tuple<CmpThrow> a(1), b(2);
    BEGIN_TRY
    (void)(a < b);
    END_TRY
    chk("compare-throw", threw);
  }
  // 9) 转换构造抛出
  {
    Throw a(1), b(2);
    NS::tuple<Throw, Throw> src(a, b);
    const int base = Throw::live;
    Throw::reset(2);
    BEGIN_TRY
    NS::tuple<Throw, Throw> t(src);
    (void)t;
    END_TRY
    chk("convert-throw", threw);
    chk("convert-live", Throw::live == base);
  }
  printf("SUMMARY fail=%d live=%d\n", g_fail, Throw::live);
  return g_fail ? 1 : 0;
}
