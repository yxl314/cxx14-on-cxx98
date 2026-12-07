#include <typeinfo>
const std::type_info& f() { return typeid(int); }
int main() { return f() == typeid(double) ? 1 : 0; }
