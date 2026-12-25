
#ifndef RANGES_V3_FUNCTIONAL_BIND_HPP
#define RANGES_V3_FUNCTIONAL_BIND_HPP

#include <range/v3/detail/cxx14_compat.hpp>

#include <functional>
#include <type_traits>

#include <meta/meta.hpp>

#include <concepts/concepts.hpp>

#include <range/v3/range_fwd.hpp>

#include <range/v3/utility/static_const.hpp>

#include <range/v3/detail/prologue.hpp>

namespace ranges
{
    template<typename T,
             typename U = meta::if_<
                 ranges::cxx14_port::is_lvalue_reference<T>,
                 std::reference_wrapper<meta::_t<ranges::cxx14_port::remove_reference<T>>>, T &&>>
    U bind_forward(meta::_t<ranges::cxx14_port::remove_reference<T>> & t) noexcept
    {
        return static_cast<U>(t);
    }

    template<typename T>
    T && bind_forward(meta::_t<ranges::cxx14_port::remove_reference<T>> && t) noexcept
    {
        static_assert(!ranges::cxx14_port::is_lvalue_reference<T>::value, "You didn't just do that!");
        return static_cast<T &&>(t);
    }

    template<typename T>
    struct bind_element
      : meta::if_c<RANGES_IS_SAME(detail::decay_t<T>, T), meta::id<T>,
                   bind_element<detail::decay_t<T>>>
    {};

    template<typename T>
    struct bind_element<std::reference_wrapper<T>>
    {
        using type = T &;
    };

    template<typename T>
    struct bind_element<reference_wrapper<T>>
    {
        using type = typename reference_wrapper<T>::reference;
    };

    template<typename T>
    using bind_element_t = meta::_t<bind_element<T>>;

    template<typename Bind>
    struct protector
    {
    private:
        Bind bind_;

    public:
        protector() = default;
        protector(Bind b)
          : bind_(std::move(b))
        {}
        template<typename...Ts>
        auto CPP_auto_fun(operator())(Ts &&...ts)
        (
            return bind_(static_cast<Ts &&>(ts)...)
        )
        template<typename...Ts>
        auto CPP_auto_fun(operator())(Ts &&...ts) (const)
        (
            return bind_(static_cast<Ts &&>(ts)...)
        )
    };

    struct protect_fn
    {
        template(typename F)(
            requires std::is_bind_expression<uncvref_t<F>>::value)
        protector<uncvref_t<F>> operator()(F && f) const
        {
            return {static_cast<F &&>(f)};
        }
        template(typename F)(
            requires (!std::is_bind_expression<uncvref_t<F>>::value))
        F operator()(F && f) const
        {
            return static_cast<F &&>(f);
        }
    };

    RANGES_INLINE_VARIABLE(protect_fn, protect)
}

#include <range/v3/detail/epilogue.hpp>

#endif
