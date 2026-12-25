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
