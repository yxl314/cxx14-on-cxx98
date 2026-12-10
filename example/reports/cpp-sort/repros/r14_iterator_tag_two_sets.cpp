// B 类：cxx14::iterator_traits 对「宿主 std tag 的迭代器」（如 std::string 迭代器）
// 原样返回 std tag，与 cxx14 tag 是两套类型；cxx14 tag 分派无法识别。
// 本项目在 cpp-sort/detail/iterator_traits.h 增加单向归一（std tag -> cxx14 tag）。
// 期望：编译通过（证明两套 tag/归一化的必要性）。
#include <cxx14/cxx14.hpp>
#include <iterator>

static_assert(!cxx14::is_same<
                  typename cxx14::iterator_traits<std::string::iterator>::iterator_category,
                  cxx14::random_access_iterator_tag>::value,
              "std::string 迭代器类别来自宿主 std tag");
static_assert(cxx14::is_same<
                  typename cxx14::iterator_traits<int*>::iterator_category,
                  cxx14::random_access_iterator_tag>::value,
              "指针归一为 cxx14 tag");
int main() {}
