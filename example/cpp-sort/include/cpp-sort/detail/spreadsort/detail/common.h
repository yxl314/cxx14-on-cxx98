#ifndef CPPSORT_DETAIL_SPREADSORT_DETAIL_COMMON_H_
#define CPPSORT_DETAIL_SPREADSORT_DETAIL_COMMON_H_

#include <cstddef>
#include <vector>
#include "constants.h"
#include "../../type_traits.h"
#include <cxx14/cxx14.hpp>

namespace cppsort
{
namespace detail
{
namespace spreadsort
{
namespace detail
{
    template<typename T>
    constexpr auto rough_log_2_size(const T& input)
        -> unsigned
    {
      unsigned result = 0;
      while ((result < (8*sizeof(T))) && (input >> result)) ++result;
      return result;
    }

    template<
        unsigned log_mean_bin_size,
        unsigned log_min_split_count,
        unsigned log_finishing_count
    >
    constexpr auto get_min_count(unsigned log_range)
        -> std::size_t
    {
      constexpr std::size_t typed_one = 1;
      constexpr unsigned min_size = log_mean_bin_size + log_min_split_count;
      static_assert(log_min_split_count <= max_splits &&
                    log_min_split_count > 0, "");
      static_assert(max_splits > 1 &&
                    max_splits < (8 * sizeof(unsigned)), "");
      static_assert(max_finishing_splits >= max_splits &&
                    max_finishing_splits < (8 * sizeof(unsigned)), "");
      static_assert(log_mean_bin_size >= 0, "");
      static_assert(log_finishing_count >= 0, "");
      if (log_finishing_count < min_size) {
        if (log_range <= min_size && log_range <= max_splits) {
          if (log_range <= log_finishing_count)
            return typed_one << log_finishing_count;
          return typed_one << log_range;
        }
      }
      constexpr unsigned base_iterations = max_splits - log_min_split_count;
      constexpr unsigned base_range =
          ((base_iterations + 1) * (max_splits + log_min_split_count))/2
          + log_mean_bin_size;
      if (log_range < base_range) {
        unsigned result = log_min_split_count;
        for (unsigned offset = min_size; offset < log_range;
          offset += ++result);
        if ((result + log_mean_bin_size) >= (8 * sizeof(std::size_t)))
          return typed_one << ((8 * sizeof(std::size_t)) - 1);
        return typed_one << (result + log_mean_bin_size);
      }
      unsigned remainder = log_range - base_range;
      unsigned bit_length = ((((max_splits - 1) + remainder)/max_splits)
        + base_iterations + min_size);
      if (bit_length >= (8 * sizeof(std::size_t)))
        return typed_one << ((8 * sizeof(std::size_t)) - 1);
      return typed_one << bit_length;
    }

    template<typename RandomAccessIterator>
    auto size_bins(std::size_t *bin_sizes,
                   cxx14::vector<RandomAccessIterator> &bin_cache,
                   unsigned cache_offset, unsigned &cache_end,
                   unsigned bin_count)
        -> RandomAccessIterator*
    {
      for (std::size_t u = 0; u < bin_count; u++)
        bin_sizes[u] = 0;
      cache_end = cache_offset + bin_count;
      if (cache_end > bin_cache.size())
        bin_cache.resize(cache_end);
      return &(bin_cache[cache_offset]);
    }
}}}}

#endif
