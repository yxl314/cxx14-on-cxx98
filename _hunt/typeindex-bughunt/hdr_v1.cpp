#include <cxx14/typeindex/typeindex.hpp>
#include <typeinfo>
int main() { cxx14::type_index t(typeid(int)); return t.name() ? 0 : 1; }
