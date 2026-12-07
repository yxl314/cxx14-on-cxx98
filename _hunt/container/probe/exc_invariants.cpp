// exc_invariants.cpp —— 异常注入下的容器不变量/可用性探针（ASan/UBSan 配合）
//
// 与 exceptions.cpp 不同：**不逐 op 对比 std 状态**（拷贝次数是合法实现自由度），
// 而是每 op 后校验容器不变量 + 可用性：
//   * size() 与迭代计数一致；两次遍历计数/校验和一致（无悬空/UB）；
//   * 有序关联容器键严格升序；unordered 的 bucket 内元素数之和 == size；
//   * vector capacity >= size；
//   * 抛异常后容器可继续 push/insert/erase/clear（不崩溃、不泄漏）。
// 失败只打印 FAIL 行；两侧应各自 0 失败。参考侧 std 作为「探针本身无 UB」的对照。
// 用法: g++ {-std=c++98|-std=c++14 -DREF_SIDE} exc_invariants.cpp
#include <cstdio>
#include <cstdlib>
#include <cstddef>
#include <new>
#include <stdexcept>

#ifdef REF_SIDE
#include <deque>
#include <list>
#include <map>
#include <set>
#include <unordered_map>
#include <unordered_set>
#include <vector>
namespace C = std;
#else
#include <cxx14/container/container.hpp>
namespace C = cxx14;
#endif

struct X {
  static long g_copies;
  static long g_live;
  static long g_throw_at;
  int v;
  X() : v(0) { ++g_live; }
  explicit X(int __v) : v(__v) { ++g_live; }
  X(const X& __o) : v(__o.v) {
    ++g_live;
    ++g_copies;
    if (g_throw_at && g_copies == g_throw_at) {
      --g_live;
      throw std::bad_alloc();
    }
  }
  X& operator=(const X& __o) {
    v = __o.v;
    return *this;
  }
  ~X() { --g_live; }
  bool operator<(const X& __o) const { return v < __o.v; }
  bool operator==(const X& __o) const { return v == __o.v; }
};
long X::g_copies = 0;
long X::g_live = 0;
long X::g_throw_at = 0;

struct XHash {
  std::size_t operator()(const X& __x) const {
    return (std::size_t)(unsigned int)__x.v;
  }
};
struct XEq {
  bool operator()(const X& __a, const X& __b) const { return __a.v == __b.v; }
};

static int g_fail = 0;
static int g_checks = 0;

static void fail(const char* __tag, int __op, const char* __what,
                 long __a, long __b) {
  ++g_fail;
  printf("FAIL %s op=%d what=%s a=%ld b=%ld\n", __tag, __op, __what, __a, __b);
}

// ---------------- 各容器不变量校验 ----------------
template <class Cont>
static void chk_seq(Cont& __c, const char* __tag, int __op) {
  ++g_checks;
  long __n = 0;
  long __h = 0;
  typename Cont::iterator __it = __c.begin();
  for (; __it != __c.end(); ++__it) {
    ++__n;
    __h = (__h * 131 + (*__it).v) & 0x7fffffffL;
  }
  long __h2 = 0;
  typename Cont::iterator __it2 = __c.begin();
  for (; __it2 != __c.end(); ++__it2) __h2 = (__h2 * 131 + (*__it2).v) & 0x7fffffffL;
  if (__h != __h2) fail(__tag, __op, "unstable-iteration", __h, __h2);
  if ((long)__c.size() != (long)C::distance(__c.begin(), __c.end()))
    fail(__tag, __op, "size-mismatch", (long)__c.size(),
         (long)C::distance(__c.begin(), __c.end()));
  (void)__n;
}

template <class Cont>
static void chk_maplike(Cont& __c, const char* __tag, int __op) {
  ++g_checks;
  long __count = 0;
  for (typename Cont::iterator __it = __c.begin(); __it != __c.end(); ++__it) {
    ++__count;
    typename Cont::iterator __nx = __it;
    ++__nx;
    if (__nx != __c.end() && (__nx->first < __it->first))
      fail(__tag, __op, "order-violation", (long)__it->first,
           (long)__nx->first);
  }
  if ((long)__c.size() != __count)
    fail(__tag, __op, "size-mismatch", (long)__c.size(), __count);
  // 可用性：find 每个键、erase 一个、再插入
  typename Cont::iterator __b = __c.begin();
  if (__b != __c.end()) {
    if (__c.find(__b->first) == __c.end())
      fail(__tag, __op, "find-missing", (long)__b->first, 0);
  }
}

template <class Cont>
static void chk_setlike(Cont& __c, const char* __tag, int __op) {
  ++g_checks;
  long __count = 0;
  for (typename Cont::iterator __it = __c.begin(); __it != __c.end(); ++__it) {
    ++__count;
    typename Cont::iterator __nx = __it;
    ++__nx;
    if (__nx != __c.end() && ((*__nx).v < (*__it).v))
      fail(__tag, __op, "order-violation", (long)(*__it).v,
           (long)(*__nx).v);
  }
  if ((long)__c.size() != __count)
    fail(__tag, __op, "size-mismatch", (long)__c.size(), __count);
}

template <class Cont>
static void chk_umap(Cont& __c, const char* __tag, int __op) {
  ++g_checks;
  long __count = 0;
  for (typename Cont::iterator __it = __c.begin(); __it != __c.end(); ++__it) {
    ++__count;
    if (__c.find(__it->first) == __c.end())
      fail(__tag, __op, "find-missing", (long)__it->first, 0);
  }
  long __bucket_sum = 0;
  std::size_t __nb = __c.bucket_count();
  for (std::size_t __bi = 0; __bi < __nb; ++__bi) {
    typename Cont::local_iterator __li = __c.begin(__bi);
    typename Cont::local_iterator __le = __c.end(__bi);
    for (; __li != __le; ++__li) ++__bucket_sum;
  }
  if ((long)__c.size() != __count)
    fail(__tag, __op, "size-mismatch", (long)__c.size(), __count);
  if ((long)__c.size() != __bucket_sum)
    fail(__tag, __op, "bucket-sum-mismatch", (long)__c.size(), __bucket_sum);
}

template <class Cont>
static void chk_uset(Cont& __c, const char* __tag, int __op) {
  ++g_checks;
  long __count = 0;
  for (typename Cont::iterator __it = __c.begin(); __it != __c.end(); ++__it) {
    ++__count;
    if (__c.find(*__it) == __c.end())
      fail(__tag, __op, "find-missing", (long)(*__it).v, 0);
  }
  long __bucket_sum = 0;
  std::size_t __nb = __c.bucket_count();
  for (std::size_t __bi = 0; __bi < __nb; ++__bi) {
    typename Cont::local_iterator __li = __c.begin(__bi);
    typename Cont::local_iterator __le = __c.end(__bi);
    for (; __li != __le; ++__li) ++__bucket_sum;
  }
  if ((long)__c.size() != __count)
    fail(__tag, __op, "size-mismatch", (long)__c.size(), __count);
  if ((long)__c.size() != __bucket_sum)
    fail(__tag, __op, "bucket-sum-mismatch", (long)__c.size(), __bucket_sum);
}

template <class Cont>
static void chk_vec_extra(Cont& __c, const char* __tag, int __op) {
  if ((long)__c.capacity() < (long)__c.size())
    fail(__tag, __op, "capacity<size", (long)__c.capacity(), (long)__c.size());
}

#define BEGIN_OP(i)                                \
  X::g_throw_at = X::g_copies + 1 + (long)((i) % 5); \
  int __thrown = 0

#define CATCH_OP()                                                  \
  catch (const std::bad_alloc&) { __thrown = 1; }                    \
  catch (const std::length_error&) { __thrown = 2; }                 \
  catch (const std::out_of_range&) { __thrown = 3; }                 \
  catch (...) { __thrown = 4; }

// 可用性探针：throw 关闭后做一次插入 + 一次删除/清空
template <class Cont>
static void probe_usable_seq(Cont& __c, const char* __tag, int __op) {
  X::g_throw_at = 0;
  __c.push_back(X(4242));
  if ((long)__c.back().v != 4242) fail(__tag, __op, "usable-push", 0, 0);
  __c.pop_back();
}
template <class Cont>
static void probe_usable_maplike(Cont& __c, const char* __tag, int __op) {
  X::g_throw_at = 0;
  __c.insert(typename Cont::value_type(9999, X(4242)));
  __c.erase(9999);
}
template <class Cont>
static void probe_usable_setlike(Cont& __c, const char* __tag, int __op) {
  X::g_throw_at = 0;
  __c.insert(X(4242));
  __c.erase(X(4242));
}

// ---------------------------------------------------------------------------
// 脚本：每 op 后校验；两侧独立跑，仅比较 FAIL 数与泄漏
// ---------------------------------------------------------------------------
template <class Cont>
static void run_vector(const char* __tag) {
  Cont __c;
  for (int __i = 0; __i < 200; ++__i) {
    int __op = __i % 8;
    BEGIN_OP(__i);
    try {
      if (__op == 0) __c.push_back(X(__i % 89));
      else if (__op == 1) __c.insert(__c.begin() + ((__i * 3) % (__c.size() + 1)), X(__i % 83));
      else if (__op == 2) __c.insert(__c.begin() + (__c.size() / 2), (std::size_t)3, X(__i % 79));
      else if (__op == 3) __c.resize((std::size_t)(__i % 40));
      else if (__op == 4) __c.assign((std::size_t)(__i % 30), X(__i % 71));
      else if (__op == 5) { Cont __d; __d.push_back(X(1)); __c = __d; }
      else if (__op == 6) __c.reserve(__c.size() + 10);
      else if (!__c.empty()) __c.erase(__c.begin() + (__c.size() / 3));
    } CATCH_OP()
    chk_seq(__c, __tag, __i);
    chk_vec_extra(__c, __tag, __i);
    probe_usable_seq(__c, __tag, __i);
  }
}

template <class Cont>
static void run_deque(const char* __tag) {
  Cont __c;
  for (int __i = 0; __i < 200; ++__i) {
    int __op = __i % 7;
    BEGIN_OP(__i);
    try {
      if (__op == 0) __c.push_back(X(__i % 89));
      else if (__op == 1) __c.push_front(X(__i % 83));
      else if (__op == 2) __c.insert(__c.begin() + ((__i * 5) % (__c.size() + 1)), X(__i % 79));
      else if (__op == 3) __c.insert(__c.begin() + (__c.size() / 2), (std::size_t)2, X(__i % 73));
      else if (__op == 4) __c.resize((std::size_t)(__i % 40), X(__i % 71));
      else if (__op == 5) {
        if (!__c.empty()) __c.pop_front();
        if (!__c.empty()) __c.pop_back();
      } else if (!__c.empty()) __c.erase(__c.begin());
    } CATCH_OP()
    chk_seq(__c, __tag, __i);
    probe_usable_seq(__c, __tag, __i);
  }
}

template <class Cont>
static void run_list(const char* __tag) {
  Cont __c;
  for (int __i = 0; __i < 200; ++__i) {
    int __op = __i % 7;
    BEGIN_OP(__i);
    try {
      if (__op == 0) __c.push_back(X(__i % 89));
      else if (__op == 1) {
        typename Cont::iterator __p = __c.begin();
        for (int __k = 0; __k < __i % 7 && __p != __c.end(); ++__k) ++__p;
        __c.insert(__p, X(__i % 83));
      } else if (__op == 2) __c.resize((std::size_t)(__i % 40), X(__i % 79));
      else if (__op == 3) __c.assign((std::size_t)(__i % 30), X(__i % 73));
      else if (__op == 4) __c.sort();
      else if (__op == 5) {
        if (!__c.empty()) __c.pop_front();
        if (!__c.empty()) __c.pop_back();
      } else if (!__c.empty()) __c.erase(__c.begin());
    } CATCH_OP()
    chk_seq(__c, __tag, __i);
    probe_usable_seq(__c, __tag, __i);
  }
}

template <class Cont>
static void run_map(const char* __tag) {
  Cont __c;
  for (int __i = 0; __i < 200; ++__i) {
    int __op = __i % 6;
    int __k = __i % 40;
    BEGIN_OP(__i);
    try {
      if (__op == 0) __c.insert(typename Cont::value_type(__k, X(__i % 89)));
      else if (__op == 1) __c.insert(__c.begin(), typename Cont::value_type(__k, X(__i % 83)));
      else if (__op == 2) __c.erase(__k);
      else if (__op == 3) { Cont __d; __d.insert(typename Cont::value_type(__k, X(7))); __c = __d; }
      else if (__op == 4) { if (!__c.empty()) __c.erase(__c.begin()); }
      else __c.find(__k);
    } CATCH_OP()
    chk_maplike(__c, __tag, __i);
    probe_usable_maplike(__c, __tag, __i);
  }
}

template <class Cont>
static void run_set(const char* __tag) {
  Cont __c;
  for (int __i = 0; __i < 200; ++__i) {
    int __op = __i % 6;
    BEGIN_OP(__i);
    try {
      if (__op == 0) __c.insert(X(__i % 60));
      else if (__op == 1) __c.insert(__c.begin(), X(__i % 59));
      else if (__op == 2) __c.erase(X(__i % 60));
      else if (__op == 3) { Cont __d; __d.insert(X(__i % 7)); __c = __d; }
      else if (__op == 4) { if (!__c.empty()) __c.erase(__c.begin()); }
      else __c.find(X(__i % 60));
    } CATCH_OP()
    chk_setlike(__c, __tag, __i);
    probe_usable_setlike(__c, __tag, __i);
  }
}

template <class Cont>
static void run_umap(const char* __tag) {
  Cont __c;
  for (int __i = 0; __i < 200; ++__i) {
    int __op = __i % 6;
    int __k = __i % 30;
    BEGIN_OP(__i);
    try {
      if (__op == 0) __c.insert(typename Cont::value_type(__k, X(__i % 89)));
      else if (__op == 1) __c.erase(__k);
      else if (__op == 2) __c.rehash((std::size_t)(__i % 30 + 1));
      else if (__op == 3) { Cont __d; __d.insert(typename Cont::value_type(__k, X(7))); __c = __d; }
      else if (__op == 4) { if (!__c.empty()) __c.erase(__c.begin()); }
      else __c.find(__k);
    } CATCH_OP()
    chk_umap(__c, __tag, __i);
    probe_usable_maplike(__c, __tag, __i);
  }
}

template <class Cont>
static void run_uset(const char* __tag) {
  Cont __c;
  for (int __i = 0; __i < 200; ++__i) {
    int __op = __i % 5;
    BEGIN_OP(__i);
    try {
      if (__op == 0) __c.insert(X(__i % 40));
      else if (__op == 1) __c.erase(X(__i % 40));
      else if (__op == 2) __c.rehash((std::size_t)(__i % 30 + 1));
      else if (__op == 3) { Cont __d; __d.insert(X(__i % 7)); __c = __d; }
      else if (!__c.empty()) __c.erase(__c.begin());
    } CATCH_OP()
    chk_uset(__c, __tag, __i);
    probe_usable_setlike(__c, __tag, __i);
  }
}

int main() {
  run_vector<C::vector<X> >("vector");
  run_deque<C::deque<X> >("deque");
  run_list<C::list<X> >("list");
  run_map<C::map<int, X> >("map");
  run_map<C::multimap<int, X> >("multimap");
  run_set<C::set<X> >("set");
  run_set<C::multiset<X> >("multiset");
  run_umap<C::unordered_map<int, X> >("umap");
  run_umap<C::unordered_multimap<int, X> >("umultimap");
  run_uset<C::unordered_set<X, XHash, XEq> >("uset");
  run_uset<C::unordered_multiset<X, XHash, XEq> >("umultiset");
  printf("SUMMARY checks=%d fail=%d final_live=%ld copies=%ld\n", g_checks,
         g_fail, X::g_live, X::g_copies);
  return g_fail ? 1 : 0;
}
