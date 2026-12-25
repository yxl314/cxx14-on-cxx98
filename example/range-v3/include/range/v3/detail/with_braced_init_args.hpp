#ifndef RANGES_V3_DETAIL_WITH_BRACED_INIT_ARGS_HPP
#define RANGES_V3_DETAIL_WITH_BRACED_INIT_ARGS_HPP

#include <initializer_list>

#include <range/v3/functional/invoke.hpp>

#include <range/v3/detail/prologue.hpp>

namespace ranges
{
    namespace detail
    {
        template<typename ImplFn>
        struct with_braced_init_args : ImplFn
        {
        private:
            constexpr ImplFn const & base() const
            {
                return *this;
            }

        public:
            using ImplFn::operator();

            template<typename V0, typename... Args>
            constexpr invoke_result_t<ImplFn const &, std::initializer_list<V0>, Args...>
            operator()(std::initializer_list<V0> && rng0, Args &&... args) const
            {
                return base()(static_cast<std::initializer_list<V0> &&>(rng0),
                              static_cast<Args &&>(args)...);
            }
            template<typename Rng0, typename V1, typename... Args>
            constexpr invoke_result_t<ImplFn const &,
                                      Rng0,
                                      std::initializer_list<V1>,
                                      Args...>
            operator()(Rng0 && rng0, std::initializer_list<V1> && rng1, Args &&... args)
                const
            {
                return base()(
                    static_cast<Rng0 &&>(rng0),
                    static_cast<std::initializer_list<V1> &&>(rng1),
                    static_cast<Args &&>(args)...);
            }
            template<typename V0, typename V1, typename... Args>
            constexpr invoke_result_t<ImplFn const &,
                                      std::initializer_list<V0>,
                                      std::initializer_list<V1>,
                                      Args...>
            operator()(std::initializer_list<V0> && rng0,
                       std::initializer_list<V1> && rng1,
                       Args &&... args) const
            {
                return base()(
                    static_cast<std::initializer_list<V0> &&>(rng0),
                    static_cast<std::initializer_list<V1> &&>(rng1),
                    static_cast<Args &&>(args)...);
            }
        };
    }
}

#include <range/v3/detail/epilogue.hpp>

#endif
