#ifndef CPPSORT_DETAIL_SPREADSORT_STRING_SORT_H_
#define CPPSORT_DETAIL_SPREADSORT_STRING_SORT_H_

#include <functional>
#include <utility>
#include "detail/constants.h"
#include "detail/string_sort.h"
#include "../pdqsort.h"
#include <cxx14/cxx14.hpp>

namespace cppsort
{
namespace detail
{
namespace spreadsort
{

  template<typename RandomAccessIter, typename Projection, typename Unsigned_char_type>
  auto string_sort(RandomAccessIter first, RandomAccessIter last,
                   Projection projection, Unsigned_char_type unused)
      -> void
  {
    if (last - first < detail::min_sort_size)
      pdqsort(static_cast<typename std::remove_reference<decltype((first))>::type&&>(first), static_cast<typename std::remove_reference<decltype((last))>::type&&>(last),
              cxx14::less<>{}, static_cast<typename std::remove_reference<decltype((projection))>::type&&>(projection));
    else
      detail::string_sort(static_cast<typename std::remove_reference<decltype((first))>::type&&>(first), static_cast<typename std::remove_reference<decltype((last))>::type&&>(last),
                          static_cast<typename std::remove_reference<decltype((projection))>::type&&>(projection), unused);
  }

  template<typename RandomAccessIter, typename Compare,
           typename Projection, typename Unsigned_char_type>
  auto reverse_string_sort(RandomAccessIter first, RandomAccessIter last,
                           Compare comp, Projection projection,
                           Unsigned_char_type unused)
      -> void
  {
    if (last - first < detail::min_sort_size)
      pdqsort(static_cast<typename std::remove_reference<decltype((first))>::type&&>(first), static_cast<typename std::remove_reference<decltype((last))>::type&&>(last),
              static_cast<typename std::remove_reference<decltype((comp))>::type&&>(comp), static_cast<typename std::remove_reference<decltype((projection))>::type&&>(projection));
    else
      detail::reverse_string_sort(static_cast<typename std::remove_reference<decltype((first))>::type&&>(first), static_cast<typename std::remove_reference<decltype((last))>::type&&>(last),
                                  static_cast<typename std::remove_reference<decltype((projection))>::type&&>(projection), unused);
  }
}}}

#endif
