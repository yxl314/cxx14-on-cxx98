// GAP-3: cxx14::less 无默认模板实参（C++11 特性），`cxx14::less<>` 不可用；
//        透明版本必须显式写 cxx14::less<void>。
#include <cxx14/cxx14.hpp>
int main() { cxx14::less<> l; (void)l(1, 2); }
