#ifndef CXX14_TESTS_TUPLE_MISC_CASES_HPP
#define CXX14_TESTS_TUPLE_MISC_CASES_HPP 1

/* task-163（ODR 卫生）：**用例函数**改 static inline（TU 内链接）。两侧 TU 以不同
 * 侧别名（cxx14/std、ct:: 等）实例化同一头 → 用例函数同名不同体，全局 inline
 * 违反 ODR 且判定受链接顺序/内联影响（tuple_core 同模式）。**本文件内的共享
 * 计数/辅助设施保持 inline**（同名同体、函数内 static 跨 TU 共用是设计语义），
 * 不在此列；避免把「共用计数」误改成每 TU 一份。*/

/* 语言侧判定（task-154）：不用 `__cplusplus` —— MSVC 在 `/std:c++14` 下仍为
 * 199711L（除非 /Zc:__cplusplus），会让参考侧走 C++98 分支并引用 cxx14::tag。
 * 由参考侧 TU 定义 TUPLE_MISC_ORACLE_USE_STD 标识 C++14 侧。 */
#if defined(TUPLE_MISC_ORACLE_USE_STD)
# define TUPLE_MISC_ORACLE_CXX14_SIDE 1
#else
# define TUPLE_MISC_ORACLE_CXX14_SIDE 0
#endif

/* ===========================================================================
 * tuple 模块 oracle 组 2（交换/移动/异常安全/ADL/tuple_cat 矩阵）共享资产。
 * 两侧：tuple_misc_oracle_test.cpp（-std=c++98，TUP=cxx14）
 *       oracle/tuple_misc_oracle_stdref.cpp（-std=c++14，TUP=std）
 * 本文件必须是纯 C++98 语法（C++14 侧额外启用 move ctor 分支）。
 * =========================================================================== */

struct TUPLE_MISC_CASE
{
  const char *name;
  int value;
};

extern "C" const TUPLE_MISC_CASE *tuple_misc_std_cases(void);
extern "C" int tuple_misc_std_count(void);

/* ---- 计数类型：构造/拷贝/移动/析构 ---- */
struct TupleTracked
{
  // 计数用内联访问器（每 TU 独立静态；oracle 两侧各自求值，互不干扰）
  static int &constructed() { static int v = 0; return v; }
  static int &copies() { static int v = 0; return v; }
  static int &moves() { static int v = 0; return v; }
  static int &destroyed() { static int v = 0; return v; }
  static int &throw_on_copy() { static int v = 0; return v; }

  int value;

  TupleTracked() : value(0) { ++constructed(); }
  explicit TupleTracked(int v) : value(v) { ++constructed(); }
  TupleTracked(const TupleTracked &o) : value(o.value)
  {
    ++copies();
    if (throw_on_copy() != 0 && copies() == throw_on_copy())
      throw 42;
    ++constructed();
  }
#if TUPLE_MISC_ORACLE_CXX14_SIDE
  TupleTracked(TupleTracked &&o) : value(o.value)
  {
    ++moves();
    ++constructed();
  }
#else
  // C++98 无右值引用：移动入口由 tag 载体承担（TUP = cxx14）
  TupleTracked(const cxx14::tag<TupleTracked> &o) : value(o.get().value)
  {
    ++moves();
    ++constructed();
    o.get().value = -1;
  }
#endif
  ~TupleTracked() { ++destroyed(); }

  TupleTracked &operator=(const TupleTracked &o)
  {
    value = o.value;
    return *this;
  }
#if !TUPLE_MISC_ORACLE_CXX14_SIDE
  TupleTracked &operator=(const cxx14::tag<TupleTracked> &o)
  {
    value = o.get().value;
    o.get().value = -1;
    return *this;
  }
#endif

  static void reset()
  {
    constructed() = 0;
    copies() = 0;
    moves() = 0;
    destroyed() = 0;
    throw_on_copy() = 0;
  }
};

/* ---- move-only 类型（拷贝 private，tag/移动入口可用） ---- */
struct TupleMoveOnly
{
  int value;
  TupleMoveOnly() : value(0) {}
  explicit TupleMoveOnly(int v) : value(v) {}
#if TUPLE_MISC_ORACLE_CXX14_SIDE
  TupleMoveOnly(TupleMoveOnly &&o) : value(o.value) { o.value = -1; }
  TupleMoveOnly &operator=(TupleMoveOnly &&o)
  {
    value = o.value;
    o.value = -1;
    return *this;
  }
#else
  TupleMoveOnly(const cxx14::tag<TupleMoveOnly> &o) : value(o.get().value)
  {
    o.get().value = -1;
  }
  TupleMoveOnly &operator=(const cxx14::tag<TupleMoveOnly> &o)
  {
    value = o.get().value;
    o.get().value = -1;
    return *this;
  }
#endif

private:
  TupleMoveOnly(const TupleMoveOnly &);
  TupleMoveOnly &operator=(const TupleMoveOnly &);
};

/* ---- ADL 定制 swap 类型（拷贝赋值 private） ---- */
struct TupleAdlSwap
{
  int v;
  TupleAdlSwap() : v(0) {}
  explicit TupleAdlSwap(int x) : v(x) {}
  TupleAdlSwap(const TupleAdlSwap &o) : v(o.v) {}

private:
  TupleAdlSwap &operator=(const TupleAdlSwap &);
};

inline int &tuple_misc_adl_swap_calls()
{
  static int v = 0;
  return v;
}
inline void swap(TupleAdlSwap &a, TupleAdlSwap &b)
{
  ++tuple_misc_adl_swap_calls();
  int t = a.v;
  a.v = b.v;
  b.v = t;
}

/* ---- 比较计数类型（短路语义） ---- */
struct TupleCompareCounter
{
  static int &less_calls() { static int v = 0; return v; }
  static int &eq_calls() { static int v = 0; return v; }
  int v;
  TupleCompareCounter() : v(0) {}
  explicit TupleCompareCounter(int x) : v(x) {}
  bool operator<(const TupleCompareCounter &o) const
  {
    ++less_calls();
    return v < o.v;
  }
  bool operator==(const TupleCompareCounter &o) const
  {
    ++eq_calls();
    return v == o.v;
  }
};

struct TupleMiscEmpty
{
};

/* ---- tuple_cat 54 组合矩阵（0~8 元 × 0~8 元，总和 <= 8） ---- */
template <int N>
struct TupleMiscN;
template <>
struct TupleMiscN<0>
{
  typedef TUP::tuple<> type;
  static type make() { return TUP::make_tuple(); }
};
template <>
struct TupleMiscN<1>
{
  typedef TUP::tuple<int> type;
  static type make() { return TUP::make_tuple(1); }
};
template <>
struct TupleMiscN<2>
{
  typedef TUP::tuple<int, int> type;
  static type make() { return TUP::make_tuple(1, 2); }
};
template <>
struct TupleMiscN<3>
{
  typedef TUP::tuple<int, int, int> type;
  static type make() { return TUP::make_tuple(1, 2, 3); }
};
template <>
struct TupleMiscN<4>
{
  typedef TUP::tuple<int, int, int, int> type;
  static type make() { return TUP::make_tuple(1, 2, 3, 4); }
};
template <>
struct TupleMiscN<5>
{
  typedef TUP::tuple<int, int, int, int, int> type;
  static type make() { return TUP::make_tuple(1, 2, 3, 4, 5); }
};
template <>
struct TupleMiscN<6>
{
  typedef TUP::tuple<int, int, int, int, int, int> type;
  static type make() { return TUP::make_tuple(1, 2, 3, 4, 5, 6); }
};
template <>
struct TupleMiscN<7>
{
  typedef TUP::tuple<int, int, int, int, int, int, int> type;
  static type make() { return TUP::make_tuple(1, 2, 3, 4, 5, 6, 7); }
};
template <>
struct TupleMiscN<8>
{
  typedef TUP::tuple<int, int, int, int, int, int, int, int> type;
  static type make() { return TUP::make_tuple(1, 2, 3, 4, 5, 6, 7, 8); }
};

template <typename Tup, int I, int N, int A>
struct TupleMiscCheck
{
  static bool run(const Tup &t)
  {
    return TUP::get<I>(t) == (I < A ? I + 1 : I - A + 1) &&
           TupleMiscCheck<Tup, I + 1, N, A>::run(t);
  }
};
template <typename Tup, int N, int A>
struct TupleMiscCheck<Tup, N, N, A>
{
  static bool run(const Tup &) { return true; }
};

template <int A>
struct TupleMiscSingle
{
  static void fill(int *out, int &idx)
  {
    typedef typename TupleMiscN<A>::type T;
    T t = TupleMiscN<A>::make();
    T r = TUP::tuple_cat(t);
    out[idx++] = TupleMiscCheck<T, 0, A, A>::run(r) ? 1 : 0;
    TupleMiscSingle<A + 1>::fill(out, idx);
  }
};
template <>
struct TupleMiscSingle<9>
{
  static void fill(int *, int &) {}
};

template <int A, int B, bool Done>
struct TupleMiscPairs;
template <int A, int B>
struct TupleMiscPairs<A, B, false>
{
  static void fill(int *out, int &idx)
  {
    typedef typename TupleMiscN<A>::type TA;
    typedef typename TupleMiscN<B>::type TB;
    typedef typename TupleMiscN<A + B>::type TR;
    TA a = TupleMiscN<A>::make();
    TB b = TupleMiscN<B>::make();
    TR r = TUP::tuple_cat(a, b);
    out[idx++] = TupleMiscCheck<TR, 0, A + B, A>::run(r) ? 1 : 0;
    TupleMiscPairs<A, B + 1, (A + B + 1 > 8)>::fill(out, idx);
  }
};
template <int A, int B>
struct TupleMiscPairs<A, B, true>
{
  static void fill(int *, int &) {}
};
template <int A>
struct TupleMiscAllPairs
{
  static void fill(int *out, int &idx)
  {
    TupleMiscPairs<A, 0, false>::fill(out, idx);
    TupleMiscAllPairs<A + 1>::fill(out, idx);
  }
};
template <>
struct TupleMiscAllPairs<9>
{
  static void fill(int *, int &) {}
};

/* 54 个组合的“全部值正确”标志 */
inline void tuple_misc_matrix_fill(int *out)
{
  int idx = 0;
  TupleMiscSingle<0>::fill(out, idx);
  TupleMiscAllPairs<0>::fill(out, idx);
}

extern "C" int tuple_misc_matrix_count(void);

/* ---- 用例实现 ---- */
static inline int tuple_misc_adl_swap()
{
  TupleAdlSwap s1(1), s2(2);
  TUP::tuple<TupleAdlSwap, TupleAdlSwap> a(s1, s2);
  TUP::tuple<TupleAdlSwap, TupleAdlSwap> b(TupleAdlSwap(3),
                                           TupleAdlSwap(4));
  tuple_misc_adl_swap_calls() = 0;
  a.swap(b);
  return tuple_misc_adl_swap_calls();
}

static inline int tuple_misc_move_only_swap()
{
  TupleMoveOnly m1(11), m2(22);
  TUP::tuple<TupleMoveOnly> a(TUP::move(m1));
  TUP::tuple<TupleMoveOnly> b(TUP::move(m2));
  a.swap(b);
  return TUP::get<0>(a).value * 100 + TUP::get<0>(b).value;
}

static inline int tuple_misc_ref_move_identity()
{
  int x = 1;
  TUP::tuple<int &> a(x);
  TUP::tuple<int &> b(TUP::move(a));
  return &TUP::get<0>(b) == &x;
}

static inline int tuple_misc_ref_pair_move_identity()
{
  int x = 1, y = 2;
  TUP::tuple<int &, int &> a(x, y);
  TUP::tuple<int &, int &> b(TUP::move(a));
  return (&TUP::get<0>(b) == &x) + (&TUP::get<1>(b) == &y) * 2;
}

static inline int tuple_misc_convert_move_ctor()
{
  TUP::tuple<int, int> a(3, 4);
  TUP::tuple<long, long> b(TUP::move(a));
  return static_cast<int>(TUP::get<0>(b)) * 10 +
         static_cast<int>(TUP::get<1>(b));
}

static inline int tuple_misc_convert_move_assign()
{
  TUP::tuple<int, int, int> a(1, 2, 3);
  TUP::tuple<long, long, long> b(0, 0, 0);
  b = TUP::move(a);
  return static_cast<int>(TUP::get<2>(b));
}

static inline int tuple_misc_tracked_move_clears_source()
{
  TupleTracked m(5);
  TUP::tuple<TupleTracked> a(TUP::move(m));
  return TUP::get<0>(a).value * 100 + (m.value == -1 ? 1 : 0);
}

static inline int tuple_misc_tracked_lvalue_copy_count()
{
  TupleTracked::reset();
  TupleTracked m(5);
  TUP::tuple<TupleTracked> a(m);
  return TupleTracked::copies();
}

static inline int tuple_misc_tracked_rvalue_move_count()
{
  TupleTracked::reset();
  TupleTracked tmp(5);
  TUP::tuple<TupleTracked> a(TUP::move(tmp));
  return TupleTracked::moves() * 10 + (tmp.value == -1 ? 1 : 0);
}

static inline int tuple_misc_exception_constructed()
{
  TupleTracked::reset();
  TupleTracked a(1);
  TupleTracked::reset();
  TupleTracked::throw_on_copy() = 2;
  try
  {
    TUP::tuple<TupleTracked, TupleTracked> t(a, a);
  }
  catch (int)
  {
    return TupleTracked::constructed();
  }
  return -1;
}

inline int tuple_misc_exception_destroyed()
{
  return TupleTracked::destroyed();
}

static inline int tuple_misc_ebo_same_type_distinct()
{
  TUP::tuple<TupleMiscEmpty, TupleMiscEmpty> t;
  return &TUP::get<0>(t) != &TUP::get<1>(t);
}

static inline int tuple_misc_empty_size()
{
  return static_cast<int>(sizeof(TUP::tuple<>));
}

static inline int tuple_misc_compare_short_circuit()
{
  TupleCompareCounter::less_calls() = 0;
  TupleCompareCounter::eq_calls() = 0;
  TUP::tuple<TupleCompareCounter, TupleCompareCounter> a(
      TupleCompareCounter(1), TupleCompareCounter(2));
  TUP::tuple<TupleCompareCounter, TupleCompareCounter> b(
      TupleCompareCounter(2), TupleCompareCounter(0));
  const bool lt = a < b; // 第 0 个元素已决定：只调 1 次 operator<
  return lt && TupleCompareCounter::less_calls() == 1;
}

static inline int tuple_misc_compare_second_element()
{
  TupleCompareCounter::less_calls() = 0;
  TupleCompareCounter::eq_calls() = 0;
  TUP::tuple<TupleCompareCounter, TupleCompareCounter> a(
      TupleCompareCounter(1), TupleCompareCounter(2));
  TUP::tuple<TupleCompareCounter, TupleCompareCounter> b(
      TupleCompareCounter(1), TupleCompareCounter(3));
  const bool lt = a < b; // 相等后比较第二个元素
  return lt && TupleCompareCounter::less_calls() >= 2;
}

static inline int tuple_misc_cat_ref_write()
{
  int x = 1;
  TUP::tuple<int &> t(x);
  TUP::tuple<int &> r = TUP::tuple_cat(t);
  TUP::get<0>(r) = 42;
  return x;
}

static inline int tuple_misc_cat_const_keep()
{
  TUP::tuple<const int> t(3);
  TUP::tuple<const int> r = TUP::tuple_cat(t);
  return TUP::is_same<TUP::tuple_element<0, TUP::tuple<const int> >::type,
                      const int>::value &&
         TUP::get<0>(r) == 3;
}

static inline int tuple_misc_swap_values()
{
  TUP::tuple<int, int> a(1, 2), b(3, 4);
  TUP::swap(a, b);
  return TUP::get<0>(a) * 10 + TUP::get<1>(a);
}

#endif /* CXX14_TESTS_TUPLE_MISC_CASES_HPP */
