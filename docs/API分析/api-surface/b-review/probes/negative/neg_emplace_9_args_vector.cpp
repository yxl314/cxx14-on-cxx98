// B 边界（container-emplace）：emplace/emplace_back 上限 8 元 → 9 元必须硬错。
#include <cxx14/container/container.hpp>
struct Nine
{
    Nine(int, int, int, int, int, int, int, int, int) {}
};
int main()
{
    cxx14::vector<Nine> v;
    v.emplace_back(1, 2, 3, 4, 5, 6, 7, 8, 9);
    Nine n(1, 2, 3, 4, 5, 6, 7, 8, 9);
    v.emplace(v.begin(), 1, 2, 3, 4, 5, 6, 7, 8, 9);
    return 0;
}
