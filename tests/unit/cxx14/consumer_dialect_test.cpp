/* ===========================================================================
 * consumer_dialect_test.cpp —— C++11「消费方言」守卫（task-76，v8.3.1）
 *
 * 本 TU 只在编译器支持 -std=c++11（MSVC：/std:c++14）时由
 * tests/CMakeLists.txt 注册；C++98 编译器（centos6 gcc4.4.7 / clang3.4.2 等）
 * 显式 SKIP 且不注册——对应能力条件已登记在 tools/fake_green_guard.py 的
 * 登记对账逻辑中（不能按「源未登记」判假绿）。
 *
 * 背景：库自身全部测试按 `-std=c++98` 编译（交付基线），真实消费方按
 * C++11/C++14 编译本库头；两类「消费方言」缺口在此守卫（v8.3 移植报告 A1/A2）：
 *   A2：cxx14::begin/end/cbegin/cend/rbegin/rend/crbegin/crend 接受「仅提供
 *       对应成员函数」的 range（C++98 实现要求嵌套 iterator typedef）。
 *   A1：cxx14::is_integral/is_unsigned/is_arithmetic/is_signed 覆盖
 *       char16_t / char32_t（C++11 独有整型），与 std 行为一致。
 *
 * 断言分两层：`static_assert` 锁定编译期 trait 值；TEST 内真实调用/取值。
 * =========================================================================== */

#include <cxx14/cxx14.hpp>

#include <gtest/gtest.h>

#include <cstddef>
#include <memory>
#include <string>
#include <valarray>
#include <vector>

namespace
{

/* 仅成员 begin/end、**没有**嵌套 iterator/const_iterator typedef 的 range
 * （移植报告 A2 的最小复现形态）。 */
struct MemberRange
{
  int a[3];
  MemberRange()
  {
    a[0] = 11;
    a[1] = 22;
    a[2] = 33;
  }
  int* begin() { return a; }
  int* end() { return a + 3; }
};

struct ConstMemberRange
{
  int a[2];
  ConstMemberRange()
  {
    a[0] = 7;
    a[1] = 8;
  }
  const int* begin() const { return a; }
  const int* end() const { return a + 2; }
};

/* 仅成员 rbegin/rend 的 range（C++14 std::rbegin 同型语义）。 */
struct ReverseMemberRange
{
  int a[2];
  ReverseMemberRange()
  {
    a[0] = 4;
    a[1] = 5;
  }
  cxx14::reverse_iterator<int*> rbegin()
  { return cxx14::reverse_iterator<int*>(a + 2); }
  cxx14::reverse_iterator<int*> rend()
  { return cxx14::reverse_iterator<int*>(a); }
  cxx14::reverse_iterator<const int*> rbegin() const
  { return cxx14::reverse_iterator<const int*>(a + 2); }
  cxx14::reverse_iterator<const int*> rend() const
  { return cxx14::reverse_iterator<const int*>(a); }
};

} // namespace

// ---------------------------------------------------------------------------
// 1. 伞头在 C++11 消费方言下可编译（本 TU 能编过即通过；再做一次真实使用）
// ---------------------------------------------------------------------------
TEST(ConsumerDialect, UmbrellaUsable)
{
  EXPECT_GE(CXX14_LANG_VERSION, 201103L);
  cxx14::unique_ptr<int> up(new int(5));
  EXPECT_EQ(5, *up);
  std::vector<int> v(2, 9);
  EXPECT_EQ(2u, static_cast<unsigned>(v.size()));
}

// ---------------------------------------------------------------------------
// 2. A2：仅成员 begin()/end() 的 range（C++11+ 消费方言，与 std 一致）
// ---------------------------------------------------------------------------
TEST(ConsumerDialect, MemberOnlyRange)
{
  static_assert(
      cxx14::is_same<decltype(cxx14::begin(*(MemberRange*)0)), int*>::value,
      "begin(MemberRange&) 须返回成员 begin() 的推导类型 int*");
  MemberRange r;
  int* b = cxx14::begin(r);
  int* e = cxx14::end(r);
  EXPECT_EQ(11, *b);
  EXPECT_EQ(3, static_cast<int>(e - b));
  EXPECT_EQ(33, *(e - 1));

  ConstMemberRange cr;
  const int* cb = cxx14::cbegin(cr);
  const int* ce = cxx14::cend(cr);
  EXPECT_EQ(7, *cb);
  EXPECT_EQ(2, static_cast<int>(ce - cb));
  EXPECT_EQ(8, *(ce - 1));

  /* 有嵌套 typedef 的宿主容器与数组路径保持可用（回归）。 */
  int arr[2] = {1, 2};
  EXPECT_EQ(1, *cxx14::begin(arr));
  EXPECT_EQ(2, static_cast<int>(cxx14::end(arr) - cxx14::begin(arr)));
  EXPECT_EQ(2u, static_cast<unsigned>(cxx14::end(arr) - cxx14::begin(arr)));
  std::vector<int> v(3, 1);
  EXPECT_EQ(3, static_cast<int>(cxx14::end(v) - cxx14::begin(v)));
}

// ---------------------------------------------------------------------------
// 3. A2：rbegin/rend/crbegin/crend 的成员-only range + 数组/容器回归
// ---------------------------------------------------------------------------
TEST(ConsumerDialect, MemberOnlyReverseRange)
{
  ReverseMemberRange r;
  cxx14::reverse_iterator<int*> rb = cxx14::rbegin(r);
  cxx14::reverse_iterator<int*> re = cxx14::rend(r);
  EXPECT_EQ(5, *rb);
  EXPECT_EQ(4, *(rb + 1));
  EXPECT_EQ(2, static_cast<int>(re - rb));

  cxx14::reverse_iterator<const int*> crb = cxx14::crbegin(r);
  cxx14::reverse_iterator<const int*> cre = cxx14::crend(r);
  EXPECT_EQ(5, *crb);
  EXPECT_EQ(2, static_cast<int>(cre - crb));

  int arr[2] = {1, 2};
  EXPECT_EQ(2, *cxx14::rbegin(arr));
  EXPECT_EQ(2, static_cast<int>(cxx14::rend(arr) - cxx14::rbegin(arr)));
  std::vector<int> v;
  v.push_back(1);
  v.push_back(2);
  EXPECT_EQ(2, *cxx14::rbegin(v));
  EXPECT_EQ(2, static_cast<int>(cxx14::rend(v) - cxx14::rbegin(v)));
}

// ---------------------------------------------------------------------------
// 4. A2 边界：valarray 特化在两种模式下都可用（C++11 分支不遮蔽显式重载）
// ---------------------------------------------------------------------------
TEST(ConsumerDialect, ValarrayOverloadsPreserved)
{
  std::valarray<int> va(2);
  va[0] = 10;
  va[1] = 20;
  int* b = cxx14::begin(va);
  int* e = cxx14::end(va);
  EXPECT_EQ(10, *b);
  EXPECT_EQ(2, static_cast<int>(e - b));
  const std::valarray<int>& cva = va;
  const int* cb = cxx14::cbegin(cva);
  EXPECT_EQ(10, *cb);
}

// ---------------------------------------------------------------------------
// 5. A1：char16_t / char32_t 的整型 trait（与 std 行为一致）
// ---------------------------------------------------------------------------
TEST(ConsumerDialect, Char16Char32Traits)
{
  static_assert(cxx14::is_integral<char16_t>::value,
                "is_integral<char16_t> 必须为 true");
  static_assert(cxx14::is_integral<char32_t>::value,
                "is_integral<char32_t> 必须为 true");
  static_assert(cxx14::is_integral<const char16_t>::value,
                "is_integral<const char16_t> 必须为 true（剥 cv）");
  static_assert(cxx14::is_unsigned<char16_t>::value,
                "is_unsigned<char16_t> 必须为 true");
  static_assert(cxx14::is_unsigned<char32_t>::value,
                "is_unsigned<char32_t> 必须为 true");
  static_assert(!cxx14::is_signed<char16_t>::value,
                "is_signed<char16_t> 必须为 false");
  static_assert(!cxx14::is_signed<char32_t>::value,
                "is_signed<char32_t> 必须为 false");
  static_assert(cxx14::is_arithmetic<char16_t>::value,
                "is_arithmetic<char16_t> 必须为 true");
  static_assert(cxx14::is_arithmetic<char32_t>::value,
                "is_arithmetic<char32_t> 必须为 true");
  static_assert(cxx14::is_fundamental<char16_t>::value,
                "is_fundamental<char16_t> 必须为 true");

  /* C++98 既有类型判定在 C++11 消费方言下不回归。 */
  static_assert(cxx14::is_integral<int>::value, "int");
  static_assert(!cxx14::is_integral<float>::value, "float 不是整型");
  static_assert(cxx14::is_signed<int>::value, "int 有符号");
  static_assert(cxx14::is_unsigned<unsigned int>::value, "unsigned 无符号");

  char16_t c16 = u'A';
  char32_t c32 = U'A';
  EXPECT_EQ(65, static_cast<int>(c16));
  EXPECT_EQ(65, static_cast<int>(c32));
  EXPECT_EQ(static_cast<std::size_t>(2), sizeof(char16_t));
  EXPECT_EQ(static_cast<std::size_t>(4), sizeof(char32_t));
}

// ---------------------------------------------------------------------------
// 6. A6–A9：C++11+ 消费方言的 type_traits 修复（其他工作线合入，lead 复核）
//
// 这些修复原先用裸 `__cplusplus >= 201103L` 守卫——MSVC 在 /std:c++14 下
// `__cplusplus` 仍为 199711L（需 /Zc:__cplusplus），会退化成 C++98 分支；
// 已统一改为平台层归一化宏 `CXX14_LANG_VERSION`（优先 `_MSVC_LANG`）。
// 本 TU 以 C++11 编译，锁定这些分支在消费方言下真实生效且与 std 语义一致。
// ---------------------------------------------------------------------------
namespace consumer_dialect_fixture
{
struct NonTrivialNoexceptDtor
{
  ~NonTrivialNoexceptDtor() {}
};

struct PrivateDtor
{
private:
  ~PrivateDtor() {}
};
} // namespace consumer_dialect_fixture

TEST(ConsumerDialect, TypeTraitsCxx11Fixes)
{
  typedef ::std::unique_ptr<int> Uptr;

  /* A7：declval 在 C++11+ 必须 noexcept（noexcept 传播链）。 */
  static_assert(noexcept(cxx14::declval<int&>()), "declval 必须 noexcept");
  static_assert(noexcept(cxx14::declval<int>()), "declval 必须 noexcept");

  /* A6：move-only 类型按 T&& 判定（C++98「移动即拷贝」近似不得泄漏到消费方言）。
   * 该修复依赖编译器 __is_nothrow_constructible 内建；老编译器无此内建时
   * is_nothrow_constructible 退化为保守近似（B 类能力边界），此处按能力断言。 */
#if defined(CXX14_TT_NOTHROW_CONSTRUCTIBLE)
  static_assert(cxx14::is_nothrow_move_constructible<Uptr>::value,
                "unique_ptr 移动构造必须 nothrow");
  static_assert(cxx14::is_nothrow_move_assignable<Uptr>::value,
                "unique_ptr 移动赋值必须 nothrow");
  static_assert(!cxx14::is_nothrow_copy_constructible<Uptr>::value,
                "unique_ptr 拷贝构造被删除，必须 false");
#else
  /* 无内建：A6 只能保守判定；只锁类型可编译，不锁 nothrow 值。 */
  (void)sizeof(cxx14::is_nothrow_move_constructible<Uptr>);
#endif

  /* A8：右值引用形态 trait 与 std 一致。 */
  static_assert(cxx14::is_same<cxx14::remove_reference<int&&>::type, int>::value,
                "remove_reference<int&&> 必须为 int");
  static_assert(cxx14::is_same<cxx14::decay<int&&>::type, int>::value,
                "decay<int&&> 必须为 int");
  static_assert(cxx14::is_rvalue_reference<int&&>::value, "int&& 是右值引用");
  static_assert(cxx14::is_reference<int&&>::value, "int&& 是引用");
  static_assert(!cxx14::is_lvalue_reference<int&&>::value, "int&& 不是左值引用");
  static_assert(!cxx14::is_function<int&&>::value, "int&& 不是函数类型");
  static_assert(cxx14::is_same<cxx14::add_rvalue_reference<int>::type, int&&>::value,
                "add_rvalue_reference<int> 必须为 int&&");
  static_assert(cxx14::is_same<cxx14::add_lvalue_reference<int&&>::type, int&>::value,
                "add_lvalue_reference<int&&> 必须为 int&（引用折叠）");

  /* A9：析构 noexcept / 可析构判定（非平凡但 noexcept → true；私有 → false）。 */
  static_assert(cxx14::is_nothrow_destructible<consumer_dialect_fixture::NonTrivialNoexceptDtor>::value,
                "非平凡但 noexcept 析构必须判 nothrow");
  static_assert(cxx14::is_destructible<consumer_dialect_fixture::NonTrivialNoexceptDtor>::value,
                "公共析构必须可析构");
  static_assert(!cxx14::is_destructible<consumer_dialect_fixture::PrivateDtor>::value,
                "私有析构必须判不可析构");
  static_assert(cxx14::is_nothrow_destructible<int[3]>::value,
                "数组析构 noexcept 与元素一致");
}
