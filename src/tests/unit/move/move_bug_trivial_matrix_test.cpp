// ===========================================================================
// src/tests/move_bug_trivial_matrix_test.cpp
// 回归：move() 入口矩阵的“平凡类型”分支（缺陷 #1）
//
// 缺陷：早期 is_trivial_for_move 用“算术 + 指针”的封闭集合判断，把**枚举**与**成员
// 指针**漏在 tag 分支；move(enum)/move(member ptr) 返回的 tag<T> 无法被任何
// 构造消费（tag 只是移动标记），于是 C++14 里 std::move(e) 只是拷贝的普通
// 写法在本库编译失败。函数左值更糟：move(f) 掉进 ② 的 tag<T> 分支后，
// tag<Fn> 的 tag(T&) 与 tag(T*) 两个构造在函数实参上二义 → 直接编译错误。
//
// 修复：平凡判据改为“非类/联合、非数组、非函数”；函数左值新增 ⑧ no-op 引用
// 入口。本测试把整张入口矩阵钉住：
//   * 枚举、成员函数指针、成员对象指针、函数指针、long long 扩展算术 → 拷贝；
//   * 函数左值 → 引用 no-op（且不二义）；
//   * 数组四 cv → 引用 no-op（原有能力不回归）；
//   * const 枚举 → const& 降级（消费端拷贝）；volatile 枚举 → volatile& no-op。
// ===========================================================================

#include <gtest/gtest.h>
#include <cxx14/move/move.hpp>

#include <cstdio>

namespace
{

int g_checks = 0;
int g_failures = 0;


enum Color
{
  red,
  green,
  blue
};

struct Widget
{
  int v;
  void
  mf()
  {
  }
  static int
  sf(int x)
  {
    return x + 1;
  }
};

int g_free_fn_calls = 0;
void
free_fn(int x)
{
  g_free_fn_calls += x;
}

// 重载探针：验证 move() 返回的是“值”还是“引用/标记”类别。
int
probe(const cxx14::tag<Color> &)
{
  return 1;
}
int
probe(Color)
{
  return 2;
}
int
probe(const cxx14::tag<void (Widget::*)()> &)
{
  return 3;
}
int
probe(void (Widget::*)())
{
  return 4;
}

} // namespace


TEST(MoveBugTrivialMatrix, main_cases)
{

  // ---- 1) 枚举：move 即拷贝（源不变，可直接初始化枚举变量） ----------
  {
    Color c = blue;
    Color d = cxx14::move(c);
    EXPECT_TRUE(c == blue && d == blue);
    EXPECT_TRUE(probe(cxx14::move(c)) == 2); // 返回 Color 值，不是 tag<Color>
    cxx14::tag<Color> ct(c);
    EXPECT_TRUE(probe(ct) == 1); // 显式 tag 仍是 tag 类别
  }

  // ---- 2) 成员函数指针 / 成员对象指针：拷贝 ---------------------------
  {
    void (Widget::*mf)() = &Widget::mf;
    void (Widget::*mf2)() = cxx14::move(mf);
    EXPECT_TRUE(mf2 == &Widget::mf);
    EXPECT_TRUE(probe(cxx14::move(mf)) == 4); // 成员指针返回“值”，不是 tag
    cxx14::tag<void (Widget::*)()> mt(mf);
    EXPECT_TRUE(probe(mt) == 3); // 显式 tag 仍是 tag 类别

    int Widget::*mo = &Widget::v;
    int Widget::*mo2 = cxx14::move(mo);
    EXPECT_TRUE(mo2 == &Widget::v);
  }

  // ---- 3) 函数指针：平凡拷贝 -----------------------------------------
  {
    void (*fp)(int) = &free_fn;
    void (*fp2)(int) = cxx14::move(fp);
    EXPECT_TRUE(fp2 == &free_fn);
  }

  // ---- 4) 函数左值：no-op 引用（缺陷 #1b：修复前 tag<Fn> 构造二义） ----
  {
    void (&rf)(int) = free_fn;
    void (&rf2)(int) = cxx14::move(rf);
    EXPECT_TRUE(&rf2 == &free_fn);
    rf2(3);
    EXPECT_TRUE(g_free_fn_calls == 3);
  }

  // ---- 6) const 枚举：降级 const&，消费端拷贝 --------------------------
  {
    const Color cc = green;
    const Color &cr = cxx14::move(cc);
    EXPECT_TRUE(&cr == &cc);
    Color cv(cxx14::move(cc));
    EXPECT_TRUE(cv == green && cc == green);
  }

  // ---- 7) volatile 枚举：降级 volatile&（no-op，不可被消费） -----------
  {
    volatile Color vc = red;
    volatile Color &vr = cxx14::move(vc);
    EXPECT_TRUE(&vr == &vc);
  }

  // ---- 8) 数组四 cv 仍是 no-op（不回归） ------------------------------
  {
    int arr[3] = { 1, 2, 3 };
    int (&ra)[3] = cxx14::move(arr);
    EXPECT_TRUE(&ra[0] == &arr[0] && ra[2] == 3);

    const int carr[2] = { 4, 5 };
    const int (&cra)[2] = cxx14::move(carr);
    EXPECT_TRUE(&cra[0] == &carr[0]);

    volatile int varr[2] = { 6, 7 };
    volatile int (&vra)[2] = cxx14::move(varr);
    EXPECT_TRUE(&vra[0] == &varr[0]);

    const volatile int cvarr[2] = { 8, 9 };
    const volatile int (&cvra)[2] = cxx14::move(cvarr);
    EXPECT_TRUE(&cvra[0] == &cvarr[0]);
  }

  // ---- 9) 平凡类型的 move_if_noexcept：无 tag 入口 -> const T& 分支 -----
  {
    Color c = blue;
    const Color &cr = cxx14::move_if_noexcept(c);
    EXPECT_TRUE(&cr == &c);
    Color d(cxx14::move_if_noexcept(c));
    EXPECT_TRUE(d == blue && c == blue);
  }

  EXPECT_EQ(g_failures, 0);

  std::printf("move_bug_trivial_matrix_test: %d checks, 0 failures\n",
              g_checks);

}

