// B 类：cxx14::begin/end 要求容器提供嵌套 iterator/const_iterator typedef；
// std::begin 接受只提供 begin()/end() 成员的类型。
// cpp-sort 的测试辅助类型（span 等）因此需要补 typedef，或使用宿主 std::begin。
// 期望：编译失败。
#include <cxx14/cxx14.hpp>

struct member_only_range
{
    int data[3];
    int* begin() { return data; }
    int* end() { return data + 3; }
};

int main()
{
    member_only_range r;
    (void) cxx14::begin(r);   // 失败：requires typename _Container::iterator
}
