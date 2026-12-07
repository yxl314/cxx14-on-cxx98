// 期望编译失败（cref 解包到 const int&，不能绑定 ctor(int&)）
#include <cxx14/smart_ptr/smart_ptr.hpp>
#include <cxx14/functional/functional.hpp>
struct S { explicit S(int&) { } };
int main() { int x = 0; cxx14::shared_ptr<S> p = cxx14::make_shared<S>(cxx14::cref(x)); return 0; }
