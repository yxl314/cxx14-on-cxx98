/* variadic_bug_ref_construct_test.cpp —— BUG-3 回归：construct/in_place 对
   引用、数组、函数类型实参与类型表元的支持。

   背景（缺陷）
     0~8 元特化的形参一律写成 `const A1&`。当类型表元本身是引用类型时，
     `const (int&)&` 是 C++98 非法的“引用的引用”：GCC（含 4.4/15）直接
     报错 “forming reference to reference”，而 Clang 只是宽进接受。
     后果：① 同一个 typelist<int&> 用例 GCC 编不过、Clang 编得过，三端行为
     不一致；② 构造函数要求非 const 左值引用（T(int&)）时无法通过类型表
     表达；③ 函数类型元根本不能出现在类型表里。

   修复
     apply()/in_place() 的形参改为 detail::construct_param<Ai>::type：
     值类型 -> const Ai&（零拷贝，语义不变）；引用类型 -> Ai（原引用传递）；
     函数类型 -> R(&)(...)（0~8 形参）。GCC 与 Clang 行为一致。

   覆盖
     * typelist<int&>：T(int&) 构造，且写入穿透到原对象（真正按引用）；
     * typelist<const int&>：const 左值引用绑定；
     * typelist<const int[3]>：数组引用形参；
     * typelist<int(int,int)>：函数左值引用形参（调用点传函数名）；
     * 5~8 元混合（值 + 引用 + 数组）；8 元 in_place 地址一致性与值；
     * tag 形态 6 元透传（不可拷贝实参）；
     * 构造抛异常时活动对象账为 0；
     * 值类型实参仍是 const& 绑定（不产生拷贝，用拷贝计数器验证）。 */

#include <cxx14/cxx14.hpp>

#include <cstdio>
#include <new>

#define CHECK(cond)                                                            \
  do                                                                           \
    {                                                                          \
      if (!(cond))                                                             \
        {                                                                      \
          std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond);          \
          return 1;                                                            \
        }                                                                      \
    }                                                                          \
  while (0)

namespace
{

int g_copy_count = 0;

struct CopyTrack
{
  int v;
  explicit CopyTrack(int x) : v(x) {}
  CopyTrack(const CopyTrack &o) : v(o.v) { ++g_copy_count; }
};

struct PairTrack
{
  int a;
  int b;
  PairTrack(const CopyTrack &x, const CopyTrack &y) : a(x.v), b(y.v) {}
};

/* 非 const 左值引用参数 */
struct RefCtor
{
  int &r;
  explicit RefCtor(int &x) : r(x) {}
};

/* const 左值引用参数 */
struct CRefCtor
{
  const int &r;
  explicit CRefCtor(const int &x) : r(x) {}
};

/* 数组引用参数 */
struct ArrCtor
{
  const int *p;
  explicit ArrCtor(const int (&a)[3]) : p(a) {}
};

/* 函数引用参数（类型表元写函数类型，调用点传函数名） */
struct FnCtor
{
  int (*f)(int, int);
  explicit FnCtor(int (*g)(int, int)) : f(g) {}
};

int
add_fn(int a, int b)
{
  return a + b;
}

/* 5~8 元混合：值 + 引用 + 数组 + 函数 */
struct Mixed5
{
  int sum;
  int *ref;
  const int *arr;
  int (*fn)(int, int);
  Mixed5(int a, int &b, const int (&c)[3], int (*f)(int, int), int d)
    : sum(a + d), ref(&b), arr(c), fn(f)
  {
    (void)fn;
  }
};

struct Eight
{
  int sum;
  Eight(int a1, int a2, int a3, int a4, int a5, int a6, int a7, int a8)
    : sum(a1 + a2 + a3 + a4 + a5 + a6 + a7 + a8)
  {
  }
};

struct Thrower
{
  static int constructed;
  Thrower(int, int)
  {
    ++constructed;
    throw 7;
  }
};
int Thrower::constructed = 0;

/* tag 消费：不可拷贝实参 */
struct MoveOnly
{
  int v;
  explicit MoveOnly(int x) : v(x) {}

private:
  MoveOnly(const MoveOnly &);
  MoveOnly &operator=(const MoveOnly &);
};

struct TagConsumer
{
  int sum;
  TagConsumer(int a, int b, int c, int d, int e, const cxx14::tag<MoveOnly> &t)
    : sum(a + b + c + d + e + t.get().v)
  {
  }
};

} // namespace

int
main()
{
  /* 1) 非 const 左值引用：真正穿透 */
  {
    typedef CXX14_TYPELIST_1(int &) args;
    int x = 41;
    RefCtor *p = cxx14::variadic::construct<RefCtor, args>::apply(x);
    CHECK(p != 0);
    CHECK(&p->r == &x);
    p->r = 42;
    CHECK(x == 42);
    delete p;
  }

  /* 2) const 左值引用 */
  {
    typedef CXX14_TYPELIST_1(const int &) args;
    const int x = 9;
    CRefCtor *p = cxx14::variadic::construct<CRefCtor, args>::apply(x);
    CHECK(p != 0 && &p->r == &x);
    delete p;
  }

  /* 3) 数组引用 */
  {
    typedef CXX14_TYPELIST_1(const int[3]) args;
    const int a[3] = { 1, 2, 3 };
    ArrCtor *p = cxx14::variadic::construct<ArrCtor, args>::apply(a);
    CHECK(p != 0 && p->p == a);
    delete p;
  }

  /* 4) 函数引用（类型表元写函数类型） */
  {
    typedef CXX14_TYPELIST_1(int(int, int)) args;
    FnCtor *p = cxx14::variadic::construct<FnCtor, args>::apply(add_fn);
    CHECK(p != 0 && p->f(2, 3) == 5);
    delete p;
  }

  /* 5) 5 元混合：值 + 引用 + 数组 + 函数指针 + 值 */
  {
    typedef CXX14_TYPELIST_5(int, int &, const int[3], int(int, int), int) args;
    int b = 0;
    const int c[3] = { 4, 5, 6 };
    Mixed5 *p
      = cxx14::variadic::construct<Mixed5, args>::apply(1, b, c, add_fn, 2);
    CHECK(p != 0 && p->sum == 3 && p->ref == &b && p->arr == c);
    delete p;
  }

  /* 6) 8 元 apply 与 in_place：地址一致 + 值 */
  {
    typedef CXX14_TYPELIST_8(int, int, int, int, int, int, int, int) args;
    Eight *h
      = cxx14::variadic::construct<Eight, args>::apply(1, 2, 3, 4, 5, 6, 7, 8);
    CHECK(h != 0 && h->sum == 36);
    delete h;

    void *raw = ::operator new(sizeof(Eight));
    Eight *p = cxx14::variadic::construct<Eight, args>::in_place(
      raw, 1, 2, 3, 4, 5, 6, 7, 8);
    CHECK(p == raw && p->sum == 36);
    p->~Eight();
    ::operator delete(raw);
  }

  /* 7) tag 形态 6 元：不可拷贝实参透传 */
  {
    typedef CXX14_TYPELIST_6(int, int, int, int, int, cxx14::tag<MoveOnly>)
      args;
    MoveOnly m(9);
    TagConsumer *p = cxx14::variadic::construct<TagConsumer, args>::apply(
      1, 2, 3, 4, 5, cxx14::move(m));
    CHECK(p != 0 && p->sum == 1 + 2 + 3 + 4 + 5 + 9);
    delete p;
  }

  /* 8) 值类型实参仍按 const& 绑定：零拷贝 */
  {
    typedef CXX14_TYPELIST_2(CopyTrack, CopyTrack) args;
    CopyTrack a(1), b(2);
    g_copy_count = 0;
    PairTrack *p = cxx14::variadic::construct<PairTrack, args>::apply(a, b);
    CHECK(p != 0 && p->a == 1 && p->b == 2);
    CHECK(g_copy_count == 0);
    delete p;
  }

  /* 9) 构造抛异常：new 表达式回收内存，对象未构造 */
  {
    typedef CXX14_TYPELIST_2(int, int) args;
    bool threw = false;
    try
      {
        (void)cxx14::variadic::construct<Thrower, args>::apply(1, 2);
      }
    catch (int)
      {
        threw = true;
      }
    CHECK(threw && Thrower::constructed == 1);
  }

  std::printf("variadic_bug_ref_construct_test: all checks passed\n");
  return 0;
}
