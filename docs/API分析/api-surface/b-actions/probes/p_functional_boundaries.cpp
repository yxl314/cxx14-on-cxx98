// functional B 边界独立复核（C++98 档）：定长 arity、tag 载体、隐式 bool、
// Lvalue-Callable SFINAE、placeholders 上限。
#include <cxx14/functional/functional.hpp>
#include <cstdio>
#include <string>

struct Sum8 {
  int operator()(int a, int b, int c, int d, int e, int f, int g, int h) const
  { return a+b+c+d+e+f+g+h; }
};
struct NonCallable {};
struct Ref {
  typedef int result_type;  // 弱结果类型：否则 #17 目标返回 void（C++98 口径）
  int operator()(int a, int b, int c, int d, int e, int f, int g, int h) const
  { return a+b+c+d+e+f+g+h; }
};
int free8(int a, int b, int c, int d, int e, int f, int g, int h)
{ return a+b+c+d+e+f+g+h; }
int forty_two() { return 42; }

#define C(x) std::printf("%-62s = %d\n", #x, (int)(x))

int main()
{
  // #33/#44: function 0~8 元定长（8 元调用可实例化/可调用）
  cxx14::function<int(int,int,int,int,int,int,int,int)> f8;
  C((!f8));                                     // #43 隐式 operator bool
  C((sizeof(cxx14::function<int()>) > 0));
  C((sizeof(cxx14::function<int(int,int,int,int,int,int,int,int)>) > 0));
  // #37/#40/#56: Lvalue-Callable 约束近似（不可调用体拒绝）
  C((cxx14::is_constructible<cxx14::function<int()>, NonCallable>::value));
  C((cxx14::is_constructible<cxx14::function<int()>, int (*)()>::value));
  C((cxx14::is_constructible<cxx14::function<int(int)>, int (*)()>::value));
  // #36/#41: tag 移动载体，源变空
  cxx14::function<int()> src;
  src = &forty_two;
  cxx14::function<int()> dst(cxx14::move(src));
  C((int)!src);
  C((dst() == 42));
  // #28: bind 0~8 个绑定实参；#24 placeholders _1.._29
  C((cxx14::bind(&free8, 1, 2, 3, 4, 5, 6, 7, 8)() == 36));
  C((cxx14::is_placeholder<cxx14::_Placeholder<9> >::value == 9));
  C((cxx14::is_placeholder<cxx14::_Placeholder<29> >::value == 29));
  // #29: bind<R> TR1 扩展
  C((cxx14::bind<int>(&forty_two)() == 42));
  // #17: reference_wrapper::operator() 0~8 元定长
  Ref r;
  cxx14::reference_wrapper<Ref> rw(r);
  int a1=1,a2=2,a3=3,a4=4,a5=5,a6=6,a7=7,a8=8;
  C((rw(a1,a2,a3,a4,a5,a6,a7,a8) == 36));       // #17: 8 元定长；实参须左值（§7-4 B 边界）
  return 0;
}
