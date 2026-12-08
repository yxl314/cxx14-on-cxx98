// GAP-8: cxx14::pair 与 std::pair 是不同类型，且 cxx14::get 不接受 std::pair；
//        必须“成对替换”，不能与测试数据的 std::pair 混用。
#include <cxx14/cxx14.hpp>
#include <utility>
int main() { std::pair<int,int> p{1,2}; (void)cxx14::get<0>(p); }
