#include <cxx14/cxx14.hpp>
// std::true_type{}() 是 constexpr；消费方常量表达式里调用
constexpr bool b = cxx14::true_type{}();
int main(){ return b ? 0 : 1; }
