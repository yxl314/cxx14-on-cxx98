#include <cxx14/cxx14.hpp>
#include <type_traits>
// std::less<> 透明比较器；cxx14::less 无默认模板实参
cxx14::less<> l1;            // 期望：语法可用（std::less<> 透明比较器）
int main(){ return 0; }
