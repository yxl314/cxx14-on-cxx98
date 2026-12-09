#include <cxx14/cxx14.hpp>
#include <type_traits>
int main(){ auto p = cxx14::make_unique<int>(3); static_assert(std::is_same<decltype(p), cxx14::unique_ptr<int>>::value, "make_unique 应返回 unique_ptr"); return 0; }
