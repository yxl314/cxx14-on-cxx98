// 1.0.8 B 收口（meta 组）move 模块可观察语义差分：exchange（copy 入口 / 自交换）、
// swap（类/自交换/数组）在 C++98 档 + cxx14 头与 C++14 档 + std 头下逐项比较。
// 期望：对象状态/返回值行 0 差异（`copies=` 行属交付形态边界，脚本过滤后比较）。
#ifdef REF
#include <utility>
#include <algorithm>
#include <cstddef>
namespace ns = std;
#else
#include <cxx14/move/move.hpp>
#include <cstddef>
namespace ns = cxx14;
#endif
#include <iostream>

static int g_destroyed = 0;
static int g_copies = 0;

struct CopyOnly
{
  int v;
  CopyOnly() : v(0) {}
  CopyOnly(int x) : v(x) {}
  CopyOnly(const CopyOnly& o) : v(o.v) { ++g_copies; }
  CopyOnly& operator=(const CopyOnly& o) { v = o.v; ++g_copies; return *this; }
  ~CopyOnly() {}
};

struct Res
{
  int v;
  int* p;
  Res() : v(0), p(0) {}
  Res(int x) : v(x), p(new int(x)) {}
  Res(const Res& o) : v(o.v), p(o.p ? new int(*o.p) : 0) { ++g_copies; }
  Res& operator=(const Res& o) { v = o.v; if (p) delete p; p = o.p ? new int(*o.p) : 0; ++g_copies; return *this; }
  ~Res() { if (p) { ++g_destroyed; delete p; } }
};

#ifdef REF
// std::move/std::exchange 对 CopyOnly/Res 的语义（C++14）
#endif

#define V(expr) (std::cout << (#expr) << "=" << (((expr)) ? 1 : 0) << "\n")

template <typename T>
void exchange_copy_entry(int oldv, int newv)
{
  T a(oldv), b(newv);
  T old = ns::exchange(a, b);
  V(old.v == oldv);
  V(a.v == newv);
  V(b.v == newv);
  // self-exchange
  T c(oldv);
  T old2 = ns::exchange(c, c);
  V(old2.v == oldv);
  V(c.v == oldv);
}

int main()
{
  exchange_copy_entry<CopyOnly>(7, 9);
  exchange_copy_entry<Res>(7, 9);
  {
    CopyOnly a(1), b(2);
    ns::swap(a, b);
    V(a.v == 2); V(b.v == 1);
  }
  {
    CopyOnly x(3);
    ns::swap(x, x);
    V(x.v == 3);
  }
  {
    CopyOnly arr1[2]; arr1[0].v = 1; arr1[1].v = 2;
    CopyOnly arr2[2]; arr2[0].v = 3; arr2[1].v = 4;
    ns::swap(arr1, arr2);
    V(arr1[0].v == 3); V(arr1[1].v == 4); V(arr2[0].v == 1); V(arr2[1].v == 2);
  }
  // 副本计数属交付形态边界（C++98 tag/copy 入口与 std::exchange 的转发差异），
  // 单独成行并由脚本过滤；不做语义等价断言。
  std::cout << "copy-counts destroyed=" << g_destroyed
            << " copies=" << g_copies << "\n";
  return 0;
}
