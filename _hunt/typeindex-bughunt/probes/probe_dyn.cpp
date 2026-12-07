#include <typeinfo>
struct B { virtual ~B(){} }; struct D : B {};
int main() { B* p = new D; const std::type_info& t = typeid(*p); delete p; return t == typeid(D) ? 0 : 1; }
