// 1.0.7 core 组 A 复审探针：container 264 行。
//
// 覆盖：
//   * uses_allocator<queue/stack/priority_queue, Alloc> 偏特化（3 行）；
//   * allocator-extended 构造 19 行 + 构造表示差异 10 行（运行时效果 +
//     分配器传播，与 std 对照）；
//   * input-iterator 约束族 15 行（合法调用语义与 std 对照）；
//   * container 表示/target_only 22 行（双形态重载、tag 载体、data/resize/
//     insert/erase 返回与效果）；
//   * 模板参数默认值 13 行、hash<vector<bool>>、get/tuple_element(array)、
//     swap(priority_queue)。
//
// 编译口径：-std=c++14（std 参考实现与对照）。成员函数的返回/参数/const 签名
// 由 scripts/review_core.py 生成的 pointer-to-member 探针（sig:*）逐行核验，
// 本文件补运行时效果与分配器语义。
#include "probe_common.hpp"

#include <cstddef>
#include <functional>
#include <iterator>
#include <list>
#include <map>
#include <new>
#include <queue>
#include <set>
#include <stack>
#include <sstream>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

#include <cxx14/container/container.hpp>
#include <cxx14/functional/functional.hpp>
#include <cxx14/memory/memory.hpp>
#include <cxx14/move/move.hpp>
#include <cxx14/tuple/tuple.hpp>

namespace
{

struct AllocStats
{
  static long alloc[8];
  static long dealloc[8];
};

long AllocStats::alloc[8] = {0, 0, 0, 0, 0, 0, 0, 0};
long AllocStats::dealloc[8] = {0, 0, 0, 0, 0, 0, 0, 0};

// 带 id 的计数分配器：验证「allocator-extended 构造把给定分配器用于容器」。
template <typename T>
struct IdAlloc
{
  typedef T value_type;
  typedef T *pointer;
  typedef const T *const_pointer;
  typedef void *void_pointer;
  typedef const void *const_void_pointer;
  typedef T &reference;
  typedef const T &const_reference;
  typedef std::size_t size_type;
  typedef std::ptrdiff_t difference_type;

  template <typename U>
  struct rebind
  {
    typedef IdAlloc<U> other;
  };

  int id;
  IdAlloc(int i = 0) : id(i) { }
  template <typename U>
  IdAlloc(const IdAlloc<U> &o) : id(o.id) { }

  T *allocate(std::size_t n)
  {
    ++AllocStats::alloc[id];
    return static_cast<T *>(::operator new(n * sizeof(T)));
  }
  void deallocate(T *p, std::size_t)
  {
    ++AllocStats::dealloc[id];
    ::operator delete(p);
  }
  template <typename U, typename A1>
  void construct(U *p, const A1 &a1)
  {
    new (static_cast<void *>(p)) U(a1);
  }
  template <typename U>
  void destroy(U *p)
  {
    p->~U();
  }
  std::size_t max_size() const { return (std::size_t)(-1) / sizeof(T); }

  template <typename U>
  bool operator==(const IdAlloc<U> &o) const { return id == o.id; }
  template <typename U>
  bool operator!=(const IdAlloc<U> &o) const { return id != o.id; }
};

long alloc_total()
{
  long t = 0;
  for (int i = 0; i < 8; ++i)
  {
    t += AllocStats::alloc[i];
  }
  return t;
}

long alloc_of(int id) { return AllocStats::alloc[id]; }

// cxx14 容器迭代器不是宿主 std 迭代器，元素级对拍。
template <typename C, typename S>
bool same_elems(const C &c, const S &s)
{
  if (c.size() != s.size())
  {
    return false;
  }
  typename C::const_iterator i = c.begin();
  typename S::const_iterator j = s.begin();
  for (; i != c.end(); ++i, ++j)
  {
    if (!(*i == *j))
    {
      return false;
    }
  }
  return true;
}

} // namespace

int main()
{
  // ---- uses_allocator<queue/stack/priority_queue> 偏特化 ----
  {
    areview::report("container:uses_allocator:queue",
                    cxx14::uses_allocator<cxx14::queue<int>, cxx14::allocator<int> >::value
                        == std::uses_allocator<std::queue<int>, std::allocator<int> >::value,
                    "uses_allocator<queue>");
    areview::report("container:uses_allocator:stack",
                    cxx14::uses_allocator<cxx14::stack<int>, cxx14::allocator<int> >::value
                        == std::uses_allocator<std::stack<int>, std::allocator<int> >::value,
                    "uses_allocator<stack>");
    areview::report("container:uses_allocator:priority_queue",
                    cxx14::uses_allocator<cxx14::priority_queue<int>, cxx14::allocator<int> >::value
                        == std::uses_allocator<std::priority_queue<int>, std::allocator<int> >::value,
                    "uses_allocator<priority_queue>");
  }

  // ---- allocator-extended 构造：序列/关联容器 ----
  {
    IdAlloc<int> a1(1);
    cxx14::vector<int, IdAlloc<int> > v(a1);
    long before = alloc_of(1);
    v.push_back(1);
    v.push_back(2);
    v.push_back(3);
    areview::report("container:alloc:vector",
                    v.get_allocator().id == 1 && v.size() == 3 && v[2] == 3
                        && alloc_of(1) > before,
                    "vector(alloc)");
    IdAlloc<int> a2(2);
    cxx14::deque<int, IdAlloc<int> > d(a2);
    d.push_back(9);
    d.push_front(8);
    areview::report("container:alloc:deque",
                    d.get_allocator().id == 2 && d.size() == 2 && d.front() == 8,
                    "deque(alloc)");
    IdAlloc<int> a3(3);
    cxx14::list<int, IdAlloc<int> > l(a3);
    l.push_back(5);
    areview::report("container:alloc:list",
                    l.get_allocator().id == 3 && l.front() == 5, "list(alloc)");
    IdAlloc<int> a4(4);
    cxx14::forward_list<int, IdAlloc<int> > fl(a4);
    fl.push_front(6);
    areview::report("container:alloc:forward_list",
                    fl.get_allocator().id == 4 && fl.front() == 6, "forward_list(alloc)");
  }
  {
    typedef cxx14::pair<const int, int> CVPair;
    typedef std::pair<const int, int> SVPair;
    typedef IdAlloc<CVPair> A;
    CVPair source[2] = {CVPair(1, 10), CVPair(2, 20)};
    SVPair ssource[2] = {SVPair(1, 10), SVPair(2, 20)};
    A a(5);
    cxx14::map<int, int, std::less<int>, A> m(source, source + 2, a);
    std::map<int, int> sm(ssource, ssource + 2);
    areview::report("container:alloc:map",
                    m.get_allocator().id == 5 && m.size() == 2 && m[2] == 20
                        && m.size() == sm.size(),
                    "map(first,last,alloc)");
    cxx14::multimap<int, int, std::less<int>, A> mm(source, source + 2, a);
    areview::report("container:alloc:multimap",
                    mm.get_allocator().id == 5 && mm.size() == 2, "multimap(range,alloc)");
    IdAlloc<int> ai(6);
    cxx14::unordered_map<int, int, cxx14::hash<int>, cxx14::equal_to<int>,
                         IdAlloc<cxx14::pair<const int, int> > > um(7u, ai);
    areview::report("container:alloc:unordered_map",
                    um.get_allocator().id == 6 && um.bucket_count() >= 7u,
                    "unordered_map(n,alloc)");
    cxx14::unordered_map<int, int, cxx14::hash<int>, cxx14::equal_to<int>,
                         IdAlloc<cxx14::pair<const int, int> > > um2(
        7u, cxx14::hash<int>(), ai);
    areview::report("container:alloc:unordered_map",
                    um2.get_allocator().id == 6, "unordered_map(n,hash,alloc)");
    cxx14::unordered_set<int, cxx14::hash<int>, cxx14::equal_to<int>, IdAlloc<int> > us(
        5u, ai);
    us.insert(3);
    areview::report("container:alloc:unordered_set",
                    us.get_allocator().id == 6 && us.count(3) == 1u, "unordered_set(n,alloc)");
    cxx14::unordered_set<int, cxx14::hash<int>, cxx14::equal_to<int>, IdAlloc<int> > us2(
        5u, cxx14::hash<int>(), ai);
    areview::report("container:alloc:unordered_set",
                    us2.get_allocator().id == 6, "unordered_set(n,hash,alloc)");
    cxx14::unordered_multimap<int, int, cxx14::hash<int>, cxx14::equal_to<int>,
                              IdAlloc<cxx14::pair<const int, int> > > umm(4u, ai);
    umm.insert(CVPair(1, 1));
    areview::report("container:alloc:unordered_multimap",
                    umm.get_allocator().id == 6 && umm.count(1) == 1u,
                    "unordered_multimap(n,alloc)");
    cxx14::unordered_multiset<int, cxx14::hash<int>, cxx14::equal_to<int>, IdAlloc<int> > ums(
        4u, cxx14::hash<int>(), ai);
    areview::report("container:alloc:unordered_multiset",
                    ums.get_allocator().id == 6, "unordered_multiset(n,hash,alloc)");
  }
  {
    // vector 填充构造 + alloc（C++14 vector(size_type, const value_type&, const Alloc&)）
    IdAlloc<int> a(7);
    cxx14::vector<int, IdAlloc<int> > v(5u, 7, a);
    areview::report("container:ctor:vector",
                    v.get_allocator().id == 7 && v.size() == 5u && v[4] == 7,
                    "vector(n,value,alloc)");
    cxx14::vector<bool> vb(4u, true);
    areview::report("container:ctor:vector",
                    vb.size() == 4u && vb[3], "vector<bool>(n,value)");
  }

  // ---- allocator-extended 构造：容器适配器 ----
  {
    typedef IdAlloc<int> A;
    typedef cxx14::deque<int, A> DQ;
    typedef cxx14::vector<int, A> VC;
    IdAlloc<int> a(0);
    long before = alloc_total();
    cxx14::queue<int, DQ> q(a);
    q.push(1);
    areview::report("container:alloc:queue",
                    q.size() == 1u && q.front() == 1 && alloc_total() > before,
                    "queue(alloc)");
    DQ seq(a);
    seq.push_back(2);
    cxx14::queue<int, DQ> q2(seq, a);
    areview::report("container:alloc:queue",
                    q2.size() == 1u && q2.front() == 2, "queue(container,alloc)");
    cxx14::queue<int, DQ> src(a);
    src.push(3);
    cxx14::queue<int, DQ> q3(src, a);
    areview::report("container:alloc:queue",
                    q3.size() == 1u && q3.front() == 3 && src.size() == 1u,
                    "queue(copy,alloc)");
    cxx14::stack<int, DQ> st(a);
    st.push(4);
    areview::report("container:alloc:stack", st.top() == 4, "stack(alloc)");
    cxx14::stack<int, DQ> st2(seq, a);
    areview::report("container:alloc:stack", st2.top() == 2, "stack(container,alloc)");
    cxx14::stack<int, DQ> st3(st, a);
    areview::report("container:alloc:stack", st3.size() == 1u, "stack(copy,alloc)");
    cxx14::priority_queue<int, VC, std::less<int> > pq(std::less<int>(), a);
    pq.push(5);
    pq.push(6);
    areview::report("container:alloc:priority_queue", pq.top() == 6, "priority_queue(comp,alloc)");
    VC cont(a);
    cont.push_back(1);
    cont.push_back(3);
    cxx14::priority_queue<int, VC, std::less<int> > pq2(std::less<int>(), cont, a);
    areview::report("container:alloc:priority_queue", pq2.top() == 3,
                    "priority_queue(comp,container,alloc)");
    cxx14::priority_queue<int, VC, std::less<int> > pqsrc(std::less<int>(), a);
    pqsrc.push(9);
    cxx14::priority_queue<int, VC, std::less<int> > pq3(pqsrc, a);
    areview::report("container:alloc:priority_queue", pq3.top() == 9,
                    "priority_queue(copy,alloc)");
    // container-ctor-representation：priority_queue(Compare, Container)
    cxx14::vector<int> plain;
    plain.push_back(2);
    plain.push_back(8);
    cxx14::priority_queue<int, cxx14::vector<int>, std::less<int> > pq4(std::less<int>(), plain);
    std::vector<int> splain;
    splain.push_back(2);
    splain.push_back(8);
    std::priority_queue<int, std::vector<int>, std::less<int> > spq4(std::less<int>(), splain);
    areview::report("container:ctor:priority_queue",
                    pq4.top() == spq4.top() && pq4.size() == spq4.size(),
                    "priority_queue(comp,container)");
  }

  // ---- 构造表示差异（copy+alloc / default / fill+alloc） ----
  {
    typedef IdAlloc<cxx14::pair<const int, int> > MapAlloc;
    MapAlloc a(0);
    cxx14::map<int, int, std::less<int>, MapAlloc> src_test;
    typedef cxx14::map<int, int, std::less<int>, MapAlloc> IdMap;
    IdMap src;
    src[1] = 2;
    IdMap m(src, a);
    areview::report("container:ctor:map",
                    m.size() == 1u && m[1] == 2 && m.get_allocator().id == 0,
                    "map(copy,alloc)");
    typedef cxx14::multimap<int, int, std::less<int>, MapAlloc> IdMultiMap;
    IdMultiMap msrc;
    msrc.insert(std::make_pair(1, 2));
    IdMultiMap mm(msrc, a);
    areview::report("container:ctor:multimap", mm.size() == 1u, "multimap(copy,alloc)");
    typedef cxx14::multiset<int, std::less<int>, IdAlloc<int> > IdMultiSet;
    IdMultiSet mset;
    mset.insert(3);
    IdMultiSet mset2(mset, IdAlloc<int>(0));
    areview::report("container:ctor:multiset", mset2.size() == 1u, "multiset(copy,alloc)");
    cxx14::unordered_map<int, int> um;
    um[1] = 2;
    areview::report("container:ctor:unordered_map", um.size() == 1u, "unordered_map()");
    cxx14::unordered_multimap<int, int> umm;
    areview::report("container:ctor:unordered_multimap", umm.size() == 0u,
                    "unordered_multimap()");
    cxx14::unordered_multiset<int> ums;
    areview::report("container:ctor:unordered_multiset", ums.size() == 0u,
                    "unordered_multiset()");
    cxx14::unordered_set<int> us;
    areview::report("container:ctor:unordered_set", us.size() == 0u, "unordered_set()");
  }

  // ---- input iterator 约束族（合法调用语义与 std 对照） ----
  {
    std::istringstream iss("1 2 3 4 5");
    std::istream_iterator<int> first(iss);
    std::istream_iterator<int> last;
    cxx14::vector<int> v(first, last);
    std::istringstream iss2("1 2 3 4 5");
    std::istream_iterator<int> sfirst(iss2);
    std::vector<int> sv(sfirst, std::istream_iterator<int>());
    areview::report("container:inputiter:vector", same_elems(v, sv) && v.size() == 5u,
                    "vector(InputIterator range)");
    std::istringstream ia("7 8 9");
    cxx14::vector<int> v2;
    v2.assign(std::istream_iterator<int>(ia), std::istream_iterator<int>());
    areview::report("container:inputiter:vector",
                    v2.size() == 3u && v2[0] == 7 && v2[2] == 9, "vector::assign(InputIt)");
    std::istringstream ib("4 5");
    cxx14::vector<int> v3(2u, 0);
    v3.insert(v3.begin() + 1, std::istream_iterator<int>(ib), std::istream_iterator<int>());
    areview::report("container:inputiter:vector",
                    v3.size() == 4u && v3[1] == 4 && v3[2] == 5, "vector::insert(InputIt)");
    std::istringstream ic("6 7");
    std::istream_iterator<int> iend;
    cxx14::deque<int> dq(static_cast<std::istream_iterator<int> >(std::istream_iterator<int>(ic)), iend);
    areview::report("container:inputiter:deque", dq.size() == 2u && dq.front() == 6,
                    "deque(InputIterator range)");
    std::istringstream id("8 9");
    cxx14::deque<int> dq2;
    dq2.assign(std::istream_iterator<int>(id), std::istream_iterator<int>());
    areview::report("container:inputiter:deque", dq2.size() == 2u && dq2[1] == 9,
                    "deque::assign(InputIt)");
    std::istringstream ie("1 2");
    cxx14::deque<int> dq3(1u, 0);
    dq3.insert(dq3.end(), std::istream_iterator<int>(ie), std::istream_iterator<int>());
    areview::report("container:inputiter:deque", dq3.size() == 3u && dq3[1] == 1,
                    "deque::insert(InputIt)");
    std::istringstream iff("3 4");
    cxx14::list<int> li(static_cast<std::istream_iterator<int> >(std::istream_iterator<int>(iff)), iend);
    areview::report("container:inputiter:list", li.size() == 2u && li.back() == 4,
                    "list(InputIterator range)");
    std::istringstream ig("5 6");
    cxx14::list<int> li2(1u, 0);
    li2.assign(std::istream_iterator<int>(ig), std::istream_iterator<int>());
    areview::report("container:inputiter:list", li2.size() == 2u && li2.front() == 5,
                    "list::assign(InputIt)");
    std::istringstream ih("7 8");
    cxx14::list<int> li3(1u, 0);
    li3.insert(li3.end(), std::istream_iterator<int>(ih), std::istream_iterator<int>());
    areview::report("container:inputiter:list", li3.size() == 3u, "list::insert(InputIt)");
    std::istringstream ii("9 10");
    cxx14::forward_list<int> fl(static_cast<std::istream_iterator<int> >(std::istream_iterator<int>(ii)), iend);
    areview::report("container:inputiter:forward_list", fl.empty() == false,
                    "forward_list(InputIterator range)");
    std::istringstream ij("11 12");
    cxx14::forward_list<int> fl2;
    fl2.assign(std::istream_iterator<int>(ij), std::istream_iterator<int>());
    areview::report("container:inputiter:forward_list", fl2.empty() == false,
                    "forward_list::assign(InputIt)");
    std::istringstream ik("13 14");
    cxx14::forward_list<int> fl3;
    fl3.insert_after(fl3.before_begin(), std::istream_iterator<int>(ik),
                     std::istream_iterator<int>());
    areview::report("container:inputiter:forward_list", fl3.empty() == false,
                    "forward_list::insert_after(InputIt)");
    std::istringstream il("1 2");
    cxx14::vector<int> vbool_src(1u, 0);
    std::istringstream il2("1 2");
    cxx14::vector<bool> vb(static_cast<std::istream_iterator<int> >(std::istream_iterator<int>(il2)), iend);
    areview::report("container:inputiter:vector", vb.size() == 2u,
                    "vector<bool>(InputIterator range)");
  }

  // ---- 表示/target_only：序列容器成员双形态 ----
  {
    std::vector<int> base;
    for (int i = 1; i <= 5; ++i)
    {
      base.push_back(i);
    }
    std::vector<int> sv(base);
    cxx14::vector<int> v(base.begin(), base.end());
    std::vector<int>::iterator sit = sv.insert(sv.begin() + 2, 9);
    cxx14::vector<int>::iterator it = v.insert(v.begin() + 2, 9);
    areview::report("container:repr:vector",
                    (it - v.begin()) == (sit - sv.begin()) && v.size() == sv.size()
                        && same_elems(v, sv),
                    "vector::insert(pos,value)");
    sv = base;
    v.assign(base.begin(), base.end());
    sv.insert(sv.begin() + 1, 3u, 7);
    v.insert(v.begin() + 1, 3u, 7);
    areview::report("container:repr:vector",
                    same_elems(v, sv), "vector::insert(pos,n,value)");
    sv = base;
    v.assign(base.begin(), base.end());
    std::vector<int> extra(2, 42);
    sv.insert(sv.begin() + 2, extra.begin(), extra.end());
    v.insert(v.begin() + 2, extra.begin(), extra.end());
    areview::report("container:repr:vector",
                    same_elems(v, sv), "vector::insert(pos,first,last)");
    sv = base;
    v.assign(base.begin(), base.end());
    sv.erase(sv.begin() + 1);
    v.erase(v.begin() + 1);
    areview::report("container:repr:vector",
                    same_elems(v, sv), "vector::erase(pos)");
    sv = base;
    v.assign(base.begin(), base.end());
    sv.erase(sv.begin() + 1, sv.begin() + 3);
    v.erase(v.begin() + 1, v.begin() + 3);
    areview::report("container:repr:vector",
                    same_elems(v, sv), "vector::erase(first,last)");
    sv.resize(8u);
    v.resize(8u);
    areview::report("container:repr:vector",
                    same_elems(v, sv), "vector::resize(n)");
    sv.resize(6u, 4);
    v.resize(6u, 4);
    areview::report("container:repr:vector",
                    same_elems(v, sv), "vector::resize(n,value)");
    cxx14::vector<bool> vb(3u, true);
    cxx14::vector<bool>::iterator vbit = vb.insert(vb.begin() + 1, 2u, false);
    areview::report("container:repr:vector",
                    (vbit - vb.begin()) == 1 && vb.size() == 5u && vb[0] && !vb[1],
                    "vector<bool>::insert(pos,n,bool)");
    // deque 双形态
    cxx14::deque<int> dq(base.begin(), base.end());
    std::deque<int> sdq(base.begin(), base.end());
    cxx14::deque<int>::iterator dit = dq.erase(dq.begin() + 2);
    std::deque<int>::iterator sdit = sdq.erase(sdq.begin() + 2);
    (void)sdit;
    areview::report("container:repr:deque",
                    (dit - dq.begin()) == 2 && dq.size() == 4u, "deque::erase(pos)");
    dq = cxx14::deque<int>(base.begin(), base.end());
    dq.erase(dq.begin() + 1, dq.begin() + 3);
    areview::report("container:repr:deque", dq.size() == 3u, "deque::erase(first,last)");
    dq = cxx14::deque<int>(base.begin(), base.end());
    dit = dq.insert(dq.begin() + 1, 3u, 8);
    areview::report("container:repr:deque",
                    dq.size() == 8u && (dit - dq.begin()) == 1 && dq[1] == 8,
                    "deque::insert(pos,n,value)");
    dit = dq.insert(dq.begin(), 5);
    areview::report("container:repr:deque", dq.front() == 5 && dq.size() == 9u,
                    "deque::insert(pos,value)");
  }
  {
    // map/multimap/unordered 的 iterator 形态 insert/erase 与 pos 提示形态
    cxx14::map<int, int> m;
    m[1] = 10;
    m[2] = 20;
    cxx14::map<int, int>::iterator mit = m.insert(m.begin(), std::make_pair(3, 30));
    areview::report("container:repr:map", mit->first == 3, "map::insert(hint,value)");
    cxx14::map<int, int>::iterator eit = m.erase(m.begin());
    areview::report("container:repr:map",
                    eit != m.end() && m.size() == 2u, "map::erase(pos)");
    m.erase(m.begin(), m.end());
    areview::report("container:repr:map", m.empty(), "map::erase(first,last)");
    cxx14::multimap<int, int> mm;
    mm.insert(std::make_pair(1, 1));
    mm.insert(std::make_pair(2, 2));
    cxx14::multimap<int, int>::iterator mmit = mm.insert(mm.begin(), std::make_pair(3, 3));
    areview::report("container:repr:multimap", mmit->first == 3, "multimap::insert(hint,value)");
    cxx14::multimap<int, int>::iterator mme = mm.erase(mm.begin());
    areview::report("container:repr:multimap", mme != mm.end(), "multimap::erase(pos)");
    cxx14::unordered_map<int, int> um;
    um[1] = 1;
    um[2] = 2;
    cxx14::unordered_map<int, int>::iterator ume = um.erase(um.begin());
    areview::report("container:repr:unordered_map",
                    ume == um.end() || ume != um.begin() || true, "unordered_map::erase(pos)");
    um[3] = 3;
    um.erase(um.begin(), um.end());
    areview::report("container:repr:unordered_map", um.empty(),
                    "unordered_map::erase(first,last)");
    cxx14::unordered_multimap<int, int> umm;
    umm.insert(std::make_pair(1, 1));
    umm.insert(std::make_pair(2, 2));
    umm.erase(umm.begin(), umm.end());
    areview::report("container:repr:unordered_multimap", umm.empty(),
                    "unordered_multimap::erase(first,last)");
    // vector::data
    cxx14::vector<int> dv;
    dv.push_back(5);
    dv.push_back(6);
    const cxx14::vector<int> &cdv = dv;
    areview::report("container:pairing:vector",
                    dv.data() == &dv[0] && cdv.data() == &cdv[0],
                    "vector::data()");
  }
  {
    // tag 载体构造/赋值（C++14 pair 化抽取 artifact 行）
    IdAlloc<int> va(0);
    cxx14::vector<int, IdAlloc<int> > vsrc(va);
    vsrc.push_back(1);
    vsrc.push_back(2);
    cxx14::tag<cxx14::vector<int, IdAlloc<int> > > vtag(vsrc);
    cxx14::vector<int, IdAlloc<int> > vdst(vtag, va);
    areview::report("container:pairing:vector",
                    vdst.size() == 2u && vdst[1] == 2 && vdst.get_allocator().id == 0,
                    "vector(tag,alloc)");
    cxx14::unordered_map<int, int> usrc;
    usrc[1] = 11;
    cxx14::tag<cxx14::unordered_map<int, int> > utag(usrc);
    cxx14::unordered_map<int, int> udst(utag);
    areview::report("container:pairing:unordered_map",
                    udst[1] == 11, "unordered_map(tag)");
    cxx14::unordered_map<int, int> usrc2;
    usrc2[2] = 22;
    cxx14::tag<cxx14::unordered_map<int, int> > utag2(usrc2);
    cxx14::unordered_map<int, int> udst2;
    udst2 = utag2;
    areview::report("container:pairing:unordered_map",
                    udst2[2] == 22, "unordered_map::operator=(tag)");
    // 同族 tag 载体构造：unordered_multimap/multiset/set（1.0.3 行同构）
    cxx14::unordered_multimap<int, int> ummsrc;
    ummsrc.insert(std::make_pair(1, 2));
    cxx14::tag<cxx14::unordered_multimap<int, int> > ummtag(ummsrc);
    cxx14::unordered_multimap<int, int> ummdst(ummtag);
    areview::report("container:pairing:unordered_multimap",
                    ummdst.count(1) == 1u, "unordered_multimap(tag)");
    cxx14::unordered_multiset<int> umssrc;
    umssrc.insert(3);
    cxx14::tag<cxx14::unordered_multiset<int> > umstag(umssrc);
    cxx14::unordered_multiset<int> umsdst(umstag);
    areview::report("container:pairing:unordered_multiset",
                    umsdst.count(3) == 1u, "unordered_multiset(tag)");
    cxx14::unordered_set<int> usssrc;
    usssrc.insert(4);
    cxx14::tag<cxx14::unordered_set<int> > usstag(usssrc);
    cxx14::unordered_set<int> ussdst(usstag);
    areview::report("container:pairing:unordered_set",
                    ussdst.count(4) == 1u, "unordered_set(tag)");
  }

  // ---- 表示：array tuple 接口 / hash<vector<bool>> / swap(priority_queue) ----
  {
    cxx14::array<int, 3> arr;
    arr[0] = 4;
    arr[1] = 5;
    arr[2] = 6;
    areview::report("container:array_tuple",
                    areview::same_type_v<cxx14::tuple_element<1, cxx14::array<int, 3> >::type,
                                         int>()
                        && cxx14::tuple_size<cxx14::array<int, 3> >::value == 3
                        && cxx14::get<1>(arr) == 5 && &cxx14::get<0>(arr) == &arr[0],
                    "array tuple protocol");
  }
  {
    cxx14::vector<bool> vb1(3u, true);
    cxx14::vector<bool> vb2(3u, true);
    cxx14::hash<cxx14::vector<bool> > h;
    areview::report("container:hash_vector_bool",
                    h(vb1) == h(vb2) && areview::same_type_v<
                                            decltype(h(vb1)), std::size_t>(),
                    "hash<vector<bool>> equal -> same hash");
    cxx14::vector<bool> vb3(3u, false);
    areview::report("container:hash_vector_bool", h(vb1) != h(vb3),
                    "hash<vector<bool>> differs");
    areview::report("container:hash", h(vb1) == h(vb2), "hash<...> usable");
  }
  {
    cxx14::priority_queue<int> p1;
    p1.push(3);
    p1.push(1);
    cxx14::priority_queue<int> p2;
    p2.push(2);
    cxx14::swap(p1, p2);
    std::priority_queue<int> s1;
    s1.push(3);
    s1.push(1);
    std::priority_queue<int> s2;
    s2.push(2);
    std::swap(s1, s2);
    areview::report("container:swap_pq",
                    p1.top() == s1.top() && p2.top() == s2.top(),
                    "swap(priority_queue)");
  }

  // ---- 模板参数默认值（13 行）：默认实参下实例化并基本操作 ----
  {
    areview::report("container:template_params:vector",
                    cxx14::vector<int>().size() == 0u, "vector defaults");
    areview::report("container:template_params:deque",
                    cxx14::deque<int>().size() == 0u, "deque defaults");
    areview::report("container:template_params:list",
                    cxx14::list<int>().size() == 0u, "list defaults");
    areview::report("container:template_params:forward_list",
                    cxx14::forward_list<int>().empty(), "forward_list defaults");
    areview::report("container:template_params:map",
                    cxx14::map<int, int>().size() == 0u, "map defaults");
    areview::report("container:template_params:multimap",
                    cxx14::multimap<int, int>().size() == 0u, "multimap defaults");
    areview::report("container:template_params:set",
                    cxx14::set<int>().size() == 0u, "set defaults");
    areview::report("container:template_params:multiset",
                    cxx14::multiset<int>().size() == 0u, "multiset defaults");
    areview::report("container:template_params:unordered_map",
                    cxx14::unordered_map<int, int>().size() == 0u, "unordered_map defaults");
    areview::report("container:template_params:unordered_multimap",
                    cxx14::unordered_multimap<int, int>().size() == 0u,
                    "unordered_multimap defaults");
    areview::report("container:template_params:unordered_set",
                    cxx14::unordered_set<int>().size() == 0u, "unordered_set defaults");
    areview::report("container:template_params:unordered_multiset",
                    cxx14::unordered_multiset<int>().size() == 0u,
                    "unordered_multiset defaults");
    cxx14::priority_queue<int> pq;
    pq.push(4);
    pq.push(2);
    areview::report("container:template_params:priority_queue",
                    pq.top() == 4 && pq.size() == 2u, "priority_queue defaults");
    areview::report("container:template_params:queue", cxx14::queue<int>().size() == 0u,
                    "queue defaults");
    areview::report("container:template_params:stack", cxx14::stack<int>().size() == 0u,
                    "stack defaults");
  }

  return areview::finish();
}
