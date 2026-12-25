#ifndef RANGES_V3_FUNCTIONAL_PIPEABLE_HPP
#define RANGES_V3_FUNCTIONAL_PIPEABLE_HPP

#include <concepts/concepts.hpp>

#include <range/v3/range_fwd.hpp>

#include <range/v3/functional/compose.hpp>
#include <range/v3/functional/concepts.hpp>
#include <range/v3/utility/static_const.hpp>

#include <range/v3/detail/prologue.hpp>

namespace ranges
{

    struct pipeable_base;

    template<typename T>
    RANGES_INLINE_VAR constexpr bool is_pipeable_v = META_IS_BASE_OF(pipeable_base, T);

    template<typename T>
    RANGES_INLINE_VAR constexpr bool is_pipeable_v<T &> = META_IS_BASE_OF(pipeable_base,
                                                                          T);
    template<typename T>
    RANGES_INLINE_VAR constexpr bool is_pipeable_v<T &&> = META_IS_BASE_OF(pipeable_base,
                                                                           T);
    template<typename T>
    using is_pipeable = meta::bool_<is_pipeable_v<T>>;

    struct make_pipeable_fn
    {
        template<typename Fun, typename PipeableBase = pipeable_base>
        constexpr auto operator()(Fun fun) const
        {
            struct local
              : Fun
              , PipeableBase
            {
                constexpr explicit local(Fun && f)
                  : Fun(static_cast<Fun &&>(f))
                {}
            };
            return local{static_cast<Fun &&>(fun)};
        }
    };

    RANGES_INLINE_VARIABLE(make_pipeable_fn, make_pipeable)

    struct pipeable_access
    {
        template<typename Pipeable>
        struct impl : Pipeable
        {
            using Pipeable::pipe;
        };
    };

    struct pipeable_base
    {
    private:
        friend pipeable_access;

        template(typename Arg, typename Pipe)(
            requires (!is_pipeable_v<Arg>) AND is_pipeable_v<Pipe> AND
            invocable<Pipe, Arg>)
        friend constexpr auto operator|(Arg &&arg, Pipe pipe)
        {
            return static_cast<Pipe &&>(pipe)(static_cast<Arg &&>(arg));
        }

        template(typename Pipe0, typename Pipe1)(
            requires is_pipeable_v<Pipe0> AND is_pipeable_v<Pipe1>)
        friend constexpr auto operator|(Pipe0 pipe0, Pipe1 pipe1)
        {
            return make_pipeable(compose(detail::move(pipe1), detail::move(pipe0)));
        }

        template<typename Arg, typename Pipe>
        friend auto operator|=(Arg & arg, Pipe pipe)
            -> CPP_broken_friend_ret(Arg &)(
                requires (is_pipeable_v<Pipe>) &&
                    (!is_pipeable_v<Arg>) && invocable<Pipe, Arg &>)
        {
            static_cast<Pipe &&>(pipe)(arg);
            return arg;
        }

        template<typename Arg, typename Pipe>
        static constexpr auto CPP_auto_fun(pipe)(Arg && arg, Pipe p)
        (
            return static_cast<Pipe &&>(p)(static_cast<Arg &&>(arg))
        )
    };

    template<typename>
    using pipeable RANGES_DEPRECATED("Please use pipeable_base instead") = pipeable_base;

}

#include <range/v3/detail/epilogue.hpp>

#endif
