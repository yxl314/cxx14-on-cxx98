// ===========================================================================
// iterator_test.cpp —— cxx14::<iterator> 公开模块自测
//
// 覆盖：
//   1. iterator_traits / 五类 tag / 自研迭代器五件套 typedef 矩阵（指针、
//      容器迭代器、reverse_iterator、move_iterator、插入迭代器、流迭代器）；
//   2. distance/advance/next/prev 各 category（input/forward/bidirectional/random）
//   3. reverse_iterator 完整算术与 make_reverse_iterator
//   4. move_iterator 算术、base()、tag 载体解引用、make_move_iterator
//   5. 插入迭代器：back/front/insert_iterator + 三个工厂函数（含 tag 移动赋值）
//   6. 流迭代器：istream_iterator / ostream_iterator / istreambuf_iterator /
//      ostreambuf_iterator（宿主 C++98 iostream seam）
//   7. 范围访问自由函数 begin/end/cbegin/cend/rbegin/rend/crbegin/crend
//      （数组 + 容器）。C 类：C++17 非成员 size/empty/data 不提供，负向测试
//      neg_iterator_nonmember_{size,empty,data}.cpp 覆盖；
//   8. 与真实 std:: 迭代器设施的可观察语义对照（同一 TU 内 C++98 可用部分）。
// 合规备注：D 类 `std::iterator` 基类不提供，负向测试
//   neg_iterator_std_iterator_base.cpp 覆盖。
// ===========================================================================
#include <cxx14/iterator/iterator.hpp>
#include <cxx14/container/container.hpp>

#include <cassert>
#include <cstdio>
#include <cstring>
#include <sstream>
#include <string>
#include <vector>
#include <list>
#include <iterator>

static int g_fail = 0;

#define CHECK(cond)                                                          \
  do                                                                         \
    {                                                                        \
      if (!(cond))                                                           \
        {                                                                    \
          std::printf("FAIL line %d: %s\n", __LINE__, #cond);                \
          ++g_fail;                                                          \
        }                                                                    \
    }                                                                        \
  while (0)

#define CHECK_TYPE(expr, type)                                               \
  do                                                                         \
    {                                                                        \
      bool ok = cxx14::is_same<expr, type>::value;                           \
      if (!ok)                                                               \
        {                                                                    \
          std::printf("FAIL line %d: type mismatch\n", __LINE__);            \
          ++g_fail;                                                          \
        }                                                                    \
    }                                                                        \
  while (0)

// 计数对象：验证 move_iterator 的 tag 载体与插入迭代器不泄漏。
struct Counted
{
  static int live;
  static int copies;
  int v;
  Counted() : v(0) { ++live; }
  explicit Counted(int x) : v(x) { ++live; }
  Counted(const Counted& o) : v(o.v) { ++live; ++copies; }
  Counted& operator=(const Counted& o) { v = o.v; return *this; }
  ~Counted() { --live; }
  bool operator==(const Counted& o) const { return v == o.v; }
  bool operator<(const Counted& o) const { return v < o.v; }
};
int Counted::live = 0;
int Counted::copies = 0;

// ---------------------------------------------------------------------------
// 1. traits / tags / iterator 基类
// ---------------------------------------------------------------------------
static void test_traits()
{
  // 指针特化
  CHECK_TYPE(cxx14::iterator_traits<int*>::iterator_category,
             cxx14::random_access_iterator_tag);
  CHECK_TYPE(cxx14::iterator_traits<int*>::value_type, int);
  CHECK_TYPE(cxx14::iterator_traits<int*>::difference_type, std::ptrdiff_t);
  CHECK_TYPE(cxx14::iterator_traits<int*>::pointer, int*);
  CHECK_TYPE(cxx14::iterator_traits<int*>::reference, int&);
  CHECK_TYPE(cxx14::iterator_traits<const int*>::value_type, int);
  CHECK_TYPE(cxx14::iterator_traits<const int*>::pointer, const int*);
  CHECK_TYPE(cxx14::iterator_traits<const int*>::reference, const int&);

  // 容器迭代器（cxx14::deque / std::list 的 iterator_traits 转发）
  typedef cxx14::deque<int>::iterator DQIt;
  CHECK_TYPE(cxx14::iterator_traits<DQIt>::value_type, int);
  CHECK_TYPE(cxx14::iterator_traits<DQIt>::iterator_category,
             cxx14::random_access_iterator_tag);
  typedef std::list<int>::iterator LIt;
  CHECK_TYPE(cxx14::iterator_traits<LIt>::value_type, int);

  // reverse_iterator / move_iterator 的五件套
  CHECK_TYPE(cxx14::reverse_iterator<int*>::iterator_type, int*);
  CHECK_TYPE(cxx14::reverse_iterator<int*>::iterator_category,
             cxx14::random_access_iterator_tag);
  CHECK_TYPE(cxx14::reverse_iterator<int*>::value_type, int);
  CHECK_TYPE(cxx14::move_iterator<int*>::iterator_type, int*);
  CHECK_TYPE(cxx14::move_iterator<int*>::value_type, int);
  CHECK_TYPE(cxx14::move_iterator<int*>::difference_type, std::ptrdiff_t);

  // iterator 基类（D 类）已删除：自研迭代器改为直接声明五件套 typedef；
  // 负向测试 neg_iterator_std_iterator_base.cpp 证明 cxx14::iterator 不存在。
  // 这里正向验证自研迭代器的五件套（等价于 C++14 源里继承基类得到的 typedef）。
  typedef cxx14::back_insert_iterator<std::vector<int> > BI;
  CHECK_TYPE(BI::iterator_category, cxx14::output_iterator_tag);
  CHECK_TYPE(BI::value_type, void);
  CHECK_TYPE(BI::difference_type, void);
  CHECK_TYPE(BI::pointer, void);
  CHECK_TYPE(BI::reference, void);
  CHECK_TYPE(BI::container_type, std::vector<int>);
  typedef cxx14::istream_iterator<int> ISI;
  CHECK_TYPE(ISI::iterator_category, cxx14::input_iterator_tag);
  CHECK_TYPE(ISI::value_type, int);
  CHECK_TYPE(ISI::difference_type, std::ptrdiff_t);
  CHECK_TYPE(ISI::pointer, const int*);
  CHECK_TYPE(ISI::reference, const int&);
  typedef cxx14::istreambuf_iterator<char> ISBI;
  CHECK_TYPE(ISBI::iterator_category, cxx14::input_iterator_tag);
  CHECK_TYPE(ISBI::value_type, char);
  CHECK_TYPE(ISBI::reference, char);  // LWG 445：_CharT 而非 _CharT&
  typedef cxx14::ostream_iterator<int> OSI;
  CHECK_TYPE(OSI::iterator_category, cxx14::output_iterator_tag);
  CHECK_TYPE(OSI::value_type, void);

  // 标签继承关系
  CHECK((cxx14::is_base_of<cxx14::input_iterator_tag,
                           cxx14::forward_iterator_tag>::value));
  CHECK((cxx14::is_base_of<cxx14::forward_iterator_tag,
                           cxx14::bidirectional_iterator_tag>::value));
  CHECK((cxx14::is_base_of<cxx14::bidirectional_iterator_tag,
                           cxx14::random_access_iterator_tag>::value));

  // __iterator_category
  int arr[3];
  int* arr_p = arr;
  typedef cxx14::iterator_traits<int*>::iterator_category Cat;
  Cat cat = cxx14::__iterator_category(arr_p);
  CHECK((cxx14::is_same<Cat, cxx14::random_access_iterator_tag>::value));
  (void)cat;
}

// ---------------------------------------------------------------------------
// 2. distance / advance / next / prev
// ---------------------------------------------------------------------------
static void test_distance_advance()
{
  // random access：指针与 deque 迭代器
  int arr[7] = {0, 1, 2, 3, 4, 5, 6};
  CHECK(cxx14::distance(arr, arr + 7) == 7);
  int* p = arr;
  cxx14::advance(p, 3);
  CHECK(*p == 3);
  cxx14::advance(p, -2);
  CHECK(*p == 1);
  CHECK(*cxx14::next(arr, 4) == 4);
  CHECK(*cxx14::prev(arr + 6, 5) == 1);

  cxx14::deque<int> d(10, 5);
  CHECK(cxx14::distance(d.begin(), d.end()) == 10);
  cxx14::deque<int>::iterator di = d.begin();
  cxx14::advance(di, 7);
  CHECK(di == d.begin() + 7);
  cxx14::advance(di, -4);
  CHECK(di == d.begin() + 3);
  CHECK(*cxx14::next(d.begin(), 9) == 5);

  // bidirectional（std::list，宿主 C++98 迭代器 tag 互操作路径）
  std::list<int> l;
  for (int i = 0; i < 5; ++i)
    l.push_back(i);
  CHECK(cxx14::distance(l.begin(), l.end()) == 5);
  std::list<int>::iterator li = l.begin();
  cxx14::advance(li, 4);
  CHECK(*li == 4);
  cxx14::advance(li, -3);
  CHECK(*li == 1);
  CHECK(*cxx14::next(l.begin(), 2) == 2);
  CHECK(*cxx14::prev(l.end()) == 4);

  // input（流迭代器）
  std::istringstream in("1 2 3 4");
  cxx14::istream_iterator<int> first(in), last;
  CHECK(cxx14::distance(first, last) == 4);
  std::istringstream in2("5 6 7");
  cxx14::istream_iterator<int> a(in2), b;
  cxx14::advance(a, 2);
  CHECK(*a == 7);
  std::istringstream in5("11 12");
  cxx14::istream_iterator<int> f5(in5), l5;
  CHECK(*cxx14::next(f5, 1) == 12);
  (void)l5;

  // forward（forward_list 迭代器）
  cxx14::forward_list<int> fl;
  fl.push_front(3);
  fl.push_front(2);
  fl.push_front(1);
  CHECK(cxx14::distance(fl.begin(), fl.end()) == 3);
  CHECK(*cxx14::next(fl.begin(), 2) == 3);
}

// ---------------------------------------------------------------------------
// 3. reverse_iterator
// ---------------------------------------------------------------------------
static void test_reverse_iterator()
{
  int arr[6] = {10, 20, 30, 40, 50, 60};
  cxx14::reverse_iterator<int*> r(arr + 6);
  CHECK(*r == 60);
  CHECK(r.base() == arr + 6);
  CHECK(*(r + 2) == 40);
  CHECK(r[1] == 50);
  CHECK(*(r + 1) == 50);  // reverse_iterator: base 前移 ←→ 解引用元素后移
  CHECK(r - r == 0);
  CHECK((r + 3) - r == 3);
  cxx14::reverse_iterator<int*> r2 = cxx14::make_reverse_iterator(arr + 6);
  CHECK(r2 == r);
  CHECK(r2 < cxx14::reverse_iterator<int*>(arr + 5));  // base 更小 → less
  ++r2;
  CHECK(*r2 == 50);
  r2 += 2;
  CHECK(*r2 == 30);
  r2 -= 1;
  CHECK(*r2 == 40);
  --r2;
  CHECK(*r2 == 50);
  r2++;
  CHECK(*r2 == 40);
  r2--;
  CHECK(*r2 == 50);
  // const 与非 const 反向迭代器互操作
  const int* cp = arr;
  cxx14::reverse_iterator<const int*> cr(cp + 6);
  CHECK(*cr == 60);
  CHECK(cr == r);  // 跨类型比较
  CHECK(!(cr != r));
  CHECK(cr.base() == r.base());

  // 容器 reverse_iterator
  cxx14::deque<int> d;
  for (int i = 0; i < 100; ++i)
    d.push_back(i);
  CHECK(*d.rbegin() == 99);
  CHECK(*(d.rend() - 1) == 0);
  CHECK(d.rend() - d.rbegin() == 100);
  cxx14::deque<int>::reverse_iterator rp = d.rbegin();
  cxx14::advance(rp, 10);
  CHECK(*rp == 89);

  // 与 std::reverse_iterator 可观察行为对照（同一数组）
  std::reverse_iterator<int*> sr(arr + 6);
  CHECK(*sr == *r);
  CHECK(*(sr + 3) == *(r + 3));
  CHECK((sr - std::reverse_iterator<int*>(arr)) == (r - cxx14::reverse_iterator<int*>(arr)));
}

// ---------------------------------------------------------------------------
// 4. move_iterator
// ---------------------------------------------------------------------------
static void test_move_iterator()
{
  int arr[4] = {1, 2, 3, 4};
  cxx14::move_iterator<int*> mi(arr);
  cxx14::move_iterator<int*> me(arr + 4);
  CHECK(me - mi == 4);
  CHECK(*mi == 1);            // 非类类型：move() 返回副本
  CHECK(mi[2] == 3);
  CHECK(mi.base() == arr);
  CHECK(mi.operator->() == arr);  // pointer typedef 是底层迭代器（DR680）
  ++mi;
  CHECK(*mi == 2);
  mi += 2;
  CHECK(*mi == 4);
  mi -= 1;
  CHECK(*mi == 3);
  --mi;
  CHECK(*mi == 2);
  CHECK(mi < me);
  CHECK(mi != me);
  CHECK(cxx14::make_move_iterator(arr + 1) == mi);
  mi = cxx14::move_iterator<int*>(arr);
  CHECK(mi == cxx14::make_move_iterator(arr));

  // 类类型：解引用返回 cxx14::tag<Counted>（move 模块载体），不改变源值
  {
    cxx14::deque<Counted> src;
    src.push_back(Counted(1));
    src.push_back(Counted(2));
    src.push_back(Counted(3));
    typedef cxx14::move_iterator<cxx14::deque<Counted>::iterator> MI;
    CHECK_TYPE(MI::reference, cxx14::tag<Counted>);
    MI m(src.begin());
    cxx14::tag<Counted> t = *m;
    CHECK(t.get().v == 1);
    CHECK(src[0].v == 1);       // move() 只标记，不搬
    CHECK(m->v == 1);           // operator-> 返回底层迭代器
    // 由容器的 tag 重载消费（deque::push_back(const tag<value_type>&)）
    cxx14::deque<Counted> dst;
    for (MI it(src.begin()); it != MI(src.end()); ++it)
      dst.push_back(*it);
    CHECK(dst.size() == 3);
    CHECK(dst[0].v == 1 && dst[2].v == 3);
  }
  CHECK(Counted::live == 0);

  // 与 std::move_iterator 可观察行为对照（C++98 宿主无 std::move_iterator，
  // 只对照底层迭代器算术：base() 距离/元素）
  CHECK(mi.base() - arr == 0);
}

// ---------------------------------------------------------------------------
// 5. 插入迭代器
// ---------------------------------------------------------------------------
static void test_insert_iterators()
{
  // back_inserter：cxx14::vector / cxx14::deque / std::list
  cxx14::vector<int> v;
  cxx14::back_insert_iterator<cxx14::vector<int> > bi(v);
  *bi = 1;
  *bi++ = 2;
  CHECK(v.size() == 2 && v[0] == 1 && v[1] == 2);
  cxx14::back_inserter(v) = 3;
  CHECK(v.size() == 3 && v[2] == 3);

  cxx14::deque<int> d;
  cxx14::back_inserter(d) = 7;
  cxx14::back_inserter(d) = 8;
  CHECK(d.size() == 2 && d[0] == 7 && d[1] == 8);

  std::list<int> l;
  cxx14::back_inserter(l) = 4;
  cxx14::back_inserter(l) = 5;
  CHECK(l.size() == 2 && l.back() == 5);

  // front_inserter：cxx14::deque / std::list
  cxx14::deque<int> fd;
  cxx14::front_inserter(fd) = 1;
  cxx14::front_inserter(fd) = 2;
  CHECK(fd[0] == 2 && fd[1] == 1);
  std::list<int> fl;
  cxx14::front_inserter(fl) = 9;
  cxx14::front_inserter(fl) = 8;
  CHECK(fl.front() == 8);

  // insert_iterator：cxx14::deque / std::list
  cxx14::deque<int> id;
  id.push_back(1);
  id.push_back(3);
  cxx14::insert_iterator<cxx14::deque<int> > ii(id, id.begin() + 1);
  *ii = 2;
  CHECK(id.size() == 3 && id[0] == 1 && id[1] == 2 && id[2] == 3);
  cxx14::inserter(id, id.end()) = 4;
  CHECK(id.size() == 4 && id[3] == 4);

  std::list<int> il;
  il.push_back(1);
  il.push_back(3);
  cxx14::insert_iterator<std::list<int> > li(il, ++il.begin());
  *li = 2;
  CHECK(il.size() == 3 && il.front() == 1);

  // tag 移动赋值：类类型元素（容器 tag 重载消费）
  {
    cxx14::deque<Counted> src;
    src.push_back(Counted(5));
    src.push_back(Counted(6));
    cxx14::deque<Counted> dst;
    for (cxx14::deque<Counted>::iterator it = src.begin(); it != src.end(); ++it)
      {
        cxx14::tag<Counted> t(cxx14::move(*it));
        cxx14::back_inserter(dst) = t;
      }
    CHECK(dst.size() == 2 && dst[0].v == 5 && dst[1].v == 6);
  }
  CHECK(Counted::live == 0);

  // 与 std::back_inserter 行为对照（std::vector）
  std::vector<int> sv;
  *std::back_inserter(sv) = 1;
  *std::back_inserter(sv) = 2;
  CHECK(sv.size() == 2 && sv[0] == 1);
  std::vector<int> cv;
  cxx14::back_inserter(cv) = 1;
  cxx14::back_inserter(cv) = 2;
  CHECK(cv.size() == sv.size() && cv[0] == sv[0] && cv[1] == sv[1]);
}

// ---------------------------------------------------------------------------
// 6. 流迭代器
// ---------------------------------------------------------------------------
static void test_stream_iterators()
{
  // istream_iterator<int>
  std::istringstream in("10 20 30");
  cxx14::istream_iterator<int> first(in), last;
  CHECK(first != last);
  CHECK(*first == 10);
  CHECK(*first.operator->() == 10);
  int sum = 0;
  for (; first != last; ++first)
    sum += *first;
  CHECK(sum == 60);

  // 与 std::istream_iterator 对照（宿主 C++98 有）
  std::istringstream in2("4 5 6");
  std::istream_iterator<int> sf(in2), sl;
  cxx14::istream_iterator<int> cf(in2.rdbuf() ? in2 : in2), cl;  // 保持语义简单
  (void)cf;
  (void)cl;
  std::istringstream in3("4 5 6");
  std::istream_iterator<int> s3(in3);
  int ssum = 0;
  for (; s3 != sl; ++s3)
    ssum += *s3;
  std::istringstream in4("4 5 6");
  cxx14::istream_iterator<int> c4(in4), cend4;
  int csum = 0;
  std::size_t n4 = 0;
  for (; c4 != cend4; ++c4, ++n4)
    csum += *c4;
  CHECK(ssum == csum && n4 == 3);

  // istream_iterator<std::string>
  std::istringstream sin("alpha beta gamma");
  cxx14::istream_iterator<std::string> sfirst(sin), slast;
  std::string joined;
  for (; sfirst != slast; ++sfirst)
    joined += *sfirst;
  CHECK(joined == "alphabetagamma");

  // ostream_iterator<int>（带分隔符）
  std::ostringstream out;
  cxx14::ostream_iterator<int> oit(out, ",");
  *oit++ = 1;
  *oit = 2;
  CHECK(out.str() == "1,2,");
  // 对照 std::ostream_iterator
  std::ostringstream sout;
  std::ostream_iterator<int> soit(sout, ",");
  *soit++ = 1;
  *soit = 2;
  CHECK(sout.str() == out.str());

  std::ostringstream out2;
  cxx14::ostream_iterator<int> oit2(out2);
  *oit2 = 42;
  CHECK(out2.str() == "42");

  // istreambuf_iterator<char>
  std::stringstream ss("abcxyz");
  cxx14::istreambuf_iterator<char> ib(ss), ie;
  std::string got;
  for (; ib != ie; ++ib)
    got += *ib;
  CHECK(got == "abcxyz");

  // 与 std::istreambuf_iterator 对照
  std::stringstream ss2("abcxyz");
  std::istreambuf_iterator<char> sib(ss2), sie;
  std::string sgot;
  for (; sib != sie; ++sib)
    sgot += *sib;
  CHECK(sgot == got);

  // ostreambuf_iterator<char>
  std::ostringstream outb;
  cxx14::ostreambuf_iterator<char> ob(outb);
  CHECK(!ob.failed());
  *ob = 'x';
  *ob = 'y';
  CHECK(outb.str() == "xy");
  std::ostringstream outb2;
  std::ostreambuf_iterator<char> sb2(outb2);
  *sb2 = 'x';
  *sb2 = 'y';
  CHECK(outb2.str() == outb.str());

  // 空流 / 结束状态
  std::istringstream empty_in("");
  cxx14::istream_iterator<int> ef(empty_in), ee;
  CHECK(ef == ee);
  std::istringstream empty_chars("");
  cxx14::istreambuf_iterator<char> eb(empty_chars), ebe;
  CHECK(eb == ebe);
}

// ---------------------------------------------------------------------------
// 7. 范围访问自由函数
// ---------------------------------------------------------------------------
static void test_range_access()
{
  // C 类：C++17 非成员 size/empty/data 不提供（负向测试覆盖）；本用例只验证
  // C++14 <iterator> 的 begin/end/cbegin/cend/rbegin/rend/crbegin/crend。
  int arr[5] = {1, 2, 3, 4, 5};
  const int carr[3] = {7, 8, 9};

  CHECK(cxx14::begin(arr) == arr);
  CHECK(cxx14::end(arr) == arr + 5);
  CHECK(cxx14::end(arr) - cxx14::begin(arr) == 5);
  CHECK(*cxx14::cbegin(arr) == 1);
  CHECK(cxx14::cend(arr) == arr + 5);
  CHECK(*cxx14::rbegin(arr) == 5);
  CHECK(*(cxx14::rend(arr) - 1) == 1);
  CHECK(*cxx14::crbegin(arr) == 5);
  CHECK(*(cxx14::crend(arr) - 1) == 1);
  int* arr_b = cxx14::begin(arr);
  CHECK(arr_b == arr);
  const int* arr_cb = cxx14::cbegin(arr);
  CHECK(arr_cb == arr);

  CHECK(cxx14::begin(carr) == carr);
  CHECK(cxx14::end(carr) == carr + 3);
  CHECK(*cxx14::rbegin(carr) == 9);
  const int* carr_b = cxx14::begin(carr);
  CHECK(carr_b == carr);

  // cxx14::array
  cxx14::array<int, 4> a;
  a[0] = 10; a[1] = 20; a[2] = 30; a[3] = 40;
  CHECK(cxx14::begin(a) == a.begin());
  CHECK(cxx14::end(a) == a.end());
  CHECK(a.size() == 4);
  CHECK(!a.empty());
  CHECK(*cxx14::rbegin(a) == 40);
  CHECK(*cxx14::crbegin(a) == 40);

  // cxx14::vector
  cxx14::vector<int> v;
  v.push_back(1); v.push_back(2);
  CHECK(v.size() == 2);
  CHECK(!v.empty());
  CHECK(*cxx14::begin(v) == 1);
  CHECK(*cxx14::rbegin(v) == 2);
  CHECK(cxx14::cend(v) == v.end());
  CHECK(cxx14::end(v) - cxx14::begin(v) == 2);

  // cxx14::deque / list
  cxx14::deque<int> d(3, 5);
  CHECK(d.size() == 3);
  CHECK(!d.empty());
  CHECK(*cxx14::begin(d) == 5);
  CHECK(*cxx14::rbegin(d) == 5);
  cxx14::list<int> l;
  CHECK(l.empty());
  l.push_back(9);
  CHECK(l.size() == 1);
  CHECK(*cxx14::begin(l) == 9);

  // 宿主 std::vector / std::list（容器形态 + 数组）
  std::vector<int> sv;
  sv.push_back(1); sv.push_back(2);
  CHECK(cxx14::begin(sv) == sv.begin());
  CHECK(cxx14::end(sv) == sv.end());
  CHECK(sv.size() == 2);
  CHECK(!sv.empty());
  CHECK(*cxx14::rbegin(sv) == 2);
  CHECK(*cxx14::crbegin(sv) == 2);

  std::list<int> sl;
  sl.push_back(3);
  CHECK(sl.size() == 1);
  CHECK(*cxx14::begin(sl) == 3);

  // 空容器
  cxx14::deque<int> ed;
  CHECK(ed.empty());
  CHECK(ed.size() == 0);
  CHECK(cxx14::begin(ed) == cxx14::end(ed));
}

int main()
{
  test_traits();
  test_distance_advance();
  test_reverse_iterator();
  test_move_iterator();
  test_insert_iterators();
  test_stream_iterators();
  test_range_access();
  CHECK(Counted::live == 0);
  std::printf("iterator_test: %s (fails=%d)\n", g_fail == 0 ? "PASS" : "FAIL",
              g_fail);
  return g_fail == 0 ? 0 : 1;
}
