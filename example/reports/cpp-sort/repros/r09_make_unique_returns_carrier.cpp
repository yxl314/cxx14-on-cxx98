// C 类：cxx14::make_unique 返回工厂载体 rvalue<unique_ptr<T>>，不是 unique_ptr<T>；
// `auto p = cxx14::make_unique<T>(...)` 得到载体类型，需显式指定 unique_ptr<T>。
// 期望：编译失败（载体没有 get()/operator*）。
#include <cxx14/cxx14.hpp>

int main()
{
    auto p = cxx14::make_unique<int>(42);   // p 是 rvalue<unique_ptr<int>>
    return *p;                              // 失败
}
