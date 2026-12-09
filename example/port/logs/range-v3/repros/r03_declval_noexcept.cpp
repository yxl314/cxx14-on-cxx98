// A 类（**已修**：主仓 commit e2b5b94）：cxx14::declval 原先未声明 noexcept，
// 出现在 noexcept(...) 中会改变结果（range-v3 zip.cpp 的
// static_assert(noexcept(iter_move(it))) 即由此失败）。修复后本文件通过。
#include <utility>
#include <cxx14/cxx14.hpp>
int main()
{
    static_assert(noexcept(std::declval<int &>()), "std");
    static_assert(noexcept(cxx14::declval<int &>()), "cxx14（e2b5b94 后）");
    static_assert(noexcept(cxx14::declval<int>()), "cxx14（e2b5b94 后）");
    return 0;
}
