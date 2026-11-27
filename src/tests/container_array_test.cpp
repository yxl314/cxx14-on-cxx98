// src/tests/container_array_test.cpp
// cxx14/container/array.hpp 的 C++14 公开面自测 TU（纯 C++98）。
//
// 覆盖（按 GCC 6.4 <array> 公开名逐项走查）：
//   1) 类型别名全表 + 迭代器类别（随机访问）；
//   2) 聚合语义：无用户构造函数，`array<int,3> a = {{1,2,3}}`（显式内层
//      花括号）与 `= {1,2,3}`（花括号省略）两种聚合初始化；
//   3) 容量：size/max_size/empty（含 N==0 的零长数组强制支持）；
//   4) 元素访问：operator[]/at（越界异常，const 两版）/front/back/data
//      （const 两版）；
//   5) 迭代器：begin/end/cbegin/cend/rbegin/rend/crbegin/crend、反向迭代器
//      运算、指针即迭代器（iterator == value_type*）；
//   6) fill / swap（成员与自由函数）/ 比较运算全套；
//   7) tuple 接口：tuple_size / tuple_element / get（左值、const 左值）；
//   8) 非平凡元素类型与常量性（const array 的只读访问）。
//
// 编译：g++/clang++ -std=c++98 -Wall -Wextra -pedantic -I src/include
//           src/tests/container_array_test.cpp -pthread

#include <cxx14/container/container.hpp>

#include <cstdio>
#include <stdexcept>

namespace
{

int g_checks = 0;
int g_failures = 0;

#define CXX14_CHECK(cond)                                                      \
  do                                                                           \
    {                                                                          \
      ++g_checks;                                                              \
      if (!(cond))                                                             \
        {                                                                      \
          std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond);          \
          ++g_failures;                                                        \
        }                                                                      \
    }                                                                          \
  while (0)

// 编译期断言（C++98）：false 档类型不完整 -> sizeof 处编译失败。
template <bool B>
struct static_ok;

template <>
struct static_ok<true>
{
};

#define CXX14_STATIC_OK(cond) ((void)sizeof(::static_ok<(bool)(cond)>))

template <typename T, typename U>
struct same_type
{
  enum
  {
    value = 0
  };
};

template <typename T>
struct same_type<T, T>
{
  enum
  {
    value = 1
  };
};

// 非平凡元素类型（带计数的拷贝构造/赋值）。
struct counted
{
  static int alive;
  static int copies;
  static int assigns;

  int v;

  explicit counted(int __v = 0) : v(__v) { ++alive; }
  counted(const counted &__o) : v(__o.v)
  {
    ++alive;
    ++copies;
  }
  counted &
  operator=(const counted &__o)
  {
    v = __o.v;
    ++assigns;
    return *this;
  }
  ~counted() { --alive; }
};

int counted::alive = 0;
int counted::copies = 0;
int counted::assigns = 0;

// ---------------------------------------------------------------------------
// 1) 类型别名 + 聚合语义
// ---------------------------------------------------------------------------
void
test_type_aliases_and_aggregate()
{
  typedef cxx14::array<int, 4> A;

  CXX14_STATIC_OK((same_type<A::value_type, int>::value));
  CXX14_STATIC_OK((same_type<A::pointer, int *>::value));
  CXX14_STATIC_OK((same_type<A::const_pointer, const int *>::value));
  CXX14_STATIC_OK((same_type<A::reference, int &>::value));
  CXX14_STATIC_OK((same_type<A::const_reference, const int &>::value));
  CXX14_STATIC_OK((same_type<A::iterator, int *>::value));
  CXX14_STATIC_OK((same_type<A::const_iterator, const int *>::value));
  CXX14_STATIC_OK((same_type<A::size_type, std::size_t>::value));
  CXX14_STATIC_OK((same_type<A::difference_type, std::ptrdiff_t>::value));
  CXX14_STATIC_OK((same_type<A::reverse_iterator::iterator_category,
                             cxx14::random_access_iterator_tag>::value));
  CXX14_STATIC_OK((same_type<A::const_reverse_iterator::iterator_category,
                             cxx14::random_access_iterator_tag>::value));

  // 聚合初始化：显式内层花括号
  A a = { { 1, 2, 3, 4 } };
  CXX14_CHECK(a.size() == 4);
  CXX14_CHECK(a[0] == 1 && a[1] == 2 && a[2] == 3 && a[3] == 4);

  // 注：C++98 允许聚合初始化的花括号省略（`= {5,6,7,8}`），但
  // g++ 4.4 的 -Wall 会对「int[4] 的缺省花括号」告警；本仓库 0 告警
  // 硬门槛下测试只用显式内层花括号写法。

  // 元素类型为类类型时聚合初始化照常
  counted::alive = 0;
  counted::copies = 0;
  {
    cxx14::array<counted, 2> c = { { counted(1), counted(2) } };
    CXX14_CHECK(c[0].v == 1 && c[1].v == 2);
  }
  CXX14_CHECK(counted::alive == 0);
}

// ---------------------------------------------------------------------------
// 2) 容量
// ---------------------------------------------------------------------------
void
test_capacity()
{
  cxx14::array<int, 5> a = { { 0, 0, 0, 0, 0 } };
  CXX14_CHECK(a.size() == 5);
  CXX14_CHECK(a.max_size() == 5);
  CXX14_CHECK(!a.empty());

  cxx14::array<int, 0> z;
  CXX14_CHECK(z.size() == 0);
  CXX14_CHECK(z.max_size() == 0);
  CXX14_CHECK(z.empty());

  cxx14::array<int, 1> one = { { 42 } };
  CXX14_CHECK(one.size() == 1 && one[0] == 42);
}

// ---------------------------------------------------------------------------
// 3) 元素访问
// ---------------------------------------------------------------------------
void
test_element_access()
{
  cxx14::array<int, 5> a = { { 10, 20, 30, 40, 50 } };
  CXX14_CHECK(a[0] == 10 && a[4] == 50);
  CXX14_CHECK(a.at(0) == 10 && a.at(4) == 50);
  CXX14_CHECK(a.front() == 10 && a.back() == 50);
  CXX14_CHECK(a.data() == &a[0]);
  CXX14_CHECK(a.data() + 5 == &a[0] + 5);

  const cxx14::array<int, 5> &ca = a;
  CXX14_CHECK(ca[1] == 20 && ca.at(1) == 20);
  CXX14_CHECK(ca.front() == 10 && ca.back() == 50);
  CXX14_CHECK(ca.data() == &ca[0]);

  // 可写访问
  a[2] = 300;
  a.front() = 100;
  a.back() = 500;
  CXX14_CHECK(a[2] == 300 && a.front() == 100 && a.back() == 500);
  a.at(1) = 200;
  CXX14_CHECK(a[1] == 200);
  *a.data() = 111;
  CXX14_CHECK(a[0] == 111);

  // 越界：const 与非 const 两版
  bool threw = false;
  try
    {
      (void)a.at(5);
    }
  catch (const std::out_of_range &)
    {
      threw = true;
    }
  CXX14_CHECK(threw);
  threw = false;
  try
    {
      (void)ca.at(100);
    }
  catch (const std::out_of_range &)
    {
      threw = true;
    }
  CXX14_CHECK(threw);
}

// ---------------------------------------------------------------------------
// 4) 迭代器
// ---------------------------------------------------------------------------
void
test_iterators()
{
  cxx14::array<int, 6> a = { { 0, 1, 2, 3, 4, 5 } };

  CXX14_CHECK(a.end() - a.begin() == 6);
  CXX14_CHECK(*(a.begin() + 2) == 2);
  CXX14_CHECK(a.begin()[3] == 3);
  CXX14_CHECK(a.begin() < a.end());
  CXX14_CHECK(a.cbegin() == a.begin());
  CXX14_CHECK(a.cend() == a.end());

  // 反向迭代器
  CXX14_CHECK(*a.rbegin() == 5);
  CXX14_CHECK(*(a.rend() - 1) == 0);
  CXX14_CHECK(*(a.crbegin()) == 5);
  CXX14_CHECK(*(a.crend() - 1) == 0);
  CXX14_CHECK(a.rbegin() + 2 == a.rend() - 4);

  // 遍历并写回
  for (cxx14::array<int, 6>::iterator i = a.begin(); i != a.end(); ++i)
    *i += 10;
  CXX14_CHECK(a[0] == 10 && a[5] == 15);

  // 指针即迭代器
  int *p = a.begin();
  CXX14_CHECK(p + 6 == a.end());

  // const 迭代器
  const cxx14::array<int, 6> &ca = a;
  CXX14_CHECK(ca.begin() + 1 == ca.end() - 5);
  CXX14_CHECK(ca.cbegin() != ca.cend());
}

// ---------------------------------------------------------------------------
// 5) fill / swap / 比较
// ---------------------------------------------------------------------------
void
test_fill_swap_compare()
{
  cxx14::array<int, 4> a = { { 1, 2, 3, 4 } };
  a.fill(9);
  CXX14_CHECK(a[0] == 9 && a[1] == 9 && a[2] == 9 && a[3] == 9);

  cxx14::array<int, 4> b;
  b.fill(0);
  cxx14::array<int, 4> c = { { 5, 6, 7, 8 } };
  b.swap(c);
  CXX14_CHECK(b[0] == 5 && c[0] == 0);
  cxx14::swap(b, c);
  CXX14_CHECK(b[0] == 0 && c[0] == 5);

  // 比较
  cxx14::array<int, 4> x = { { 1, 2, 3, 4 } };
  cxx14::array<int, 4> y = { { 1, 2, 3, 4 } };
  CXX14_CHECK(x == y && !(x != y));
  CXX14_CHECK(!(x < y) && x <= y && x >= y && !(x > y));

  cxx14::array<int, 4> z = { { 1, 2, 3, 5 } };
  CXX14_CHECK(x != z && x < z && z > x && x <= z && z >= x);

  cxx14::array<int, 0> e1, e2;
  CXX14_CHECK(e1 == e2 && !(e1 < e2));

  // swap 对类类型元素逐元素赋值（不重建对象）
  counted::alive = 0;
  counted::assigns = 0;
  {
    cxx14::array<counted, 2> p = { { counted(1), counted(2) } };
    cxx14::array<counted, 2> q = { { counted(3), counted(4) } };
    p.swap(q);
    CXX14_CHECK(p[0].v == 3 && q[0].v == 1);
    CXX14_CHECK(counted::assigns == 4);
  }
  CXX14_CHECK(counted::alive == 0);
}

// ---------------------------------------------------------------------------
// 6) tuple 接口
// ---------------------------------------------------------------------------
void
test_tuple_interface()
{
  typedef cxx14::array<int, 3> A;

  CXX14_STATIC_OK((cxx14::tuple_size<A>::value == 3));
  CXX14_STATIC_OK((cxx14::tuple_size<const A>::value == 3));

  typedef cxx14::tuple_element<1, A>::type E1;
  CXX14_STATIC_OK((same_type<E1, int>::value));
  typedef cxx14::tuple_element<0, const A>::type E0C;
  CXX14_STATIC_OK((same_type<E0C, const int>::value));

  A a = { { 7, 8, 9 } };
  CXX14_CHECK(cxx14::get<0>(a) == 7);
  CXX14_CHECK(cxx14::get<1>(a) == 8);
  CXX14_CHECK(cxx14::get<2>(a) == 9);

  const A &ca = a;
  CXX14_CHECK(cxx14::get<0>(ca) == 7);
  CXX14_CHECK(cxx14::get<2>(ca) == 9);

  // get 返回引用（可写）
  cxx14::get<1>(a) = 88;
  CXX14_CHECK(a[1] == 88);

  // get 的越界下标在 get<3> 处应当编译失败（负例见
  // negative/neg_container_array_get_oob.cpp），此处只验证合法下标。
}

// ---------------------------------------------------------------------------
// 7) 常量性
// ---------------------------------------------------------------------------
void
test_constness()
{
  const cxx14::array<int, 3> a = { { 1, 2, 3 } };
  CXX14_CHECK(a[0] == 1 && a.at(1) == 2 && a.front() == 1 && a.back() == 3);
  CXX14_CHECK(*a.begin() == 1);
  CXX14_CHECK(*(a.end() - 1) == 3);
  // 下一行若取消注释应编译失败（const 元素不可写）：
  // a[0] = 1;
}

} // namespace

int
main()
{
  std::printf("== cxx14 array C++14 公开面自测（C++98）==\n");

  test_type_aliases_and_aggregate();
  test_capacity();
  test_element_access();
  test_iterators();
  test_fill_swap_compare();
  test_tuple_interface();
  test_constness();

  std::printf("== %d checks, %d failures ==\n", g_checks, g_failures);
  return g_failures == 0 ? 0 : 1;
}
