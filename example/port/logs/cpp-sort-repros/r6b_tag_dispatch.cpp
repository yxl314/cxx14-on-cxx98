// GAP-6b: cxx14::iterator_traits<T*> 归一出的类别是 cxx14 tag；按宿主 std tag
// 分派的代码（cpp-sort 的 tag 分派风格）对裸指针失配。
#include <cxx14/cxx14.hpp>
#include <iterator>
#include <vector>

template<typename It>
int category_rank(It) {
    return category_rank_impl(typename std::iterator_traits<It>::iterator_category{});
}
// 用 cxx14::iterator_traits 后，裸指针走进 cxx14 tag，std tag 重载失配：
template<typename It>
int category_rank2(It) {
    return category_rank_impl(typename cxx14::iterator_traits<It>::iterator_category{});
}
int category_rank_impl(std::random_access_iterator_tag) { return 2; }
int category_rank_impl(std::forward_iterator_tag) { return 1; }

int main() {
    const int arr[2] = {0, 1};
    return category_rank2(arr);   // error: 无匹配（cxx14::random_access_iterator_tag）
}
