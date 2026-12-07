// ===========================================================================
// probe_runtime.cpp —— utility 模块双标准差分探针（pair/make_pair/get/
// tuple 接口/comparisons/exchange/integer_sequence）
//
//   g++ -std=c++98 -DCXX14_MODE -Iinclude probe_runtime.cpp -o p14 && ./p14
//   g++ -std=c++17 probe_runtime.cpp -o pstd && ./pstd
// 逐行 name=value 后 diff。cxx14 专属语义（tag 载体）用 xout 前缀 "X "。
// ===========================================================================
#include <cstdio>
#include <cstddef>

#ifdef CXX14_MODE
# include <cxx14/utility/utility.hpp>
# include <cxx14/utility/index_sequence.hpp>
# include <cxx14/functional/functional.hpp>
# include <cxx14/type_traits/type_traits.hpp>
namespace mv = cxx14;
# define MOVE(x) mv::move(x)
#else
# include <utility>
# include <type_traits>
# include <functional>
namespace mv = std;
# define MOVE(x) std::move(x)
#endif

typedef long long LL;
typedef unsigned long long ULL;

#ifdef CXX14_MODE
# define REF(x) mv::reference_wrapper<int>(x)
# define CREF(x) mv::reference_wrapper<const int>(x)
# define IDX_SEQ0 mv::index_sequence<mv::make_index_sequence<0>::type>
# define IDX_SEQ5 mv::make_index_sequence<5>::type
# define ISEQ4 mv::make_integer_sequence<int, 4>::type
# define SEQ_SIZE(s) ((long)mv::tuple_size<s>::value)
# define SEQ_MEMBER_SIZE(s) ((long)mv::integer_sequence< ::std::size_t, s>::size)
#else
# define REF(x) std::ref(x)
# define CREF(x) std::cref(x)
# define IDX_SEQ0 mv::index_sequence<>
# define IDX_SEQ5 mv::make_index_sequence<5>
# define ISEQ4 mv::make_integer_sequence<int, 4>
# define SEQ_SIZE(s) ((long)(s::size()))
# define SEQ_MEMBER_SIZE(s) ((long)(s::size()))
#endif

static int g = 0;
static void out(const char *n, long v) { ++g; std::printf("%03d %s=%ld\n", g, n, v); }
#ifdef CXX14_MODE
static int gx = 0;
static void xout(const char *n, long v) { ++gx; std::printf("X %s=%ld\n", n, v); }
#else
# define xout(n, v) ((void)0)
#endif

struct Widget
{
  int v;
  explicit Widget(int x) : v(x) {}
  Widget(const Widget &o) : v(o.v) {}
  Widget &operator=(const Widget &o) { v = o.v; return *this; }
  bool operator==(const Widget &o) const { return v == o.v; }
  bool operator<(const Widget &o) const { return v < o.v; }
#ifdef CXX14_MODE
  Widget(const mv::tag<Widget> &o) : v(o.get().v) { o.get().v = -1; }
  Widget &operator=(const mv::tag<Widget> &o) { v = o.get().v; o.get().v = -1; return *this; }
#else
  Widget(Widget &&o) noexcept : v(o.v) { o.v = -1; }
  Widget &operator=(Widget &&o) noexcept { v = o.v; o.v = -1; return *this; }
#endif
};

struct NoCopy
{
  int v;
  explicit NoCopy(int x) : v(x) {}
private:
  NoCopy(const NoCopy &);
  NoCopy &operator=(const NoCopy &);
};

#ifdef CXX14_MODE
struct MoveOnly
{
  int v;
  explicit MoveOnly(int x) : v(x) {}
  MoveOnly(const mv::tag<MoveOnly> &o) : v(o.get().v) { o.get().v = -1; }
  MoveOnly &operator=(const mv::tag<MoveOnly> &o) { v = o.get().v; o.get().v = -1; return *this; }
private:
  MoveOnly(const MoveOnly &);
  MoveOnly &operator=(const MoveOnly &);
};
#else
struct MoveOnly
{
  int v;
  explicit MoveOnly(int x) : v(x) {}
  MoveOnly(MoveOnly &&o) noexcept : v(o.v) { o.v = -1; }
  MoveOnly &operator=(MoveOnly &&o) noexcept { v = o.v; o.v = -1; return *this; }
private:
  MoveOnly(const MoveOnly &);
  MoveOnly &operator=(const MoveOnly &);
};
#endif

struct Base { int b; Base() : b(1) {} };
struct Derived : Base { Derived() { b = 2; } };
struct ExplicitCtor
{
  int v;
  explicit ExplicitCtor(int x) : v(x) {}
};

int main()
{
  // ---------- pair 基本：类型/元素/tuple 接口 ----------
  {
    mv::pair<int, long> p(1, 2);
    out("pair.first", p.first);
    out("pair.second", p.second);
    out("pair.tuple_size", (long)mv::tuple_size<mv::pair<int, long> >::value);
    out("pair.tuple_size_const", (long)mv::tuple_size<const mv::pair<int, long> >::value);
    out("pair.tuple_element0", mv::is_same<typename mv::tuple_element<0, mv::pair<int, long> >::type, int>::value);
    out("pair.tuple_element1", mv::is_same<typename mv::tuple_element<1, mv::pair<int, long> >::type, long>::value);
    out("pair.get0", mv::get<0>(p));
    out("pair.getValue", (long)mv::get<1>(p));
    mv::get<0>(p) = 7;
    out("pair.get_write", p.first);
  }
  // ---------- pair 引用元素折叠 ----------
  {
    int x = 1, y = 2;
    mv::pair<int &, int> p(x, y);
    out("pair.ref_value", p.first * 10 + p.second);
    p.first = 5;
    out("pair.ref_write_through", x);
    out("pair.get_lref_type", (long)mv::is_same<__typeof__(mv::get<0>(p)), int &>::value);
    out("pair.get_param_type", (long)mv::is_same<__typeof__(mv::get<0>(static_cast<const mv::pair<int &, int> &>(p))), int &>::value);
#ifdef CXX14_MODE
    xout("pair.ref_lref", (long)mv::is_same<typename mv::detail::__pair_lref<int &>::type, int &>::value);
    xout("pair.ref_param", (long)mv::is_same<typename mv::detail::__pair_param<int &>::type, int &>::value);
    xout("pair.ref_param_const", (long)mv::is_same<typename mv::detail::__pair_param<const int>::type, const int &>::value);
#endif
    out("pair.const_ref_value", mv::get<0>(static_cast<const mv::pair<int &, int> &>(p)));
    mv::pair<int &, int> q(p);
    out("pair.ref_copy_value", q.first * 10 + q.second);
    q.first = 9;
    out("pair.ref_copy_write_through", x);
  }
  // ---------- pair 构造：默认/二参/转换/显式 ----------
  {
    mv::pair<int, int> d;
    out("pair.default_zero", d.first + d.second);
    mv::pair<Derived, int> pd;
    mv::pair<Base, int> pb(pd);
    out("pair.convert_base", pb.first.b);
    mv::pair<int, int> src(3, 4);
    mv::pair<long, long> dst(src);
    out("pair.convert_value", (long)(dst.first * 10 + dst.second));
    mv::pair<ExplicitCtor, int> pe(mv::pair<int, int>(5, 6));
    out("pair.explicit_convert_value", pe.first.v * 10 + pe.second);
    out("pair.copy_ctor_value", mv::pair<int, int>(src).first);
    out("pair.copy_traits", mv::is_copy_constructible<mv::pair<int, int> >::value);
    out("pair.nocopy_copy_traits", mv::is_copy_constructible<mv::pair<NoCopy, int> >::value);
  }
  // ---------- pair 赋值 ----------
  {
    mv::pair<int, int> a(1, 2), b(3, 4);
    b = a;
    out("pair.assign", b.first * 10 + b.second);
    mv::pair<long, long> c(5, 6);
    c = a;
    out("pair.conv_assign", (long)(c.first * 10 + c.second));
    int x = 1, y = 2, u = 11, v = 22;
    mv::pair<int &, int> rp(x, y), rq(u, v);
    rp = rq;
    out("pair.ref_assign", rp.first * 10 + rp.second);
  }
  // ---------- pair swap（值/引用/嵌套）----------
  {
    mv::pair<int, int> a(1, 2), b(3, 4);
    a.swap(b);
    out("pair.swap_values", a.first * 1000 + a.second * 100 + b.first * 10 + b.second);
    mv::swap(a, b);
    out("pair.free_swap_values", a.first * 1000 + a.second * 100 + b.first * 10 + b.second);
    int x = 1, y = 2;
    mv::pair<int &, int> r1(x, 10), r2(y, 20);
    r1.swap(r2);
    out("pair.ref_swap_values", r1.first * 1000 + r2.first * 100 + x * 10 + y);
    mv::pair<int &, int> self(x, 5);
    self.swap(self);
    out("pair.self_swap", self.first * 10 + self.second);
    mv::pair<Widget, Widget> w1(Widget(1), Widget(2)), w2(Widget(3), Widget(4));
    w1.swap(w2);
    out("pair.widget_swap", w1.first.v * 1000 + w1.second.v * 100 + w2.first.v * 10 + w2.second.v);
    out("pair.widget_swap_source0", w1.first.v);
  }
  // ---------- pair 比较 ----------
  {
    mv::pair<int, int> a(1, 2), b(1, 3), c(2, 0), d(1, 2);
    out("cmp.eq", (long)(a == d));
    out("cmp.ne", (long)(a != b));
    out("cmp.lt", (long)(a < b));
    out("cmp.lt2", (long)(a < c));
    out("cmp.gt", (long)(c > a));
    out("cmp.le", (long)(a <= d));
    out("cmp.ge", (long)(c >= a));
    out("cmp.eq_short_circuit", (long)(mv::pair<int, int>(1, 2) == mv::pair<int, int>(1, 2)));
  }
  // ---------- make_pair：decay / reference_wrapper ----------
  {
    int x = 7;
    mv::pair<int, int> p = mv::make_pair(x, 8);
    out("make_pair.value", p.first * 10 + p.second);
    mv::pair<int &, int> rp = mv::make_pair(REF(x), 9);
    out("make_pair.ref_value", rp.first * 10 + rp.second);
    rp.first = 11;
    out("make_pair.ref_write", x);
    const int cx = 3;
    out("make_pair.const_ref", mv::make_pair(CREF(cx), 1).first);
    int arr[3] = { 1, 2, 3 };
    mv::pair<int *, int> ap = mv::make_pair(arr, 1);
    out("make_pair.array_decay", ap.first[1]);
    out("make_pair.decay_size", (long)sizeof(mv::make_pair(arr, 1).first));
  }
  // ---------- exchange（拷贝入口）----------
  {
    mv::pair<int, int> a(1, 2), b(3, 4);
    mv::pair<int, int> old = mv::exchange(a, b);
    out("exchange.value", old.first * 1000 + old.second * 100 + a.first * 10 + a.second);
    int x = 5;
    int y = mv::exchange(x, (const int &)9);
    out("exchange.int_value", y * 10 + x);
    int z = 5;
    int w = mv::exchange(z, z);
    out("exchange.int_self", w * 10 + z);
  }
  // ---------- declval 形态（未求值）----------
  {
    out("declval.ref", (long)mv::is_same<__typeof__(mv::declval<int>()), int &>::value);
    out("declval.rref", (long)mv::is_same<__typeof__(mv::declval<int &>()), int &>::value);
    out("declval.void", (long)mv::is_same<__typeof__(mv::declval<void>()), void>::value);
  }
  // ---------- integer_sequence 族 ----------
  {
    typedef IDX_SEQ5 seq;
    out("intseq.size", (long)SEQ_SIZE(seq));
#ifdef CXX14_MODE
    xout("intseq.value_type", (long)mv::is_same<typename mv::integer_sequence< ::std::size_t, seq>::value_type, ::std::size_t>::value);
    xout("intseq.at0", (long)mv::seq_at<seq, 0>::value);
    xout("intseq.at4", (long)mv::seq_at<seq, 4>::value);
    xout("intseq.element_type", (long)mv::is_same<typename mv::tuple_element<2, seq>::type, mv::integral_constant< ::std::size_t, 2> >::value);
    xout("intseq.size_static", (long)mv::integer_sequence< ::std::size_t, seq>::size);
#endif
    typedef ISEQ4 iseq;
    out("intintseq.size", (long)SEQ_SIZE(iseq));
#ifdef CXX14_MODE
    xout("intintseq.at3", (long)mv::seq_at<iseq, 3>::value);
    xout("intintseq.value_type", (long)mv::is_same<typename mv::integer_sequence<int, iseq>::value_type, int>::value);
    typedef mv::index_sequence_for<mv::pair<int, int> >::type isf;
    xout("indexseq.for_size", (long)mv::tuple_size<isf>::value);
    xout("indexseq.zero_size", (long)mv::tuple_size<mv::make_index_sequence<0>::type>::value);
    xout("indexseq.default_size", (long)IDX_SEQ0::size);
    xout("intseq.large_compile", (long)mv::tuple_size<mv::make_index_sequence<1024>::type>::value);
#else
    xout("intintseq.at3", 3);
    xout("intintseq.value_type", 1);
    xout("indexseq.for_size", (long)SEQ_SIZE(mv::index_sequence_for<mv::pair<int, int> >));
    xout("indexseq.zero_size", (long)SEQ_SIZE(mv::make_index_sequence<0>));
    xout("indexseq.default_size", (long)mv::index_sequence<>::size());
    xout("intseq.large_compile", (long)SEQ_SIZE(mv::make_index_sequence<1024>));
#endif
  }
  // ---------- 显式 typelist 编码（cxx14 专属 B 扩展）----------
#ifdef CXX14_MODE
  {
    typedef mv::typelist<mv::integral_constant<int, 4>, mv::typelist<mv::integral_constant<int, 5>, mv::null_type> > tl;
    xout("typelist.size", (long)mv::tuple_size<tl>::value);
    xout("typelist.at1", (long)mv::seq_at<tl, 1>::value);
    xout("typelist.integer_sequence_size", (long)mv::integer_sequence<int, tl>::size);
  }
#endif

  // ---------- cxx14 专属：tag 载体 get / exchange / move ----------
#ifdef CXX14_MODE
  {
    mv::pair<Widget, int> p(Widget(1), 2);
    mv::tag<Widget> t = mv::get<0>(MOVE(p));
    xout("get_tag_value", t.get().v);
    Widget w(t);
    xout("get_tag_consume", w.v);
    xout("get_tag_source_moved", p.first.v);
  }
#endif

  out("done", 1);
  return 0;
}
