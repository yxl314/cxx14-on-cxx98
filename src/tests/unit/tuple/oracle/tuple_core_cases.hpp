#ifndef CXX14_TESTS_TUPLE_CORE_CASES_HPP
#define CXX14_TESTS_TUPLE_CORE_CASES_HPP 1

/* ===========================================================================
 * tuple 模块 oracle 组 1（核心值语义）共享声明 / 类型 / 用例函数。
 *
 * 两侧：
 *   被测侧 memory 风格：tuple_core_oracle_test.cpp（-std=c++98，namespace TUP = cxx14）
 *   参考侧：oracle/tuple_core_oracle_stdref.cpp（-std=c++14，namespace TUP = std）
 * 同一份用例代码在两侧各自求值，运行期逐项比对（名字 + int 值）。
 * 本文件必须是纯 C++98 语法（两侧都可编译）。
 *
 * ODR 说明（task-162）：用例函数一律 **static inline**（TU 内链接）。两侧 TU 用
 * 不同 TUP（cxx14 / std）实例化同名不同体的函数；旧实现是全局 inline → 两 TU 的
 * 同名符号在链接期只保留一份（选谁取决于链接顺序/内联决策），MSVC 上导致
 * 「harness 假 PASS、CMake 验收 FAIL」的不可复现差异。static 后每侧各自求值。
 * =========================================================================== */

struct TUPLE_CORE_CASE
{
  const char *name;
  int value;
};

extern "C" const TUPLE_CORE_CASE *tuple_core_std_cases(void);
extern "C" int tuple_core_std_count(void);

struct TupleCorePoint
{
  int x;
  int y;
  TupleCorePoint() : x(0), y(0) {}
  TupleCorePoint(int a, int b) : x(a), y(b) {}
  bool operator==(const TupleCorePoint &o) const
  {
    return x == o.x && y == o.y;
  }
  bool operator<(const TupleCorePoint &o) const
  {
    return x < o.x || (x == o.x && y < o.y);
  }
};

struct TupleCoreEmpty
{
};

/* make_tuple 结果元素类型探测（重载决议） */
static inline int tuple_core_literal_kind(const TUP::tuple<const char *, int> &)
{
  return 1;
}
static inline int tuple_core_literal_kind(const TUP::tuple<char *, int> &) { return 2; }
static inline int tuple_core_array_kind(const TUP::tuple<int *, int> &) { return 1; }
static inline int tuple_core_array_kind(const TUP::tuple<const int *, int> &)
{
  return 2;
}
static inline int tuple_core_ref_kind(const TUP::tuple<int> &) { return 1; }
static inline int tuple_core_ref_kind(const TUP::tuple<int &> &) { return 2; }

/* 用例实现（两侧同一份代码） */
static inline int tuple_core_size_0() { return TUP::tuple_size<TUP::tuple<> >::value; }
static inline int tuple_core_size_1() { return TUP::tuple_size<TUP::tuple<int> >::value; }
static inline int tuple_core_size_2()
{
  return TUP::tuple_size<TUP::tuple<int, double> >::value;
}
static inline int tuple_core_size_3()
{
  return TUP::tuple_size<TUP::tuple<int, int, int> >::value;
}
static inline int tuple_core_size_4()
{
  return TUP::tuple_size<TUP::tuple<int, int, int, int> >::value;
}
static inline int tuple_core_size_5()
{
  return TUP::tuple_size<TUP::tuple<int, int, int, int, int> >::value;
}
static inline int tuple_core_size_6()
{
  return TUP::tuple_size<TUP::tuple<int, int, int, int, int, int> >::value;
}
static inline int tuple_core_size_7()
{
  return TUP::tuple_size<TUP::tuple<int, int, int, int, int, int, int> >::value;
}
static inline int tuple_core_size_8()
{
  return TUP::tuple_size<
      TUP::tuple<int, int, int, int, int, int, int, int> >::value;
}
static inline int tuple_core_elem_0()
{
  return TUP::is_same<TUP::tuple_element<0, TUP::tuple<int, double> >::type,
                      int>::value;
}
static inline int tuple_core_elem_1()
{
  return TUP::is_same<TUP::tuple_element<1, TUP::tuple<int, double> >::type,
                      double>::value;
}
static inline int tuple_core_elem_cv()
{
  return TUP::is_same<
      TUP::tuple_element<0, const TUP::tuple<int, double> >::type,
      const int>::value;
}
static inline int tuple_core_get_0()
{
  TUP::tuple<int> t(1);
  return TUP::get<0>(t);
}
static inline int tuple_core_get_1()
{
  TUP::tuple<int, int> t(1, 2);
  return TUP::get<1>(t);
}
static inline int tuple_core_get_2()
{
  TUP::tuple<int, int, int> t(1, 2, 3);
  return TUP::get<2>(t);
}
static inline int tuple_core_get_3()
{
  TUP::tuple<int, int, int, int> t(1, 2, 3, 4);
  return TUP::get<3>(t);
}
static inline int tuple_core_get_4()
{
  TUP::tuple<int, int, int, int, int> t(1, 2, 3, 4, 5);
  return TUP::get<4>(t);
}
static inline int tuple_core_get_5()
{
  TUP::tuple<int, int, int, int, int, int> t(1, 2, 3, 4, 5, 6);
  return TUP::get<5>(t);
}
static inline int tuple_core_get_6()
{
  TUP::tuple<int, int, int, int, int, int, int> t(1, 2, 3, 4, 5, 6, 7);
  return TUP::get<6>(t);
}
static inline int tuple_core_get_7()
{
  TUP::tuple<int, int, int, int, int, int, int, int> t(1, 2, 3, 4, 5, 6, 7,
                                                       8);
  return TUP::get<7>(t);
}
static inline int tuple_core_get_type_int()
{
  TUP::tuple<int, double> t(1, 2.5);
  return TUP::get<int>(t);
}
static inline int tuple_core_get_type_double()
{
  TUP::tuple<int, double> t(1, 2.5);
  return static_cast<int>(TUP::get<double>(t));
}
static inline int tuple_core_ref_identity()
{
  int x = 1;
  TUP::tuple<int &> t(x);
  return &TUP::get<0>(t) == &x;
}
static inline int tuple_core_ref_write()
{
  int x = 1;
  TUP::tuple<int &> t(x);
  TUP::get<0>(t) = 42;
  return x;
}
static inline int tuple_core_const_element()
{
  TUP::tuple<const int> t(3);
  return TUP::get<0>(t);
}
static inline int tuple_core_empty_size()
{
  return static_cast<int>(sizeof(TUP::tuple<>));
}
static inline int tuple_core_ebo_tuple_int()
{
  return static_cast<int>(sizeof(TUP::tuple<TUP::tuple<>, int>) == sizeof(int));
}
static inline int tuple_core_ebo_empty_int()
{
  return static_cast<int>(
      sizeof(TUP::tuple<TupleCoreEmpty, int>) == sizeof(int));
}
static inline int tuple_core_make_literal()
{
  return tuple_core_literal_kind(TUP::make_tuple("abc", 1));
}
static inline int tuple_core_make_array()
{
  int arr[3] = {1, 2, 3};
  return tuple_core_array_kind(TUP::make_tuple(arr, 2));
}
static inline int tuple_core_make_ref_decay()
{
  int x = 7;
  return tuple_core_ref_kind(TUP::make_tuple(x));
}
static inline int tuple_core_tie_assign()
{
  int a = 0, b = 0;
  TUP::tie(a, b) = TUP::make_tuple(3, 4);
  return a * 10 + b;
}
static inline int tuple_core_tie_ignore()
{
  int a = 0;
  char c = 0;
  TUP::tie(a, TUP::ignore, c) = TUP::make_tuple(7, 8.5, 'q');
  return a * 100 + c;
}
static inline int tuple_core_cat_ref_write()
{
  int x = 1;
  TUP::tuple<int &> t(x);
  TUP::tuple<int &> r = TUP::tuple_cat(t);
  TUP::get<0>(r) = 42;
  return x;
}
static inline int tuple_core_cat_const()
{
  TUP::tuple<const int> t(3);
  TUP::tuple<const int> r = TUP::tuple_cat(t);
  return TUP::is_same<TUP::tuple_element<0, TUP::tuple<const int> >::type,
                      const int>::value &&
         TUP::get<0>(r) == 3;
}
static inline int tuple_core_cat_mixed()
{
  TUP::tuple<char> c('c');
  TUP::tuple<double> d(2.5);
  TUP::tuple<char, double> r = TUP::tuple_cat(c, d);
  return TUP::get<0>(r) == 'c' && TUP::get<1>(r) == 2.5;
}
static inline int tuple_core_cat_empty()
{
  TUP::tuple<> e;
  TUP::tuple<> r = TUP::tuple_cat(e, e);
  return static_cast<int>(sizeof(r)); // 空 tuple 尺寸 1
}
static inline int tuple_core_cat_empty_single()
{
  TUP::tuple<int> r = TUP::tuple_cat(TUP::make_tuple(1), TUP::tuple<>());
  return TUP::get<0>(r);
}
static inline int tuple_core_pair_ctor()
{
  TUP::pair<int, double> p(1, 2.5);
  TUP::tuple<int, double> t(p);
  return TUP::get<0>(t) * 10 + static_cast<int>(TUP::get<1>(t));
}
static inline int tuple_core_pair_assign()
{
  TUP::pair<int, double> p(1, 2.5);
  TUP::tuple<int, double> t(0, 0.0);
  t = p;
  return TUP::get<0>(t);
}
static inline int tuple_core_convert_ctor()
{
  TUP::tuple<int, double> a(1, 2.5);
  TUP::tuple<long, double> b(a);
  return static_cast<int>(TUP::get<0>(b));
}
static inline int tuple_core_convert_assign()
{
  TUP::tuple<int, double> a(1, 2.5);
  TUP::tuple<long, double> b(0, 0.0);
  b = a;
  return static_cast<int>(TUP::get<0>(b));
}
static inline int tuple_core_cmp_eq()
{
  TUP::tuple<int, int> a(1, 2), b(1, 2);
  return a == b;
}
static inline int tuple_core_cmp_lt()
{
  TUP::tuple<int, int> a(1, 2), b(1, 3);
  return a < b;
}
static inline int tuple_core_cmp_le_gt()
{
  TUP::tuple<int, int> a(1, 3), b(1, 2);
  return (a <= b ? 0 : 1) + (a > b ? 2 : 0) + (a >= b ? 4 : 0);
}
static inline int tuple_core_swap_values()
{
  TUP::tuple<int, int> a(1, 2), b(3, 4);
  a.swap(b);
  return TUP::get<0>(a) * 10 + TUP::get<1>(a);
}
static inline int tuple_core_swap_free()
{
  TUP::tuple<int, double> a(1, 2.5), b(3, 4.5);
  TUP::swap(a, b);
  return TUP::get<0>(a) * 10 + static_cast<int>(TUP::get<1>(a));
}
static inline int tuple_core_cv_tuple_size()
{
  return TUP::tuple_size<const TUP::tuple<int, double> >::value;
}
static inline int tuple_core_nested_compare()
{
  TUP::tuple<int, TupleCorePoint> a(1, TupleCorePoint(1, 2));
  TUP::tuple<int, TupleCorePoint> b(1, TupleCorePoint(1, 3));
  return (a < b) && (a != b) && (b > a);
}
static inline int tuple_core_forward_tuple_value()
{
  int x = 5;
  TUP::tuple<int &> t = TUP::forward_as_tuple(x);
  TUP::get<0>(t) = 6;
  return x;
}

#endif /* CXX14_TESTS_TUPLE_CORE_CASES_HPP */
