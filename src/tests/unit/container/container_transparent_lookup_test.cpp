// ===========================================================================
// container_transparent_lookup_test.cpp —— 有序关联容器 C++14 透明查找自测
// （cxx14::map/multimap/set/multiset 的 is_transparent 重载，底层
//   detail/container/tree.hpp 的 _M_*_tr 助手）
//
// C++14 标准契约（B 类边界）：
//   1. 仅当比较器带嵌套 typedef `is_transparent` 时，find/count/lower_bound/
//      upper_bound/equal_range 的成员模板才参与重载（SFINAE）；
//   2. 比较器 operator() 必须能同时接受 key_type 与查找实参类型；
//   3. 非透明比较器下查找实参必须先隐式转换到 key_type（编译期约束，
//      由负向用例固化）。
//
// 覆盖：map/multimap/set/multiset 各 5 组查找接口（const/非 const），
//       有状态透明比较器、异构实参（const char* / std::string）、
//       等价键分组语义（multimap/multiset 的 count/equal_range）。
// ===========================================================================
#include <gtest/gtest.h>
#include <cxx14/container/container.hpp>

#include <cstddef>
#include <cstdio>
#include <string>



// C++14 透明比较器契约：嵌套 typedef + 异构 operator()
struct TransparentLess
{
  typedef void is_transparent;

  template <class A, class B>
  bool operator()(const A& a, const B& b) const
  {
    return a < b;
  }
};

// 有状态透明比较器（验证状态随容器转移、不影响查找）
struct StatefulLess
{
  typedef void is_transparent;
  int id;
  StatefulLess(int i = 0) : id(i) {}

  template <class A, class B>
  bool operator()(const A& a, const B& b) const
  {
    return a < b;
  }
};


TEST(ContainerTransparentLookup, main_cases)
{

  // ---- 1. map<std::string, int, TransparentLess> ----
  {
    typedef cxx14::map<std::string, int, TransparentLess> M;
    M m;
    m.insert(cxx14::make_pair(std::string("alpha"), 1));
    m.insert(cxx14::make_pair(std::string("beta"), 2));
    m.insert(cxx14::make_pair(std::string("gamma"), 3));

    // find / count（异构实参 const char*）
    M::iterator i = m.find("beta");
    EXPECT_TRUE(i != m.end() && i->second == 2);
    EXPECT_TRUE(m.find("delta") == m.end());
    EXPECT_TRUE(m.count("alpha") == 1);
    EXPECT_TRUE(m.count("delta") == 0);

    // lower_bound / upper_bound
    EXPECT_TRUE(m.lower_bound("b")->first == std::string("beta"));
    EXPECT_TRUE(m.upper_bound("b")->first == std::string("beta"));
    EXPECT_TRUE(m.lower_bound("gamma")->first == std::string("gamma"));
    EXPECT_TRUE(m.upper_bound("gamma") == m.end());

    // equal_range（非 const / const）
    cxx14::pair<M::iterator, M::iterator> r = m.equal_range("gamma");
    EXPECT_TRUE(r.first != r.second && r.first->second == 3);
    M::iterator step = r.first;
    ++step;
    EXPECT_TRUE(step == r.second);

    const M& cm = m;
    EXPECT_TRUE(cm.find("alpha") != cm.end());
    EXPECT_TRUE(cm.count("alpha") == 1);
    EXPECT_TRUE(cm.lower_bound("a")->first == std::string("alpha"));
    EXPECT_TRUE(cm.upper_bound("a")->first == std::string("alpha"));
    cxx14::pair<M::const_iterator, M::const_iterator> cr
      = cm.equal_range("alpha");
    EXPECT_TRUE(cr.first != cr.second);
  }

  // ---- 2. multimap 等价键分组 ----
  {
    typedef cxx14::multimap<std::string, int, TransparentLess> MM;
    MM mm;
    mm.insert(cxx14::make_pair(std::string("k"), 1));
    mm.insert(cxx14::make_pair(std::string("k"), 2));
    mm.insert(cxx14::make_pair(std::string("k"), 3));
    mm.insert(cxx14::make_pair(std::string("z"), 9));

    EXPECT_TRUE(mm.count("k") == 3);
    EXPECT_TRUE(mm.count("z") == 1);
    cxx14::pair<MM::iterator, MM::iterator> r = mm.equal_range("k");
    int n = 0;
    for (; r.first != r.second; ++r.first)
      ++n;
    EXPECT_TRUE(n == 3);
    EXPECT_TRUE(mm.lower_bound("k") == mm.find("k"));
    EXPECT_TRUE(mm.upper_bound("k")->first == std::string("z"));
    EXPECT_TRUE(mm.find("zz") == mm.end());

    const MM& cmm = mm;
    EXPECT_TRUE(cmm.count("k") == 3);
    EXPECT_TRUE(cmm.find("k") != cmm.end());
    static_cast<void>(cmm.lower_bound("k"));
    static_cast<void>(cmm.upper_bound("k"));
    cxx14::pair<MM::const_iterator, MM::const_iterator> cr
      = cmm.equal_range("k");
    n = 0;
    for (; cr.first != cr.second; ++cr.first)
      ++n;
    EXPECT_TRUE(n == 3);
  }

  // ---- 3. set<std::string, TransparentLess> ----
  {
    typedef cxx14::set<std::string, TransparentLess> S;
    S s;
    s.insert(std::string("aa"));
    s.insert(std::string("bb"));
    s.insert(std::string("cc"));

    EXPECT_TRUE(s.find("bb") != s.end());
    EXPECT_TRUE(s.find("dd") == s.end());
    EXPECT_TRUE(s.count("aa") == 1);
    EXPECT_TRUE(s.lower_bound("b")->c_str()[0] == 'b');
    EXPECT_TRUE(s.upper_bound("b")->c_str()[0] == 'b'); // "b" < "bb"（前缀序）
    EXPECT_TRUE(s.lower_bound("zz") == s.end());
    EXPECT_TRUE(s.upper_bound("zz") == s.end());

    const S& cs = s;
    EXPECT_TRUE(cs.find("cc") != cs.end());
    EXPECT_TRUE(cs.count("cc") == 1);
    static_cast<void>(cs.lower_bound("a"));
    static_cast<void>(cs.upper_bound("c"));
    cxx14::pair<S::const_iterator, S::const_iterator> cr = cs.equal_range("bb");
    EXPECT_TRUE(cr.first != cr.second);
  }

  // ---- 4. multiset<std::string, TransparentLess> 等价键分组 ----
  {
    typedef cxx14::multiset<std::string, TransparentLess> MS;
    MS ms;
    ms.insert(std::string("x"));
    ms.insert(std::string("x"));
    ms.insert(std::string("x"));
    ms.insert(std::string("y"));

    EXPECT_TRUE(ms.count("x") == 3);
    cxx14::pair<MS::iterator, MS::iterator> r = ms.equal_range("x");
    int n = 0;
    for (; r.first != r.second; ++r.first)
      ++n;
    EXPECT_TRUE(n == 3);
    EXPECT_TRUE(ms.lower_bound("x") == ms.find("x"));
    EXPECT_TRUE(ms.upper_bound("x")->c_str()[0] == 'y');
    EXPECT_TRUE(ms.find("zz") == ms.end());

    const MS& cms = ms;
    EXPECT_TRUE(cms.count("x") == 3);
    EXPECT_TRUE(cms.find("y") != cms.end());
    cxx14::pair<MS::const_iterator, MS::const_iterator> cr
      = cms.equal_range("x");
    n = 0;
    for (; cr.first != cr.second; ++cr.first)
      ++n;
    EXPECT_TRUE(n == 3);
  }

  // ---- 5. 有状态透明比较器：状态在 copy/swap 后保留，查找不受影响 ----
  {
    typedef cxx14::map<int, int, StatefulLess> M;
    M m(StatefulLess(41));
    m.insert(cxx14::make_pair(1, 10));
    m.insert(cxx14::make_pair(2, 20));
    EXPECT_TRUE(m.key_comp().id == 41);
    EXPECT_TRUE(m.find(2) != m.end() && m.find(2)->second == 20);
    EXPECT_TRUE(m.count(3) == 0);

    M n(StatefulLess(1));
    n.swap(m);
    EXPECT_TRUE(n.key_comp().id == 41);
    EXPECT_TRUE(n.find(1) != n.end());
    EXPECT_TRUE(m.key_comp().id == 1);
    EXPECT_TRUE(m.find(1) == m.end());

    // 非透明比较器路径仍正常（成员模板被 SFINAE 移除，非模板重载可用）
    cxx14::map<int, int> plain;
    plain.insert(cxx14::make_pair(7, 70));
    EXPECT_TRUE(plain.find(7) != plain.end());
    EXPECT_TRUE(plain.count(7) == 1);
    EXPECT_TRUE(plain.lower_bound(7) == plain.find(7));
    cxx14::set<int> pset;
    pset.insert(3);
    EXPECT_TRUE(pset.find(3) != pset.end());
  }

  // ---- 6. 显式实参类型（key_type 左值）走非模板重载，行为不变 ----
  {
    cxx14::map<std::string, int, TransparentLess> m;
    m.insert(cxx14::make_pair(std::string("one"), 1));
    std::string key("one");
    EXPECT_TRUE(m.find(key) != m.end());
    EXPECT_TRUE(m.count(key) == 1);
  }


}

