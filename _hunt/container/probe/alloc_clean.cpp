// alloc_clean.cpp —— 合规场景下的分配器传播差分（POC-SW 真/假、POC-CA、SOC）
#include <cstdio>
#include <cstdlib>
#include <cstddef>
#include <new>
#ifdef REF_SIDE
#include <vector>
#include <list>
#include <map>
#include <unordered_map>
namespace C = std;
#define MOVE(x) std::move(x)
#else
#include <cxx14/cxx14.hpp>
namespace C = cxx14;
#define MOVE(x) cxx14::move(x)
#endif
static long g_out = 0, g_mis = 0;
template <class Tp, class CA, class SW, bool SOC>
struct A {
  typedef Tp value_type; typedef Tp* pointer; typedef const Tp* const_pointer;
  typedef Tp& reference; typedef const Tp& const_reference;
  typedef std::size_t size_type;
  typedef std::ptrdiff_t difference_type;
  typedef CA propagate_on_container_copy_assignment;
  typedef SW propagate_on_container_swap;
  template <class U> struct rebind { typedef A<U,CA,SW,SOC> other; };
  int id;
  A() : id(0) {} explicit A(int i) : id(i) {}
  template <class U> A(const A<U,CA,SW,SOC>& o) : id(o.id) {}
  Tp* allocate(std::size_t n) {
    char* p = (char*)::operator new(n*sizeof(Tp)+16); *(int*)p = id; ++g_out;
    return (Tp*)(p+16);
  }
  void deallocate(Tp* p, std::size_t) {
    char* b = (char*)p-16; if (*(int*)b != id) ++g_mis; --g_out; ::operator delete(b);
  }
  std::size_t max_size() const { return (std::size_t)-1/sizeof(Tp); }
  bool operator==(const A& o) const { return id==o.id; }
  bool operator!=(const A& o) const { return id!=o.id; }
  A select_on_container_copy_construction() const { return A(SOC ? id+100 : id); }
};
static void pr(const char* t, int op, int id, long n) { printf("%s op=%d id=%d n=%ld out=%ld mis=%ld\n", t,op,id,n,g_out,g_mis); }
int main(){
  // POC-SW=true：不等实例 swap 必须交换分配器实例（合法场景）
  {
    typedef C::vector<int, A<int, C::false_type, C::true_type, false> > V;
    V a((V::allocator_type(1))), b((V::allocator_type(2)));
    for (int i=0;i<3;++i) a.push_back(i);
    for (int i=10;i<13;++i) b.push_back(i);
    a.swap(b); pr("v-sw",0,(int)a.get_allocator().id,(long)a.size()); pr("v-sw",1,(int)b.get_allocator().id,(long)b.size());
  }
  // POC-SW=false：相等实例 swap（合法）
  {
    typedef C::list<int, A<int, C::false_type, C::false_type, false> > L;
    L a((L::allocator_type(1))), b((L::allocator_type(1)));
    for (int i=0;i<3;++i) a.push_back(i);
    for (int i=10;i<13;++i) b.push_back(i);
    a.swap(b); pr("l-sw",0,(int)a.get_allocator().id,(long)a.size()); pr("l-sw",1,(int)b.get_allocator().id,(long)b.size());
  }
  // POC-CA=true：拷贝赋值必须传播
  {
    typedef C::map<int,int,C::less<int>,A<C::pair<const int,int>, C::true_type, C::false_type, false> > M;
    M a((M::allocator_type(1))), b((M::allocator_type(2)));
    for (int i=0;i<3;++i) a.insert(M::value_type(i,i));
    for (int i=10;i<13;++i) b.insert(M::value_type(i,i));
    b = a; pr("m-ca",0,(int)b.get_allocator().id,(long)b.size());
    typedef C::unordered_map<int,int,C::hash<int>,C::equal_to<int>,A<C::pair<const int,int>, C::true_type, C::true_type, false> > U;
    U u1((U::allocator_type(1))), u2((U::allocator_type(2)));
    for (int i=0;i<3;++i) u1.insert(U::value_type(i,i));
    for (int i=10;i<13;++i) u2.insert(U::value_type(i,i));
    u2 = u1; pr("u-ca",0,(int)u2.get_allocator().id,(long)u2.size());
  }
  // SOC：拷贝构造的分配器选择
  {
    typedef C::vector<int, A<int, C::false_type, C::false_type, true> > V;
    V a((V::allocator_type(1)));
    for (int i=0;i<3;++i) a.push_back(i);
    V b(a); pr("v-soc",0,(int)b.get_allocator().id,(long)b.size());
  }
  // 移动赋值：分配器相等 -> 接管；不等 -> 逐元素（目标分配器保持）
  {
    typedef C::vector<int, A<int, C::false_type, C::false_type, false> > V;
    V a((V::allocator_type(1))), b((V::allocator_type(1)));
    for (int i=0;i<3;++i) a.push_back(i);
    b = MOVE(a); pr("v-ma-eq",0,(int)b.get_allocator().id,(long)b.size());
    V c((V::allocator_type(1))), d((V::allocator_type(2)));
    for (int i=0;i<3;++i) c.push_back(i);
    for (int i=10;i<12;++i) d.push_back(i);
    d = MOVE(c); pr("v-ma-ne",0,(int)d.get_allocator().id,(long)d.size());
  }
  printf("FINAL out=%ld mis=%ld\n",g_out,g_mis);
  return 0;
}
