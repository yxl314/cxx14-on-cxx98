#ifndef CPPSORT_DETAIL_STABLE_ADAPTER_HYBRID_ADAPTER_H_
#define CPPSORT_DETAIL_STABLE_ADAPTER_HYBRID_ADAPTER_H_

#include <cstddef>
#include <type_traits>
#include <utility>
#include <cxx14/cxx14.hpp>

namespace cppsort
{
    template<typename... Sorters>
    struct stable_adapter<hybrid_adapter<Sorters...>>:
        hybrid_adapter<stable_t<Sorters>...>
    {
        private:

            template<std::size_t... Indices>
            constexpr explicit stable_adapter(std::index_sequence<Indices...>, hybrid_adapter<Sorters...>&& sorters):
                hybrid_adapter<stable_t<Sorters>...>(
                    (stable_t<Sorters>(static_cast<typename std::remove_reference<decltype((sorters))>::type&&>(sorters).template get<Indices>()))...
                )
            {}

        public:

            stable_adapter() = default;

            constexpr explicit stable_adapter(hybrid_adapter<Sorters...> sorters):
                stable_adapter(std::make_index_sequence<sizeof...(Sorters)>{}, static_cast<typename std::remove_reference<decltype((sorters))>::type&&>(sorters))
            {}

            using is_always_stable = cxx14::true_type;
    };
}

#endif
