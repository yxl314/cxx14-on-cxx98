// B 边界（container-emplace）：关联容器 emplace 上限 8 元 → 9 元必须硬错。
#include <cxx14/container/container.hpp>
int main()
{
    cxx14::map<int, int> m;
    m.emplace(1, 2, 3, 4, 5, 6, 7, 8, 9);
    return 0;
}
