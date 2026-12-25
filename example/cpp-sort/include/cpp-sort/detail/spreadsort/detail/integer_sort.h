#ifndef CPPSORT_DETAIL_SPREADSORT_DETAIL_INTEGER_SORT_H_
#define CPPSORT_DETAIL_SPREADSORT_DETAIL_INTEGER_SORT_H_

#include <cstddef>
#include <cstdint>
#include <functional>
#include <type_traits>
#include <utility>
#include <vector>
#include <cpp-sort/utility/as_function.h>
#include <cpp-sort/utility/iter_move.h>
#include "common.h"
#include "constants.h"
#include "../../pdqsort.h"
#include "../../type_traits.h"
#include <cxx14/cxx14.hpp>

namespace cppsort
{
namespace detail
{
namespace spreadsort
{
  namespace detail {
    template<typename RandomAccessIter, typename Projection>
    auto is_sorted_or_find_extremes(RandomAccessIter current, RandomAccessIter last,
                                    RandomAccessIter & max, RandomAccessIter & min,
                                    Projection projection)
        -> bool
    {
      auto&& proj = utility::as_function(projection);

      min = max = current;
      while (!(proj(*(current + 1)) < proj(*current))) {
        if (++current == last - 1)
          return true;
      }

      max = current;
      while (++current < last) {
        if (proj(*max) < proj(*current))
          max = current;
        else if (proj(*current) < proj(*min))
          min = current;
      }
      return false;
    }

    template<unsigned log_mean_bin_size>
    auto get_log_divisor(std::size_t count, int log_range)
        -> int
    {
      int log_divisor;
      if ((log_divisor = log_range - rough_log_2_size(count)) <= 0 &&
         log_range <= max_finishing_splits)
        log_divisor = 0;
      else {
        log_divisor += log_mean_bin_size;
        if ((log_range - log_divisor) > max_splits)
          log_divisor = log_range - max_splits;
      }
      return log_divisor;
    }

    template<typename RandomAccessIter, typename Div_type,
             typename Size_type, typename Projection>
    auto spreadsort_rec(RandomAccessIter first, RandomAccessIter last,
                        cxx14::vector<RandomAccessIter> &bin_cache, unsigned cache_offset,
                        std::size_t *bin_sizes, Projection projection)
        -> void
    {
      using utility::iter_move;
      auto&& proj = utility::as_function(projection);

      RandomAccessIter max, min;
      if (is_sorted_or_find_extremes(first, last, max, min, projection))
        return;
      RandomAccessIter * target_bin;
      unsigned log_divisor = get_log_divisor<int_log_mean_bin_size>(
          last - first, rough_log_2_size(Size_type((proj(*max) >> 0) - (proj(*min) >> 0))));
      Div_type div_min = proj(*min) >> log_divisor;
      Div_type div_max = proj(*max) >> log_divisor;
      unsigned bin_count = unsigned(div_max - div_min) + 1;
      unsigned cache_end;
      RandomAccessIter * bins =
        size_bins(bin_sizes, bin_cache, cache_offset, cache_end, bin_count);

      for (RandomAccessIter current = first; current != last;) {
        bin_sizes[std::size_t((proj(*current) >> log_divisor) - div_min)]++;
        ++current;
      }
      bins[0] = first;
      for (unsigned u = 0; u < bin_count - 1; u++)
        bins[u + 1] = bins[u] + bin_sizes[u];

      RandomAccessIter nextbinstart = first;
      for (unsigned u = 0; u < bin_count - 1; ++u) {
        RandomAccessIter * local_bin = bins + u;
        nextbinstart += bin_sizes[u];
        for (RandomAccessIter current = *local_bin; current < nextbinstart;
            ++current) {
          for (target_bin = (bins + ((proj(*current) >> log_divisor) - div_min));
              target_bin != local_bin;
            target_bin = bins + ((proj(*current) >> log_divisor) - div_min)) {
            RandomAccessIter b = *target_bin;
            ++(*target_bin);
            RandomAccessIter * b_bin = bins + ((proj(*b) >> log_divisor) - div_min);
            if (b_bin != local_bin) {
              RandomAccessIter c = *b_bin;
              ++(*b_bin);
              auto tmp = iter_move(c);
              *c = iter_move(b);
              *b = iter_move(current);
              *current = static_cast<typename std::remove_reference<decltype((tmp))>::type&&>(tmp);
            } else {
              auto tmp = iter_move(b);
              *b = iter_move(current);
              *current = static_cast<typename std::remove_reference<decltype((tmp))>::type&&>(tmp);
            }
          }
        }
        *local_bin = nextbinstart;
      }
      bins[bin_count - 1] = last;

      if (!log_divisor)
        return;
      std::size_t max_count =
        get_min_count<int_log_mean_bin_size, int_log_min_split_count,
                      int_log_finishing_count>(log_divisor);

      RandomAccessIter lastPos = first;
      for (unsigned u = cache_offset; u < cache_end; lastPos = bin_cache[u],
          (void) ++u) {
        Size_type count = bin_cache[u] - lastPos;
        if (count < 2)
          continue;
        if (count < max_count)
          pdqsort(lastPos, bin_cache[u], cxx14::less<>{}, projection);
        else
          spreadsort_rec<RandomAccessIter, Div_type, Size_type>(lastPos,
                                                                bin_cache[u],
                                                                bin_cache,
                                                                cache_end,
                                                                bin_sizes,
                                                                projection);
      }
    }

    template<typename RandomAccessIter, typename Div_type, typename Projection>
    auto integer_sort(RandomAccessIter first, RandomAccessIter last,
                      Div_type, Projection projection)
        -> cppsort::detail::enable_if_t<
            sizeof(Div_type) <= sizeof(std::size_t),
            void
        >
    {
      std::size_t bin_sizes[1 << max_finishing_splits];
      cxx14::vector<RandomAccessIter> bin_cache;
      spreadsort_rec<RandomAccessIter, Div_type, std::size_t, Projection>(
          first, last, bin_cache, 0, bin_sizes, projection);
    }

    template<typename RandomAccessIter, typename Div_type, typename Projection>
    auto integer_sort(RandomAccessIter first, RandomAccessIter last,
                      Div_type, Projection projection)
        -> cppsort::detail::enable_if_t<
            (sizeof(Div_type) > sizeof(std::size_t)) &&
            sizeof(Div_type) <= sizeof(std::uintmax_t),
            void
        >
    {
      std::size_t bin_sizes[1 << max_finishing_splits];
      cxx14::vector<RandomAccessIter> bin_cache;
      spreadsort_rec<RandomAccessIter, Div_type, std::uintmax_t, Projection>(
          first, last, bin_cache, 0, bin_sizes, projection);
    }
  }
}}}

#endif
