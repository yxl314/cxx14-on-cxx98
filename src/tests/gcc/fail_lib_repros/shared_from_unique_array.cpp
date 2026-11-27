// 复现 2：shared_ptr<T[]> 从 unique_ptr<T[]> 构造时数组指针类型转换错误
#include <cxx14/smart_ptr/smart_ptr.hpp>
struct A { };
int main() {
  cxx14::unique_ptr<A[]> u(new A[2]);
  cxx14::shared_ptr<A[]> s(cxx14::move(u));
  return s.use_count() == 1 ? 0 : 1;
}
