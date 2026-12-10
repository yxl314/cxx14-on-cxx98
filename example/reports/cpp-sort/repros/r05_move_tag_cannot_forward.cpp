// B 类：cxx14::move 返回 tag<T> 载体，无法穿 C++14 的完美转发/右值引用链
// （本项目因此改用语言级 static_cast<T&&>，源文件里不再出现 std::move/forward）。
// 期望：编译失败（tag<X> 不能绑定到 X&&）。
#include <cxx14/cxx14.hpp>

struct X { int v; X(): v(1) {} };

int main()
{
    X x;
    X&& r = cxx14::move(x);   // 失败：返回 tag<X>，不是 X&&
    (void) r;
}
