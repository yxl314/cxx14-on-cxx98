// GAP-5: cxx14::begin/end 依赖容器嵌套 iterator/const_iterator typedef；
//        对只有 begin()/end() 成员（C++11 auto 返回）的可迭代类型不等价。
#include <cxx14/cxx14.hpp>
#include <vector>
struct Range {
    std::vector<int> v;
    auto begin() -> decltype(v.begin()) { return v.begin(); }
    auto end()   -> decltype(v.end())   { return v.end(); }
};
int main() { Range r; (void)cxx14::begin(r); }
