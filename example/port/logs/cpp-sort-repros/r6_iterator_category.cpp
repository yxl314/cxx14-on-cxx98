// GAP-6（证据文件，编译通过）：cxx14::iterator_traits<T*> 的类别是 cxx14 tag，
// 与宿主 std 迭代器的 std tag 是两套类型；两者 is_same=false、is_base_of=false。
#include <cxx14/cxx14.hpp>
#include <iterator>
#include <type_traits>
static_assert(cxx14::is_same<cxx14::iterator_traits<int*>::iterator_category,
                             cxx14::random_access_iterator_tag>::value, "");
static_assert(!cxx14::is_same<cxx14::iterator_traits<int*>::iterator_category,
                              std::random_access_iterator_tag>::value,
              "two tag families");
static_assert(!cxx14::is_base_of<std::random_access_iterator_tag,
              cxx14::iterator_traits<int*>::iterator_category>::value,
              "no cross-namespace tag interop");
int main() {}
