/* variadic_test.cpp —— 纯 C++98 可变参数模块自测。
   覆盖：tuple_size / tuple_element / contains / index_of / push_front /
   push_back / concat / reverse 的编译期断言（含 cv 限定类型表转发与
   头部匹配命中）；construct 0~8 元；tag 形态透传（含地址一致性验证）；
   类型表宏 CXX14_TYPELIST_1..8 与统一入口 CXX14_TYPELIST(...)；in_place。
   编译：g++ -std=c++98 -Wall -Wextra -pedantic -I <include> variadic_test.cpp
 */

#include <cxx14/variadic/variadic.hpp>

#include <cstdio>
#include <new>

/* -------------------------------------------------------------------- */
/* C++98 编译期断言：条件为假时数组长度 -1，编译直接失败；条件为真时      */
/* 是普通 typedef，-Wall -Wextra -pedantic 下零告警。                     */
/* 调用时把整个表达式用括号包住，避免模板实参里的逗号被宏参数切分。       */
/* -------------------------------------------------------------------- */
#define CXX14_TEST_STATIC_ASSERT(id, expr)                                     \
  typedef char cxx14_test_static_assert_##id[(expr) ? 1 : -1]

/* 运行期断言：失败打印位置与表达式后返回 1（被 main 的 return 1 吞掉）。 */
#define CXX14_TEST_CHECK(cond)                                                 \
  do                                                                           \
    {                                                                          \
      if (!(cond))                                                             \
        {                                                                      \
          std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond);          \
          return 1;                                                            \
        }                                                                      \
    }                                                                          \
  while (0)

namespace cxx14
{

/* 最小 tag 复刻：验收只要求本模块把 `const tag<X>&` 形态原样透传，真实定义
   来自 move.hpp（本模块不 include 它）。字段与 get() 形状对齐 move.hpp 的
   `class tag { explicit tag(T&); T& get() const; ... }`，以便未来合并。 */
template <typename T>
class tag
{
public:
  explicit tag(T &x) : ref_(&x) {}
  T &
  get() const
  {
    return *ref_;
  }

private:
  T *ref_;
};

} // namespace cxx14

/* ==================================================================== */
/* 被测目标类型                                                         */
/* ==================================================================== */

struct default_ctor_target
{
  default_ctor_target() : value(7) {}
  int value;
};

struct one_arg_target
{
  explicit one_arg_target(int a) : a(a) {}
  int a;
};

struct two_arg_target
{
  two_arg_target(int a, char b) : a(a), b(b) {}
  int a;
  char b;
};

struct three_arg_target
{
  three_arg_target(int a, char b, const char *c) : a(a), b(b), c(c) {}
  int a;
  char b;
  const char *c;
};

/* 4~7 元：确保每个固定元数特化都能被类型表命中（不只是语法上存在）。 */
struct four_arg_target
{
  four_arg_target(int a1, int a2, int a3, int a4) : sum(a1 + a2 + a3 + a4) {}
  int sum;
};

struct five_arg_target
{
  five_arg_target(int a1, int a2, int a3, int a4, int a5)
    : sum(a1 + a2 + a3 + a4 + a5)
  {
  }
  int sum;
};

struct six_arg_target
{
  six_arg_target(int a1, int a2, int a3, int a4, int a5, int a6)
    : sum(a1 + a2 + a3 + a4 + a5 + a6)
  {
  }
  int sum;
};

struct seven_arg_target
{
  seven_arg_target(int a1, int a2, int a3, int a4, int a5, int a6, int a7)
    : sum(a1 + a2 + a3 + a4 + a5 + a6 + a7)
  {
  }
  int sum;
};

struct eight_arg_target
{
  eight_arg_target(
    int a1, int a2, int a3, int a4, int a5, int a6, int a7, int a8)
    : sum(a1 + a2 + a3 + a4 + a5 + a6 + a7 + a8)
  {
  }
  int sum;
};

/* tag 形态透传用：payload 由 tag 引用，tag_consumer 构造时记录 tag 地址，
   以证明 apply 的 const tag<X>& 参数没有被复制、原样转交给 T 的构造函数。 */
struct payload
{
  explicit payload(int v) : n(v) {}
  int n;
};

struct tag_consumer
{
  explicit tag_consumer(const cxx14::tag<payload> &t)
    : got(t.get().n), seen_tag(&t)
  {
  }
  int got;
  const cxx14::tag<payload> *seen_tag;
};

/* 不可拷贝实参：证明 construct 只做 const& 绑定，不复制实参。 */
struct noncopyable
{
  explicit noncopyable(int v) : v(v) {}

private:
  noncopyable(const noncopyable &);
  noncopyable &operator=(const noncopyable &);

public:
  int v;
};

struct takes_noncopyable
{
  explicit takes_noncopyable(const noncopyable &r) : v(r.v) {}
  int v;
};

/* ==================================================================== */
/* 编译期断言                                                           */
/* ==================================================================== */

typedef CXX14_TYPELIST_3(int, char, double) triple;

/* ---- tuple_size ---- */
CXX14_TEST_STATIC_ASSERT(tuple_size_null,
                         (cxx14::tuple_size<cxx14::null_type>::value == 0));
CXX14_TEST_STATIC_ASSERT(tuple_size_one,
                         (cxx14::tuple_size<CXX14_TYPELIST_1(long)>::value
                          == 1));
CXX14_TEST_STATIC_ASSERT(tuple_size_three,
                         (cxx14::tuple_size<triple>::value == 3));

/* ---- tuple_element ---- */
CXX14_TEST_STATIC_ASSERT(
  tuple_element_0,
  (cxx14::detail::same<cxx14::tuple_element<0, triple>::type, int>::value));
CXX14_TEST_STATIC_ASSERT(
  tuple_element_1,
  (cxx14::detail::same<cxx14::tuple_element<1, triple>::type, char>::value));
CXX14_TEST_STATIC_ASSERT(
  tuple_element_2,
  (cxx14::detail::same<cxx14::tuple_element<2, triple>::type, double>::value));

/* ---- typelist 默认 tail ---- */
CXX14_TEST_STATIC_ASSERT(
  typelist_default_tail,
  (cxx14::detail::same<cxx14::typelist<int>, CXX14_TYPELIST_1(int)>::value));

/* ---- contains ---- */
CXX14_TEST_STATIC_ASSERT(contains_hit_0, (cxx14::contains<triple, int>::value));
CXX14_TEST_STATIC_ASSERT(contains_hit_2,
                         (cxx14::contains<triple, double>::value));
CXX14_TEST_STATIC_ASSERT(contains_miss,
                         (!cxx14::contains<triple, float>::value));
CXX14_TEST_STATIC_ASSERT(contains_empty,
                         (!cxx14::contains<cxx14::null_type, int>::value));

/* ---- index_of（未命中返回表长哨兵） ---- */
CXX14_TEST_STATIC_ASSERT(index_of_0,
                         (cxx14::index_of<triple, int>::value == 0));
CXX14_TEST_STATIC_ASSERT(index_of_1,
                         (cxx14::index_of<triple, char>::value == 1));
CXX14_TEST_STATIC_ASSERT(index_of_2,
                         (cxx14::index_of<triple, double>::value == 2));
CXX14_TEST_STATIC_ASSERT(index_of_miss,
                         (cxx14::index_of<triple, float>::value == 3));
CXX14_TEST_STATIC_ASSERT(index_of_npos,
                         (cxx14::index_of<triple, float>::npos
                          == cxx14::tuple_size<triple>::value));

/* ---- push_front / push_back ---- */
CXX14_TEST_STATIC_ASSERT(
  push_front_ok,
  (cxx14::detail::same<
    cxx14::push_front<CXX14_TYPELIST_2(char, double), int>::type,
    triple>::value));
CXX14_TEST_STATIC_ASSERT(
  push_back_ok,
  (cxx14::detail::same<
    cxx14::push_back<CXX14_TYPELIST_2(int, char), double>::type,
    triple>::value));

/* ---- reverse ---- */
CXX14_TEST_STATIC_ASSERT(
  reverse_ok,
  (cxx14::detail::same<cxx14::detail::reverse<triple>::type,
                       CXX14_TYPELIST_3(double, char, int)>::value));
CXX14_TEST_STATIC_ASSERT(
  reverse_empty,
  (cxx14::detail::same<cxx14::detail::reverse<cxx14::null_type>::type,
                       cxx14::null_type>::value));
CXX14_TEST_STATIC_ASSERT(
  reverse_one,
  (cxx14::detail::same<cxx14::detail::reverse<CXX14_TYPELIST_1(int)>::type,
                       CXX14_TYPELIST_1(int)>::value));

/* ---- concat ---- */
CXX14_TEST_STATIC_ASSERT(
  concat_ok,
  (cxx14::detail::same<
    cxx14::concat<CXX14_TYPELIST_1(int), CXX14_TYPELIST_2(char, double)>::type,
    triple>::value));
CXX14_TEST_STATIC_ASSERT(
  concat_left_empty,
  (cxx14::detail::same<
    cxx14::concat<cxx14::null_type, CXX14_TYPELIST_1(int)>::type,
    CXX14_TYPELIST_1(int)>::value));
CXX14_TEST_STATIC_ASSERT(
  concat_right_empty,
  (cxx14::detail::same<
    cxx14::concat<CXX14_TYPELIST_1(int), cxx14::null_type>::type,
    CXX14_TYPELIST_1(int)>::value));

/* ---- tag 类型作为类型表元素（仅检类型表算法，运行期见 main） ---- */
typedef cxx14::typelist<cxx14::tag<payload> > tag_arg_list;
CXX14_TEST_STATIC_ASSERT(tag_list_size,
                         (cxx14::tuple_size<tag_arg_list>::value == 1));
CXX14_TEST_STATIC_ASSERT(
  tag_list_element,
  (cxx14::detail::same<cxx14::tuple_element<0, tag_arg_list>::type,
                       cxx14::tag<payload> >::value));

/* ---- construct 元数枚举：0~8 元每种分派都查一次 ---- */
typedef CXX14_TYPELIST_1(int) one_int;
typedef CXX14_TYPELIST_2(int, int) two_ints;
typedef CXX14_TYPELIST_3(int, int, int) three_ints;
typedef CXX14_TYPELIST_4(int, int, int, int) four_ints;
typedef CXX14_TYPELIST_5(int, int, int, int, int) five_ints;
typedef cxx14::typelist<
  int,
  cxx14::typelist<
    int,
    cxx14::typelist<
      int,
      cxx14::typelist<int, cxx14::typelist<int, cxx14::typelist<int> > > > > >
  six_ints;
typedef cxx14::typelist<
  int,
  cxx14::typelist<
    int,
    cxx14::typelist<
      int,
      cxx14::typelist<
        int,
        cxx14::typelist<int,
                        cxx14::typelist<int, cxx14::typelist<int> > > > > > >
  seven_ints;
typedef cxx14::typelist<
  int,
  cxx14::typelist<
    int,
    cxx14::typelist<
      int,
      cxx14::typelist<
        int,
        cxx14::typelist<
          int,
          cxx14::typelist<
            int,
            cxx14::typelist<int, cxx14::typelist<int> > > > > > > >
  eight_ints;
CXX14_TEST_STATIC_ASSERT(
  construct_arity_0,
  (cxx14::variadic::construct<default_ctor_target, cxx14::null_type>::arity
   == 0));
CXX14_TEST_STATIC_ASSERT(
  construct_arity_1,
  (cxx14::variadic::construct<one_arg_target, one_int>::arity == 1));
CXX14_TEST_STATIC_ASSERT(
  construct_arity_2,
  (cxx14::variadic::construct<two_arg_target, two_ints>::arity == 2));
CXX14_TEST_STATIC_ASSERT(
  construct_arity_3,
  (cxx14::variadic::construct<three_arg_target, three_ints>::arity == 3));
CXX14_TEST_STATIC_ASSERT(
  construct_arity_4,
  (cxx14::variadic::construct<four_arg_target, four_ints>::arity == 4));
CXX14_TEST_STATIC_ASSERT(
  construct_arity_5,
  (cxx14::variadic::construct<five_arg_target, five_ints>::arity == 5));
CXX14_TEST_STATIC_ASSERT(
  construct_arity_6,
  (cxx14::variadic::construct<six_arg_target, six_ints>::arity == 6));
CXX14_TEST_STATIC_ASSERT(
  construct_arity_7,
  (cxx14::variadic::construct<seven_arg_target, seven_ints>::arity == 7));
CXX14_TEST_STATIC_ASSERT(
  construct_arity_8,
  (cxx14::variadic::construct<eight_arg_target, eight_ints>::arity == 8));

/* ---- P2：cv 限定类型表的转发（tuple_size 长度不变、元素带同层 cv） ---- */
CXX14_TEST_STATIC_ASSERT(cv_size_const,
                         (cxx14::tuple_size<const triple>::value == 3));
CXX14_TEST_STATIC_ASSERT(cv_size_volatile,
                         (cxx14::tuple_size<volatile triple>::value == 3));
CXX14_TEST_STATIC_ASSERT(cv_size_const_volatile,
                         (cxx14::tuple_size<const volatile triple>::value
                          == 3));
CXX14_TEST_STATIC_ASSERT(
  cv_element_const,
  (cxx14::detail::same<cxx14::tuple_element<0, const triple>::type,
                       const int>::value));
CXX14_TEST_STATIC_ASSERT(
  cv_element_volatile,
  (cxx14::detail::same<cxx14::tuple_element<1, volatile triple>::type,
                       volatile char>::value));
CXX14_TEST_STATIC_ASSERT(
  cv_element_const_volatile,
  (cxx14::detail::same<cxx14::tuple_element<2, const volatile triple>::type,
                       const volatile double>::value));

/* 元素本身已带 cv 时，cv 列表不得叠加出非法/重复 cv。 */
typedef cxx14::typelist<const int, cxx14::typelist<volatile char> > cv_elems;
CXX14_TEST_STATIC_ASSERT(
  cv_element_already_const,
  (cxx14::detail::same<cxx14::tuple_element<0, const cv_elems>::type,
                       const int>::value));
CXX14_TEST_STATIC_ASSERT(
  cv_element_already_volatile,
  (cxx14::detail::same<cxx14::tuple_element<1, const cv_elems>::type,
                       const volatile char>::value));

/* ---- P2：contains/index_of 命中即止（语义与未优化前一致） ---- */
CXX14_TEST_STATIC_ASSERT(contains_head_hit,
                         (cxx14::contains<triple, int>::value));
CXX14_TEST_STATIC_ASSERT(index_of_head_hit,
                         (cxx14::index_of<triple, int>::value == 0));
CXX14_TEST_STATIC_ASSERT(index_of_tail_hit,
                         (cxx14::index_of<triple, double>::value == 2));
CXX14_TEST_STATIC_ASSERT(index_of_still_misses,
                         (cxx14::index_of<triple, float>::value == 3));

/* ---- P7：CXX14_TYPELIST_1..8 固定元数宏 ---- */
typedef CXX14_TYPELIST_8(
  int, char, double, long, short, unsigned, float, bool) oct;
CXX14_TEST_STATIC_ASSERT(tl8_size, (cxx14::tuple_size<oct>::value == 8));
CXX14_TEST_STATIC_ASSERT(
  tl8_first,
  (cxx14::detail::same<cxx14::tuple_element<0, oct>::type, int>::value));
CXX14_TEST_STATIC_ASSERT(
  tl8_last,
  (cxx14::detail::same<cxx14::tuple_element<7, oct>::type, bool>::value));
CXX14_TEST_STATIC_ASSERT(tl6_size,
                         (cxx14::tuple_size<CXX14_TYPELIST_6(
                            int, char, double, long, short, unsigned)>::value
                          == 6));
CXX14_TEST_STATIC_ASSERT(
  tl7_size,
  (cxx14::tuple_size<
     CXX14_TYPELIST_7(int, char, double, long, short, unsigned, float)>::value
   == 7));
CXX14_TEST_STATIC_ASSERT(index_of_long_list,
                         (cxx14::index_of<oct, bool>::value == 7));

/* ---- P7：CXX14_TYPELIST(...) 计数入口（1~8 元，扩展小头提供） ---- */
CXX14_TEST_STATIC_ASSERT(
  unified_same_2,
  (cxx14::detail::same<CXX14_TYPELIST(int, char),
                       CXX14_TYPELIST_2(int, char)>::value));
CXX14_TEST_STATIC_ASSERT(unified_size_1,
                         (cxx14::tuple_size<CXX14_TYPELIST(int)>::value == 1));
CXX14_TEST_STATIC_ASSERT(
  unified_size_8,
  (cxx14::tuple_size<CXX14_TYPELIST(
     int, char, double, long, short, unsigned, float, bool)>::value
   == 8));
CXX14_TEST_STATIC_ASSERT(
  unified_same_8,
  (cxx14::detail::same<
    CXX14_TYPELIST(int, char, double, long, short, unsigned, float, bool),
    oct>::value));

/* ==================================================================== */
/* 运行期断言                                                           */
/* ==================================================================== */

int
main()
{
  /* ---- construct 0 元 ---- */
  {
    default_ctor_target *p
      = cxx14::variadic::construct<default_ctor_target,
                                   cxx14::null_type>::apply();
    CXX14_TEST_CHECK(p != 0);
    CXX14_TEST_CHECK(p->value == 7);
    delete p;
  }

  /* ---- construct 1 元 ---- */
  {
    one_arg_target *p
      = cxx14::variadic::construct<one_arg_target,
                                   CXX14_TYPELIST_1(int)>::apply(42);
    CXX14_TEST_CHECK(p != 0);
    CXX14_TEST_CHECK(p->a == 42);
    delete p;
  }

  /* ---- construct 2 元 ---- */
  {
    two_arg_target *p
      = cxx14::variadic::construct<two_arg_target,
                                   CXX14_TYPELIST_2(int, char)>::apply(3, 'x');
    CXX14_TEST_CHECK(p != 0);
    CXX14_TEST_CHECK(p->a == 3);
    CXX14_TEST_CHECK(p->b == 'x');
    delete p;
  }

  /* ---- construct 3 元 ---- */
  {
    three_arg_target *p = cxx14::variadic::construct<
      three_arg_target,
      CXX14_TYPELIST_3(int, char, const char *)>::apply(5, 'y', "hello");
    CXX14_TEST_CHECK(p != 0);
    CXX14_TEST_CHECK(p->a == 5);
    CXX14_TEST_CHECK(p->b == 'y');
    CXX14_TEST_CHECK(p->c != 0 && p->c[0] == 'h');
    delete p;
  }

  /* ---- construct 4~7 元：逐档验证分派命中 ---- */
  {
    four_arg_target *p
      = cxx14::variadic::construct<four_arg_target, four_ints>::apply(
        1, 2, 3, 4);
    CXX14_TEST_CHECK(p != 0);
    CXX14_TEST_CHECK(p->sum == 10);
    delete p;
  }
  {
    five_arg_target *p
      = cxx14::variadic::construct<five_arg_target, five_ints>::apply(
        1, 2, 3, 4, 5);
    CXX14_TEST_CHECK(p != 0);
    CXX14_TEST_CHECK(p->sum == 15);
    delete p;
  }
  {
    six_arg_target *p
      = cxx14::variadic::construct<six_arg_target, six_ints>::apply(
        1, 2, 3, 4, 5, 6);
    CXX14_TEST_CHECK(p != 0);
    CXX14_TEST_CHECK(p->sum == 21);
    delete p;
  }
  {
    seven_arg_target *p
      = cxx14::variadic::construct<seven_arg_target, seven_ints>::apply(
        1, 2, 3, 4, 5, 6, 7);
    CXX14_TEST_CHECK(p != 0);
    CXX14_TEST_CHECK(p->sum == 28);
    delete p;
  }

  /* ---- construct 8 元（上限） ---- */
  {
    eight_arg_target *p
      = cxx14::variadic::construct<eight_arg_target, eight_ints>::apply(
        1, 2, 3, 4, 5, 6, 7, 8);
    CXX14_TEST_CHECK(p != 0);
    CXX14_TEST_CHECK(p->sum == 36);
    delete p;
  }

  /* ---- tag 形态透传：const tag<X>& 原样转交，未被复制 ---- */
  {
    payload v(99);
    cxx14::tag<payload> t(v);
    tag_consumer *p
      = cxx14::variadic::construct<tag_consumer, tag_arg_list>::apply(t);
    CXX14_TEST_CHECK(p != 0);
    CXX14_TEST_CHECK(p->got == 99);
    CXX14_TEST_CHECK(p->seen_tag == &t);
    delete p;
  }

  /* ---- 不可拷贝实参：证明 apply 只做 const& 绑定 ---- */
  {
    noncopyable nc(11);
    takes_noncopyable *p
      = cxx14::variadic::construct<takes_noncopyable,
                                   CXX14_TYPELIST_1(noncopyable)>::apply(nc);
    CXX14_TEST_CHECK(p != 0);
    CXX14_TEST_CHECK(p->v == 11);
    delete p;
  }

  /* ---- in_place：在 raw 内存上就地构造 ---- */
  {
    void *raw = ::operator new(sizeof(default_ctor_target));
    default_ctor_target *p
      = cxx14::variadic::construct<default_ctor_target,
                                   cxx14::null_type>::in_place(raw);
    CXX14_TEST_CHECK(p == raw);
    CXX14_TEST_CHECK(p->value == 7);
    p->~default_ctor_target();
    ::operator delete(raw);
  }
  {
    void *raw = ::operator new(sizeof(two_arg_target));
    two_arg_target *p
      = cxx14::variadic::construct<two_arg_target,
                                   CXX14_TYPELIST_2(int, char)>::in_place(raw,
                                                                          8,
                                                                          'z');
    CXX14_TEST_CHECK(p == raw);
    CXX14_TEST_CHECK(p->a == 8);
    CXX14_TEST_CHECK(p->b == 'z');
    p->~two_arg_target();
    ::operator delete(raw);
  }

  std::printf("variadic_test: all compile-time and run-time checks passed\n");
  return 0;
}
