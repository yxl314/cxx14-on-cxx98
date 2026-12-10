// B 类：cxx14 容器的 emplace_back 为 0~8 元 const& 定长重载，不能把非 const
// 左值引用转发给元素构造函数（成对转发/完美转发不可用）。
// cpp-sort melsort 的 `lists.emplace_back(node_pool)` 因此改为显式构造 + tag 移动。
// 期望：编译失败。
#include <cxx14/cxx14.hpp>

struct pool {};
struct element
{
    explicit element(pool&) {}
};

int main()
{
    pool p;
    cxx14::vector<element> v;
    v.emplace_back(p);   // 失败：const pool& 不能绑定 pool&
}
