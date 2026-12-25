#ifndef CPPSORT_DETAIL_INDIESORT_H_
#define CPPSORT_DETAIL_INDIESORT_H_

#include <iterator>
#include <utility>
#include <cpp-sort/utility/functional.h>
#include <cpp-sort/utility/iter_move.h>
#include "immovable_vector.h"
#include "iterator_traits.h"
#include "scope_exit.h"
#include <cxx14/cxx14.hpp>

namespace cppsort
{
namespace detail
{
    template<typename Iterator>
    struct it_and_index
    {
        Iterator original_location;
        difference_type_t<Iterator> original_index;

        it_and_index() = default;

        it_and_index(Iterator item, difference_type_t<Iterator> index) noexcept:
            original_location(item),
            original_index(index)
        {}
    };

    template<typename ForwardIterator, typename Sorter, typename Compare, typename Projection>
    auto indiesort(Sorter&& sorter, ForwardIterator first, ForwardIterator last,
                   difference_type_t<ForwardIterator> size,
                   Compare compare, Projection projection)
#ifdef __cpp_lib_uncaught_exceptions
        -> decltype(static_cast<Sorter&&>(sorter)(
            (it_and_index<ForwardIterator>*)0, (it_and_index<ForwardIterator>*)0,
            static_cast<typename std::remove_reference<decltype((compare))>::type&&>(compare),
            &it_and_index<ForwardIterator>::original_location | utility::indirect{} | static_cast<typename std::remove_reference<decltype((projection))>::type&&>(projection)
        ))
#else
        -> typename cxx14::enable_if<
                has_comparison_projection_sort_iterator<
                    Sorter,
                    it_and_index<ForwardIterator>*,
                    Compare,
                    decltype(&it_and_index<ForwardIterator>::original_location | utility::indirect{} | static_cast<typename std::remove_reference<decltype((projection))>::type&&>(projection))
                >::value
            >::type
#endif
    {
        using utility::iter_move;

        using item_index_tuple = it_and_index<ForwardIterator>;
        immovable_vector<item_index_tuple> storage(size);

        difference_type_t<ForwardIterator> index = 0;
        for (auto current_element = first; current_element != last; ++current_element) {
            storage.emplace_back(current_element, index);
            ++index;
        }

#ifndef __cpp_lib_uncaught_exceptions
        static_cast<Sorter&&>(sorter)(
            storage.begin(), storage.end(), static_cast<typename std::remove_reference<decltype((compare))>::type&&>(compare),
            &item_index_tuple::original_location | utility::indirect{} | static_cast<typename std::remove_reference<decltype((projection))>::type&&>(projection)
        );
#else
        auto exit_function = make_scope_success([&] {
#endif

            index = 0;
            for (auto const& current_tuple : storage) {
                if (current_tuple.original_index != index) {
                    auto end_value = iter_move(current_tuple.original_location);

                    auto destination_index = index;
                    auto source_index = current_tuple.original_index;

                    do {
                        *(storage[destination_index].original_location) = iter_move(storage[source_index].original_location);

                        destination_index = source_index;
                        source_index = cxx14::exchange(storage[destination_index].original_index, destination_index);
                    } while (source_index != index);
                    *(storage[destination_index].original_location) = static_cast<typename std::remove_reference<decltype((end_value))>::type&&>(end_value);
                }
                ++index;
            }

#ifdef __cpp_lib_uncaught_exceptions
        });

        if (size < 2) {
            exit_function.deactivate();
        }

        return static_cast<Sorter&&>(sorter)(
            storage.begin(), storage.end(), static_cast<typename std::remove_reference<decltype((compare))>::type&&>(compare),
            &item_index_tuple::original_location | utility::indirect{} | static_cast<typename std::remove_reference<decltype((projection))>::type&&>(projection)
        );
#endif
    }
}}

#endif
