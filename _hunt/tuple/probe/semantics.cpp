// semantics.cpp —— tuple 运行时语义差分（同源码 std C++14 vs cxx14 C++98）
#include <cstdio>
#include <cstddef>

#ifdef REF_SIDE
#include <tuple>
#include <utility>
#include <functional>
namespace NS = std;
#define MOVE(x) std::move(x)
#else
#include <cxx14/cxx14.hpp>
#include <cxx14/tuple/tuple.hpp>
namespace NS = cxx14;
#define MOVE(x) cxx14::move(x)
#endif

static unsigned long g_h = 1469598103UL;
static void mix(long __v) { g_h = (g_h ^ (unsigned long)__v) * 1099511628211UL; }
static void fin(const char *__tag) { printf("%s h=%lu\n", __tag, g_h); g_h = 1469598103UL; }

struct Empty {};
struct Cmp { int v; Cmp(int x = 0) : v(x) {} };
static bool operator<(const Cmp &a, const Cmp &b) { return a.v < b.v; }
static bool operator==(const Cmp &a, const Cmp &b) { return a.v == b.v; }

int main()
{
  // 1) 基础 get / set
  {
    NS::tuple<int, double, char> t(1, 2.5, 'x');
    mix(NS::get<0>(t));
    mix((long)NS::get<1>(t));
    mix(NS::get<2>(t));
    NS::get<0>(t) = 11;
    NS::get<1>(t) = 3.5;
    NS::get<2>(t) = 'y';
    mix(NS::get<0>(t));
    fin("basic-get-set");
  }
  // 2) 拷贝 / 转换 / 赋值 / 自赋值
  {
    NS::tuple<int, double> a(1, 2.0);
    NS::tuple<int, double> b(a);
    NS::tuple<long, float> c(b);
    c = b;
    c = c;
    mix(NS::get<0>(c));
    mix((long)NS::get<1>(c));
    fin("copy-convert-assign");
  }
  // 3) tag 移动（源被搬空）
  {
    NS::tuple<int, double> a(5, 6.5);
    NS::tuple<int, double> b(MOVE(a));
    mix(NS::get<0>(b));
    mix((long)NS::get<1>(b));
    mix(NS::get<0>(a));  // moved-from：契约 -1/空
    mix((long)NS::get<1>(a));
    NS::tuple<int, double> c(7, 8.5);
    c = MOVE(b);
    mix(NS::get<0>(c));
    mix((long)NS::get<1>(c));
    fin("tag-move");
  }
  // 4) 比较（字典序 + 短路观察）
  {
    NS::tuple<int, char> a(1, 'a'), b(1, 'b'), c(2, 'a');
    mix((int)(a == b));
    mix((int)(a != b));
    mix((int)(a < b));
    mix((int)(a <= b));
    mix((int)(a > b));
    mix((int)(a >= b));
    mix((int)(a < c));
    mix((int)(c > a));
    NS::tuple<Cmp, Cmp> p(Cmp(1), Cmp(2)), q(Cmp(1), Cmp(3));
    mix((int)(p < q));
    mix((int)(p == q));
    fin("compare");
  }
  // 5) swap 成员 / 自由 / 空 tuple
  {
    NS::tuple<int, double> a(1, 2.0), b(3, 4.0);
    a.swap(b);
    mix(NS::get<0>(a));
    mix((long)NS::get<1>(a));
    mix(NS::get<0>(b));
    NS::swap(a, b);
    mix(NS::get<0>(a));
    NS::tuple<> e1, e2;
    e1.swap(e2);
    NS::swap(e1, e2);
    mix((long)sizeof(e1));
    fin("swap");
  }
  // 6) make_tuple / tie / forward_as_tuple / ignore
  {
    NS::tuple<int, double, char> t = NS::make_tuple(3, 4.5, 'z');
    mix(NS::get<0>(t));
    mix((long)NS::get<1>(t));
    mix(NS::get<2>(t));
    int a = 0;
    double d = 0;
    char ch = 0;
    NS::tie(a, d, ch) = t;
    mix(a);
    mix((long)d);
    mix(ch);
    int b = 0;
    NS::tie(b, NS::ignore) = NS::make_tuple(9, 10);
    mix(b);
    NS::ignore = 123;
    int x = 1;
    double y = 2.0;
    NS::tuple<int &, double &> f = NS::forward_as_tuple(x, y);
    NS::get<0>(f) = 7;
    mix(x);
    fin("make-tie-forward-ignore");
  }
  // 7) tuple_cat（值/引用/const/空源）
  {
    NS::tuple<int, char> a(1, 'a');
    NS::tuple<double> b(2.5);
    NS::tuple<int, char, double> c = NS::tuple_cat(a, b);
    mix(NS::get<0>(c));
    mix(NS::get<1>(c));
    mix((long)NS::get<2>(c));
    int x = 3;
    NS::tuple<int &> r(x);
    NS::tuple<int &> r2 = NS::tuple_cat(r);
    NS::get<0>(r2) = 9;  // 写穿源
    mix(x);
    const int cx = 4;
    NS::tuple<const int &> cr(cx);
    NS::tuple<const int &> cr2 = NS::tuple_cat(cr);
    mix(NS::get<0>(cr2));
    NS::tuple<> e;
    NS::tuple<int> v(5);
    NS::tuple<int> v2 = NS::tuple_cat(e, v);
    mix(NS::get<0>(v2));
    NS::tuple<> e2 = NS::tuple_cat();
    mix((long)sizeof(e2));
    fin("cat");
  }
  // 8) 引用 / const 元素身份
  {
    int x = 5;
    NS::tuple<int &> t(x);
    NS::get<0>(t) = 6;
    mix(x);
    NS::tuple<int &> t2(t);
    NS::get<0>(t2) = 7;
    mix(x);
    NS::tuple<const int> ct(8);
    mix(NS::get<0>(ct));
    fin("reference-const");
  }
  // 9) pair 互操作 / piecewise
  {
    NS::pair<int, double> p(1, 2.0);
    NS::tuple<int, double> t(p);
    mix(NS::get<0>(t));
    mix((long)NS::get<1>(t));
    t = p;
    NS::get<0>(p) = 3;
    mix(p.first);
    NS::pair<int, double> q(4, 5.0);
    NS::swap(p, q);
    mix(p.first);
    mix(q.first);
    /* pair 的 piecewise 构造属 utility 模块 D 类边界（本库不提供，负向
       neg_piecewise_pair_ctor_not_provided.cpp 锁定）；tuple 侧只保证
       piecewise_construct_t 类型可见（见 api_compat piecewise_visible）。 */
    fin("pair");
  }
  // 10) 嵌套 / 8 元 / get<T>
  {
    NS::tuple<NS::tuple<int, char>, double> t(NS::make_tuple(1, 'a'), 2.0);
    mix(NS::get<0>(NS::get<0>(t)));
    mix(NS::get<1>(NS::get<0>(t)));
    mix((long)NS::get<1>(t));
    NS::tuple<int, int, int, int, int, int, int, char> t8(
        1, 2, 3, 4, 5, 6, 7, 'z');
    mix(NS::get<7>(t8));
    mix(NS::get<3>(t8));
    NS::tuple<int, double> t9(11, 12.5);
    mix(NS::get<double>(t9));
    mix(NS::get<int>(t9));
    fin("nested-arity-get");
  }
  // 11) 空 tuple 比较
  {
    NS::tuple<> a, b;
    mix((int)(a == b));
    mix((int)(a <= b));
    mix((int)sizeof(a));
    fin("empty");
  }
  printf("SUMMARY ok\n");
  return 0;
}
