#ifndef RANGES_V3_VIEW_ADDRESSOF_HPP
#define RANGES_V3_VIEW_ADDRESSOF_HPP

#include <range/v3/detail/cxx14_compat.hpp>

#include <type_traits>
#include <utility>

#include <meta/meta.hpp>

#include <range/v3/utility/addressof.hpp>
#include <range/v3/view/transform.hpp>
#include <range/v3/view/view.hpp>

#include <range/v3/detail/prologue.hpp>

namespace ranges
{
    namespace views
    {
        struct addressof_fn
        {
        private:
            struct take_address
            {
                template<typename V>
                constexpr V * operator()(V & value) const noexcept
                {
                    return detail::addressof(value);
                }
            };

        public:
            template(typename Rng)(
                requires viewable_range<Rng> AND input_range<Rng> AND
                    ranges::cxx14_port::is_lvalue_reference<range_reference_t<Rng>>::value)
            constexpr auto CPP_auto_fun(operator())(Rng && rng)(const)
            (
                return transform(all(static_cast<Rng &&>(rng)), take_address{})
            )
        };

        RANGES_INLINE_VARIABLE(view_closure<addressof_fn>, addressof)
    }
}

#include <range/v3/detail/epilogue.hpp>

#endif
