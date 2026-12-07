// exceptions.cpp —— 异常安全差分探针（强/基本保证 + 泄漏/状态一致性）
//
// 同一份源码编译两次：
//   g++ -std=c++14 -DREF_SIDE ... -o exc_ref   (参考侧 std::)
//   g++ -std=c++98            ... -o exc_cc    (被测侧 cxx14::)
// 两侧回放同一套操作 + 同一套「第 K 次拷贝抛出」调度，逐 op 打印
// 异常类别 / 容器大小 / 内容校验和 / 拷贝计数 / 存活对象数，外层 diff。
//
// C++98 语法（无 lambda）；多语句操作用 helper 函数承载。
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

// ---------------------------------------------------------------------------
// 抛出的值类型：第 g_throw_at 次拷贝构造抛 bad_alloc（0 = 不抛）
// ---------------------------------------------------------------------------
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

struct XHash {
  std::size_t operator()(const X& __x) const {
    return (std::size_t)(unsigned int)__x.v;
  }
};
struct XEq {
  bool operator()(const X& __a, const X& __b) const { return __a.v == __b.v; }
};

long X::g_copies = 0;
long X::g_live = 0;
long X::g_throw_at = 0;

static long g_hash(long __h, long __v) { return (__h * 131 + __v) & 0x7fffffffL; }

template <class Cont>
static long cs(const Cont& __c) {
  long __h = 0;
  typename Cont::const_iterator __it = __c.begin();
  for (; __it != __c.end(); ++__it) __h = g_hash(__h, (long)(*__it).v);
  return __h;
}

template <class Map>
static long cs_map(const Map& __c) {
  long __h = 0;
  typename Map::const_iterator __it = __c.begin();
  for (; __it != __c.end(); ++__it) {
    __h = g_hash(__h, (long)__it->first);
    __h = g_hash(__h, (long)__it->second.v);
  }
  return __h;
}

template <class Set>
static long cs_set(const Set& __c) {
  long __h = 0;
  typename Set::const_iterator __it = __c.begin();
  for (; __it != __c.end(); ++__it) __h = g_hash(__h, (long)__it->v);
  return __h;
}

static int g_op = 0;

static void report(const char* __tag, int __thrown, long __size,
                   long __checksum, int __value) {
  printf("%s op=%d thrown=%d size=%ld cs=%ld copies=%ld live=%ld val=%d\n",
         __tag, g_op, __thrown, __size, __checksum, X::g_copies, X::g_live,
         __value);
}

#define TRY_BEGIN(opidx)                                                       \
  g_op = (opidx);                                                              \
  X::g_throw_at = X::g_copies + 1 + (long)((opidx) % 4)

#define DO_TRY(thrown, expr)                                                   \
  int thrown = 0;                                                              \
  try {                                                                        \
    expr;                                                                      \
  } catch (const std::bad_alloc&) {                                            \
    thrown = 1;                                                                \
  } catch (const std::length_error&) {                                         \
    thrown = 2;                                                                \
  } catch (const std::out_of_range&) {                                         \
    thrown = 3;                                                                \
  } catch (...) {                                                              \
    thrown = 4;                                                                \
  }

static void do_nothing() {}

// ---- 多语句操作 helper（两侧同实现）----
template <class Cont>
static void op_swap(Cont& __c) {
  Cont __t;
  __t.push_back(X(1));
  __c.swap(__t);
}

template <class Cont, class Other>
static void op_copy(Cont& __c, const Other& __o) {
  __c = __o;
}

template <class Cont>
static void op_range_insert(Cont& __c, long __i) {
  X __arr[4];
  __arr[0] = X(1);
  __arr[1] = X(2);
  __arr[2] = X(3);
  __arr[3] = X(4);
  typename Cont::iterator __p = __c.begin();
  long __n = (long)__c.size() / 3;
  for (long __k = 0; __k < __n && __p != __c.end(); ++__k) ++__p;
  (void)__i;
  __c.insert(__p, __arr, __arr + 4);
}

template <class Cont>
static void op_erase_mid(Cont& __c) {
  if (__c.empty()) return;
  typename Cont::iterator __p = __c.begin();
  long __n = (long)__c.size() / 2;
  for (long __k = 0; __k < __n && __p != __c.end(); ++__k) ++__p;
  __c.erase(__p);
}

template <class Cont>
static void op_advance_insert(Cont& __c, int __i) {
  typename Cont::iterator __p = __c.begin();
  for (int __k = 0; __k < __i % 7 && __p != __c.end(); ++__k) ++__p;
  __c.insert(__p, X(__i % 89));
}

template <class Cont>
static void op_list_sort(Cont& __c) { __c.sort(); }

template <class Cont>
static void op_pop_front(Cont& __c) { if (!__c.empty()) __c.pop_front(); }

template <class Cont>
static void op_erase_begin(Cont& __c) { if (!__c.empty()) __c.erase(__c.begin()); }

template <class Map>
static void op_map_copy(Map& __c, int __i) {
  Map __d;
  for (int __k = 0; __k < 4; ++__k)
    __d.insert(typename Map::value_type(__k, X(__k + __i % 5)));
  __c = __d;
}

template <class Map>
static void op_map_erase_first(Map& __c) {
  if (!__c.empty()) __c.erase(__c.begin());
}

// map 专有 operator[] 的编译期分派（multimap 无此成员）
template <class Cont, bool IS_MAP>
struct map_index {
  static void apply(Cont& __c, int __k, int __v) {
    try {
      __c[__k] = X(__v);
    } catch (...) {
      throw;
    }
  }
};
template <class Cont>
struct map_index<Cont, false> {
  static void apply(Cont&, int, int) {}
};

template <class Cont, bool IS_MAP>
static void op_map_index(Cont& __c, int __k, int __v) {
  map_index<Cont, IS_MAP>::apply(__c, __k, __v);
}

// ---------------------------------------------------------------------------
// 各容器操作脚本
// ---------------------------------------------------------------------------
template <class Vec>
static void run_vector(const char* __tag) {
  Vec __c;
  Vec __other;
  for (int __i = 0; __i < 12; ++__i) __other.push_back(X(__i + 1));
  for (int __i = 0; __i < 400; ++__i) {
    int __op = __i % 10;
    if (__op == 0) {
      TRY_BEGIN(__i);
      DO_TRY(__t, __c.push_back(X(__i % 97)));
      report(__tag, __t, (long)__c.size(), cs(__c), 0);
    } else if (__op == 1) {
      TRY_BEGIN(__i);
      DO_TRY(__t, __c.insert(__c.begin() + ((__i * 3) % (__c.size() + 1)),
                             X(__i % 89)));
      report(__tag, __t, (long)__c.size(), cs(__c), 0);
    } else if (__op == 2) {
      TRY_BEGIN(__i);
      DO_TRY(__t, __c.insert(__c.begin() + (__c.size() / 2), (std::size_t)3,
                             X(__i % 83)));
      report(__tag, __t, (long)__c.size(), cs(__c), 0);
    } else if (__op == 3) {
      TRY_BEGIN(__i);
      DO_TRY(__t, op_range_insert(__c, __i));
      report(__tag, __t, (long)__c.size(), cs(__c), 0);
    } else if (__op == 4) {
      TRY_BEGIN(__i);
      DO_TRY(__t, __c.resize((std::size_t)(__i % 60)));
      report(__tag, __t, (long)__c.size(), cs(__c), 0);
    } else if (__op == 5) {
      TRY_BEGIN(__i);
      DO_TRY(__t, __c.assign((std::size_t)(__i % 40), X(__i % 79)));
      report(__tag, __t, (long)__c.size(), cs(__c), 0);
    } else if (__op == 6) {
      TRY_BEGIN(__i);
      DO_TRY(__t, op_copy(__c, __other));
      report(__tag, __t, (long)__c.size(), cs(__c), 0);
    } else if (__op == 7) {
      TRY_BEGIN(__i);
      DO_TRY(__t, op_swap(__c));
      report(__tag, __t, (long)__c.size(), cs(__c), 0);
    } else if (__op == 8) {
      TRY_BEGIN(__i);
      DO_TRY(__t, __c.reserve(__c.size() + 50));
      report(__tag, __t, (long)__c.size(), cs(__c), 0);
    } else {
      TRY_BEGIN(__i);
      DO_TRY(__t, __c.pop_back());
      report(__tag, __t, (long)__c.size(), cs(__c), 0);
    }
  }
}

template <class Deq>
static void run_deque(const char* __tag) {
  Deq __c;
  for (int __i = 0; __i < 400; ++__i) {
    int __op = __i % 8;
    if (__op == 0) {
      TRY_BEGIN(__i);
      DO_TRY(__t, __c.push_back(X(__i % 97)));
      report(__tag, __t, (long)__c.size(), cs(__c), 0);
    } else if (__op == 1) {
      TRY_BEGIN(__i);
      DO_TRY(__t, __c.push_front(X(__i % 96)));
      report(__tag, __t, (long)__c.size(), cs(__c), 0);
    } else if (__op == 2) {
      TRY_BEGIN(__i);
      DO_TRY(__t, __c.insert(__c.begin() + ((__i * 5) % (__c.size() + 1)),
                             X(__i % 89)));
      report(__tag, __t, (long)__c.size(), cs(__c), 0);
    } else if (__op == 3) {
      TRY_BEGIN(__i);
      DO_TRY(__t, __c.insert(__c.begin() + (__c.size() / 2), (std::size_t)2,
                             X(__i % 83)));
      report(__tag, __t, (long)__c.size(), cs(__c), 0);
    } else if (__op == 4) {
      TRY_BEGIN(__i);
      DO_TRY(__t, __c.resize((std::size_t)(__i % 50), X(__i % 78)));
      report(__tag, __t, (long)__c.size(), cs(__c), 0);
    } else if (__op == 5) {
      TRY_BEGIN(__i);
      DO_TRY(__t, op_copy(__c, __c));
      report(__tag, __t, (long)__c.size(), cs(__c), 0);
    } else if (__op == 6) {
      TRY_BEGIN(__i);
      DO_TRY(__t, op_pop_front(__c));
      if (!__c.empty()) __c.pop_back();
      report(__tag, __t, (long)__c.size(), cs(__c), 0);
    } else {
      TRY_BEGIN(__i);
      DO_TRY(__t, op_erase_mid(__c));
      report(__tag, __t, (long)__c.size(), cs(__c), 0);
    }
  }
}

template <class Lst>
static void run_list(const char* __tag) {
  Lst __c;
  for (int __i = 0; __i < 400; ++__i) {
    int __op = __i % 8;
    if (__op == 0) {
      TRY_BEGIN(__i);
      DO_TRY(__t, __c.push_back(X(__i % 97)));
      report(__tag, __t, (long)__c.size(), cs(__c), 0);
    } else if (__op == 1) {
      TRY_BEGIN(__i);
      DO_TRY(__t, op_advance_insert(__c, __i));
      report(__tag, __t, (long)__c.size(), cs(__c), 0);
    } else if (__op == 2) {
      TRY_BEGIN(__i);
      DO_TRY(__t, __c.resize((std::size_t)(__i % 50), X(__i % 78)));
      report(__tag, __t, (long)__c.size(), cs(__c), 0);
    } else if (__op == 3) {
      TRY_BEGIN(__i);
      DO_TRY(__t, __c.assign((std::size_t)(__i % 40), X(__i % 77)));
      report(__tag, __t, (long)__c.size(), cs(__c), 0);
    } else if (__op == 4) {
      TRY_BEGIN(__i);
      DO_TRY(__t, op_copy(__c, __c));
      report(__tag, __t, (long)__c.size(), cs(__c), 0);
    } else if (__op == 5) {
      TRY_BEGIN(__i);
      DO_TRY(__t, op_list_sort(__c));
      report(__tag, __t, (long)__c.size(), cs(__c), 0);
    } else if (__op == 6) {
      TRY_BEGIN(__i);
      DO_TRY(__t, op_pop_front(__c));
      if (!__c.empty()) __c.pop_back();
      report(__tag, __t, (long)__c.size(), cs(__c), 0);
    } else {
      TRY_BEGIN(__i);
      DO_TRY(__t, op_erase_begin(__c));
      report(__tag, __t, (long)__c.size(), cs(__c), 0);
    }
  }
}

template <class Map, bool IS_MAP>
static void run_maplike(const char* __tag) {
  Map __c;
  for (int __i = 0; __i < 400; ++__i) {
    int __op = __i % 7;
    int __key = __i % 50;
    if (__op == 0) {
      TRY_BEGIN(__i);
      DO_TRY(__t, __c.insert(typename Map::value_type(__key, X(__i % 97))));
      report(__tag, __t, (long)__c.size(), cs_map(__c), 0);
    } else if (__op == 1) {
      TRY_BEGIN(__i);
      DO_TRY(__t, (op_map_index<Map, IS_MAP>(__c, __key, __i % 89)));
      report(__tag, __t, (long)__c.size(), cs_map(__c), 0);
    } else if (__op == 2) {
      TRY_BEGIN(__i);
      DO_TRY(__t, __c.insert(__c.begin(),
                             typename Map::value_type(__key, X(__i % 83))));
      report(__tag, __t, (long)__c.size(), cs_map(__c), 0);
    } else if (__op == 3) {
      TRY_BEGIN(__i);
      DO_TRY(__t, __c.erase(__key));
      report(__tag, __t, (long)__c.size(), cs_map(__c), 0);
    } else if (__op == 4) {
      TRY_BEGIN(__i);
      DO_TRY(__t, op_map_copy(__c, __i));
      report(__tag, __t, (long)__c.size(), cs_map(__c), 0);
    } else if (__op == 5) {
      TRY_BEGIN(__i);
      DO_TRY(__t, op_map_erase_first(__c));
      report(__tag, __t, (long)__c.size(), cs_map(__c), 0);
    } else {
      TRY_BEGIN(__i);
      DO_TRY(__t, __c.find(__key));
      report(__tag, __t, (long)__c.size(), cs_map(__c), 0);
    }
  }
}

template <class Set>
static void run_setlike(const char* __tag) {
  Set __c;
  for (int __i = 0; __i < 400; ++__i) {
    int __op = __i % 6;
    if (__op == 0) {
      TRY_BEGIN(__i);
      DO_TRY(__t, __c.insert(X(__i % 60)));
      report(__tag, __t, (long)__c.size(), cs_set(__c), 0);
    } else if (__op == 1) {
      TRY_BEGIN(__i);
      DO_TRY(__t, __c.insert(__c.begin(), X(__i % 59)));
      report(__tag, __t, (long)__c.size(), cs_set(__c), 0);
    } else if (__op == 2) {
      TRY_BEGIN(__i);
      DO_TRY(__t, __c.erase(X(__i % 60)));
      report(__tag, __t, (long)__c.size(), cs_set(__c), 0);
    } else if (__op == 3) {
      TRY_BEGIN(__i);
      DO_TRY(__t, op_copy(__c, __c));
      report(__tag, __t, (long)__c.size(), cs_set(__c), 0);
    } else if (__op == 4) {
      TRY_BEGIN(__i);
      DO_TRY(__t, __c.erase(__c.begin()));
      report(__tag, __t, (long)__c.size(), cs_set(__c), 0);
    } else {
      TRY_BEGIN(__i);
      DO_TRY(__t, __c.find(X(__i % 60)));
      report(__tag, __t, (long)__c.size(), cs_set(__c), 0);
    }
  }
}

template <class UMap, bool IS_MAP>
static void run_umaplike(const char* __tag) {
  UMap __c;
  for (int __i = 0; __i < 300; ++__i) {
    int __op = __i % 8;
    int __key = __i % 40;
    if (__op == 0) {
      TRY_BEGIN(__i);
      DO_TRY(__t, __c.insert(typename UMap::value_type(__key, X(__i % 97))));
      report(__tag, __t, (long)__c.size(), cs_map(__c), 0);
    } else if (__op == 1) {
      TRY_BEGIN(__i);
      DO_TRY(__t, (op_map_index<UMap, IS_MAP>(__c, __key, __i % 89)));
      report(__tag, __t, (long)__c.size(), cs_map(__c), 0);
    } else if (__op == 2) {
      TRY_BEGIN(__i);
      DO_TRY(__t, __c.erase(__key));
      report(__tag, __t, (long)__c.size(), cs_map(__c), 0);
    } else if (__op == 3) {
      TRY_BEGIN(__i);
      DO_TRY(__t, __c.rehash((std::size_t)(__i % 40 + 1)));
      report(__tag, __t, (long)__c.size(), cs_map(__c), 0);
    } else if (__op == 4) {
      TRY_BEGIN(__i);
      DO_TRY(__t, __c.reserve((std::size_t)(__i % 80 + 1)));
      report(__tag, __t, (long)__c.size(), cs_map(__c), 0);
    } else if (__op == 5) {
      TRY_BEGIN(__i);
      DO_TRY(__t, op_map_copy(__c, __i));
      report(__tag, __t, (long)__c.size(), cs_map(__c), 0);
    } else if (__op == 6) {
      TRY_BEGIN(__i);
      DO_TRY(__t, op_map_erase_first(__c));
      report(__tag, __t, (long)__c.size(), cs_map(__c), 0);
    } else {
      TRY_BEGIN(__i);
      DO_TRY(__t, __c.find(__key));
      report(__tag, __t, (long)__c.size(), cs_map(__c), 0);
    }
  }
}

template <class USet>
static void run_usetlike(const char* __tag) {
  USet __c;
  for (int __i = 0; __i < 300; ++__i) {
    int __op = __i % 6;
    if (__op == 0) {
      TRY_BEGIN(__i);
      DO_TRY(__t, __c.insert(X(__i % 60)));
      report(__tag, __t, (long)__c.size(), cs_set(__c), 0);
    } else if (__op == 1) {
      TRY_BEGIN(__i);
      DO_TRY(__t, __c.erase(X(__i % 60)));
      report(__tag, __t, (long)__c.size(), cs_set(__c), 0);
    } else if (__op == 2) {
      TRY_BEGIN(__i);
      DO_TRY(__t, __c.rehash((std::size_t)(__i % 40 + 1)));
      report(__tag, __t, (long)__c.size(), cs_set(__c), 0);
    } else if (__op == 3) {
      TRY_BEGIN(__i);
      DO_TRY(__t, op_copy(__c, __c));
      report(__tag, __t, (long)__c.size(), cs_set(__c), 0);
    } else if (__op == 4) {
      TRY_BEGIN(__i);
      DO_TRY(__t, __c.erase(__c.begin()));
      report(__tag, __t, (long)__c.size(), cs_set(__c), 0);
    } else {
      TRY_BEGIN(__i);
      DO_TRY(__t, __c.find(X(__i % 60)));
      report(__tag, __t, (long)__c.size(), cs_set(__c), 0);
    }
  }
}

int main() {
  run_vector<C::vector<X> >("vector");
  run_deque<C::deque<X> >("deque");
  run_list<C::list<X> >("list");
  run_maplike<C::map<int, X>, true>("map");
  run_maplike<C::multimap<int, X>, false>("multimap");
  run_setlike<C::set<X> >("set");
  run_setlike<C::multiset<X> >("multiset");
  run_umaplike<C::unordered_map<int, X>, true>("umap");
  run_umaplike<C::unordered_multimap<int, X>, false>("umultimap");
  run_usetlike<C::unordered_set<X, XHash, XEq> >("uset");
  run_usetlike<C::unordered_multiset<X, XHash, XEq> >("umultiset");
  printf("FINAL live=%ld copies=%ld\n", X::g_live, X::g_copies);
  return 0;
}
