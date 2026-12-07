// 期望编译失败（make_unique 裸左值按 const& 转发）
#include <cxx14/smart_ptr/smart_ptr.hpp>
struct S { explicit S(int&) { } };
int main() { int x = 0; cxx14::unique_ptr<S> p(cxx14::make_unique<S>(x)); return 0; }
