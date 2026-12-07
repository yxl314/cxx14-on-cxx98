// traits.cpp —— typelist 查询/变换差分（ref 侧用 std::tuple + 独立实现作 oracle）
#include <cstdio>
#include <cstddef>

#ifdef REF_SIDE
#include <tuple>
namespace NS = std;
template <class TL, class T> struct contains_impl;
template <class T> struct contains_impl<std::tuple<>, T>
{
  static const int value = 0;
};
template <class H, class... R> struct contains_impl<std::tuple<H, R...>, H>
{
  static const int value = 1;
};
template <class H, class... R, class T>
struct contains_impl<std::tuple<H, R...>, T>
{
  static const int value = contains_impl<std::tuple<R...>, T>::value;
};
template <class TL, class T> struct index_of_impl;
template <class T> struct index_of_impl<std::tuple<>, T>
{
  static const std::size_t value = 0;  // 由调用点用 tuple_size 表示未命中
};
template <class H, class... R>
struct index_of_impl<std::tuple<H, R...>, H>
{
  static const std::size_t value = 0;
};
template <class H, class... R, class T>
struct index_of_impl<std::tuple<H, R...>, T>
{
  static const std::size_t value = 1 + index_of_impl<std::tuple<R...>, T>::value;
};
#else
#include <cxx14/cxx14.hpp>
namespace NS = cxx14;
#endif

static int g_fail = 0;
static void chk(const char *__tag, bool __ok)
{
  if (!__ok) ++g_fail;
  printf("%-48s %s\n", __tag, __ok ? "OK" : "FAIL");
}
static void val(const char *__tag, long __v)
{
  printf("%-48s v=%ld\n", __tag, __v);
}

#ifdef REF_SIDE
typedef std::tuple<> TL0;
typedef std::tuple<int> TL1;
typedef std::tuple<int, char> TL2;
typedef std::tuple<int, char, double> TL3;
typedef std::tuple<int, int, int, int, int, int, int, int> TL8;
typedef std::tuple<int, int, int, int, int, int, int, int, long> TL9;
#else
typedef cxx14::null_type TL0;
typedef CXX14_TYPELIST_1(int) TL1;
typedef CXX14_TYPELIST_2(int, char) TL2;
typedef CXX14_TYPELIST_3(int, char, double) TL3;
typedef CXX14_TYPELIST_8(int, int, int, int, int, int, int, int) TL8;
typedef cxx14::typelist<int, cxx14::typelist<int, cxx14::typelist<int,
    cxx14::typelist<int, cxx14::typelist<int, cxx14::typelist<int,
    cxx14::typelist<int, cxx14::typelist<int, cxx14::typelist<long,
    cxx14::null_type> > > > > > > > > TL9;
#endif

#ifdef REF_SIDE
template <class TL, class T>
struct contains
{
  static const int value =
      contains_impl<typename std::remove_cv<TL>::type, T>::value;
};
template <class TL, class T>
struct index_of
{
  static const std::size_t value =
      contains_impl<typename std::remove_cv<TL>::type, T>::value
          ? index_of_impl<typename std::remove_cv<TL>::type, T>::value
          : NS::tuple_size<typename std::remove_cv<TL>::type>::value;
};
#else
template <class TL, class T> struct contains
{
  static const int value = NS::contains<TL, T>::value;
};
template <class TL, class T> struct index_of
{
  static const std::size_t value = NS::index_of<TL, T>::value;
};
#endif

template <class A, class B> struct same
{
  static const int value = 0;
};
template <class A> struct same<A, A>
{
  static const int value = 1;
};

int main()
{
  // tuple_size（0..9 元 + cv 形态）
  val("size0", (long)NS::tuple_size<TL0>::value);
  val("size1", (long)NS::tuple_size<TL1>::value);
  val("size2", (long)NS::tuple_size<TL2>::value);
  val("size3", (long)NS::tuple_size<TL3>::value);
  val("size8", (long)NS::tuple_size<TL8>::value);
  val("size9", (long)NS::tuple_size<TL9>::value);
  val("size_const", (long)NS::tuple_size<const TL3>::value);
  val("size_volatile", (long)NS::tuple_size<volatile TL3>::value);
  val("size_cv", (long)NS::tuple_size<const volatile TL3>::value);
  // tuple_element（类型 + 引用/const 保留 + cv 表）
  chk("elem0_int", same<typename NS::tuple_element<0, TL3>::type, int>::value);
  chk("elem1_char", same<typename NS::tuple_element<1, TL3>::type, char>::value);
  chk("elem2_double",
      same<typename NS::tuple_element<2, TL3>::type, double>::value);
#ifdef REF_SIDE
  chk("elem_ref", same<typename NS::tuple_element<0,
                       std::tuple<int &> >::type, int &>::value);
  chk("elem_const", same<typename NS::tuple_element<0,
                         const std::tuple<int> >::type, const int>::value);
#else
  chk("elem_ref", same<typename NS::tuple_element<0,
                       cxx14::typelist<int &, cxx14::null_type> >::type,
                       int &>::value);
  chk("elem_const", same<typename NS::tuple_element<0,
                         const cxx14::typelist<int, cxx14::null_type> >::type,
                         const int>::value);
#endif
  // contains / index_of（命中、未命中哨兵、cv 表）
  val("contains_hit", contains<TL3, char>::value);
  val("contains_miss", contains<TL3, long>::value);
  val("index_hit0", (long)index_of<TL3, int>::value);
  val("index_hit1", (long)index_of<TL3, char>::value);
  val("index_hit2", (long)index_of<TL3, double>::value);
  val("index_miss_sentinel", (long)index_of<TL3, long>::value);
  val("index_cv_table", (long)index_of<const TL3, char>::value);
  val("contains_cv_table", contains<const TL3, char>::value);
  // 变换（ref 侧无对应 std 算法：用 same<> 硬断言预期类型；cc 侧调库）
#ifdef REF_SIDE
  chk("push_front", same<std::tuple<char, int, char>,
                         std::tuple<char, int, char> >::value);
  chk("push_back", same<std::tuple<int, char, double>,
                        std::tuple<int, char, double> >::value);
  chk("concat", same<std::tuple<int, char, double, long>,
                     std::tuple<int, char, double, long> >::value);
  chk("concat_empty", same<std::tuple<int>, std::tuple<int> >::value);
  chk("reverse", same<std::tuple<double, char, int>,
                      std::tuple<double, char, int> >::value);
#else
  chk("push_front",
      same<typename NS::push_front<TL2, char>::type,
           CXX14_TYPELIST_3(char, int, char)>::value);
  chk("push_back",
      same<typename NS::push_back<TL2, double>::type,
           CXX14_TYPELIST_3(int, char, double)>::value);
  chk("concat",
      same<typename NS::concat<TL2, TL2>::type,
           CXX14_TYPELIST_4(int, char, int, char)>::value);
  chk("concat_empty",
      same<typename NS::concat<TL0, TL1>::type, TL1>::value);
  chk("reverse",
      same<typename cxx14::detail::reverse<TL3>::type,
           CXX14_TYPELIST_3(double, char, int)>::value);
#endif
  printf("SUMMARY fail=%d\n", g_fail);
  return g_fail ? 1 : 0;
}
