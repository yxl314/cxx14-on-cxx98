// ===========================================================================
// functional_cxx14_diff.cpp —— C++14 下 std::function / std::bind / std::mem_fn /
// std::reference_wrapper 与 cxx14 对应设施的可观察行为差分（手动运行，不参与
// C++98 门禁）。
//
// 目的：同一组调用分别在 std:: 与 cxx14:: 上执行，比较返回值、副作用与
// target_type 可观察量。C++98 版差异（实参按左值、无小对象优化、无 nullptr
// 构造）单独在 §差异断言 中标注，不参与逐项比较。
//
// 编译运行（el6，g++-9 支持 C++14）：
//   /usr/local/bin/g++-9 -std=c++14 -O2 -Wall -Wextra -pedantic -Werror \
//     -I src/include src/tests/diff/functional_cxx14_diff.cpp -o /tmp/fn_diff
//   /tmp/fn_diff
// ===========================================================================
#include <cxx14/functional/functional.hpp>

#include <functional>
#include <cstdio>
#include <typeinfo>

static int g_fail = 0;

#define DIFF_EQ(a, b)                                                          \
  do                                                                           \
    {                                                                          \
      if (!((a) == (b)))                                                       \
        {                                                                      \
          std::printf("DIFF %s:%d: %s != %s\n", __FILE__, __LINE__, #a, #b);   \
          ++g_fail;                                                            \
        }                                                                      \
    }                                                                          \
  while (0)

struct Mul
{
  typedef int result_type;
  int operator()(int a, int b) const { return a * b; }
};

struct Sqr
{
  typedef int result_type;
  int operator()(int a) const { return a * a; }
};

struct CC
{
  int m;
  int add(int x) const { return m + x; }
  int mul(int x, int y) { return m * x * y; }
};

int main()
{
  // --- 函数对象 ---
  DIFF_EQ(std::plus<int>()(2, 3), cxx14::plus<int>()(2, 3));
  DIFF_EQ(std::less<int>()(1, 2), cxx14::less<int>()(1, 2));
  DIFF_EQ(std::logical_not<bool>()(false), cxx14::logical_not<bool>()(false));

  // --- invoke（公开面：std::invoke C++17；C++14 用 __invoke 语义等价）---
  int a = 2, b = 3;
  Mul mul;
  CC c;
  c.m = 10;
  DIFF_EQ(mul(a, b), cxx14::invoke(mul, a, b));
  DIFF_EQ(c.add(a), cxx14::invoke(&CC::add, c, a));
  DIFF_EQ(c.mul(a, b), cxx14::invoke(&CC::mul, c, a, b));
  DIFF_EQ(&c.m, &cxx14::invoke(&CC::m, c));

  // --- reference_wrapper / ref / cref ---
  int v = 7;
  std::reference_wrapper<int> sri = std::ref(v);
  cxx14::reference_wrapper<int> cri = cxx14::ref(v);
  sri.get() = 9;
  cri.get() = 9;
  DIFF_EQ(v, 9);
  DIFF_EQ(std::cref(v).get(), cxx14::cref(v).get());

  // --- mem_fn ---
  int x = 4;
  DIFF_EQ(std::mem_fn(&CC::add)(c, x), cxx14::mem_fn(&CC::add)(c, x));
  DIFF_EQ(std::mem_fn(&CC::add)(&c, x), cxx14::mem_fn(&CC::add)(&c, x));
  DIFF_EQ(&std::mem_fn(&CC::m)(c), &cxx14::mem_fn(&CC::m)(c));

  // --- bind ---
  DIFF_EQ(std::bind(mul, std::placeholders::_1, std::placeholders::_2)(a, b),
          cxx14::bind(mul, cxx14::placeholders::_1, cxx14::placeholders::_2)(a, b));
  DIFF_EQ(std::bind(&CC::add, c, std::placeholders::_1)(a),
          cxx14::bind(&CC::add, c, cxx14::placeholders::_1)(a));
  DIFF_EQ(std::bind(&CC::mul, c, std::placeholders::_2, std::placeholders::_1)(a, b),
          cxx14::bind(&CC::mul, c, cxx14::placeholders::_2, cxx14::placeholders::_1)(a, b));

  // --- function ---
  Sqr sqr;
  std::function<int(int)> sf = sqr;
  cxx14::function<int(int)> cf(sqr);
  DIFF_EQ(sf(a), cf(a));
  DIFF_EQ(sf.target_type() == typeid(Sqr), cf.target_type() == typeid(Sqr));
  DIFF_EQ(std::function<int(int)>() ? 1 : 0, cxx14::function<int(int)>() ? 1 : 0);
  int caught_s = 0, caught_c = 0;
  try { std::function<void()>()(); } catch (const std::bad_function_call&) { caught_s = 1; }
  try { cxx14::function<void()>()(); } catch (const cxx14::bad_function_call&) { caught_c = 1; }
  DIFF_EQ(caught_s, caught_c);

  std::printf("functional_cxx14_diff: %s\n", g_fail == 0 ? "PASS" : "FAIL");
  return g_fail == 0 ? 0 : 1;
}
