#include <cxx14/move/move.hpp>
struct ET {
  int v; explicit ET(int x):v(x){} ET(const ET&o):v(o.v){} ET& operator=(const ET&o){v=o.v;return *this;}
  explicit ET(const cxx14::tag<ET>&o):v(o.get().v){o.get().v=-1;}
};
struct MO { int v; explicit MO(int x):v(x){} MO(const cxx14::tag<MO>&o):v(o.get().v){o.get().v=-1;} MO& operator=(const cxx14::tag<MO>&o){v=o.get().v;o.get().v=-1;return *this;} private: MO(const MO&); MO& operator=(const MO&); };
int main(){
  ET a(1), b(2); cxx14::swap(a,b);
  ET arr1[2] = {ET(1), ET(2)}; ET arr2[2] = {ET(3), ET(4)}; cxx14::swap(arr1, arr2);
  MO m1(5), m2(6); cxx14::swap(m1,m2);
  ET c(1), d(2); cxx14::rvalue<ET> old = cxx14::exchange(c, cxx14::move(d));
  MO n1(7), n2(8); cxx14::rvalue<MO> old2 = cxx14::exchange(n1, cxx14::move(n2));
  return (int)(a.v+b.v+old.get().v+old2.get().v);
}
