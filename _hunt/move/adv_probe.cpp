#include <cxx14/move/move.hpp>
struct ET { int v; explicit ET(int x):v(x){} ET(const ET&o):v(o.v){} ET& operator=(const ET&o){v=o.v;return *this;} explicit ET(const cxx14::tag<ET>&o):v(o.get().v){o.get().v=-1;} };
struct PC { int v; explicit PC(int x):v(x){} PC(const PC&o):v(o.v){} PC& operator=(const PC&o){v=o.v;return *this;} }; // 纯拷贝
struct MO { int v; explicit MO(int x):v(x){} MO(const cxx14::tag<MO>&o):v(o.get().v){o.get().v=-1;} MO& operator=(const cxx14::tag<MO>&o){v=o.get().v;o.get().v=-1;return *this;} private: MO(const MO&); MO& operator=(const MO&); };
int main(){
  ET a(1), b(2); cxx14::rvalue<ET> old = cxx14::exchange(a, cxx14::move(b)); (void)old;
  MO m1(3), m2(4); cxx14::rvalue<MO> old2 = cxx14::exchange(m1, cxx14::move(m2)); (void)old2;
  return 0;
}
