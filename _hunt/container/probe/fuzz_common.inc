// fuzz_common.inc —— container 差分模糊测试共享体
//
// 被两个 TU 以完全相同文本包含：
//   fuzz_ref.cpp : namespace C = std;     用 -std=c++14 编译（参考侧）
//   fuzz_cc.cpp  : namespace C = cxx14;   用 -std=c++98 编译（被测侧）
//
// 两侧读取同一 ops.bin（由 gen_ops.py 生成）、逐 op 回放、打印逐 op trace，
// 外层 diff 两次输出：任何差异都是语义偏差候选（需人工排除实现自由度）。
//
// 只使用 public API（黑盒）；不使用 C++11 语法，保证 -std=c++98 可编译。

#include <cstdio>
#include <cstdlib>
#include <cstring>

struct FuzzOp {
  int c;
  int a;
  int b;
};

static FuzzOp* g_ops = 0;
static int g_cnt[5];
static int g_off[5];
static const int FUZZ_MAXE = 8192;

static void load_ops(const char* path) {
  FILE* f = fopen(path, "rb");
  if (!f) {
    fprintf(stderr, "fuzz: cannot open %s\n", path);
    exit(2);
  }
  unsigned int hdr[7];
  if (fread(hdr, sizeof(unsigned int), 7, f) != 7 || hdr[0] != 0xC0FFEE00u ||
      hdr[1] != 5u) {
    fprintf(stderr, "fuzz: bad ops header\n");
    exit(2);
  }
  int total = 0;
  for (int i = 0; i < 5; ++i) {
    g_cnt[i] = (int)hdr[2 + i];
    g_off[i] = total;
    total += g_cnt[i];
  }
  g_ops = (FuzzOp*)malloc(sizeof(FuzzOp) * (size_t)total);
  if (!g_ops || fread(g_ops, sizeof(FuzzOp), (size_t)total, f) != (size_t)total) {
    fprintf(stderr, "fuzz: bad ops body\n");
    exit(2);
  }
  fclose(f);
}

static const FuzzOp* cat_ops(int cat) { return g_ops + g_off[cat]; }
static int cat_n(int cat) { return g_cnt[cat]; }

// ---------------------------------------------------------------------------
// 哈希（两侧同实现；32/64 位 unsigned long 宽度不同但同一次运行两侧一致）
// ---------------------------------------------------------------------------
static unsigned long mix(unsigned long h, int v) {
  h ^= (unsigned long)(unsigned int)v;
  h *= 16777619UL;
  h ^= (h >> 13);
  return h;
}

// 顺序敏感（序列容器 / 有序关联容器）
template <class Cont>
static unsigned long cs_seq(const Cont& c) {
  unsigned long h = 2166136261UL;
  typename Cont::const_iterator it = c.begin();
  for (; it != c.end(); ++it) h = mix(h, (int)(*it));
  return h;
}

template <class Cont>
static unsigned long cs_setlike(const Cont& c) {
  unsigned long h = 2166136261UL;
  typename Cont::const_iterator it = c.begin();
  for (; it != c.end(); ++it) h = mix(h, (int)(*it));
  return mix(h, (int)c.size());
}

template <class Cont>
static unsigned long cs_maplike(const Cont& c) {
  unsigned long h = 2166136261UL;
  typename Cont::const_iterator it = c.begin();
  for (; it != c.end(); ++it) {
    h = mix(h, (int)it->first);
    h = mix(h, (int)it->second);
  }
  return mix(h, (int)c.size());
}

// 顺序无关（unordered_*：迭代顺序是实现自由度，用交换律求和）
template <class Cont>
static unsigned long cs_unordered_setlike(const Cont& c) {
  unsigned long acc = 0;
  typename Cont::const_iterator it = c.begin();
  for (; it != c.end(); ++it) acc += mix(0x9E3779B9UL, (int)(*it));
  return mix(acc, (int)c.size());
}

template <class Cont>
static unsigned long cs_unordered_maplike(const Cont& c) {
  unsigned long acc = 0;
  typename Cont::const_iterator it = c.begin();
  for (; it != c.end(); ++it)
    acc += mix(0x9E3779B9UL, (int)it->first) * 31UL + mix(0x85EBCA6BUL, (int)it->second);
  return mix(acc, (int)c.size());
}

// ---------------------------------------------------------------------------
// 迭代器辅助（index -> iterator；只对合法 index 调用）
// ---------------------------------------------------------------------------
template <class Cont>
static typename Cont::iterator at_idx(Cont& c, int i) {
  typename Cont::iterator it = c.begin();
  for (int k = 0; k < i && it != c.end(); ++k) ++it;
  return it;
}

template <class Cont>
static int iter_sum(const Cont& c) {
  long s = 0;
  typename Cont::const_iterator it = c.begin();
  for (; it != c.end(); ++it) s += (long)(*it);
  return (int)(s & 0x7fffffffL);
}

template <class Cont>
static int iter_sum_maplike(const Cont& c) {
  long s = 0;
  typename Cont::const_iterator it = c.begin();
  for (; it != c.end(); ++it) s += (long)it->first + (long)it->second;
  return (int)(s & 0x7fffffffL);
}

static void emit(int cid, int i, int size, unsigned long h, int extra) {
  printf("%d %d %d %lu %d\n", cid, i, size, h, extra);
}

// ---------------------------------------------------------------------------
// vector runner
// ---------------------------------------------------------------------------
template <class Cont>
static void run_vector(const FuzzOp* ops, int n, int cid) {
  Cont c;
  for (int i = 0; i < n; ++i) {
    int op = ops[i].c % 21;
    int a = ops[i].a;
    int b = ops[i].b;
    int extra = -1;
    switch (op) {
      case 0:
        if ((int)c.size() < 1500) c.push_back(b);
        break;
      case 2:
        if (!c.empty()) c.pop_back();
        break;
      case 4:
        if ((int)c.size() < 1500) c.insert(at_idx(c, a % ((int)c.size() + 1)), b);
        break;
      case 5:
        if (!c.empty()) c.erase(at_idx(c, a % (int)c.size()));
        break;
      case 6:
        c.resize((size_t)(a % 400), b);
        break;
      case 7:
        c.assign((size_t)(a % 300), b);
        break;
      case 8:
        if ((int)c.size() < 1400) c.reserve((size_t)(a % 600));
        break;
      case 9:
        if (a % 50 == 0) c.clear();
        break;
      case 10:
        if (!c.empty()) extra = (int)c[(size_t)(a % (int)c.size())];
        break;
      case 11:
        if (!c.empty()) extra = (int)c.front();
        break;
      case 12:
        if (!c.empty()) extra = (int)c.back();
        break;
      case 13:
        extra = iter_sum(c);
        break;
      case 14: {
        Cont d(c);
        c = d;
        break;
      }
      case 15: {
        Cont t(c);
        if (!t.empty()) t.pop_back();
        c.swap(t);
        break;
      }
      case 16:
        if ((int)c.size() < 1400)
          c.insert(at_idx(c, a % ((int)c.size() + 1)), (size_t)(a % 5), b);
        break;
    }
    emit(cid, i, (int)c.size(), cs_seq(c), extra);
  }
}

// ---------------------------------------------------------------------------
// deque runner
// ---------------------------------------------------------------------------
template <class Cont>
static void run_deque(const FuzzOp* ops, int n, int cid) {
  Cont c;
  for (int i = 0; i < n; ++i) {
    int op = ops[i].c % 21;
    int a = ops[i].a;
    int b = ops[i].b;
    int extra = -1;
    switch (op) {
      case 0:
        if ((int)c.size() < 1500) c.push_back(b);
        break;
      case 1:
        if ((int)c.size() < 1500) c.push_front(b);
        break;
      case 2:
        if (!c.empty()) c.pop_back();
        break;
      case 3:
        if (!c.empty()) c.pop_front();
        break;
      case 4:
        if ((int)c.size() < 1500) c.insert(at_idx(c, a % ((int)c.size() + 1)), b);
        break;
      case 5:
        if (!c.empty()) c.erase(at_idx(c, a % (int)c.size()));
        break;
      case 6:
        c.resize((size_t)(a % 400), b);
        break;
      case 7:
        c.assign((size_t)(a % 300), b);
        break;
      case 9:
        if (a % 50 == 0) c.clear();
        break;
      case 10:
        if (!c.empty()) extra = (int)c[(size_t)(a % (int)c.size())];
        break;
      case 11:
        if (!c.empty()) extra = (int)c.front();
        break;
      case 12:
        if (!c.empty()) extra = (int)c.back();
        break;
      case 13:
        extra = iter_sum(c);
        break;
      case 14: {
        Cont d(c);
        c = d;
        break;
      }
      case 15: {
        Cont t(c);
        if (!t.empty()) t.pop_front();
        c.swap(t);
        break;
      }
      case 16:
        if ((int)c.size() < 1400)
          c.insert(at_idx(c, a % ((int)c.size() + 1)), (size_t)(a % 5), b);
        break;
    }
    emit(cid, i, (int)c.size(), cs_seq(c), extra);
  }
}

// ---------------------------------------------------------------------------
// list runner
// ---------------------------------------------------------------------------
template <class Cont>
static void run_list(const FuzzOp* ops, int n, int cid) {
  Cont c;
  for (int i = 0; i < n; ++i) {
    int op = ops[i].c % 21;
    int a = ops[i].a;
    int b = ops[i].b;
    int extra = -1;
    switch (op) {
      case 0:
        if ((int)c.size() < 1500) c.push_back(b);
        break;
      case 1:
        if ((int)c.size() < 1500) c.push_front(b);
        break;
      case 2:
        if (!c.empty()) c.pop_back();
        break;
      case 3:
        if (!c.empty()) c.pop_front();
        break;
      case 4:
        if ((int)c.size() < 1500) c.insert(at_idx(c, a % ((int)c.size() + 1)), b);
        break;
      case 5:
        if (!c.empty()) c.erase(at_idx(c, a % (int)c.size()));
        break;
      case 6:
        c.resize((size_t)(a % 400), b);
        break;
      case 7:
        c.assign((size_t)(a % 300), b);
        break;
      case 9:
        if (a % 50 == 0) c.clear();
        break;
      case 11:
        if (!c.empty()) extra = (int)c.front();
        break;
      case 12:
        if (!c.empty()) extra = (int)c.back();
        break;
      case 13:
        extra = iter_sum(c);
        break;
      case 14: {
        Cont d(c);
        c = d;
        break;
      }
      case 15: {
        Cont t(c);
        if (!t.empty()) t.pop_front();
        c.swap(t);
        break;
      }
      case 16:
        if ((int)c.size() < 1400)
          c.insert(at_idx(c, a % ((int)c.size() + 1)), (size_t)(a % 5), b);
        break;
      case 17:
        c.sort();
        break;
      case 18:
        c.reverse();
        break;
      case 19:
        c.unique();
        break;
      case 20:
        c.remove(b);
        break;
    }
    emit(cid, i, (int)c.size(), cs_seq(c), extra);
  }
}

// ---------------------------------------------------------------------------
// forward_list runner
// ---------------------------------------------------------------------------
template <class Cont>
static int fwd_size(const Cont& c) {
  int n = 0;
  typename Cont::const_iterator it = c.begin();
  for (; it != c.end(); ++it) ++n;
  return n;
}

template <class Cont>
static void run_fwd(const FuzzOp* ops, int n, int cid) {
  Cont c;
  for (int i = 0; i < n; ++i) {
    int op = ops[i].c % 14;
    int a = ops[i].a;
    int b = ops[i].b;
    int extra = -1;
    int sz = fwd_size(c);
    switch (op) {
      case 0:
        if (sz < 1500) c.push_front(b);
        break;
      case 1:
        if (sz > 0) c.pop_front();
        break;
      case 2:
        if (sz < 1500) {
          int p = a % (sz + 1);
          typename Cont::iterator it = c.before_begin();
          for (int k = 0; k < p; ++k) ++it;
          c.insert_after(it, b);
        }
        break;
      case 3:
        if (sz > 0) {
          int p = a % sz;
          typename Cont::iterator it = c.before_begin();
          for (int k = 0; k < p; ++k) ++it;
          c.erase_after(it);
        }
        break;
      case 4:
        c.sort();
        break;
      case 5:
        c.reverse();
        break;
      case 6:
        c.unique();
        break;
      case 7:
        c.remove(b);
        break;
      case 8:
        c.resize((size_t)(a % 400), b);
        break;
      case 9:
        c.assign((size_t)(a % 300), b);
        break;
      case 10:
        if (a % 50 == 0) c.clear();
        break;
      case 11:
        if (sz > 0) extra = (int)c.front();
        break;
      case 12:
        extra = iter_sum(c);
        break;
      case 13: {
        Cont d(c);
        c = d;
        break;
      }
    }
    emit(cid, i, fwd_size(c), cs_seq(c), extra);
  }
}

// 关联容器 operator[] 编译期分派：multimap/unordered_multimap 无 operator[]
template <class Cont, bool IS_MAP>
struct map_index_helper {
  static void apply(Cont& c, int k, int v) { c[k] = v; }
};
template <class Cont>
struct map_index_helper<Cont, false> {
  static void apply(Cont&, int, int) {}
};

// ---------------------------------------------------------------------------
// 有序关联容器（map/multimap：IS_MAP 控制 operator[]；set/multiset 另有 runner）
// ---------------------------------------------------------------------------
template <class Cont, bool IS_MAP>
static void run_assoc_maplike(const FuzzOp* ops, int n, int cid) {
  Cont c;
  for (int i = 0; i < n; ++i) {
    int op = ops[i].c % 16;
    int a = ops[i].a;
    int b = ops[i].b;
    int extra = -1;
    int key = a % 500;
    switch (op) {
      case 0:
        if ((int)c.size() < 1500) c.insert(typename Cont::value_type(key, b));
        break;
      case 1:
        c.erase(key);
        break;
      case 2:
        // unordered: 迭代顺序是实现自由度，不能按迭代器位置删；改删确定 key
        c.erase((a + 7) % 500);
        break;
      case 3: {
        typename Cont::iterator it = c.find(key);
        extra = (it != c.end()) ? 1 : 0;
        break;
      }
      case 4:
        extra = (int)c.count(key);
        break;
      case 5: {
        typename Cont::iterator it = c.lower_bound(key);
        extra = (it != c.end()) ? 1 : 0;
        break;
      }
      case 6: {
        typename Cont::iterator it = c.upper_bound(key);
        extra = (it != c.end()) ? 1 : 0;
        break;
      }
      case 7:
        map_index_helper<Cont, IS_MAP>::apply(c, key, b);
        break;
      case 8:
        if (a % 50 == 0) c.clear();
        break;
      case 9: {
        Cont d(c);
        c = d;
        break;
      }
      case 10: {
        Cont t(c);
        t.erase((a + 13) % 500);
        c.swap(t);
        break;
      }
      case 11:
        extra = iter_sum_maplike(c);
        break;
      case 12:
        if ((int)c.size() < 1500)
          c.insert(c.begin(), typename Cont::value_type(key, b));
        break;
      case 13: {
        typename Cont::iterator lo = c.lower_bound(key);
        typename Cont::iterator hi = c.upper_bound((int)(b % 500));
        int d = 0;
        while (lo != hi && lo != c.end()) {
          ++lo;
          ++d;
        }
        extra = (lo == hi) ? d : -2;
        break;
      }
      case 14: {
        int k2 = b % 500;
        if (key <= k2) {
          typename Cont::iterator lo = c.lower_bound(key);
          typename Cont::iterator hi = c.lower_bound(k2);
          if (lo != hi) c.erase(lo, hi);
        }
        break;
      }
      case 15: {
        int s = 0;
        typename Cont::iterator it = c.begin();
        for (; it != c.end(); ++it) s += (int)it->first;
        extra = s & 0x7fffffff;
        break;
      }
    }
    emit(cid, i, (int)c.size(), cs_maplike(c), extra);
  }
}

template <class Cont>
static void run_assoc_setlike(const FuzzOp* ops, int n, int cid) {
  Cont c;
  for (int i = 0; i < n; ++i) {
    int op = ops[i].c % 13;
    int a = ops[i].a;
    int b = ops[i].b;
    int extra = -1;
    int key = a % 500;
    switch (op) {
      case 0:
        if ((int)c.size() < 1500) c.insert(key);
        break;
      case 1:
        c.erase(key);
        break;
      case 2:
        // unordered: 迭代顺序是实现自由度，不能按迭代器位置删；改删确定 key
        c.erase((a + 7) % 500);
        break;
      case 3: {
        typename Cont::iterator it = c.find(key);
        extra = (it != c.end()) ? 1 : 0;
        break;
      }
      case 4:
        extra = (int)c.count(key);
        break;
      case 5: {
        typename Cont::iterator it = c.lower_bound(key);
        extra = (it != c.end()) ? 1 : 0;
        break;
      }
      case 6: {
        typename Cont::iterator it = c.upper_bound(key);
        extra = (it != c.end()) ? 1 : 0;
        break;
      }
      case 7:
        if (a % 50 == 0) c.clear();
        break;
      case 8: {
        Cont d(c);
        c = d;
        break;
      }
      case 9: {
        Cont t(c);
        if (!t.empty()) t.erase(t.begin());
        c.swap(t);
        break;
      }
      case 10:
        extra = iter_sum(c);
        break;
      case 11:
        if ((int)c.size() < 1500) c.insert(c.begin(), key);
        break;
      case 12: {
        int k2 = b % 500;
        if (key <= k2) {
          typename Cont::iterator lo = c.lower_bound(key);
          typename Cont::iterator hi = c.lower_bound(k2);
          if (lo != hi) c.erase(lo, hi);
        }
        break;
      }
    }
    emit(cid, i, (int)c.size(), cs_setlike(c), extra);
  }
}

// ---------------------------------------------------------------------------
// unordered_* runner
// ---------------------------------------------------------------------------
template <class Cont, bool IS_MAP>
static void run_unordered_maplike(const FuzzOp* ops, int n, int cid) {
  Cont c;
  for (int i = 0; i < n; ++i) {
    int op = ops[i].c % 16;
    int a = ops[i].a;
    int b = ops[i].b;
    int extra = -1;
    int key = a % 500;
    switch (op) {
      case 0:
        if ((int)c.size() < 1500) c.insert(typename Cont::value_type(key, b));
        break;
      case 1:
        c.erase(key);
        break;
      case 2:
        // unordered: 迭代顺序是实现自由度，不能按迭代器位置删；改删确定 key
        c.erase((a + 7) % 500);
        break;
      case 3: {
        typename Cont::iterator it = c.find(key);
        extra = (it != c.end()) ? 1 : 0;
        break;
      }
      case 4:
        extra = (int)c.count(key);
        break;
      case 5:
        map_index_helper<Cont, IS_MAP>::apply(c, key, b);
        break;
      case 6:
        if ((int)c.size() < 1500) c.rehash((size_t)(a % 400 + 1));
        break;
      case 7:
        if ((int)c.size() < 1500) c.reserve((size_t)(a % 300 + 1));
        break;
      case 8:
        c.max_load_factor((float)(a % 200 + 1) / 100.0f);
        break;
      case 9:
        if (a % 50 == 0) c.clear();
        break;
      case 10: {
        Cont d(c);
        c = d;
        break;
      }
      case 11: {
        Cont t(c);
        t.erase((a + 13) % 500);
        c.swap(t);
        break;
      }
      case 12:
        extra = iter_sum_maplike(c);
        break;
      case 13: {
        typename Cont::iterator lo = c.equal_range(key).first;
        typename Cont::iterator hi = c.equal_range(key).second;
        int d = 0;
        for (; lo != hi; ++lo) ++d;
        extra = d;
        break;
      }
      case 14: {
        // local iterator 覆盖完整性：sum_bucket |local_begin(b),local_end(b)| 应等于 size
        int sum = 0;
        size_t nb = c.bucket_count();
        for (size_t bi = 0; bi < nb; ++bi) {
          typename Cont::local_iterator li = c.begin(bi);
          typename Cont::local_iterator le = c.end(bi);
          for (; li != le; ++li) ++sum;
        }
        extra = (sum == (int)c.size()) ? 1 : 0;
        break;
      }
      case 15:
        extra = ((size_t)c.bucket(key) < c.bucket_count()) ? 1 : 0;
        break;
    }
    emit(cid, i, (int)c.size(), cs_unordered_maplike(c), extra);
  }
}

template <class Cont>
static void run_unordered_setlike(const FuzzOp* ops, int n, int cid) {
  Cont c;
  for (int i = 0; i < n; ++i) {
    int op = ops[i].c % 14;
    int a = ops[i].a;
    int b = ops[i].b;
    int extra = -1;
    int key = a % 500;
    switch (op) {
      case 0:
        if ((int)c.size() < 1500) c.insert(key);
        break;
      case 1:
        c.erase(key);
        break;
      case 2:
        // unordered: 迭代顺序是实现自由度，不能按迭代器位置删；改删确定 key
        c.erase((a + 7) % 500);
        break;
      case 3: {
        typename Cont::iterator it = c.find(key);
        extra = (it != c.end()) ? 1 : 0;
        break;
      }
      case 4:
        extra = (int)c.count(key);
        break;
      case 5:
        if ((int)c.size() < 1500) c.rehash((size_t)(a % 400 + 1));
        break;
      case 6:
        if ((int)c.size() < 1500) c.reserve((size_t)(a % 300 + 1));
        break;
      case 7:
        c.max_load_factor((float)(a % 200 + 1) / 100.0f);
        break;
      case 8:
        if (a % 50 == 0) c.clear();
        break;
      case 9: {
        Cont d(c);
        c = d;
        break;
      }
      case 10: {
        Cont t(c);
        t.erase((a + 13) % 500);
        c.swap(t);
        break;
      }
      case 11:
        extra = iter_sum(c);
        break;
      case 12: {
        int sum = 0;
        size_t nb = c.bucket_count();
        for (size_t bi = 0; bi < nb; ++bi) {
          typename Cont::local_iterator li = c.begin(bi);
          typename Cont::local_iterator le = c.end(bi);
          for (; li != le; ++li) ++sum;
        }
        extra = (sum == (int)c.size()) ? 1 : 0;
        break;
      }
      case 13: {
        typename Cont::iterator lo = c.equal_range(key).first;
        typename Cont::iterator hi = c.equal_range(key).second;
        int d = 0;
        for (; lo != hi; ++lo) ++d;
        extra = d;
        break;
      }
    }
    emit(cid, i, (int)c.size(), cs_unordered_setlike(c), extra);
  }
}

// ---------------------------------------------------------------------------
// 适配器
// ---------------------------------------------------------------------------
template <class StackT>
static void run_stack(const FuzzOp* ops, int n, int cid) {
  StackT s;
  for (int i = 0; i < n; ++i) {
    int op = ops[i].c % 3;
    int b = ops[i].b;
    int extra = -1;
    switch (op) {
      case 0:
        if ((int)s.size() < 1500) s.push(b);
        break;
      case 1:
        if (!s.empty()) s.pop();
        break;
      case 2:
        if (!s.empty()) extra = (int)s.top();
        break;
    }
    emit(cid, i, (int)s.size(), (unsigned long)s.size(), extra);
  }
}

template <class QueueT>
static void run_queue(const FuzzOp* ops, int n, int cid) {
  QueueT q;
  for (int i = 0; i < n; ++i) {
    int op = ops[i].c % 4;
    int b = ops[i].b;
    int extra = -1;
    switch (op) {
      case 0:
        if ((int)q.size() < 1500) q.push(b);
        break;
      case 1:
        if (!q.empty()) q.pop();
        break;
      case 2:
        if (!q.empty()) extra = (int)q.front();
        break;
      case 3:
        if (!q.empty()) extra = (int)q.back();
        break;
    }
    emit(cid, i, (int)q.size(), (unsigned long)q.size(), extra);
  }
}

template <class PqT>
static void run_pq(const FuzzOp* ops, int n, int cid) {
  PqT q;
  for (int i = 0; i < n; ++i) {
    int op = ops[i].c % 3;
    int b = ops[i].b;
    int extra = -1;
    switch (op) {
      case 0:
        if ((int)q.size() < 1500) q.push(b);
        break;
      case 1:
        if (!q.empty()) q.pop();
        break;
      case 2:
        if (!q.empty()) extra = (int)q.top();
        break;
    }
    emit(cid, i, (int)q.size(), (unsigned long)q.size(), extra);
  }
}


// ---------------------------------------------------------------------------
// vector<bool> runner（位代理/翻转/边界）
// ---------------------------------------------------------------------------
template <class Cont>
static void run_vector_bool(const FuzzOp* ops, int n, int cid) {
  Cont c;
  for (int i = 0; i < n; ++i) {
    int op = ops[i].c % 21;
    int a = ops[i].a;
    int b = ops[i].b;
    int extra = -1;
    bool bv = (b & 1) != 0;
    switch (op) {
      case 0:
        if ((int)c.size() < 1500) c.push_back(bv);
        break;
      case 2:
        if (!c.empty()) c.pop_back();
        break;
      case 4:
        if ((int)c.size() < 1500) c.insert(at_idx(c, a % ((int)c.size() + 1)), bv);
        break;
      case 5:
        if (!c.empty()) c.erase(at_idx(c, a % (int)c.size()));
        break;
      case 6:
        c.resize((size_t)(a % 400), bv);
        break;
      case 7:
        c.assign((size_t)(a % 300), bv);
        break;
      case 8:
        if ((int)c.size() < 1400) c.reserve((size_t)(a % 600));
        break;
      case 9:
        if (a % 50 == 0) c.clear();
        break;
      case 10:
        if (!c.empty()) extra = c[(size_t)(a % (int)c.size())] ? 1 : 0;
        break;
      case 11:
        if (!c.empty()) extra = c.front() ? 1 : 0;
        break;
      case 12:
        if (!c.empty()) extra = c.back() ? 1 : 0;
        break;
      case 13: {
        long s = 0;
        typename Cont::const_iterator it = c.begin();
        for (; it != c.end(); ++it) s += (*it ? 1 : 0);
        extra = (int)s;
        break;
      }
      case 14: {
        Cont d(c);
        c = d;
        break;
      }
      case 15: {
        Cont t(c);
        if (!t.empty()) t.pop_back();
        c.swap(t);
        break;
      }
      case 16:
        if ((int)c.size() < 1400)
          c.insert(at_idx(c, a % ((int)c.size() + 1)), (size_t)(a % 5), bv);
        break;
      case 17:
        c.flip();
        break;
      case 18:
        if (!c.empty()) {
          int p2 = a % (int)c.size();
          bool old = c[(size_t)p2];
          c[(size_t)p2] = !old;
        }
        break;
      case 19:
        if (!c.empty()) c[(size_t)(a % (int)c.size())] = bv;
        break;
      case 20:
        if (!c.empty()) {
          if (a % 3 == 0) c.flip();
          else extra = c[(size_t)(a % (int)c.size())] ? 1 : 0;
        }
        break;
    }
    unsigned long h = 2166136261UL;
    typename Cont::const_iterator it = c.begin();
    int idx = 0;
    for (; it != c.end(); ++it, ++idx) h = mix(h, (*it ? 1 : 0) + (idx & 1));
    emit(cid, i, (int)c.size(), h, extra);
  }
}

// ---------------------------------------------------------------------------
// deque 块边界确定性矩阵（GCC deque 块 = 512 字节 → int 128/块）
// ---------------------------------------------------------------------------
template <class Deq>
static void emit_dq(Deq& c, int cid, int i) {
  unsigned long h = 2166136261UL;
  typename Deq::const_iterator it = c.begin();
  for (; it != c.end(); ++it) h = mix(h, (int)*it);
  int extra = -1;
  if (!c.empty()) extra = (int)c.front() * 1000 + (int)c.back();
  emit(cid, i, (int)c.size(), h, extra);
}

template <class Deq>
static void run_deque_boundary(int cid) {
  static const int sizes[] = {0,  1,  2,  3,   63,  64,  65,  127, 128, 129,
                              255, 256, 257, 511, 512, 513, 1023, 1024, 1025,
                              1279, 1280, 1281};
  int i = 0;
  for (unsigned k = 0; k < sizeof(sizes) / sizeof(sizes[0]); ++k) {
    int want = sizes[k];
    Deq c;
    for (int j = 0; j < want; ++j) c.push_back(j * 7 % 1000);
    emit_dq(c, cid, i++);
    for (int j = 0; j < want / 2; ++j) {
      c.pop_front();
      c.push_front(1000 + j);
    }
    emit_dq(c, cid, i++);
    for (int j = 0; j < want / 2; ++j) {
      c.pop_back();
      c.push_back(2000 + j);
    }
    emit_dq(c, cid, i++);
    c.insert(c.begin(), 4242);
    c.insert(c.end(), 4343);
    c.insert(c.begin() + (c.size() / 2), 4444);
    emit_dq(c, cid, i++);
    for (int j = 0; j < 3 && !c.empty(); ++j) c.erase(c.begin() + (c.size() / 3));
    emit_dq(c, cid, i++);
    c.resize((size_t)(want + 7), 5555);
    emit_dq(c, cid, i++);
    c.resize(0);
    emit_dq(c, cid, i++);
  }
}

// ---------------------------------------------------------------------------
// 全部容器回放（两个 TU 共用；C = std 或 cxx14）
// ---------------------------------------------------------------------------
static void run_all_containers(const char* ops_path) {
  load_ops(ops_path);
  const FuzzOp* p;
  int n;

  p = cat_ops(0);
  n = cat_n(0);
  run_vector<C::vector<int> >(p, n, 0);
  run_deque<C::deque<int> >(p, n, 1);
  run_list<C::list<int> >(p, n, 2);

  p = cat_ops(1);
  n = cat_n(1);
  run_assoc_maplike<C::map<int, int>, true>(p, n, 3);
  run_assoc_maplike<C::multimap<int, int>, false>(p, n, 4);
  run_assoc_setlike<C::set<int> >(p, n, 5);
  run_assoc_setlike<C::multiset<int> >(p, n, 6);

  p = cat_ops(2);
  n = cat_n(2);
  run_unordered_maplike<C::unordered_map<int, int>, true>(p, n, 7);
  run_unordered_maplike<C::unordered_multimap<int, int>, false>(p, n, 8);
  run_unordered_setlike<C::unordered_set<int> >(p, n, 9);
  run_unordered_setlike<C::unordered_multiset<int> >(p, n, 10);

  p = cat_ops(3);
  n = cat_n(3);
  run_fwd<C::forward_list<int> >(p, n, 11);

  p = cat_ops(4);
  n = cat_n(4);
  run_stack<C::stack<int> >(p, n, 12);
  run_queue<C::queue<int> >(p, n, 13);
  run_pq<C::priority_queue<int> >(p, n, 14);

  p = cat_ops(0);
  n = cat_n(0);
  run_vector_bool<C::vector<bool> >(p, n, 15);
  run_deque_boundary<C::deque<int> >(16);
}
