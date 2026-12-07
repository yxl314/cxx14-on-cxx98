// alloc.cpp —— 分配器传播/相等性/拷贝构造选择差分探针（v2）
//
// 两侧同一源码：g++ -std=c++14 -DREF_SIDE (std) / g++ -std=c++98 (cxx14)。
// 覆盖：
//   * select_on_container_copy_construction（拷贝构造时的分配器选择）
//   * propagate_on_container_copy_assignment（POC-CA）
//   * propagate_on_container_swap（POC-SW）
//   * 移动赋值（cxx14 tag 载体）：分配器相等接管 / 不等逐元素，分配器保持
//   * 析构跨 allocator deallocate（mismatch）与泄漏
// 注：POC-MA=true 的自定义分配器是项目文档声明的 B 类边界，不在此探针承诺面。
#include <cstdio>
#include <cstdlib>
#include <cstddef>
#include <new>

#ifdef REF_SIDE
#include <deque>
#include <list>
#include <map>
#include <set>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>
#define CXX14_MOVE(x) std::move(x)
#else
#include <cxx14/cxx14.hpp>
#define CXX14_MOVE(x) cxx14::move(x)
#endif
#ifdef REF_SIDE
namespace C = std;
#else
namespace C = cxx14;
#endif

static long g_outstanding = 0;
static long g_mismatch = 0;

template <class Tp, class POC_CA, class POC_SW, bool SOC>
struct IdAlloc {
  typedef Tp value_type;
  typedef Tp* pointer;
  typedef const Tp* const_pointer;
  typedef Tp& reference;
  typedef const Tp& const_reference;
  typedef std::size_t size_type;
  typedef std::ptrdiff_t difference_type;
  typedef POC_CA propagate_on_container_copy_assignment;
  typedef POC_SW propagate_on_container_swap;

  template <class U>
  struct rebind {
    typedef IdAlloc<U, POC_CA, POC_SW, SOC> other;
  };

  int id;
  IdAlloc() : id(0) {}
  explicit IdAlloc(int __i) : id(__i) {}
  template <class U>
  IdAlloc(const IdAlloc<U, POC_CA, POC_SW, SOC>& __o) : id(__o.id) {}

  // 仅 SOC=true 版本有该成员（allocator_traits 探测路径）
  static char soc_probe;
  Tp* allocate(std::size_t __n) {
    char* __p = static_cast<char*>(::operator new(__n * sizeof(Tp) + 16));
    *reinterpret_cast<int*>(__p) = id;
    ++g_outstanding;
    return reinterpret_cast<Tp*>(__p + 16);
  }
  void deallocate(Tp* __p, std::size_t) {
    char* __b = reinterpret_cast<char*>(__p) - 16;
    if (*reinterpret_cast<int*>(__b) != id) ++g_mismatch;
    --g_outstanding;
    ::operator delete(__b);
  }
  std::size_t max_size() const { return (std::size_t)-1 / sizeof(Tp); }
  bool operator==(const IdAlloc& __o) const { return id == __o.id; }
  bool operator!=(const IdAlloc& __o) const { return id != __o.id; }
  IdAlloc select_on_container_copy_construction() const {
    return IdAlloc(SOC ? id + 100 : id);
  }
};

template <class Tp, class POC_CA, class POC_SW, bool SOC>
char IdAlloc<Tp, POC_CA, POC_SW, SOC>::soc_probe = 0;

static long g_hash(long __h, long __v) { return (__h * 131 + __v) & 0x7fffffffL; }

static void emit(const char* __tag, int __op, long __id, long __size) {
  printf("%s op=%d alloc=%ld size=%ld out=%ld mism=%ld\n", __tag, __op, __id,
         __size, g_outstanding, g_mismatch);
}

// 场景宏：CT = 容器类型别名（无逗号）
#define SCENARIO(NAME, CT)                                                    \
  do {                                                                        \
    CT __a((CT::allocator_type(1)));                                          \
    CT __b((CT::allocator_type(2)));                                          \
    for (int __i = 0; __i < 10; ++__i) __a.push_back(__i);                    \
    for (int __i = 100; __i < 104; ++__i) __b.push_back(__i);                 \
    emit(NAME, 0, (long)__a.get_allocator().id, (long)__a.size());            \
    CT __c(__a);                                                              \
    emit(NAME, 1, (long)__c.get_allocator().id, (long)__c.size());            \
    __b = __a;                                                                \
    emit(NAME, 2, (long)__b.get_allocator().id, (long)__b.size());            \
    __b.swap(__a);                                                            \
    emit(NAME, 3, (long)__a.get_allocator().id, (long)__a.size());            \
    emit(NAME, 4, (long)__b.get_allocator().id, (long)__b.size());            \
    CT __d((CT::allocator_type(5)));                                          \
    for (int __i = 200; __i < 203; ++__i) __d.push_back(__i);                 \
    __d = CXX14_MOVE(__a);                                                    \
    emit(NAME, 5, (long)__d.get_allocator().id, (long)__d.size());            \
    CT __e((CT::allocator_type(6)));                                          \
    for (int __i = 300; __i < 305; ++__i) __e.push_back(__i);                 \
    CT __f((CT::allocator_type(7)));                                          \
    for (int __i = 400; __i < 403; ++__i) __f.push_back(__i);                 \
    __e = CXX14_MOVE(__f);                                                    \
    emit(NAME, 6, (long)__e.get_allocator().id, (long)__e.size());            \
  } while (0)

// 有序关联容器（insert value_type；无 push_back）
#define SCENARIO_MAP(NAME, CT)                                                \
  do {                                                                        \
    typedef CT::value_type VT;                                                 \
    CT __a((CT::allocator_type(1)));                                          \
    CT __b((CT::allocator_type(2)));                                          \
    for (int __i = 0; __i < 10; ++__i) __a.insert(__a.end(), VT(__i, __i));    \
    for (int __i = 100; __i < 104; ++__i) __b.insert(__b.end(), VT(__i, __i)); \
    emit(NAME, 0, (long)__a.get_allocator().id, (long)__a.size());            \
    CT __c(__a);                                                              \
    emit(NAME, 1, (long)__c.get_allocator().id, (long)__c.size());            \
    __b = __a;                                                                \
    emit(NAME, 2, (long)__b.get_allocator().id, (long)__b.size());            \
    __b.swap(__a);                                                            \
    emit(NAME, 3, (long)__a.get_allocator().id, (long)__a.size());            \
    emit(NAME, 4, (long)__b.get_allocator().id, (long)__b.size());            \
    CT __d((CT::allocator_type(5)));                                          \
    for (int __i = 200; __i < 203; ++__i) __d.insert(__d.end(), VT(__i, __i)); \
    __d = CXX14_MOVE(__a);                                                    \
    emit(NAME, 5, (long)__d.get_allocator().id, (long)__d.size());            \
    CT __e((CT::allocator_type(6)));                                          \
    for (int __i = 300; __i < 305; ++__i) __e.insert(__e.end(), VT(__i, __i)); \
    CT __f((CT::allocator_type(7)));                                          \
    for (int __i = 400; __i < 403; ++__i) __f.insert(__f.end(), VT(__i, __i)); \
    __e = CXX14_MOVE(__f);                                                    \
    emit(NAME, 6, (long)__e.get_allocator().id, (long)__e.size());            \
  } while (0)

int main() {
  // ---- vector：POC-CA/SW 四种组合 ----
  typedef C::vector<int, IdAlloc<int, C::false_type, C::false_type, false> > Vff;
  typedef C::vector<int, IdAlloc<int, C::true_type, C::true_type, false> > Vtt;
  typedef C::vector<int, IdAlloc<int, C::false_type, C::false_type, true> > Vffsoc;
  SCENARIO("vector-ff", Vff);
  SCENARIO("vector-tt", Vtt);
  SCENARIO("vector-ff-soc", Vffsoc);

  typedef C::list<int, IdAlloc<int, C::true_type, C::false_type, false> > Ltf;
  SCENARIO("list-tf", Ltf);

  typedef C::deque<int, IdAlloc<int, C::false_type, C::true_type, false> > Dft;
  SCENARIO("deque-ft", Dft);

  typedef C::map<int, int, C::less<int>,
                  IdAlloc<C::pair<const int, int>, C::true_type,
                          C::false_type, false> > Mtf;
  SCENARIO_MAP("map-tf", Mtf);

  typedef C::unordered_map<int, int, C::hash<int>, C::equal_to<int>,
                           IdAlloc<C::pair<const int, int>, C::true_type,
                                   C::true_type, false> > Utt;
  SCENARIO_MAP("umap-tt", Utt);

  printf("FINAL out=%ld mism=%ld\n", g_outstanding, g_mismatch);
  return 0;
}
