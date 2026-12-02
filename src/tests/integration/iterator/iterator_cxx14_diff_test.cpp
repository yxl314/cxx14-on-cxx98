// ===========================================================================
// iterator_cxx14_diff_test.cpp —— C++14 下 std::<iterator> 与
// cxx14::<iterator> 的可观察行为差分测试。
//
// 布局：src/tests/integration/iterator/；CMake 对路径含 `_cxx14_diff` 的
// 目标设置 CXX_STANDARD 14，在 C++14 构建里注册为 CTest（C++98 门禁不编译）。
//
// 目的：同一组操作分别在 std:: 与 cxx14:: 的迭代器设施上执行，收集可观察量
// （元素、偏移、比较结果、插入结果、流迭代解析/输出结果），逐项比较。
//
// 编译运行（el6，g++-9 支持 C++14）：
//   g++ -std=c++14 -O2 -Wall -Wextra -pedantic -Werror -I src/include
//       src/tests/integration/iterator/iterator_cxx14_diff_test.cpp -o /tmp/it_diff
//   /tmp/it_diff
//
// 不比较项：libstdc++ 内部 __normal_iterator/__niter_base 等实现细节、删除/
// 废弃接口（std::iterator）、C++14 move_iterator 解引用返回 T&& 与 cxx14 tag
// 载体的类型差异本体（但由载体消费后的元素语义做等价断言）。
// ===========================================================================
#include <gtest/gtest.h>

#if __cplusplus < 201402L
# error "本差分 TU 需 -std=c++14 或更高（CMake 按路径含 _cxx14_diff 设 CXX_STANDARD 14）"
#endif
#include <cxx14/iterator/iterator.hpp>
#include <cxx14/container/container.hpp>

#include <algorithm>
#include <cstdio>
#include <cstddef>
#include <iterator>
#include <list>
#include <sstream>
#include <string>
#include <vector>

typedef std::vector<long> Obs;

static void obs(Obs& o, long v) { o.push_back(v); }

// 差分判定：std 与 cxx14 的观测序列必须逐项一致；失败时打印首个差异点，
// 再交 gtest 记录（ADD_FAILURE 在 TEST 内调用时计入当前测试）。
static void compare(const char* name, const Obs& a, const Obs& b)
{
  if (a == b)
    return;
  std::printf("DIFF FAIL %s: std.size=%lu cxx14.size=%lu\n", name,
              (unsigned long)a.size(), (unsigned long)b.size());
  const std::size_t n = a.size() < b.size() ? a.size() : b.size();
  for (std::size_t i = 0; i < n; ++i)
    if (a[i] != b[i])
      {
        std::printf("  first mismatch at %lu: %ld vs %ld\n", (unsigned long)i,
                    a[i], b[i]);
        break;
      }
  ADD_FAILURE() << "std vs cxx14 observation mismatch: " << name;
}

struct Item
{
  int v;
  explicit Item(int x) : v(x) {}
  Item(const Item& o) : v(o.v) {}
  // C++14 差分模式下同时提供真正的移动构造（std 路径）与 tag 载体构造
  // （cxx14 路径的 C++98 移动语义约定：T(const cxx14::tag<T>&)）。
  Item(Item&& o) : v(o.v) {}
  Item(const cxx14::tag<Item>& o) : v(o.get().v) {}
  Item& operator=(const Item& o) { v = o.v; return *this; }
  bool operator==(const Item& o) const { return v == o.v; }
};

// ---------------------------------------------------------------------------
// 1. reverse_iterator
// ---------------------------------------------------------------------------
static void diff_reverse()
{
  long a_std[8] = {0, 1, 2, 3, 4, 5, 6, 7};
  long a_cxx[8] = {0, 1, 2, 3, 4, 5, 6, 7};
  std::reverse_iterator<long*> rs(a_std + 8);
  cxx14::reverse_iterator<long*> rc(a_cxx + 8);

  Obs os, oc;
  for (int i = 0; i < 8; ++i)
    {
      obs(os, *rs);
      obs(oc, *rc);
      ++rs;
      ++rc;
    }
  compare("reverse.iter", os, oc);

  os.clear(); oc.clear();
  obs(os, rs.base() - a_std);
  obs(oc, rc.base() - a_cxx);
  obs(os, (std::reverse_iterator<long*>(a_std + 8) - std::reverse_iterator<long*>(a_std + 3)));
  obs(oc, (cxx14::reverse_iterator<long*>(a_cxx + 8) - cxx14::reverse_iterator<long*>(a_cxx + 3)));
  compare("reverse.arithmetic", os, oc);

  os.clear(); oc.clear();
  {
    std::reverse_iterator<long*> rs2(a_std + 8);
    cxx14::reverse_iterator<long*> rc2(a_cxx + 8);
    obs(os, *(rs2 + 2));
    obs(oc, *(rc2 + 2));
    obs(os, rs2[2]);
    obs(oc, rc2[2]);
    obs(os, (long)(rs2.base() - a_std));
    obs(oc, (long)(rc2.base() - a_cxx));
  }
  compare("reverse.deref", os, oc);

  os.clear(); oc.clear();
  obs(os, std::make_reverse_iterator(a_std + 4) < std::make_reverse_iterator(a_std + 2));
  obs(oc, cxx14::make_reverse_iterator(a_cxx + 4) < cxx14::make_reverse_iterator(a_cxx + 2));
  compare("reverse.compare", os, oc);
}

// ---------------------------------------------------------------------------
// 2. move_iterator（用 vector 消费，比较最终元素序列）
// ---------------------------------------------------------------------------
static void diff_move()
{
  {
    std::vector<Item> sv;
    sv.push_back(Item(1));
    sv.push_back(Item(2));
    sv.push_back(Item(3));
    std::vector<Item> sd;
    std::move_iterator<std::vector<Item>::iterator> sb(sv.begin()), se(sv.end());
    for (; sb != se; ++sb)
      sd.push_back(std::move(*sb));

    cxx14::vector<Item> cv;
    cv.push_back(Item(1));
    cv.push_back(Item(2));
    cv.push_back(Item(3));
    cxx14::vector<Item> cd;
    cxx14::move_iterator<cxx14::vector<Item>::iterator> cb(cv.begin()), ce(cv.end());
    for (; cb != ce; ++cb)
      cd.push_back(*cb);  // tag<Item> 载体，由容器 tag 重载消费

    Obs os, oc;
    for (std::size_t i = 0; i < sd.size(); ++i) obs(os, sd[i].v);
    for (std::size_t i = 0; i < cd.size(); ++i) obs(oc, cd[i].v);
    compare("move.consume", os, oc);
  }
  {
    std::vector<int> sv;
    sv.push_back(4); sv.push_back(5);
    std::move_iterator<std::vector<int>::iterator> sb(sv.begin()), se(sv.end());
    cxx14::vector<int> cv;
    cv.push_back(4); cv.push_back(5);
    cxx14::move_iterator<cxx14::vector<int>::iterator> cb(cv.begin()), ce(cv.end());
    Obs os, oc;
    for (; sb != se; ++sb) obs(os, *sb);
    for (; cb != ce; ++cb) obs(oc, *cb);
    compare("move.value", os, oc);
    obs(os, (se - sb));
    obs(oc, (ce - cb));
    compare("move.distance", os, oc);
  }
}

// ---------------------------------------------------------------------------
// 3. 插入迭代器
// ---------------------------------------------------------------------------
static void diff_inserters()
{
  std::vector<int> sv;
  std::back_insert_iterator<std::vector<int> > sb(sv);
  *sb++ = 1; *sb = 2;
  cxx14::vector<int> cv;
  cxx14::back_insert_iterator<cxx14::vector<int> > cb(cv);
  *cb++ = 1; *cb = 2;

  std::list<int> sl;
  std::front_insert_iterator<std::list<int> > sf(sl);
  *sf++ = 3; *sf = 4;
  std::list<int> cl;
  cxx14::front_insert_iterator<std::list<int> > cf(cl);
  *cf++ = 3; *cf = 4;

  std::list<int> il;
  il.push_back(1); il.push_back(3);
  std::insert_iterator<std::list<int> > si(il, ++il.begin());
  *si = 2;
  std::list<int> jl;
  jl.push_back(1); jl.push_back(3);
  cxx14::insert_iterator<std::list<int> > ci(jl, ++jl.begin());
  *ci = 2;

  Obs os, oc;
  obs(os, sv[0]); obs(os, sv[1]); obs(oc, cv[0]); obs(oc, cv[1]);
  obs(os, sl.back()); obs(oc, cl.back());
  for (std::list<int>::iterator it = il.begin(); it != il.end(); ++it) obs(os, *it);
  for (std::list<int>::iterator it = jl.begin(); it != jl.end(); ++it) obs(oc, *it);
  compare("inserters", os, oc);
}

// ---------------------------------------------------------------------------
// 4. 流迭代器
// ---------------------------------------------------------------------------
static void diff_streams()
{
  {
    std::istringstream ss("1 2 3 4 5");
    std::istream_iterator<int> f(ss), l;
    std::vector<int> v(f, l);
    std::istringstream cs("1 2 3 4 5");
    cxx14::istream_iterator<int> cf(cs), cl;
    cxx14::vector<int> cv;
    for (; cf != cl; ++cf)
      cv.push_back(*cf);
    Obs os, oc;
    for (std::size_t i = 0; i < v.size(); ++i) obs(os, v[i]);
    for (std::size_t i = 0; i < cv.size(); ++i) obs(oc, cv[i]);
    compare("istream_stream", os, oc);
  }
  {
    std::istringstream ss("alpha beta");
    std::istream_iterator<std::string> f(ss), l;
    std::vector<std::string> v(f, l);
    std::istringstream cs("alpha beta");
    cxx14::istream_iterator<std::string> cf(cs), cl;
    std::vector<std::string> cv;
    for (; cf != cl; ++cf)
      cv.push_back(*cf);
    Obs os, oc;
    obs(os, (long)v.size()); obs(oc, (long)cv.size());
    obs(os, (long)v[0].size()); obs(oc, (long)cv[0].size());
    obs(os, (long)v[1][0]); obs(oc, (long)cv[1][0]);
    compare("istream_string", os, oc);
  }
  {
    std::ostringstream so;
    std::ostream_iterator<int> oi(so, ",");
    *oi++ = 1; *oi = 2;
    std::ostringstream co;
    cxx14::ostream_iterator<int> ci(co, ",");
    *ci++ = 1; *ci = 2;
    Obs os, oc;
    obs(os, (long)so.str().size()); obs(oc, (long)co.str().size());
    obs(os, (long)so.str()[0]); obs(oc, (long)co.str()[0]);
    compare("ostream_stream", os, oc);
    EXPECT_TRUE(so.str() == co.str()) << "ostream.text";
  }
  {
    std::stringstream ss("abc");
    std::istreambuf_iterator<char> f(ss), l;
    std::string s(f, l);
    std::stringstream cs("abc");
    cxx14::istreambuf_iterator<char> cf(cs), cl;
    std::string c;
    for (; cf != cl; ++cf) c += *cf;
    Obs os, oc;
    obs(os, (long)s.size()); obs(oc, (long)c.size());
    obs(os, (long)s[0]); obs(oc, (long)c[0]);
    compare("streambuf_in", os, oc);
  }
  {
    std::ostringstream so;
    std::ostreambuf_iterator<char> o(so);
    *o = 'x'; *o = 'y';
    std::ostringstream co;
    cxx14::ostreambuf_iterator<char> c(co);
    *c = 'x'; *c = 'y';
    Obs os, oc;
    obs(os, (long)so.str().size()); obs(oc, (long)co.str().size());
    compare("streambuf_out", os, oc);
    EXPECT_TRUE(so.str() == co.str()) << "streambuf.text";
  }
}

// ---------------------------------------------------------------------------
// 5. 范围访问（C++14 std::begin/end/rbegin/rend vs cxx14 同名）
//
// 注：非成员 size/empty/data 是 C++17 设施，本库按“C++17 及以后排除”口径
// **不提供**（负向测试 neg_iterator_nonmember_{size,empty,data}.cpp 固化），
// 故 cxx14 侧用 end-begin / begin==end / 成员 size() 作等价可观察量对照。
// ---------------------------------------------------------------------------
static void diff_range()
{
  int arr[5] = {1, 2, 3, 4, 5};
  Obs os, oc;
  obs(os, (long)(std::end(arr) - std::begin(arr)));
  obs(oc, (long)(cxx14::end(arr) - cxx14::begin(arr)));
  obs(os, (long)(std::rbegin(arr) - std::rend(arr)));
  obs(oc, (long)(cxx14::rbegin(arr) - cxx14::rend(arr)));
  obs(os, (long)(std::end(arr) - std::begin(arr)));
  obs(oc, (long)(cxx14::end(arr) - cxx14::begin(arr)));
  obs(os, (long)(std::begin(arr) == std::end(arr)));
  obs(oc, (long)(cxx14::begin(arr) == cxx14::end(arr)));
  compare("range.array", os, oc);

  std::vector<int> sv(4, 7);
  cxx14::vector<int> cv(4, 7);
  os.clear(); oc.clear();
  obs(os, (long)(std::end(sv) - std::begin(sv)));
  obs(oc, (long)(cxx14::end(cv) - cxx14::begin(cv)));
  obs(os, (long)*std::begin(sv));
  obs(oc, (long)*cxx14::begin(cv));
  obs(os, (long)(std::end(sv) - std::begin(sv)));
  obs(oc, (long)(cxx14::end(cv) - cxx14::begin(cv)));
  obs(os, (long)(std::begin(sv) == std::end(sv)));
  obs(oc, (long)(cxx14::begin(cv) == cxx14::end(cv)));
  compare("range.container", os, oc);

  std::vector<int> se;
  cxx14::vector<int> ce;
  os.clear(); oc.clear();
  obs(os, (long)(std::begin(se) == std::end(se)));
  obs(oc, (long)(cxx14::begin(ce) == cxx14::end(ce)));
  obs(os, (long)(std::end(se) - std::begin(se)));
  obs(oc, (long)(cxx14::end(ce) - cxx14::begin(ce)));
  compare("range.empty", os, oc);
}


TEST(IteratorDiff, reverse_iterator)
{
  diff_reverse();
}

TEST(IteratorDiff, move_iterator)
{
  diff_move();
}

TEST(IteratorDiff, inserters)
{
  diff_inserters();
}

TEST(IteratorDiff, stream_iterators)
{
  diff_streams();
}

TEST(IteratorDiff, range_access)
{
  diff_range();
}
