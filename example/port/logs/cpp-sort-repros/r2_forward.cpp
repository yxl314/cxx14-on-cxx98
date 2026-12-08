// GAP-2: cxx14::forward 没有引用折叠/完美转发；显式模板实参形态只接受 tag/rvalue。
#include <cxx14/cxx14.hpp>
#include <utility>
template<typename T> void take(T&&) {}
template<typename T> void fwd(T&& t) { take(cxx14::forward<T>(t)); }
int main() { int x = 1; fwd(x); }
