// B 边界（algorithm-move-tag）：类元素须实现 tag 移动赋值；无 tag 入口必须硬错。
#include <cxx14/algorithm/algorithm.hpp>
class NoTagMove
{
public:
    NoTagMove() {}
    NoTagMove(const NoTagMove&) {}
    NoTagMove& operator=(const NoTagMove&) { return *this; }
};
int main()
{
    NoTagMove src[2];
    NoTagMove dst[2];
    cxx14::move(src, src + 2, dst);
    return 0;
}
