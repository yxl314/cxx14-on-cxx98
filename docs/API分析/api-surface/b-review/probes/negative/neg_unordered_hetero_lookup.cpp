// B 边界（container-transparent / C 类）：无序容器异构查找（C++20）不提供。
#include <cxx14/container/container.hpp>
struct Key
{
    explicit Key(int v) : value(v) {}
    int value;
};
struct Hash
{
    std::size_t operator()(int v) const { return static_cast<std::size_t>(v); }
    std::size_t operator()(const Key& k) const { return static_cast<std::size_t>(k.value); }
};
struct Eq
{
    bool operator()(int a, int b) const { return a == b; }
    bool operator()(int a, const Key& b) const { return a == b.value; }
    bool operator()(const Key& a, int b) const { return a.value == b; }
};
int main()
{
    cxx14::unordered_set<int, Hash, Eq> s;
    s.insert(1);
    (void)s.find(Key(1));
    return 0;
}
