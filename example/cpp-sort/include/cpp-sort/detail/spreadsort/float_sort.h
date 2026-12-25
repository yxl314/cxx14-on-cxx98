#ifndef CPPSORT_DETAIL_SPREADSORT_FLOAT_SORT_H_
#define CPPSORT_DETAIL_SPREADSORT_FLOAT_SORT_H_

#include <functional>
#include <utility>
#include "detail/constants.h"
#include "detail/float_sort.h"
#include "../pdqsort.h"
#include <cxx14/cxx14.hpp>

namespace cppsort
{
namespace detail
{
namespace spreadsort
{

  template<typename RandomAccessIter, typename Projection>
  auto float_sort(RandomAccessIter first, RandomAccessIter last, Projection projection)
      -> void
  {
    if (last - first < detail::min_sort_size)
      pdqsort(static_cast<typename std::remove_reference<decltype((first))>::type&&>(first), static_cast<typename std::remove_reference<decltype((last))>::type&&>(last),
              cxx14::less<>{}, static_cast<typename std::remove_reference<decltype((projection))>::type&&>(projection));
    else
      detail::float_sort(static_cast<typename std::remove_reference<decltype((first))>::type&&>(first), static_cast<typename std::remove_reference<decltype((last))>::type&&>(last),
                         static_cast<typename std::remove_reference<decltype((projection))>::type&&>(projection));
  }
}}}

#endif
