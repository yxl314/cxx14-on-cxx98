// semantics.cpp —— 容器语义差分探针：比较器等价类 / 哈希冲突 / 引用与迭代器
// 稳定性 / splice / 关系运算符。
//
// 两侧同源码：g++ -std=c++14 -DREF_SIDE (std) / g++ -std=c++98 (cxx14)；输出 diff。
#include <cstdio>
#include <cstdlib>
#include <cstddef>

#ifdef REF_SIDE
#include <deque>
#include <forward_list>
#include <list>
#include <map>
#include <set>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>
namespace C = std;
#else
#include <cxx14/cxx14.hpp>
namespace C = cxx14;
#endif

static int g_fail = 0;
static void out(const char* __tag, long __a, long __b) {
  printf("%s a=%ld b=%ld\n", __tag, __a, __b);
}
static void chk(const char* __tag, bool __ok) {
  if (!__ok) ++g_fail;
  printf("%s %s\n", __tag, __ok ? "OK" : "FAIL");
}

// 等价类比较器：|a| < |b|
struct AbsCmp {
  bool operator()(int __a, int __b) const {
    int __x = __a < 0 ? -__a : __a;
    int __y = __b < 0 ? -__b : __b;
    return __x < __y;
  }
};
// 逆序比较器
struct RevCmp {
  bool operator()(int __a, int __b) const { return __a > __b; }
};
// 全冲突哈希
struct ZeroHash {
  std::size_t operator()(int) const { return 0; }
};
// 3 桶冲突哈希
struct Mod3Hash {
  std::size_t operator()(int __x) const { return (std::size_t)(__x % 3); }
};

// ---------------------------------------------------------------------------
// 比较器等价类：map / set / multimap / multiset
// ---------------------------------------------------------------------------
static void test_equiv() {
  {
    typedef C::map<int, int, AbsCmp> M;
    M __m;
    __m.insert(M::value_type(1, 10));
    __m.insert(M::value_type(-1, 20));  // 与 1 等价 -> 不插入
    out("map-equiv-size", (long)__m.size(), (long)__m.count(-1));
    __m[-1] = 30;  // 应改到既有等价键上
    out("map-equiv-index", (long)__m.begin()->first, (long)__m.begin()->second);
    out("map-equiv-find", (long)(__m.find(1) != __m.end()),
        (long)(__m.find(-1) != __m.end()));
    __m.erase(-1);  // 等价删除
    out("map-equiv-erase", (long)__m.size(), 0);
  }
  {
    typedef C::multiset<int, AbsCmp> MS;
    MS __s;
    int __vals[8] = {3, -3, 5, -5, 3, 7, -3, -3};
    for (int __i = 0; __i < 8; ++__i) __s.insert(__vals[__i]);
    out("mset-equiv-size", (long)__s.size(), (long)__s.count(3));
    C::pair<MS::iterator, MS::iterator> __r = __s.equal_range(-3);
    long __n = 0;
    for (MS::iterator __it = __r.first; __it != __r.second; ++__it) ++__n;
    out("mset-equiv-equalrange", __n, (long)__s.count(-3));
    __s.erase(3);
    out("mset-equiv-erase", (long)__s.size(), (long)__s.count(3));
  }
  {
    typedef C::set<int, RevCmp> S;
    S __s;
    for (int __i = 7; __i >= 1; --__i) __s.insert(__i);
    long __sum = 0;
    for (S::iterator __it = __s.begin(); __it != __s.end(); ++__it)
      __sum = __sum * 10 + *__it;  // 降序 7654321
    out("set-rev-order", __sum, (long)__s.size());
    out("set-rev-lower", (long)*__s.lower_bound(4), (long)*__s.upper_bound(4));
  }
  {
    typedef C::multimap<int, int, AbsCmp> MM;
    MM __m;
    __m.insert(MM::value_type(2, 1));
    __m.insert(MM::value_type(-2, 2));
    __m.insert(MM::value_type(2, 3));
    __m.insert(MM::value_type(4, 4));
    out("mmap-equiv-size", (long)__m.size(), (long)__m.count(-2));
    C::pair<MM::iterator, MM::iterator> __r = __m.equal_range(2);
    long __sum = 0;
    for (MM::iterator __it = __r.first; __it != __r.second; ++__it)
      __sum += __it->second;
    out("mmap-equiv-range-sum", __sum, (long)__m.count(2));
    __m.erase(-2);
    out("mmap-equiv-erase", (long)__m.size(), (long)__m.count(2));
  }
}

// ---------------------------------------------------------------------------
// unordered_*：rehash 的引用/指针稳定性（标准保证 rehash 不失效引用/指针）
// ---------------------------------------------------------------------------
static void test_rehash_stability() {
  {
    typedef C::unordered_map<int, int> M;
    M __m;
    for (int __i = 0; __i < 200; ++__i) __m.insert(M::value_type(__i, __i * 3));
    int* __p[200];
    int __ok_ref = 1;
    for (int __i = 0; __i < 200; ++__i) {
      M::iterator __it = __m.find(__i);
      __p[__i] = &(__it->second);
    }
    __m.rehash(4000);
    for (int __i = 0; __i < 200; ++__i) {
      if (*__p[__i] != __i * 3) __ok_ref = 0;
      M::iterator __it = __m.find(__i);
      if (__it == __m.end() || &(__it->second) != __p[__i]) __ok_ref = 0;
    }
    chk("umap-rehash-ref-stable", __ok_ref != 0);
    for (int __i = 0; __i < 200; __i += 2) __m.erase(__i);
    int __ok2 = 1;
    for (int __i = 1; __i < 200; __i += 2) {
      if (*__p[__i] != __i * 3) __ok2 = 0;
      if (&(__m.find(__i)->second) != __p[__i]) __ok2 = 0;
    }
    chk("umap-erase-other-ref-stable", __ok2 != 0);
    out("umap-after-erase", (long)__m.size(), 0);
  }
  {
    typedef C::unordered_set<int> S;
    S __s;
    for (int __i = 0; __i < 200; ++__i) __s.insert(__i);
    const int* __p[200];
    int __ok = 1;
    for (int __i = 0; __i < 200; ++__i) __p[__i] = &(*__s.find(__i));
    __s.rehash(2000);
    for (int __i = 0; __i < 200; ++__i) {
      if (*__p[__i] != __i) __ok = 0;
      if (&(*__s.find(__i)) != __p[__i]) __ok = 0;
    }
    chk("uset-rehash-ref-stable", __ok != 0);
  }
  // 有序容器：插入/删除其它元素不失效引用
  {
    typedef C::map<int, int> M;
    M __m;
    for (int __i = 0; __i < 100; ++__i) __m.insert(M::value_type(__i * 2, __i));
    int* __p[100];
    for (int __i = 0; __i < 100; ++__i) __p[__i] = &(__m.find(__i * 2)->second);
    for (int __i = 0; __i < 100; ++__i) __m.insert(M::value_type(__i * 2 + 1, -__i));
    for (int __i = 0; __i < 100; ++__i) __m.erase(__i * 2 + 1);
    int __ok = 1;
    for (int __i = 0; __i < 100; ++__i)
      if (__p[__i] != &(__m.find(__i * 2)->second) || *__p[__i] != __i) __ok = 0;
    chk("map-ref-stable", __ok != 0);
  }
  // deque：push_front/push_back 不失效引用
  {
    typedef C::deque<int> D;
    D __d;
    for (int __i = 0; __i < 100; ++__i) __d.push_back(__i);
    int* __p[100];
    for (int __i = 0; __i < 100; ++__i) __p[__i] = &__d[__i];
    for (int __i = 0; __i < 500; ++__i) {
      __d.push_front(-__i - 1);
      __d.push_back(__i + 1000);
    }
    int __ok = 1;
    for (int __i = 0; __i < 100; ++__i)
      if (__p[__i] != &__d[__i + 500] || *__p[__i] != __i) __ok = 0;
    chk("deque-endpush-ref-stable", __ok != 0);
  }
}

// ---------------------------------------------------------------------------
// list / forward_list splice：迭代器/引用稳定 + 边界
// ---------------------------------------------------------------------------
static void test_splice() {
  typedef C::list<int> L;
  L __a, __b;
  for (int __i = 0; __i < 5; ++__i) __a.push_back(__i);
  for (int __i = 10; __i < 15; ++__i) __b.push_back(__i);
  L::iterator __it_b[5];
  int __i = 0;
  for (L::iterator __it = __b.begin(); __it != __b.end(); ++__it) __it_b[__i++] = __it;
  __a.splice(__a.end(), __b);
  int __ok = 1;
  for (int __k = 0; __k < 5; ++__k)
    if (*__it_b[__k] != 10 + __k) __ok = 0;
  chk("list-splice-all-iter-stable", __ok != 0);
  out("list-splice-all", (long)__a.size(), (long)__b.size());
  // 单元素跨表 splice
  L __c;
  for (int __i = 100; __i < 104; ++__i) __c.push_back(__i);
  L::iterator __one = __c.begin();
  ++__one;  // 101
  __a.splice(__a.begin(), __c, __one);
  chk("list-splice-single", *__a.begin() == 101 && __c.size() == 3);
  // 同表区间 splice（把前两个元素移到最后）
  L __d;
  for (int __i = 0; __i < 6; ++__i) __d.push_back(__i);
  L::iterator __first = __d.begin();
  L::iterator __last = __first;
  ++__last;
  ++__last;
  __d.splice(__d.end(), __d, __first, __last);
  long __sum = 0;
  for (L::iterator __it = __d.begin(); __it != __d.end(); ++__it)
    __sum = __sum * 10 + *__it;
  out("list-splice-self-range", __sum, (long)__d.size());
  // 空区间 splice（合法 no-op）
  L __e;
  for (int __i = 0; __i < 3; ++__i) __e.push_back(__i);
  L::iterator __z = __e.begin();
  __e.splice(__e.end(), __e, __z, __z);
  out("list-splice-empty-range", (long)__e.size(), (long)*__e.begin());

  // forward_list splice_after
  typedef C::forward_list<int> F;
  F __fa, __fb;
  for (int __i = 0; __i < 4; ++__i) __fa.push_front(__i);  // 3 2 1 0
  for (int __i = 10; __i < 13; ++__i) __fb.push_front(__i);  // 12 11 10
  int* __pd[3];
  int __k = 0;
  for (F::iterator __it = __fb.begin(); __it != __fb.end(); ++__it) __pd[__k++] = &(*__it);
  __fa.splice_after(__fa.before_begin(), __fb);
  int __ok2 = 1;
  for (int __j = 0; __j < 3; ++__j)
    if (*__pd[__j] != 12 - __j) __ok2 = 0;
  chk("flist-splice-after-ref-stable", __ok2 != 0);
  out("flist-splice-after-size", (long)C::distance(__fa.begin(), __fa.end()), 0);
}

// ---------------------------------------------------------------------------
// 哈希冲突：坏哈希下语义仍正确
// ---------------------------------------------------------------------------
template <class Map, class Hash>
static void hash_collide_impl(const char* __tag) {
  typedef C::unordered_map<int, int, Hash> M;
  typedef typename M::value_type VT;
  M __m;
  for (int __i = 0; __i < 2000; ++__i) __m.insert(VT(__i, __i + 7));
  long __found = 0;
  for (int __i = 0; __i < 2000; ++__i)
    if (__m.find(__i) != __m.end() && __m.find(__i)->second == __i + 7) ++__found;
  out(__tag, __found, (long)__m.size());
  for (int __i = 0; __i < 2000; __i += 2) __m.erase(__i);
  long __cnt = 0;
  for (typename M::iterator __it = __m.begin(); __it != __m.end(); ++__it)
    ++__cnt;
  out(__tag, __cnt, (long)__m.size());
  __m.rehash(7);
  long __cnt2 = 0;
  for (typename M::iterator __it = __m.begin(); __it != __m.end(); ++__it)
    ++__cnt2;
  out(__tag, __cnt2, (long)__m.size());
  M __copy(__m);
  long __cnt3 = 0;
  for (typename M::iterator __it = __copy.begin(); __it != __copy.end(); ++__it)
    ++__cnt3;
  out(__tag, __cnt3, (long)__copy.size());
}

static void test_hash_collide() {
  hash_collide_impl<C::unordered_map<int, int, ZeroHash>, ZeroHash>("collide0");
  hash_collide_impl<C::unordered_map<int, int, Mod3Hash>, Mod3Hash>("collide3");
  // hash 等价契约：a==b => hash(a)==hash(b)（±0.0 / 整型 / 指针）
  out("hash-double-zero", (long)C::hash<double>()(0.0),
      (long)C::hash<double>()(-0.0));
  chk("hash-double-zero-eq", C::hash<double>()(0.0) == C::hash<double>()(-0.0));
  out("hash-float-zero", (long)C::hash<float>()(0.0f),
      (long)C::hash<float>()(-0.0f));
  chk("hash-float-zero-eq", C::hash<float>()(0.0f) == C::hash<float>()(-0.0f));
  chk("hash-int-eq", C::hash<int>()(7) == C::hash<int>()(7));
  // 用 ±0.0 实际查找：等值键必须命中同一元素
  {
    typedef C::unordered_map<double, int> DM;
    DM __m;
    __m[0.0] = 42;
    out("umap-double-negzero-find", (long)(__m.find(-0.0) != __m.end()),
        (long)__m.count(-0.0));
  }
}

// ---------------------------------------------------------------------------
// 容器关系运算符（==/!=/</<=/>/>=）与 free swap
// ---------------------------------------------------------------------------
template <class Cont>
static void cmp_impl(const char* __tag, Cont& __a, Cont& __b, Cont& __c) {
  printf("%s eq=%d ne=%d lt=%d le=%d gt=%d ge=%d\n", __tag, (int)(__a == __b),
         (int)(__a != __b), (int)(__a < __b), (int)(__a <= __b),
         (int)(__a > __b), (int)(__a >= __b));
  printf("%s eq2=%d lt2=%d eq3=%d\n", __tag, (int)(__a == __c), (int)(__a < __c),
         (int)(__b == __c));
  __a.swap(__c);
  printf("%s swapped-eq=%d\n", __tag, (int)(__a == __c));
}

template <class Cont>
static void cmp_eq_impl(const char* __tag, Cont& __a, Cont& __b, Cont& __c) {
  printf("%s eq=%d ne=%d eq2=%d eq3=%d\n", __tag, (int)(__a == __b),
         (int)(__a != __b), (int)(__a == __c), (int)(__b == __c));
}

static void test_compare() {
  C::vector<int> __v1, __v2, __v3;
  for (int __i = 0; __i < 5; ++__i) __v1.push_back(__i);
  __v2 = __v1;
  __v3 = __v1;
  __v3.push_back(9);
  cmp_impl("vector", __v1, __v2, __v3);
  C::list<int> __l1, __l2, __l3;
  for (int __i = 0; __i < 4; ++__i) __l1.push_back(4 - __i);
  __l2 = __l1;
  __l3 = __l1;
  __l3.pop_front();
  cmp_impl("list", __l1, __l2, __l3);
  C::deque<int> __d1, __d2, __d3;
  for (int __i = 0; __i < 4; ++__i) __d1.push_back(__i % 2);
  __d2 = __d1;
  __d3 = __d1;
  __d3.push_back(1);
  cmp_impl("deque", __d1, __d2, __d3);
  C::set<int> __s1, __s2, __s3;
  for (int __i = 0; __i < 5; ++__i) __s1.insert(__i);
  __s2 = __s1;
  __s3 = __s1;
  __s3.insert(100);
  cmp_impl("set", __s1, __s2, __s3);
  C::map<int, int> __m1, __m2, __m3;
  for (int __i = 0; __i < 5; ++__i) __m1.insert(C::map<int, int>::value_type(__i, __i));
  __m2 = __m1;
  __m3 = __m1;
  __m3.insert(C::map<int, int>::value_type(100, 100));
  cmp_impl("map", __m1, __m2, __m3);
  C::unordered_set<int> __u1, __u2, __u3;
  for (int __i = 0; __i < 5; ++__i) __u1.insert(__i);
  __u2 = __u1;
  __u3 = __u1;
  __u3.insert(100);
  cmp_eq_impl("uset", __u1, __u2, __u3);
  C::multiset<int> __ms1, __ms2, __ms3;
  __ms1.insert(1);
  __ms1.insert(1);
  __ms1.insert(2);
  __ms2 = __ms1;
  __ms3 = __ms1;
  __ms3.insert(1);
  cmp_impl("mset", __ms1, __ms2, __ms3);
  // forward_list 无 size，比较仍应正确
  C::forward_list<int> __f1, __f2, __f3;
  __f1.push_front(3);
  __f1.push_front(2);
  __f1.push_front(1);
  __f2 = __f1;
  __f3 = __f1;
  __f3.push_front(0);
  cmp_impl("flist", __f1, __f2, __f3);
}

int main() {
  test_equiv();
  test_rehash_stability();
  test_splice();
  test_hash_collide();
  test_compare();
  printf("SUMMARY fail=%d\n", g_fail);
  return g_fail ? 1 : 0;
}
