#ifndef CPPSORT_ADAPTERS_OUT_OF_PLACE_ADAPTER_H_
#define CPPSORT_ADAPTERS_OUT_OF_PLACE_ADAPTER_H_

#include <algorithm>
#include <iterator>
#include <type_traits>
#include <utility>
#include <cpp-sort/sorter_facade.h>
#include <cpp-sort/sorter_traits.h>
#include <cpp-sort/utility/adapter_storage.h>
#include <cpp-sort/utility/size.h>
#include "../detail/checkers.h"
#include "../detail/immovable_vector.h"
#include "../detail/iterator_traits.h"
#include "../detail/scope_exit.h"
#include "../detail/type_traits.h"
#include <cxx14/cxx14.hpp>

namespace cppsort
{

    namespace detail
    {
        template<typename Sorter, typename ForwardIterator, typename Size, typename... Args>
        auto sort_out_of_place(ForwardIterator first, ForwardIterator last,
                               Size size, const Sorter& sorter, Args&&... args)
            -> decltype(auto)
        {
            using rvalue_type = rvalue_type_t<ForwardIterator>;

            immovable_vector<rvalue_type> buffer(size);
            buffer.insert_back(first, last);

#ifdef __cpp_lib_uncaught_exceptions
            auto exit_function = make_scope_success([&] {
                std::move(buffer.begin(), buffer.end(), first);
            });

            return sorter(buffer.begin(), buffer.end(), static_cast<Args&&>(args)...);
#else
            sorter(buffer.begin(), buffer.end(), static_cast<Args&&>(args)...);
            std::move(buffer.begin(), buffer.end(), first);
#endif
        }
    }

    template<typename Sorter>
    struct out_of_place_adapter:
        utility::adapter_storage<Sorter>,
        detail::check_is_always_stable<Sorter>,
        detail::sorter_facade_fptr<
            out_of_place_adapter<Sorter>,
            cxx14::is_empty<Sorter>::value
        >
    {

        out_of_place_adapter() = default;

        constexpr explicit out_of_place_adapter(Sorter sorter):
            utility::adapter_storage<Sorter>(static_cast<typename std::remove_reference<decltype((sorter))>::type&&>(sorter))
        {}

        template<typename Iterator, typename... Args>
        auto operator()(Iterator first, Iterator last, Args&&... args) const
            -> decltype(auto)
        {
            auto size = cxx14::distance(first, last);
            return detail::sort_out_of_place(first, last, size, this->get(), static_cast<Args&&>(args)...);
        }

        template<typename Iterable, typename... Args>
        auto operator()(Iterable&& iterable, Args&&... args) const
            -> decltype(auto)
        {
            auto size = utility::size(iterable);
            return detail::sort_out_of_place(std::begin(iterable), std::end(iterable), size,
                                             this->get(), static_cast<Args&&>(args)...);
        }

        using iterator_category = cxx14::forward_iterator_tag;
    };

    template<typename Sorter, typename... Args>
    struct is_stable<out_of_place_adapter<Sorter>(Args...)>:
        is_stable<Sorter(Args...)>
    {};
}

#endif
