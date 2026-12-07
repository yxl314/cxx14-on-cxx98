// probe_extra.cpp —— move 可观察细节补测（addressof 函数/枚举/成员指针/数组 cv）
#include <cstdio>
#include <cstddef>
#include <cstring>
#ifdef CXX14_MODE
# include <cxx14/move/move.hpp>
namespace mv = cxx14;
# define MOVE(x) mv::move(x)
#else
# include <utility>
namespace mv = std;
# define MOVE(x) std::move(x)
#endif

static int g = 0;
static void out(const char *n, long v) { ++g; std::printf("%03d %s=%ld\n", g, n, v); }

enum E { A = 3, B = 9 };
struct S { int v; };
int free_fn(int x) { return x + 1; }
int free_fn2(int x) { return x + 2; }

int main()
{
  // addressof：函数（std 也支持函数）
  out("addr.function_same", mv::addressof(free_fn) == &free_fn);
  out("addr.function_call", mv::addressof(free_fn)(1));
  out("addr.function_cmp", mv::addressof(free_fn) != mv::addressof(free_fn2));

  // move：枚举 / 成员指针 / 函数指针 / 数组 cv 形态
  {
    E e = B;
    E e2 = MOVE(e);
    out("move.enum_value", e2);
    out("move.enum_source_intact", e);
  }
  {
    int S::*pm = &S::v;
    int S::*pm2 = MOVE(pm);
    S s; s.v = 5;
    s.*pm2 = 7;
    out("move.member_ptr_works", s.v);
  }
  {
    int (*fp)(int) = MOVE(free_fn);
    out("move.function_ptr_call", fp(1));
    void (*fp2)(int) = (void (*)(int))0;
    out("move.function_ptr_null", fp2 == 0);
  }
  {
    const int ca[2] = { 1, 2 };
    const int (&ra)[2] = MOVE(ca);
    out("move.array_const_read", ra[1]);
  }

  // move / exchange 的输入输出值链
  {
    int x = 11;
    int y = mv::exchange(x, (const int &)5);
    out("exchange.int_value", y * 10 + x);
    int z = 11;
    int w = mv::exchange(z, z);
    out("exchange.int_self", w * 10 + z);
  }

  out("done", 1);
  return 0;
}
