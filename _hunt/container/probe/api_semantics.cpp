// api_semantics.cpp —— 容器 API 语义差分：insert/erase 返回值、hint insert、
// 自引用元素插入、move-only 元素（tag 移动载体）、emplace 0~8 元。
// 两侧同源码：g++ -std=c++14 -DREF_SIDE (std) / -std=c++98 (cxx14)；输出 diff。
#include <cstdio>
#include <cstdlib>
#include <cstddef>

#ifdef REF_SIDE
#include <deque>
#include <forward_list>
#include <list>
#include <map>
#include <memory>
#include <set>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>
namespace C = std;
#define MOVE(x) std::move(x)
typedef std::unique_ptr<int> UP;
#else
#include <cxx14/cxx14.hpp>
namespace C = cxx14;
#define MOVE(x) cxx14::move(x)
typedef cxx14::unique_ptr<int> UP;
#endif

static int g_fail = 0;
static void chk(const char* __tag, bool __ok) {
  if (!__ok) ++g_fail;
  printf("%s %s\n", __tag, __ok ? "OK" : "FAIL");
}
static void out(const char* __tag, long __a, long __b) {
  printf("%s a=%ld b=%ld\n", __tag, __a, __b);
}

static long g_hash(long __h, long __v) { return (__h * 131 + __v) & 0x7fffffffL; }

// ---------------------------------------------------------------------------
// 1) insert/erase 返回值（C++11 语义：insert 返回首插入元素迭代器、
//    erase(it) 返回后继、关联容器 insert 返回 pair<iterator,bool>）
// ---------------------------------------------------------------------------
static void test_returns() {
  {
    C::vector<int> __v;
    for (int __i = 0; __i < 5; ++__i) __v.push_back(__i * 10);
    C::vector<int>::iterator __it = __v.insert(__v.begin() + 2, 777);
    out("vec-insert-ret", (long)(__it - __v.begin()), (long)*__it);
    /* vector::insert(pos,n,v) 的返回类型另由 compile-probe 覆盖 */
    C::vector<int>::iterator __it3 = __v.erase(__v.begin() + 1);
    out("vec-erase-ret", (long)(*__it3), (long)(__it3 - __v.begin()));
    // 区间 erase 返回末删除元素的后继
    C::vector<int>::iterator __it4 = __v.erase(__v.begin(), __v.begin() + 2);
    out("vec-erase-range-ret", (long)(*__it4), (long)(__it4 - __v.begin()));
  }
  {
    C::list<int> __l;
    for (int __i = 0; __i < 5; ++__i) __l.push_back(__i);
    C::list<int>::iterator __it = __l.insert(__l.begin(), 99);
    out("list-insert-ret", (long)*__it, (long)__l.size());
    C::list<int>::iterator __itn = __l.insert(__l.begin(), (std::size_t)2, 77);
    out("list-insert-n-ret", (long)*__itn, (long)__l.size());
    int __arr[2] = {31, 32};
    C::list<int>::iterator __itr = __l.insert(__l.end(), __arr, __arr + 2);
    out("list-insert-range-ret", (long)*__itr, (long)__l.size());
    C::list<int>::iterator __it2 = __l.erase(__it);
    out("list-erase-ret", (long)*__it2, (long)__l.size());
  }
  {
    C::deque<int> __d;
    for (int __i = 0; __i < 5; ++__i) __d.push_back(__i);
    C::deque<int>::iterator __it = __d.insert(__d.begin() + 1, 55);
    out("deque-insert-ret", (long)*__it, (long)__d.size());
    C::deque<int>::iterator __itn = __d.insert(__d.begin(), (std::size_t)2, 66);
    out("deque-insert-n-ret", (long)*__itn, (long)__d.size());
    C::deque<int>::iterator __it2 = __d.erase(__it);
    out("deque-erase-ret", (long)*__it2, (long)__d.size());
  }
  {
    C::map<int, int> __m;
    C::pair<C::map<int, int>::iterator, bool> __r =
        __m.insert(C::map<int, int>::value_type(1, 10));
    out("map-insert-pair", (long)__r.second, (long)__r.first->first);
    C::pair<C::map<int, int>::iterator, bool> __r2 =
        __m.insert(C::map<int, int>::value_type(1, 20));
    out("map-insert-dup", (long)__r2.second, (long)__r2.first->second);
    C::map<int, int>::iterator __n = __m.erase(__m.begin());
    out("map-erase-ret-end", (long)(__n == __m.end()), 0);
  }
  {
    C::set<int> __s;
    C::pair<C::set<int>::iterator, bool> __r = __s.insert(5);
    out("set-insert-pair", (long)__r.second, (long)*__r.first);
    out("set-insert-dup", (long)__s.insert(5).second, 0);
  }
  {
    C::unordered_map<int, int> __u;
    C::pair<C::unordered_map<int, int>::iterator, bool> __r =
        __u.insert(C::unordered_map<int, int>::value_type(7, 8));
    out("umap-insert-pair", (long)__r.second, (long)__r.first->second);
    out("umap-insert-dup", (long)__u.insert(
        C::unordered_map<int, int>::value_type(7, 9)).second, 0);
  }
}

// ---------------------------------------------------------------------------
// 2) hint insert：任意 hint（含"错误"位置）必须仍得到正确内容
// ---------------------------------------------------------------------------
static void test_hint() {
  {
    C::map<int, int> __m;
    for (int __i = 1; __i <= 3; ++__i) __m.insert(C::map<int, int>::value_type(__i, __i));
    __m.insert(__m.end(), C::map<int, int>::value_type(9, 9));       // 正确 hint
    __m.insert(__m.begin(), C::map<int, int>::value_type(5, 5));     // 错误 hint
    __m.insert(__m.find(2), C::map<int, int>::value_type(6, 6));     // 错误 hint
    __m.insert(__m.end(), C::map<int, int>::value_type(0, 0));
    long __s = 0;
    for (C::map<int, int>::iterator __it = __m.begin(); __it != __m.end(); ++__it)
      __s = __s * 10 + __it->first;
    out("map-hint-content", __s, (long)__m.size());
  }
  {
    C::set<int> __s;
    for (int __i = 1; __i <= 4; ++__i) __s.insert(__i);
    __s.insert(__s.begin(), 0);
    __s.insert(__s.end(), 9);
    __s.insert(__s.find(2), 7);
    long __s2 = 0;
    for (C::set<int>::iterator __it = __s.begin(); __it != __s.end(); ++__it)
      __s2 = __s2 * 10 + *__it;
    out("set-hint-content", __s2, (long)__s.size());
  }
  {
    C::multimap<int, int> __m;
    for (int __i = 1; __i <= 3; ++__i) {
      __m.insert(C::multimap<int, int>::value_type(2, __i));
    }
    __m.insert(__m.begin(), C::multimap<int, int>::value_type(2, 4));
    __m.insert(__m.end(), C::multimap<int, int>::value_type(1, 0));
    long __sum = 0;
    for (C::multimap<int, int>::iterator __it = __m.begin(); __it != __m.end(); ++__it)
      __sum += __it->second;
    out("mmap-hint-content", __sum, (long)__m.size());
  }
  {
    C::unordered_map<int, int> __u;
    for (int __i = 0; __i < 20; ++__i)
      __u.insert(C::unordered_map<int, int>::value_type(__i, __i));
    __u.insert(__u.begin(), C::unordered_map<int, int>::value_type(100, 100));
    __u.insert(__u.end(), C::unordered_map<int, int>::value_type(101, 101));
    __u.insert(__u.begin(), C::unordered_map<int, int>::value_type(0, 999));  // 已存在
    out("umap-hint-size", (long)__u.size(), (long)__u.count(0));
    out("umap-hint-val", (long)__u.find(0)->second, (long)__u.find(100)->second);
  }
}

// ---------------------------------------------------------------------------
// 3) 自引用值插入：insert(pos, v[i]) / push_back(v[i]) 触发扩容时必须安全
// ---------------------------------------------------------------------------
static void test_selfvalue() {
  {
    C::vector<int> __v;
    for (int __i = 0; __i < 8; ++__i) __v.push_back(__i);
    __v.reserve(__v.size());  // 下次 push 必然扩容
    int __copy = __v[0];
    __v.push_back(__copy);    // 常规
    __v.push_back(__v[0]);    // 值来自自身元素（扩容）
    __v.insert(__v.begin(), __v[3]);   // 值来自自身元素（平移）
    int __sum = 0;
    for (C::vector<int>::iterator __it = __v.begin(); __it != __v.end(); ++__it)
      __sum = __sum * 7 + *__it;
    out("vec-selfvalue", __sum, (long)__v.size());
  }
  {
    // 元素内部自引用：vector<vector<int> > push_back(v[0])
    C::vector<C::vector<int> > __vv;
    for (int __i = 0; __i < 4; ++__i) {
      C::vector<int> __t;
      __t.push_back(__i);
      __t.push_back(__i * 2);
      __vv.push_back(__t);
    }
    __vv.push_back(__vv[0]);
    __vv.insert(__vv.begin(), __vv[2]);
    long __sum = 0;
    for (C::vector<C::vector<int> >::iterator __it = __vv.begin(); __it != __vv.end(); ++__it)
      for (C::vector<int>::iterator __jt = __it->begin(); __jt != __it->end(); ++__jt)
        __sum += *__jt;
    out("vec-nested-selfvalue", __sum, (long)__vv.size());
  }
}

// ---------------------------------------------------------------------------
// 4) move-only 元素：tag 移动载体（push_back/insert/emplace/erase/reserve/splice）
// ---------------------------------------------------------------------------
static void test_moveonly() {
  {
    C::vector<UP> __v;
    for (int __i = 0; __i < 5; ++__i) {
      UP __p(new int(__i));
      __v.push_back(MOVE(__p));
    }
    UP __p100(new int(100));
    __v.insert(__v.begin() + 2, MOVE(__p100));
    __v.reserve(50);
    __v.erase(__v.begin());
    long __sum = 0;
    for (C::vector<UP>::iterator __it = __v.begin(); __it != __v.end(); ++__it)
      __sum = __sum * 10 + (__it->get() ? *(*__it) : -1);
    out("vec-moveonly", __sum, (long)__v.size());
  }
  {
    C::list<UP> __l;
    for (int __i = 0; __i < 4; ++__i) {
      UP __p(new int(__i));
      __l.push_back(MOVE(__p));
    }
    C::list<UP> __l2;
    UP __p50(new int(50));
    __l2.push_back(MOVE(__p50));
    __l.splice(__l.end(), __l2);
    UP __p60(new int(60));
    __l.insert(__l.begin(), MOVE(__p60));
    long __sum = 0;
    for (C::list<UP>::iterator __it = __l.begin(); __it != __l.end(); ++__it)
      __sum = __sum * 10 + *(*__it);
    out("list-moveonly", __sum, (long)__l.size());
  }
  {
    C::deque<UP> __d;
    for (int __i = 0; __i < 3; ++__i) {
      UP __p(new int(__i));
      __d.push_back(MOVE(__p));
    }
    UP __p70(new int(70));
    __d.push_front(MOVE(__p70));
    out("deque-moveonly", (long)*(*__d.begin()), (long)__d.size());
  }
  {
    C::forward_list<UP> __f;
    for (int __i = 0; __i < 3; ++__i) {
      UP __p(new int(__i));
      __f.push_front(MOVE(__p));
    }
    out("flist-moveonly", (long)*(*__f.begin()), 0);
  }
  {
    typedef C::map<int, UP> M;
    M __m;
    for (int __i = 0; __i < 3; ++__i) {
      UP __p(new int(__i * 11));
      __m.emplace(__i, MOVE(__p));
    }
    UP __p33(new int(33));
    __m[3] = MOVE(__p33);                // operator[] + move assign
    UP __p99(new int(99));
    __m.emplace(9, MOVE(__p99));
    long __sum = 0;
    for (M::iterator __it = __m.begin(); __it != __m.end(); ++__it)
      __sum = __sum * 10 + *(__it->second);
    out("map-moveonly", __sum, (long)__m.size());
    __m.erase(1);
    out("map-moveonly-erase", (long)__m.size(), 0);
  }
}

// ---------------------------------------------------------------------------
// 5) emplace 0~8 元（C++98 载体定长展开）
// ---------------------------------------------------------------------------
struct E {
  int v;
  E() : v(0) {}
  explicit E(int __a) : v(__a) {}
  E(int __a, int __b) : v(__a + __b) {}
  E(int __a, int __b, int __c) : v(__a + __b + __c) {}
  E(int __a, int __b, int __c, int __d) : v(__a + __b + __c + __d) {}
  E(int __a, int __b, int __c, int __d, int __e)
      : v(__a + __b + __c + __d + __e) {}
  E(int __a, int __b, int __c, int __d, int __e, int __f)
      : v(__a + __b + __c + __d + __e + __f) {}
  E(int __a, int __b, int __c, int __d, int __e, int __f, int __g)
      : v(__a + __b + __c + __d + __e + __f + __g) {}
  E(int __a, int __b, int __c, int __d, int __e, int __f, int __g, int __h)
      : v(__a + __b + __c + __d + __e + __f + __g + __h) {}
};

static void test_emplace() {
  C::vector<E> __v;
  __v.emplace_back();
  __v.emplace_back(1);
  __v.emplace_back(1, 2);
  __v.emplace_back(1, 2, 3);
  __v.emplace_back(1, 2, 3, 4);
  __v.emplace_back(1, 2, 3, 4, 5);
  __v.emplace_back(1, 2, 3, 4, 5, 6);
  __v.emplace_back(1, 2, 3, 4, 5, 6, 7);
  __v.emplace_back(1, 2, 3, 4, 5, 6, 7, 8);
  long __s = 0;
  for (C::vector<E>::iterator __it = __v.begin(); __it != __v.end(); ++__it)
    __s = __s * 13 + __it->v;
  out("vector-emplace", __s, (long)__v.size());
  C::vector<E>::iterator __it = __v.emplace(__v.begin() + 2, 5, 5);
  out("vector-emplace-pos", (long)__it->v, (long)(__it - __v.begin()));
  C::list<E> __l;
  __l.emplace_back(2, 3);
  __l.emplace_front(4);
  __l.emplace(__l.begin(), 1, 1, 1);
  out("list-emplace", (long)__l.size(), (long)__l.front().v);
  typedef C::map<int, E> ME;
  ME __m;
  C::pair<ME::iterator, bool> __mi = __m.emplace(1, E(2, 3));
  out("map-emplace", (long)__mi.first->first, (long)__mi.first->second.v);
  out("map-emplace-dup", (long)__m.emplace(1, E(9, 9)).second, 0);
}

int main() {
  test_returns();
  test_hint();
  test_selfvalue();
  test_moveonly();
  test_emplace();
  printf("SUMMARY fail=%d\n", g_fail);
  return g_fail ? 1 : 0;
}
