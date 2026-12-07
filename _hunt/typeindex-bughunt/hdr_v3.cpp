#include <cxx14/typeindex/typeindex.hpp>
#include <cxx14/container/container.hpp>
#include <cxx14/functional/functional.hpp>
#include <cxx14/smart_ptr/smart_ptr.hpp>
#include <typeinfo>
int main() { cxx14::type_index t(typeid(int)); return t == cxx14::type_index(typeid(int)) ? 0 : 1; }
