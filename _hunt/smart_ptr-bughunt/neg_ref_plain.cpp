// 期望编译失败（B 边界：裸左值实参仍按 const& 转发，不能绑定 ctor(int&)）
#include <cxx14/smart_ptr/smart_ptr.hpp>
struct S { explicit S(int&) { } };
int main() { int x = 0; cxx14::shared_ptr<S> p = cxx14::make_shared<S>(x); return 0; }
