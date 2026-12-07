#include <cxx14/memory/memory.hpp>
#include <cstdio>
struct Eight { int a,b,c,d,e,f,g,h; Eight(int a_,int b_,int c_,int d_,int e_,int f_,int g_,int h_) : a(a_),b(b_),c(c_),d(d_),e(e_),f(f_),g(g_),h(h_) {} };
struct Nine { int a,b,c,d,e,f,g,h,i; Nine(int a_,int b_,int c_,int d_,int e_,int f_,int g_,int h_,int i_) : a(a_),b(b_),c(c_),d(d_),e(e_),f(f_),g(g_),h(h_),i(i_) {} };
struct MinimalAlloc
{
  typedef int value_type;
  int* allocate(std::size_t n) { return static_cast<int*>(::operator new(n * sizeof(int))); }
  void deallocate(int* p, std::size_t) { ::operator delete(p); }
};
int main()
{
  typedef cxx14::allocator_traits<MinimalAlloc> Tr;
  MinimalAlloc a;
  // 8 元 construct（契约 0~8）
  Eight* p8 = static_cast<Eight*>(::operator new(sizeof(Eight)));
  Tr::construct(a, p8, 1,2,3,4,5,6,7,8);
  bool ok8 = (p8->a == 1 && p8->h == 8);
  Tr::destroy(a, p8); ::operator delete(p8);
  // new_allocator 同类型比较
  cxx14::new_allocator<int> na1, na2;
  bool ok_eq = (na1 == na2);
  // allocator 成员 is_always_equal / pocma（契约 #8：成员存在且 true_type）
  bool ok_members = cxx14::allocator<int>::propagate_on_container_move_assignment::value;
  std::printf("MISC ok8=%d ok_eq=%d ok_members=%d\n", ok8?1:0, ok_eq?1:0, ok_members?1:0);
  return (ok8 && ok_eq && ok_members) ? 0 : 1;
}
