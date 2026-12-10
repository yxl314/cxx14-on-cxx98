// C 类：cxx14 容器不提供 initializer_list 构造（C++11 语言类型，不在本库 C++98
// 公开面内）。cpp-sort 测试的 82 处 brace-init 通过 tests/testing-tools/cxx14_init.h
// 的 `cppsort_test::make<Container>({...})` 适配。
// 期望：编译失败。
#include <cxx14/cxx14.hpp>

int main()
{
    cxx14::vector<int> v = {1, 2, 3};
}
