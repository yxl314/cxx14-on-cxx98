#ifndef CPPSORT_PROBES_MONO_H_
#define CPPSORT_PROBES_MONO_H_

#include <functional>
#include <iterator>
#include <cpp-sort/sorter_facade.h>
#include <cpp-sort/sorter_traits.h>
#include <cpp-sort/utility/as_function.h>
#include <cpp-sort/utility/functional.h>
#include <cpp-sort/utility/static_const.h>
#include "../detail/iterator_traits.h"
#include "../detail/type_traits.h"
#include <cxx14/cxx14.hpp>

namespace cppsort
{
namespace probe
{
    namespace detail
    {
        struct mono_impl
        {
            template<
                typename ForwardIterator,
                typename Compare = cxx14::less<>,
                typename Projection = utility::identity,
                typename = cppsort::detail::enable_if_t<
                    is_projection_iterator_v<Projection, ForwardIterator, Compare>
                >
            >
            auto operator()(ForwardIterator first, ForwardIterator last,
                            Compare compare={}, Projection projection={}) const
                -> cppsort::detail::difference_type_t<ForwardIterator>
            {
                using difference_type = cppsort::detail::difference_type_t<ForwardIterator>;
                auto&& comp = utility::as_function(compare);
                auto&& proj = utility::as_function(projection);

                if (first == last || cxx14::next(first) == last) {
                    return 0;
                }

                auto current = first;
                auto next = cxx14::next(first);

                difference_type count = 0;

                while (next != last) {

                    if (comp(proj(*current), proj(*next))) {
                        do {
                            current = next;
                            ++next;
                            if (next == last) {
                                return count;
                            }
                        } while(not comp(proj(*next), proj(*current)));
                        ++count;

                    } else if (comp(proj(*next), proj(*current))) {
                        do {
                            current = next;
                            ++next;
                            if (next == last) {
                                return count;
                            }
                        } while(not comp(proj(*current), proj(*next)));
                        ++count;
                    }

                    current = next;
                    ++next;
                }
                return count;
            }

            template<typename Integer>
            static constexpr auto max_for_size(Integer n)
                -> Integer
            {
                return n == 0 ? 0 : (n + 1) / 2 - 1;
            }
        };
    }

    namespace
    {
        constexpr auto&& mono = utility::static_const<
            sorter_facade<detail::mono_impl>
        >::value;
    }
}}

#endif
