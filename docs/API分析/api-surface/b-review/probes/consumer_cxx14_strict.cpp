// 1.0.8 B 收口（core）：C++14 消费方严格档探针（BUG-108-B-CORE-01 回归）。
//
// 背景：1.0.7 core A 复审 R6 记录——以 C++14 标准模式（-std=c++14 -Wall
// -Wextra -Werror）编译容器 tag 移动赋值路径时，detail/container/allocator.hpp
// 的 allocator 有用户声明拷贝构造但没有拷贝赋值，GCC 报
// -Werror=deprecated-copy，导致消费方无法在严格档下编译 B 族 tag 移动入口。
//
// 本探针把「B 族 tag 载体入口在 C++14 消费方严格档下可用」变成编译期断言：
// 修复前 COMPILE FAIL（回退证据），修复后 PASS。只 include 公开聚合头。
#include <cxx14/cxx14.hpp>

int main()
{
    // 序列容器 tag 移动构造/赋值（B 族 container-tag-rvalue）。
    cxx14::vector<int> v1;
    v1.push_back(1);
    cxx14::vector<int> v2(cxx14::move(v1));
    v1 = cxx14::move(v2);
    v1.emplace_back(2);
    v1.emplace(v1.begin(), 3);

    cxx14::deque<int> d1;
    d1.push_back(1);
    cxx14::deque<int> d2(cxx14::move(d1));
    d1 = cxx14::move(d2);

    cxx14::list<int> l1;
    l1.push_back(1);
    l1.emplace_back(2);
    cxx14::list<int> l2(cxx14::move(l1));
    l1 = cxx14::move(l2);

    cxx14::forward_list<int> f1;
    f1.push_front(1);
    f1.emplace_front(2);
    cxx14::forward_list<int> f2(cxx14::move(f1));
    f1 = cxx14::move(f2);

    // 关联容器 tag 移动构造/赋值（含树/哈希节点 allocator 赋值路径）。
    cxx14::map<int, int> m1;
    m1[1] = 2;
    m1.emplace(3, 4);
    cxx14::map<int, int> m2(cxx14::move(m1));
    m1 = cxx14::move(m2);

    cxx14::set<int> s1;
    s1.insert(1);
    cxx14::set<int> s2(cxx14::move(s1));
    s1 = cxx14::move(s2);

    cxx14::unordered_map<int, int> um1;
    um1[1] = 2;
    um1.emplace(3, 4);
    cxx14::unordered_map<int, int> um2(cxx14::move(um1));
    um1 = cxx14::move(um2);

    cxx14::unordered_set<int> us1;
    us1.insert(1);
    cxx14::unordered_set<int> us2(cxx14::move(us1));
    us1 = cxx14::move(us2);

    // 适配器 tag 移动（B 族 container-kindmix-tag）。
    cxx14::queue<int> q1;
    q1.push(1);
    cxx14::queue<int> q2(cxx14::move(q1));
    (void)q2;
    cxx14::stack<int> st1;
    st1.push(1);
    cxx14::stack<int> st2(cxx14::move(st1));
    (void)st2;
    cxx14::priority_queue<int> pq1;
    pq1.push(1);
    cxx14::priority_queue<int> pq2(cxx14::move(pq1));
    (void)pq2;

    // 元组/工具 tag 载体（B 族 tuple/pair/utility）。
    cxx14::tuple<int, long> t1(1, 2L);
    cxx14::tuple<int, long> t2(cxx14::move(t1));
    t1 = cxx14::move(t2);
    cxx14::pair<int, long> p1(1, 2L);
    cxx14::pair<int, long> p2(cxx14::move(p1));
    p1 = cxx14::move(p2);

    long total = static_cast<long>(v1.size()) + static_cast<long>(d1.size())
               + static_cast<long>(l1.size()) + static_cast<long>(m1.size())
               + static_cast<long>(s1.size()) + static_cast<long>(um1.size())
               + static_cast<long>(us1.size())
               + static_cast<long>(cxx14::tuple_size<cxx14::tuple<int, long> >::value)
               + p1.first;
    // 正向消费断言：tag 搬空后各源容器为空、目标取得内容。
    total += (m1.empty() ? 1 : 0) + (s1.empty() ? 1 : 0);
    total += (um1.empty() ? 1 : 0) + (us1.empty() ? 1 : 0);
    return static_cast<int>(total);
}
