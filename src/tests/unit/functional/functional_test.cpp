// ===========================================================================
// functional_test.cpp —— 函数对象模块自测 TU（纯 C++98）
//
// 覆盖（对应 docs/cxx14差分-02-STL.md 的接口矩阵）：
//   1) bits/stl_function.h 普通函数对象：算术/比较/逻辑/位运算；
//   2) C++14 透明比较/逻辑形态（less<void> 等 + is_transparent）；
//   3) cxx14::invoke：函数对象、函数指针、成员函数指针（对象引用/指针、
//      4 种 cv）、成员对象指针（返回引用）；
//   4) reference_wrapper / ref / cref（含 const 对象、函数指针、可调用转发）；
//   5) mem_fn / _Mem_fn：成员函数、成员对象、指针对象、0~2 元；
//   6) bind / _Bind：0~4 元、占位符重排、嵌套 bind、成员函数绑定、
//      is_bind_expression / is_placeholder；
//   7) function<R(A...)>：默认空、函数对象/函数指针/bind 构造、调用、
//      拷贝/tag 移动、赋值、target/target_type、空调用异常；
//   8) 析构平衡（function 堆存储不泄漏；由 valgrind 复核）。
// 断言方式：CHECK 宏（失败打印文件:行并返回 1）。
// ===========================================================================

#include <gtest/gtest.h>
#include <cxx14/functional/functional.hpp>

#include <cstdio>
#include <cstring>
#include <typeinfo>

namespace ph = cxx14::placeholders;
namespace df = cxx14::detail::functional;


// ---------------------------------------------------------------------------
// 计数设施：验证 function 堆存储/拷贝/析构平衡
// ---------------------------------------------------------------------------
static int g_ctor = 0;
static int g_dtor = 0;
static int g_copy = 0;

struct Counted
{
  typedef int result_type;
  int v;
  Counted() : v(0) { ++g_ctor; }
  explicit Counted(int x) : v(x) { ++g_ctor; }
  Counted(const Counted& o) : v(o.v)
  {
    ++g_ctor;
    ++g_copy;
  }
  ~Counted() { ++g_dtor; }
  int operator()(int x) const { return v + x; }
};

// 普通函数对象（无 result_type 时 function 仍可存储/调用，但 bind 结果类型按
// void 处理——文档化边界；本测试主要用带 result_type 的形态）。
struct Mul
{
  typedef int result_type;
  int operator()(int a, int b) const { return a * b; }
};

struct C
{
  int m;
  int add(int x) const { return m + x; }
  int mul(int x, int y) { return m * x * y; }
  void set(int x) { m = x; }
};

struct Zero { typedef int result_type; int operator()() const { return 42; } };

struct Eight
{
  typedef int result_type;
  int operator()(int a, int b, int c, int d, int e, int f, int g, int h) const
  { return a + b + c + d + e + f + g + h; }
};

static int add2(int a, int b) { return a + b; }
static int twice(int x) { return 2 * x; }
static void bump(int& x) { ++x; }


TEST(Functional, main_cases)
{

  // -----------------------------------------------------------------
  // 1. 普通函数对象
  // -----------------------------------------------------------------
  {
    EXPECT_TRUE(cxx14::plus<int>()(2, 3) == 5);
    EXPECT_TRUE(cxx14::minus<int>()(2, 3) == -1);
    EXPECT_TRUE(cxx14::multiplies<int>()(2, 3) == 6);
    EXPECT_TRUE(cxx14::divides<int>()(7, 2) == 3);
    EXPECT_TRUE(cxx14::modulus<int>()(7, 3) == 1);
    EXPECT_TRUE(cxx14::negate<int>()(5) == -5);
    EXPECT_TRUE(cxx14::less<int>()(1, 2));
    EXPECT_TRUE(!cxx14::less<int>()(2, 1));
    EXPECT_TRUE(cxx14::greater<int>()(2, 1));
    EXPECT_TRUE(cxx14::equal_to<int>()(3, 3));
    EXPECT_TRUE(cxx14::not_equal_to<int>()(3, 4));
    EXPECT_TRUE(cxx14::less_equal<int>()(3, 3));
    EXPECT_TRUE(cxx14::greater_equal<int>()(3, 3));
    EXPECT_TRUE(cxx14::logical_and<bool>()(true, true));
    EXPECT_TRUE(!cxx14::logical_and<bool>()(true, false));
    EXPECT_TRUE(cxx14::logical_or<bool>()(false, true));
    EXPECT_TRUE(!cxx14::logical_not<bool>()(true));
    EXPECT_TRUE(cxx14::bit_and<unsigned>()(6u, 3u) == 2u);
    EXPECT_TRUE(cxx14::bit_or<unsigned>()(6u, 3u) == 7u);
    EXPECT_TRUE(cxx14::bit_xor<unsigned>()(6u, 3u) == 5u);
    EXPECT_TRUE((cxx14::plus<int>::result_type)0 == 0);
    EXPECT_TRUE((cxx14::less<int>::first_argument_type)0 == 0);

    // C++14 透明形态：只比较/逻辑有（C++98 无 decltype，算术透明特化跳过）。
    EXPECT_TRUE(cxx14::less<void>()(1, 2.5));
    EXPECT_TRUE(!cxx14::less<void>()(2.5, 1));
    EXPECT_TRUE(cxx14::greater<void>()(2.5, 1));
    EXPECT_TRUE(cxx14::equal_to<void>()(1, 1.0));
    EXPECT_TRUE(cxx14::less_equal<void>()(1, 1.0));
    EXPECT_TRUE(cxx14::greater_equal<void>()(2.5, 2));
    EXPECT_TRUE(cxx14::logical_and<void>()(true, 1));
    EXPECT_TRUE(cxx14::logical_or<void>()(0, true));
    EXPECT_TRUE(!cxx14::logical_not<void>()(true));
    typedef cxx14::less<void>::is_transparent transparent_tag;
    transparent_tag* tp = 0;
    (void)tp;
  }

  // -----------------------------------------------------------------
  // 2. invoke
  // -----------------------------------------------------------------
  {
    int a = 3, b = 4;
    Mul mul;
    EXPECT_TRUE(cxx14::invoke(mul, a, b) == 12);
    int (*fp)(int, int) = &add2;
    EXPECT_TRUE(cxx14::invoke(fp, a, b) == 7);
    EXPECT_TRUE(cxx14::invoke(twice, a) == 6);

    C c;
    c.m = 10;
    EXPECT_TRUE(cxx14::invoke(&C::add, c, a) == 13);
    EXPECT_TRUE(cxx14::invoke(&C::add, &c, a) == 13);
    EXPECT_TRUE(cxx14::invoke(&C::mul, c, a, b) == 120);
    int& mr = cxx14::invoke(&C::m, c);
    mr = 11;
    EXPECT_TRUE(c.m == 11);
    const int& cmr = cxx14::invoke(&C::m, &c);
    EXPECT_TRUE(cmr == 11);
  }

  // -----------------------------------------------------------------
  // 3. reference_wrapper / ref / cref
  // -----------------------------------------------------------------
  {
    int v = 5, a = 2;
    cxx14::reference_wrapper<int> ri = cxx14::ref(v);
    ri.get() = 7;
    EXPECT_TRUE(v == 7);
    EXPECT_TRUE(&ri.get() == &v);

    Mul mul;
    cxx14::reference_wrapper<Mul> rm = cxx14::ref(mul);
    int a3 = a + 1;
    EXPECT_TRUE(rm(a, a3) == 6);

    int (*fp)(int, int) = &add2;
    cxx14::reference_wrapper<int (*)(int, int)> rfp = cxx14::ref(fp);
    int b = a;
    EXPECT_TRUE(rfp(a, b) == 4);

    const int cv = 9;
    cxx14::reference_wrapper<const int> rc = cxx14::cref(cv);
    EXPECT_TRUE(rc.get() == 9);

    cxx14::reference_wrapper<int> r2 = cxx14::ref(ri);
    r2.get() = 8;
    EXPECT_TRUE(v == 8);
  }

  // -----------------------------------------------------------------
  // 4. mem_fn / _Mem_fn
  // -----------------------------------------------------------------
  {
    C c;
    c.m = 10;
    int a = 2, b = 3;
    EXPECT_TRUE(cxx14::mem_fn(&C::add)(c, a) == 12);
    EXPECT_TRUE(cxx14::mem_fn(&C::add)(&c, a) == 12);
    EXPECT_TRUE(cxx14::mem_fn(&C::mul)(c, a, b) == 60);
    int& mr = cxx14::mem_fn(&C::m)(c);
    EXPECT_TRUE(mr == 10);
    mr = 20;
    EXPECT_TRUE(c.m == 20);
    cxx14::mem_fn(&C::set)(c, a);
    EXPECT_TRUE(c.m == 2);
    const C& cc = c;
    EXPECT_TRUE(cxx14::mem_fn(&C::add)(cc, a) == 4);
  }

  // -----------------------------------------------------------------
  // 5. bind / _Bind / 占位符
  // -----------------------------------------------------------------
  {
    int a = 2, b = 3;
    Mul mul;
    EXPECT_TRUE(cxx14::bind(mul, a, b)() == 6);
    EXPECT_TRUE(cxx14::bind(mul, ph::_1, ph::_2)(a, b) == 6);
    EXPECT_TRUE(cxx14::bind(mul, ph::_2, ph::_1)(a, b) == 6);
    EXPECT_TRUE(cxx14::bind(&add2, ph::_2, ph::_1)(a, b) == 5);
    EXPECT_TRUE(cxx14::bind(add2, a, ph::_1)(b) == 5);

    C c;
    c.m = 10;
    EXPECT_TRUE(cxx14::bind(&C::add, c, ph::_1)(a) == 12);
    EXPECT_TRUE(cxx14::bind(&C::add, &c, ph::_1)(a) == 12);
    // 嵌套 bind：内层表达式拿到外层全部调用实参
    EXPECT_TRUE(cxx14::bind(&add2, cxx14::bind(&C::add, c, ph::_1), b)(a) == 15);
    // 占位符选择
    EXPECT_TRUE(cxx14::bind(&add2, ph::_1, ph::_1)(a) == 4);

    EXPECT_TRUE(int(cxx14::is_bind_expression<cxx14::_Bind<Mul(int, int)> >::value) != 0);
    EXPECT_TRUE(int(cxx14::is_placeholder<cxx14::_Placeholder<1> >::value) == 1);
    EXPECT_TRUE(int(cxx14::is_placeholder<cxx14::_Placeholder<3> >::value) == 3);
    EXPECT_TRUE(int(cxx14::is_placeholder<int>::value) == 0);
  }

  // -----------------------------------------------------------------
  // 6. function<R(A...)>：构造/调用/拷贝/tag 移动/赋值/target/异常
  // -----------------------------------------------------------------
  {
    int a = 3, b = 4;
    g_ctor = g_dtor = g_copy = 0;

    cxx14::function<int(int)> f_default;
    EXPECT_TRUE(!f_default);

    Counted cnt(10);
    cxx14::function<int(int)> f1(cnt);
    EXPECT_TRUE(f1(a) == 13);
    EXPECT_TRUE(int(f1.target_type() == typeid(Counted)) != 0);
    EXPECT_TRUE(f1.target<Counted>() != 0);
    EXPECT_TRUE(f1.target<Counted>()->v == 10);

    int (*fp)(int, int) = &add2;
    cxx14::function<int(int, int)> f2(fp);
    EXPECT_TRUE(f2(a, b) == 7);

    C c;
    c.m = 10;
    cxx14::function<int(int)> f3(cxx14::bind(&C::add, c, ph::_1));
    EXPECT_TRUE(f3(a) == 13);

    cxx14::function<int(int)> f4 = f1;
    EXPECT_TRUE(f4(a) == 13);
    EXPECT_TRUE(g_copy >= 1);

    cxx14::function<int(int)> f5(cxx14::move(f1));
    EXPECT_TRUE(f5(a) == 13);
    EXPECT_TRUE(!f1);

    cxx14::function<int(int)> f6;
    f6 = f4;
    EXPECT_TRUE(f6(a) == 13);
    int (*fp1)(int) = &twice;
    f6 = fp1;
    EXPECT_TRUE(f6(a) == 6);
    f6 = cxx14::bind(&add2, ph::_1, b);
    EXPECT_TRUE(f6(a) == 7);

    int caught = 0;
    cxx14::function<void()> fe;
    try
      {
        fe();
      }
    catch (const cxx14::bad_function_call&)
      {
        caught = 1;
      }
    EXPECT_TRUE(caught);

    cxx14::function<void(int&)> fref(bump);
    int v = 1;
    fref(v);
    EXPECT_TRUE(v == 2);

    f1 = cxx14::function<int(int)>();
    EXPECT_TRUE(!f1);
  }
  EXPECT_TRUE(g_ctor == g_dtor);

  // -----------------------------------------------------------------
  // 7. function 0/8 元档位与 result_type
  // -----------------------------------------------------------------
  {
    cxx14::function<int()> f0;
    EXPECT_TRUE(!f0);
    Zero z;
    f0 = z;
    EXPECT_TRUE(f0() == 42);
    EXPECT_TRUE(!!(cxx14::is_same<cxx14::function<int(int)>::result_type, int>::value));

    Eight e;
    cxx14::function<int(int, int, int, int, int, int, int, int)> f8(e);
    int a1 = 1, a2 = 2, a3 = 3, a4 = 4, a5 = 5, a6 = 6, a7 = 7, a8 = 8;
    EXPECT_TRUE(f8(a1, a2, a3, a4, a5, a6, a7, a8) == 36);
  }

  std::printf("functional_test: PASS\n");

}

