// B 类（类型身份边界）：cxx14::iterator_traits<T*>::iterator_category 是
// cxx14::random_access_iterator_tag，与宿主 std tag 是两套类型（单向归一化只
// 在库内算法里做）。range-v3 按 std tag 分派 → iterator_traits/tag 保留宿主 std。
// 本文件只打印事实（编译通过）。
#include <iterator>
#include <cstdio>
#include <cxx14/cxx14.hpp>
int main()
{
    printf("std tag == cxx14 tag : %d\n",
           (int)std::is_same<std::random_access_iterator_tag,
                             cxx14::random_access_iterator_tag>::value);
    printf("cxx14::iterator_traits<int*>::category == std::random_access_iterator_tag : %d\n",
           (int)std::is_same<typename cxx14::iterator_traits<int *>::iterator_category,
                             std::random_access_iterator_tag>::value);
    return 0;
}
