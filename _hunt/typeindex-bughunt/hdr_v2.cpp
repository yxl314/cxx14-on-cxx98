#include <cxx14/container/container.hpp>
#include <cxx14/typeindex/typeindex.hpp>
#include <cxx14/functional/functional.hpp>
#include <typeinfo>
int main() { cxx14::type_index t(typeid(int)); cxx14::unordered_set<cxx14::type_index> s; s.insert(t); return s.count(t) == 1 ? 0 : 1; }
