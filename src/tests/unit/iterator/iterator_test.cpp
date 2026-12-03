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
#include <gtest/gtest.h>
#include <cxx14/iterator/iterator.hpp>
#include <cxx14/container/container.hpp>

#include <cassert>
#include <cstdio>
#include <cstring>
#include <sstream>
#include <string>
#include <valarray>
#include <vector>
#include <list>
#include <iterator>

// 五件套 typedef 矩阵断言：gtest 运行期断言 + is_same 负载。
// 两处括号保护模板实参里的逗号不被预处理器拆成多参数；!! 把 C++98 的
// static const trait 值转成 bool 纯右值，避免 gtest 以 const T& 形参绑定它
// 而 odr-use（C++98 类内初始化无类外定义，-O0 链接会报未定义引用）。
#define CHECK_TYPE(expr, type) \
  EXPECT_TRUE(!!(cxx14::is_same<expr, type>::value))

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
TEST(Iterator, traits)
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
  EXPECT_TRUE(!!(cxx14::is_base_of<cxx14::input_iterator_tag,
                           cxx14::forward_iterator_tag>::value));
  EXPECT_TRUE(!!(cxx14::is_base_of<cxx14::forward_iterator_tag,
                           cxx14::bidirectional_iterator_tag>::value));
  EXPECT_TRUE(!!(cxx14::is_base_of<cxx14::bidirectional_iterator_tag,
                           cxx14::random_access_iterator_tag>::value));

  // __iterator_category
  int arr[3];
  int* arr_p = arr;
  typedef cxx14::iterator_traits<int*>::iterator_category Cat;
  Cat cat = cxx14::__iterator_category(arr_p);
  EXPECT_TRUE(!!(cxx14::is_same<Cat, cxx14::random_access_iterator_tag>::value));
  (void)cat;
}

// ---------------------------------------------------------------------------
// 2. distance / advance / next / prev
// ---------------------------------------------------------------------------
TEST(Iterator, distance_advance)
{
  // random access：指针与 deque 迭代器
  int arr[7] = {0, 1, 2, 3, 4, 5, 6};
  EXPECT_TRUE(cxx14::distance(arr, arr + 7) == 7);
  int* p = arr;
  cxx14::advance(p, 3);
  EXPECT_TRUE(*p == 3);
  cxx14::advance(p, -2);
  EXPECT_TRUE(*p == 1);
  EXPECT_TRUE(*cxx14::next(arr, 4) == 4);
  EXPECT_TRUE(*cxx14::prev(arr + 6, 5) == 1);

  cxx14::deque<int> d(10, 5);
  EXPECT_TRUE(cxx14::distance(d.begin(), d.end()) == 10);
  cxx14::deque<int>::iterator di = d.begin();
  cxx14::advance(di, 7);
  EXPECT_TRUE(di == d.begin() + 7);
  cxx14::advance(di, -4);
  EXPECT_TRUE(di == d.begin() + 3);
  EXPECT_TRUE(*cxx14::next(d.begin(), 9) == 5);

  // bidirectional（std::list，宿主 C++98 迭代器 tag 互操作路径）
  std::list<int> l;
  for (int i = 0; i < 5; ++i)
    l.push_back(i);
  EXPECT_TRUE(cxx14::distance(l.begin(), l.end()) == 5);
  std::list<int>::iterator li = l.begin();
  cxx14::advance(li, 4);
  EXPECT_TRUE(*li == 4);
  cxx14::advance(li, -3);
  EXPECT_TRUE(*li == 1);
  EXPECT_TRUE(*cxx14::next(l.begin(), 2) == 2);
  EXPECT_TRUE(*cxx14::prev(l.end()) == 4);

  // input（流迭代器）
  std::istringstream in("1 2 3 4");
  cxx14::istream_iterator<int> first(in), last;
  EXPECT_TRUE(cxx14::distance(first, last) == 4);
  std::istringstream in2("5 6 7");
  cxx14::istream_iterator<int> a(in2), b;
  cxx14::advance(a, 2);
  EXPECT_TRUE(*a == 7);
  std::istringstream in5("11 12");
  cxx14::istream_iterator<int> f5(in5), l5;
  EXPECT_TRUE(*cxx14::next(f5, 1) == 12);
  (void)l5;

  // forward（forward_list 迭代器）
  cxx14::forward_list<int> fl;
  fl.push_front(3);
  fl.push_front(2);
  fl.push_front(1);
  EXPECT_TRUE(cxx14::distance(fl.begin(), fl.end()) == 3);
  EXPECT_TRUE(*cxx14::next(fl.begin(), 2) == 3);
}

// ---------------------------------------------------------------------------
// 3. reverse_iterator
// ---------------------------------------------------------------------------
TEST(Iterator, reverse_iterator)
{
  int arr[6] = {10, 20, 30, 40, 50, 60};
  cxx14::reverse_iterator<int*> r(arr + 6);
  EXPECT_TRUE(*r == 60);
  EXPECT_TRUE(r.base() == arr + 6);
  EXPECT_TRUE(*(r + 2) == 40);
  EXPECT_TRUE(r[1] == 50);
  EXPECT_TRUE(*(r + 1) == 50);  // reverse_iterator: base 前移 ←→ 解引用元素后移
  EXPECT_TRUE(r - r == 0);
  EXPECT_TRUE((r + 3) - r == 3);
  cxx14::reverse_iterator<int*> r2 = cxx14::make_reverse_iterator(arr + 6);
  EXPECT_TRUE(r2 == r);
  EXPECT_TRUE(r2 < cxx14::reverse_iterator<int*>(arr + 5));  // base 更小 → less
  ++r2;
  EXPECT_TRUE(*r2 == 50);
  r2 += 2;
  EXPECT_TRUE(*r2 == 30);
  r2 -= 1;
  EXPECT_TRUE(*r2 == 40);
  --r2;
  EXPECT_TRUE(*r2 == 50);
  r2++;
  EXPECT_TRUE(*r2 == 40);
  r2--;
  EXPECT_TRUE(*r2 == 50);
  // const 与非 const 反向迭代器互操作
  const int* cp = arr;
  cxx14::reverse_iterator<const int*> cr(cp + 6);
  EXPECT_TRUE(*cr == 60);
  EXPECT_TRUE(cr == r);  // 跨类型比较
  EXPECT_TRUE(!(cr != r));
  EXPECT_TRUE(cr.base() == r.base());

  // 容器 reverse_iterator
  cxx14::deque<int> d;
  for (int i = 0; i < 100; ++i)
    d.push_back(i);
  EXPECT_TRUE(*d.rbegin() == 99);
  EXPECT_TRUE(*(d.rend() - 1) == 0);
  EXPECT_TRUE(d.rend() - d.rbegin() == 100);
  cxx14::deque<int>::reverse_iterator rp = d.rbegin();
  cxx14::advance(rp, 10);
  EXPECT_TRUE(*rp == 89);

  // 与 std::reverse_iterator 可观察行为对照（同一数组）
  std::reverse_iterator<int*> sr(arr + 6);
  EXPECT_TRUE(*sr == *r);
  EXPECT_TRUE(*(sr + 3) == *(r + 3));
  EXPECT_TRUE((sr - std::reverse_iterator<int*>(arr)) == (r - cxx14::reverse_iterator<int*>(arr)));
}

// ---------------------------------------------------------------------------
// 4. move_iterator
// ---------------------------------------------------------------------------
TEST(Iterator, move_iterator)
{
  int arr[4] = {1, 2, 3, 4};
  cxx14::move_iterator<int*> mi(arr);
  cxx14::move_iterator<int*> me(arr + 4);
  EXPECT_TRUE(me - mi == 4);
  EXPECT_TRUE(*mi == 1);            // 非类类型：move() 返回副本
  EXPECT_TRUE(mi[2] == 3);
  EXPECT_TRUE(mi.base() == arr);
  EXPECT_TRUE(mi.operator->() == arr);  // pointer typedef 是底层迭代器（DR680）
  ++mi;
  EXPECT_TRUE(*mi == 2);
  mi += 2;
  EXPECT_TRUE(*mi == 4);
  mi -= 1;
  EXPECT_TRUE(*mi == 3);
  --mi;
  EXPECT_TRUE(*mi == 2);
  EXPECT_TRUE(mi < me);
  EXPECT_TRUE(mi != me);
  EXPECT_TRUE(cxx14::make_move_iterator(arr + 1) == mi);
  mi = cxx14::move_iterator<int*>(arr);
  EXPECT_TRUE(mi == cxx14::make_move_iterator(arr));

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
    EXPECT_TRUE(t.get().v == 1);
    EXPECT_TRUE(src[0].v == 1);       // move() 只标记，不搬
    EXPECT_TRUE(m->v == 1);           // operator-> 返回底层迭代器
    // 由容器的 tag 重载消费（deque::push_back(const tag<value_type>&)）
    cxx14::deque<Counted> dst;
    for (MI it(src.begin()); it != MI(src.end()); ++it)
      dst.push_back(*it);
    EXPECT_TRUE(dst.size() == 3);
    EXPECT_TRUE(dst[0].v == 1 && dst[2].v == 3);
  }
  EXPECT_TRUE(Counted::live == 0);

  // 与 std::move_iterator 可观察行为对照（C++98 宿主无 std::move_iterator，
  // 只对照底层迭代器算术：base() 距离/元素）
  EXPECT_TRUE(mi.base() - arr == 0);
}

// ---------------------------------------------------------------------------
// 5. 插入迭代器
// ---------------------------------------------------------------------------
TEST(Iterator, insert_iterators)
{
  // back_inserter：cxx14::vector / cxx14::deque / std::list
  cxx14::vector<int> v;
  cxx14::back_insert_iterator<cxx14::vector<int> > bi(v);
  *bi = 1;
  *bi++ = 2;
  EXPECT_TRUE(v.size() == 2 && v[0] == 1 && v[1] == 2);
  cxx14::back_inserter(v) = 3;
  EXPECT_TRUE(v.size() == 3 && v[2] == 3);

  cxx14::deque<int> d;
  cxx14::back_inserter(d) = 7;
  cxx14::back_inserter(d) = 8;
  EXPECT_TRUE(d.size() == 2 && d[0] == 7 && d[1] == 8);

  std::list<int> l;
  cxx14::back_inserter(l) = 4;
  cxx14::back_inserter(l) = 5;
  EXPECT_TRUE(l.size() == 2 && l.back() == 5);

  // front_inserter：cxx14::deque / std::list
  cxx14::deque<int> fd;
  cxx14::front_inserter(fd) = 1;
  cxx14::front_inserter(fd) = 2;
  EXPECT_TRUE(fd[0] == 2 && fd[1] == 1);
  std::list<int> fl;
  cxx14::front_inserter(fl) = 9;
  cxx14::front_inserter(fl) = 8;
  EXPECT_TRUE(fl.front() == 8);

  // insert_iterator：cxx14::deque / std::list
  cxx14::deque<int> id;
  id.push_back(1);
  id.push_back(3);
  cxx14::insert_iterator<cxx14::deque<int> > ii(id, id.begin() + 1);
  *ii = 2;
  EXPECT_TRUE(id.size() == 3 && id[0] == 1 && id[1] == 2 && id[2] == 3);
  cxx14::inserter(id, id.end()) = 4;
  EXPECT_TRUE(id.size() == 4 && id[3] == 4);

  std::list<int> il;
  il.push_back(1);
  il.push_back(3);
  cxx14::insert_iterator<std::list<int> > li(il, ++il.begin());
  *li = 2;
  EXPECT_TRUE(il.size() == 3 && il.front() == 1);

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
    EXPECT_TRUE(dst.size() == 2 && dst[0].v == 5 && dst[1].v == 6);
  }
  EXPECT_TRUE(Counted::live == 0);

  // 与 std::back_inserter 行为对照（std::vector）
  std::vector<int> sv;
  *std::back_inserter(sv) = 1;
  *std::back_inserter(sv) = 2;
  EXPECT_TRUE(sv.size() == 2 && sv[0] == 1);
  std::vector<int> cv;
  cxx14::back_inserter(cv) = 1;
  cxx14::back_inserter(cv) = 2;
  EXPECT_TRUE(cv.size() == sv.size() && cv[0] == sv[0] && cv[1] == sv[1]);
}

// ---------------------------------------------------------------------------
// 6. 流迭代器
// ---------------------------------------------------------------------------
TEST(Iterator, stream_iterators)
{
  // istream_iterator<int>
  std::istringstream in("10 20 30");
  cxx14::istream_iterator<int> first(in), last;
  EXPECT_TRUE(first != last);
  EXPECT_TRUE(*first == 10);
  EXPECT_TRUE(*first.operator->() == 10);
  int sum = 0;
  for (; first != last; ++first)
    sum += *first;
  EXPECT_TRUE(sum == 60);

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
  EXPECT_TRUE(ssum == csum && n4 == 3);

  // istream_iterator<std::string>
  std::istringstream sin("alpha beta gamma");
  cxx14::istream_iterator<std::string> sfirst(sin), slast;
  std::string joined;
  for (; sfirst != slast; ++sfirst)
    joined += *sfirst;
  EXPECT_TRUE(joined == "alphabetagamma");

  // ostream_iterator<int>（带分隔符）
  std::ostringstream out;
  cxx14::ostream_iterator<int> oit(out, ",");
  *oit++ = 1;
  *oit = 2;
  EXPECT_TRUE(out.str() == "1,2,");
  // 对照 std::ostream_iterator
  std::ostringstream sout;
  std::ostream_iterator<int> soit(sout, ",");
  *soit++ = 1;
  *soit = 2;
  EXPECT_TRUE(sout.str() == out.str());

  std::ostringstream out2;
  cxx14::ostream_iterator<int> oit2(out2);
  *oit2 = 42;
  EXPECT_TRUE(out2.str() == "42");

  // istreambuf_iterator<char>
  std::stringstream ss("abcxyz");
  cxx14::istreambuf_iterator<char> ib(ss), ie;
  std::string got;
  for (; ib != ie; ++ib)
    got += *ib;
  EXPECT_TRUE(got == "abcxyz");

  // 与 std::istreambuf_iterator 对照
  std::stringstream ss2("abcxyz");
  std::istreambuf_iterator<char> sib(ss2), sie;
  std::string sgot;
  for (; sib != sie; ++sib)
    sgot += *sib;
  EXPECT_TRUE(sgot == got);

  // ostreambuf_iterator<char>
  std::ostringstream outb;
  cxx14::ostreambuf_iterator<char> ob(outb);
  EXPECT_TRUE(!ob.failed());
  *ob = 'x';
  *ob = 'y';
  EXPECT_TRUE(outb.str() == "xy");
  std::ostringstream outb2;
  std::ostreambuf_iterator<char> sb2(outb2);
  *sb2 = 'x';
  *sb2 = 'y';
  EXPECT_TRUE(outb2.str() == outb.str());

  // 空流 / 结束状态
  std::istringstream empty_in("");
  cxx14::istream_iterator<int> ef(empty_in), ee;
  EXPECT_TRUE(ef == ee);
  std::istringstream empty_chars("");
  cxx14::istreambuf_iterator<char> eb(empty_chars), ebe;
  EXPECT_TRUE(eb == ebe);
}

// ---------------------------------------------------------------------------
// 7. 范围访问自由函数
// ---------------------------------------------------------------------------
TEST(Iterator, range_access)
{
  // C 类：C++17 非成员 size/empty/data 不提供（负向测试覆盖）；本用例只验证
  // C++14 <iterator> 的 begin/end/cbegin/cend/rbegin/rend/crbegin/crend。
  int arr[5] = {1, 2, 3, 4, 5};
  const int carr[3] = {7, 8, 9};

  EXPECT_TRUE(cxx14::begin(arr) == arr);
  EXPECT_TRUE(cxx14::end(arr) == arr + 5);
  EXPECT_TRUE(cxx14::end(arr) - cxx14::begin(arr) == 5);
  EXPECT_TRUE(*cxx14::cbegin(arr) == 1);
  EXPECT_TRUE(cxx14::cend(arr) == arr + 5);
  EXPECT_TRUE(*cxx14::rbegin(arr) == 5);
  EXPECT_TRUE(*(cxx14::rend(arr) - 1) == 1);
  EXPECT_TRUE(*cxx14::crbegin(arr) == 5);
  EXPECT_TRUE(*(cxx14::crend(arr) - 1) == 1);
  int* arr_b = cxx14::begin(arr);
  EXPECT_TRUE(arr_b == arr);
  const int* arr_cb = cxx14::cbegin(arr);
  EXPECT_TRUE(arr_cb == arr);

  EXPECT_TRUE(cxx14::begin(carr) == carr);
  EXPECT_TRUE(cxx14::end(carr) == carr + 3);
  EXPECT_TRUE(*cxx14::rbegin(carr) == 9);
  const int* carr_b = cxx14::begin(carr);
  EXPECT_TRUE(carr_b == carr);

  // cxx14::array
  cxx14::array<int, 4> a;
  a[0] = 10; a[1] = 20; a[2] = 30; a[3] = 40;
  EXPECT_TRUE(cxx14::begin(a) == a.begin());
  EXPECT_TRUE(cxx14::end(a) == a.end());
  EXPECT_TRUE(a.size() == 4);
  EXPECT_TRUE(!a.empty());
  EXPECT_TRUE(*cxx14::rbegin(a) == 40);
  EXPECT_TRUE(*cxx14::crbegin(a) == 40);

  // cxx14::vector
  cxx14::vector<int> v;
  v.push_back(1); v.push_back(2);
  EXPECT_TRUE(v.size() == 2);
  EXPECT_TRUE(!v.empty());
  EXPECT_TRUE(*cxx14::begin(v) == 1);
  EXPECT_TRUE(*cxx14::rbegin(v) == 2);
  EXPECT_TRUE(cxx14::cend(v) == v.end());
  EXPECT_TRUE(cxx14::end(v) - cxx14::begin(v) == 2);

  // cxx14::deque / list
  cxx14::deque<int> d(3, 5);
  EXPECT_TRUE(d.size() == 3);
  EXPECT_TRUE(!d.empty());
  EXPECT_TRUE(*cxx14::begin(d) == 5);
  EXPECT_TRUE(*cxx14::rbegin(d) == 5);
  cxx14::list<int> l;
  EXPECT_TRUE(l.empty());
  l.push_back(9);
  EXPECT_TRUE(l.size() == 1);
  EXPECT_TRUE(*cxx14::begin(l) == 9);

  // 宿主 std::vector / std::list（容器形态 + 数组）
  std::vector<int> sv;
  sv.push_back(1); sv.push_back(2);
  EXPECT_TRUE(cxx14::begin(sv) == sv.begin());
  EXPECT_TRUE(cxx14::end(sv) == sv.end());
  EXPECT_TRUE(sv.size() == 2);
  EXPECT_TRUE(!sv.empty());
  EXPECT_TRUE(*cxx14::rbegin(sv) == 2);
  EXPECT_TRUE(*cxx14::crbegin(sv) == 2);

  std::list<int> sl;
  sl.push_back(3);
  EXPECT_TRUE(sl.size() == 1);
  EXPECT_TRUE(*cxx14::begin(sl) == 3);

  // 空容器
  cxx14::deque<int> ed;
  EXPECT_TRUE(ed.empty());
  EXPECT_TRUE(ed.size() == 0);
  EXPECT_TRUE(cxx14::begin(ed) == cxx14::end(ed));
}

// ---------------------------------------------------------------------------
// 8. 回归：宿主 std 输入/forward 迭代器的 advance/next
//    （BUG-ITERATOR-001：__advance 缺 ::std::input_iterator_tag 互操作重载）
// ---------------------------------------------------------------------------
namespace
{
// 宿主 forward 迭代器的最小实现：iterator_category 为 std::forward_iterator_tag，
// 覆盖 std::forward_list::iterator 一类宿主迭代器的 tag 归一（derived-to-base
// 落到 ::std::input_iterator_tag 重载）。C++98 无法包含 <forward_list>。
struct HostForwardIt
{
  typedef std::forward_iterator_tag iterator_category;
  typedef int                       value_type;
  typedef std::ptrdiff_t            difference_type;
  typedef int*                      pointer;
  typedef int&                      reference;

  int* _M_p;
  explicit HostForwardIt(int* __p = 0) : _M_p(__p) { }
  reference operator*() const { return *_M_p; }
  HostForwardIt& operator++() { ++_M_p; return *this; }
  HostForwardIt operator++(int) { HostForwardIt __t(*this); ++_M_p; return __t; }
  bool operator==(const HostForwardIt& __o) const { return _M_p == __o._M_p; }
  bool operator!=(const HostForwardIt& __o) const { return _M_p != __o._M_p; }
};
} // namespace

TEST(Iterator, host_std_input_advance)
{
  // iterator_traits 已转发宿主 tag（互操作重载的判据）
  CHECK_TYPE(cxx14::iterator_traits<std::istream_iterator<int> >::iterator_category,
             std::input_iterator_tag);
  CHECK_TYPE(cxx14::iterator_traits<std::istreambuf_iterator<char> >::iterator_category,
             std::input_iterator_tag);
  CHECK_TYPE(cxx14::iterator_traits<HostForwardIt>::iterator_category,
             std::forward_iterator_tag);

  // 宿主 std::istream_iterator（std::input_iterator_tag）
  std::istringstream iss("1 2 3 4");
  std::istream_iterator<int> it(iss), iend;
  cxx14::advance(it, 2);
  EXPECT_TRUE(*it == 3);
  cxx14::advance(it, 1);
  EXPECT_TRUE(*it == 4);
  EXPECT_TRUE(++it == iend);

  // cxx14::next 转发 advance（宿主 input 迭代器）
  std::istringstream iss2("5 6 7");
  std::istream_iterator<int> nx = cxx14::next(std::istream_iterator<int>(iss2), 2);
  EXPECT_TRUE(*nx == 7);
  std::istringstream iss3("8 9");
  std::istream_iterator<int> nx1 = cxx14::next(std::istream_iterator<int>(iss3));
  EXPECT_TRUE(*nx1 == 9);

  // 宿主 std::istreambuf_iterator（std::input_iterator_tag）
  std::istringstream iss4("ab");
  std::istreambuf_iterator<char> b(iss4), bend;
  cxx14::advance(b, 1);
  EXPECT_TRUE(*b == 'b');
  EXPECT_TRUE(++b == bend);

  // 宿主 forward 迭代器：std::forward_iterator_tag → std::input_iterator_tag 重载
  int arr[4] = {10, 20, 30, 40};
  HostForwardIt f(arr);
  cxx14::advance(f, 3);
  EXPECT_TRUE(*f == 40);
  cxx14::advance(f, 0);
  EXPECT_TRUE(*f == 40);

  // 两个方向性用例（与 std::advance 可观察行为一致：input/forward 只支持正向）
  std::istringstream iss5("1 2 3");
  std::istream_iterator<int> d1(iss5), d2;
  EXPECT_TRUE(cxx14::distance(d1, d2) == 3);
}

// ---------------------------------------------------------------------------
// 9. 回归：reverse_iterator::operator-> 绕过用户重载 operator&
//    （BUG-ITERATOR-002：裸 & 返回代理地址 / 0 / const 指针）
// ---------------------------------------------------------------------------
namespace
{
struct ProxyAddr
{
  int v;
  static ProxyAddr dummy;
  ProxyAddr() : v(0) { }
  explicit ProxyAddr(int __x) : v(__x) { }
  ProxyAddr* operator&() { return cxx14::addressof(dummy); }
  const ProxyAddr* operator&() const { return cxx14::addressof(dummy); }
};
ProxyAddr ProxyAddr::dummy(-1);

struct NullAddr
{
  int v;
  NullAddr() : v(0) { }
  explicit NullAddr(int __x) : v(__x) { }
  NullAddr* operator&() { return 0; }
  const NullAddr* operator&() const { return 0; }
};

struct ConstOnlyAddr
{
  int v;
  ConstOnlyAddr() : v(0) { }
  explicit ConstOnlyAddr(int __x) : v(__x) { }
  const ConstOnlyAddr* operator&() const { return this; }
};
} // namespace

TEST(Iterator, reverse_operator_arrow)
{
  // 形态 1：operator& 返回代理对象地址 → operator-> 必须返回真实元素地址
  ProxyAddr pa[3];
  pa[0].v = 10; pa[1].v = 20; pa[2].v = 30;
  cxx14::reverse_iterator<ProxyAddr*> rpa(pa + 3);
  EXPECT_TRUE(rpa->v == 30);
  EXPECT_TRUE(rpa.operator->() == pa + 2);
  EXPECT_TRUE((*rpa).v == 30);

  // 形态 2：operator& 返回 0 → 修前空指针段错误（-m32 亦复现）
  NullAddr na[2];
  na[0].v = 11; na[1].v = 22;
  cxx14::reverse_iterator<NullAddr*> rna(na + 2);
  EXPECT_TRUE(rna.operator->() == na + 1);
  EXPECT_TRUE(rna->v == 22);
  EXPECT_TRUE((*rna).v == 22);

  // 形态 3：仅 const 重载 operator& → 修前返回类型转换硬错误
  ConstOnlyAddr ca[2];
  ca[0].v = 33; ca[1].v = 44;
  cxx14::reverse_iterator<ConstOnlyAddr*> rca(ca + 2);
  EXPECT_TRUE(rca.operator->() == ca + 1);
  EXPECT_TRUE(rca->v == 44);

  // 普通指针类型（无重载 operator&）不受影响
  int arr[2] = {1, 2};
  cxx14::reverse_iterator<int*> ri(arr + 2);
  EXPECT_TRUE(ri.operator->() == arr + 1);
  EXPECT_TRUE(*ri.operator->() == 2);
}

// ---------------------------------------------------------------------------
// 10. 回归：istream_iterator::operator-> 绕过用户重载 operator&
//     （BUG-ITERATOR-003）
// ---------------------------------------------------------------------------
namespace
{
struct AddrOverloadV
{
  int v;
  static AddrOverloadV dummy;
  AddrOverloadV() : v(0) { }
  AddrOverloadV* operator&() { return cxx14::addressof(dummy); }
  const AddrOverloadV* operator&() const { return cxx14::addressof(dummy); }
};
AddrOverloadV AddrOverloadV::dummy;

std::istream& operator>>(std::istream& __is, AddrOverloadV& __x)
{
  int __t = 0;
  __is >> __t;
  __x.v = __t;
  return __is;
}

struct NullAddrV
{
  int v;
  NullAddrV() : v(0) { }
  NullAddrV* operator&() { return 0; }
  const NullAddrV* operator&() const { return 0; }
};

std::istream& operator>>(std::istream& __is, NullAddrV& __x)
{
  int __t = 0;
  __is >> __t;
  __x.v = __t;
  return __is;
}

struct ConstOnlyAddrV
{
  int v;
  ConstOnlyAddrV() : v(0) { }
  const ConstOnlyAddrV* operator&() const { return this; }
};

std::istream& operator>>(std::istream& __is, ConstOnlyAddrV& __x)
{
  int __t = 0;
  __is >> __t;
  __x.v = __t;
  return __is;
}
} // namespace

TEST(Iterator, istream_operator_arrow)
{
  // 形态 1：代理地址 → 必须指向 _M_value 真实地址
  std::istringstream is1("42");
  cxx14::istream_iterator<AddrOverloadV> it1(is1);
  EXPECT_TRUE(it1.operator->() == cxx14::addressof(*it1));
  EXPECT_TRUE(it1->v == 42);
  EXPECT_TRUE((*it1).v == 42);

  // 形态 2：operator& 返回 0 → 修前 it->v 空指针段错误
  std::istringstream is2("43");
  cxx14::istream_iterator<NullAddrV> it2(is2);
  EXPECT_TRUE(it2.operator->() != 0);
  EXPECT_TRUE(it2->v == 43);

  // 形态 3：仅 const 重载 operator&
  std::istringstream is3("44");
  cxx14::istream_iterator<ConstOnlyAddrV> it3(is3);
  EXPECT_TRUE(it3.operator->() == cxx14::addressof(*it3));
  EXPECT_TRUE(it3->v == 44);
}

// ---------------------------------------------------------------------------
// 11. 回归：move_iterator::reference 按底层迭代器 reference 推导（代理迭代器）
//     （BUG-ITERATOR-004：vector<bool> 代理引用）
// ---------------------------------------------------------------------------
TEST(Iterator, move_iterator_proxy)
{
  cxx14::vector<bool> vb;
  vb.push_back(false);
  vb.push_back(true);
  vb.push_back(false);

  typedef cxx14::move_iterator<cxx14::vector<bool>::iterator> MIB;
  // 底层 reference = _Bit_reference（非引用）→ C++14 原样按值返回代理
  CHECK_TYPE(MIB::reference, cxx14::_Bit_reference);
  CHECK_TYPE(MIB::value_type, bool);

  MIB mi(vb.begin());
  bool b0 = *mi;
  bool b1 = mi[1];
  EXPECT_TRUE(b0 == false);
  EXPECT_TRUE(b1 == true);

  // 写穿透：*mi = true / mi[2] = true（C++14 合法，修前 lvalue required 硬错误）
  *mi = true;
  EXPECT_TRUE(vb[0] == true);
  mi[2] = true;
  EXPECT_TRUE(vb[2] == true);

  // 代理可拷贝赋值（写回同一 bit）
  MIB::reference r = mi[0];
  r = false;
  EXPECT_TRUE(vb[0] == false);

  // 算术/比较不受影响
  EXPECT_TRUE((mi + 2) - mi == 2);
  EXPECT_TRUE(mi.base() == vb.begin());
  EXPECT_TRUE(*(mi + 1) == true);

  // const 代理迭代器：底层 reference = bool（非引用）→ 按值 bool
  typedef cxx14::move_iterator<cxx14::vector<bool>::const_iterator> MIBConst;
  CHECK_TYPE(MIBConst::reference, bool);
  MIBConst mci(vb.begin());
  EXPECT_TRUE(*mci == false);
  EXPECT_TRUE(mci[1] == true);

  // 宿主 std::vector<bool> 的代理迭代器（跨命名空间互操作）：reference 保持
  // 宿主迭代器的代理引用类型（所有目标标准库的 vector<bool> 均为位代理）。
  CHECK_TYPE(cxx14::move_iterator<std::vector<bool>::iterator>::reference,
             std::vector<bool>::iterator::reference);
  std::vector<bool> svb;
  svb.push_back(false);
  svb.push_back(true);
  cxx14::move_iterator<std::vector<bool>::iterator> smi(svb.begin());
  EXPECT_TRUE(*smi == false);
  EXPECT_TRUE(smi[1] == true);
  *smi = true;
  EXPECT_TRUE(svb[0] == true);

  // 宿主 std::vector（普通引用迭代器）仍映射到 tag<T>
  CHECK_TYPE(cxx14::move_iterator<std::vector<Counted>::iterator>::reference,
             cxx14::tag<Counted>);
}

// ---------------------------------------------------------------------------
// 12. 回归：range access 接受宿主 std::valarray
//     （BUG-ITERATOR-005：GCC 6.4 C++14 分支的 valarray begin/end）
// ---------------------------------------------------------------------------
TEST(Iterator, range_access_valarray)
{
  std::valarray<int> va(3);
  va[0] = 1; va[1] = 2; va[2] = 3;

  int* first = cxx14::begin(va);
  int* last = cxx14::end(va);
  EXPECT_TRUE(first == &va[0]);
  EXPECT_TRUE(last == &va[0] + 3);
  EXPECT_TRUE(*first == 1);
  EXPECT_TRUE(last - first == 3);

  // 写穿透（真实元素地址）
  *first = 10;
  EXPECT_TRUE(va[0] == 10);

  // const 重载：begin/end/cbegin/cend
  const std::valarray<int>& cva = va;
  const int* cfirst = cxx14::begin(cva);
  const int* clast = cxx14::end(cva);
  const int* cb = cxx14::cbegin(cva);
  const int* ce = cxx14::cend(cva);
  EXPECT_TRUE(cfirst == &cva[0]);
  EXPECT_TRUE(clast - cfirst == 3);
  EXPECT_TRUE(cb == cfirst);
  EXPECT_TRUE(ce == clast);
  EXPECT_TRUE(*cb == 10);

  // 非 const 实参走 cbegin/cend（const 形参）
  EXPECT_TRUE(cxx14::cbegin(va) == first);
  EXPECT_TRUE(cxx14::cend(va) == last);

  // 单元素
  std::valarray<long> one(1);
  one[0] = 123;
  EXPECT_TRUE(cxx14::end(one) - cxx14::begin(one) == 1);
  EXPECT_TRUE(*cxx14::begin(one) == 123);
}

TEST(Iterator, leak_balance)
{
  // 全部用例结束后：计数对象（move_iterator 的 tag 载体 / 插入迭代器）不得泄漏。
  EXPECT_TRUE(Counted::live == 0);
}
