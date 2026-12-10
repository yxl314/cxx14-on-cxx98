// B 类：cxx14::iter_swap 用 tag 移动模型实现（tmp = move_if_noexcept(*a)），
// 对代理/句柄类型（如 cpp-sort 的 association）语义与 std::iter_swap 不同；
// 本项目在 cpp-sort 侧把 association 的 friend iter_swap 改为直接调用其 swap。
// 期望：编译失败（说明 cxx14::iter_swap 需要元素的 tag 入口）。
#include <cxx14/cxx14.hpp>

struct handle
{
    int* p;
    handle(int* p): p(p) {}
    handle(handle&&) = delete;
    handle(const handle&) = delete;
    handle& operator=(handle&&) = delete;
    handle& operator=(const handle&) = delete;
};

int main()
{
    int a = 1, b = 2;
    handle ha(&a), hb(&b);
    cxx14::iter_swap(&ha, &hb);
}
