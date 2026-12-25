#ifndef RANGES_V3_RANGE_PRIMITIVES_HPP
#define RANGES_V3_RANGE_PRIMITIVES_HPP

#include <range/v3/detail/cxx14_compat.hpp>

#include <concepts/concepts.hpp>

#include <range/v3/range_fwd.hpp>

#include <range/v3/iterator/concepts.hpp>
#include <range/v3/range/access.hpp>
#include <range/v3/utility/addressof.hpp>
#include <range/v3/utility/static_const.hpp>

#include <range/v3/detail/prologue.hpp>

namespace ranges
{
    template<typename T>
    RANGES_INLINE_VAR constexpr bool disable_sized_range = false;

    namespace _size_
    {
        template<typename T>
        void size(T &&) = delete;

#ifdef RANGES_WORKAROUND_MSVC_895622
        void size();
#endif

        template<typename T>
        CPP_requires(has_member_size_,
            requires(T && t)
            (
                ((T &&) t).size()
            ));
        template<typename T>
        CPP_concept has_member_size =
            CPP_requires_ref(_size_::has_member_size_, T);

        template<typename T>
        CPP_requires(has_non_member_size_,
            requires(T && t)
            (
                size((T &&) t)
            ));
        template<typename T>
        CPP_concept has_non_member_size =
            CPP_requires_ref(_size_::has_non_member_size_, T);

        struct fn
        {
        private:
            struct _member_result_
            {
                template<typename R>
                using invoke = decltype(+(declval(R &).size()));
            };
            struct _non_member_result_
            {
                template<typename R>
                using invoke = decltype(+(size(declval(R &))));
            };
            struct _distance_result_
            {
                template<typename R>
                using invoke = detail::iter_size_t<_begin_::_t<R>>;
            };
            struct _other_result_
            {
                template<typename R>
                using invoke =
                    meta::invoke<
                        meta::conditional_t<
                            has_non_member_size<R>,
                            _non_member_result_,
                            _distance_result_>,
                        R>;
            };

            template<typename R>
            using _result_t =
                meta::invoke<
                    meta::conditional_t<
                        has_member_size<R>,
                        _member_result_,
                        _other_result_>,
                    R>;

        public:
            template<typename R, std::size_t N>
            constexpr std::size_t operator()(R (&)[N], int) const noexcept
            {
                return N;
            }

            template<typename R, std::size_t N>
            constexpr std::size_t operator()(R(&&)[N]) const noexcept
            {
                return N;
            }

            template(typename R)(
                requires (!disable_sized_range<uncvref_t<R>>) AND
                    has_member_size<R> AND detail::integer_like_<_result_t<R>>)
            constexpr _result_t<R> operator()(R && r) const
                noexcept(noexcept(((R &&) r).size()))
            {
                return ((R &&) r).size();
            }

            template(typename R)(
                requires (!disable_sized_range<uncvref_t<R>>) AND
                    (!has_member_size<R>) AND has_non_member_size<R> AND
                    detail::integer_like_<_result_t<R>>)
            constexpr _result_t<R> operator()(R && r) const
                noexcept(noexcept(size((R &&) r)))
            {
                return size((R &&) r);
            }

            template(typename R)(
                requires (!has_member_size<R> || disable_sized_range<uncvref_t<R>>) AND
                    (!has_non_member_size<R> || disable_sized_range<uncvref_t<R>>) AND
                    forward_iterator<_begin_::_t<R>> AND
                    sized_sentinel_for<_end_::_t<R>, _begin_::_t<R>>)
            constexpr _result_t<R> operator()(R && r) const
                noexcept(noexcept(ranges::end((R &&) r) - ranges::begin((R &&) r)))
            {
                using size_type = detail::iter_size_t<_begin_::_t<R>>;
                return static_cast<size_type>(ranges::end((R &&) r) -
                                              ranges::begin((R &&) r));
            }
        };
    }

    RANGES_DEFINE_CPO(_size_::fn, size)

    namespace _data_
    {
        template<typename T>
        CPP_requires(has_member_data_,
            requires(T & t)
            (
                t.data()
            ));
        template<typename T>
        CPP_concept has_member_data =
            CPP_requires_ref(_data_::has_member_data_, T);

        struct fn
        {
        private:
            struct _member_data_
            {
                template<typename R>
                using invoke = decltype(+(declval(R &&).data()));
            };
            struct _pointer_iterator_
            {
                template<typename R>
                using invoke = _begin_::_t<R>;
            };
            struct _contiguous_iterator_
            {
                template<typename R>
                using invoke = decltype(detail::addressof(*declval(_begin_::_t<R> &&)));
            };
            struct _other_result_
            {
                template<typename R>
                using invoke =
                    meta::invoke<
                        meta::conditional_t<
                            cxx14::is_pointer<_begin_::_t<R>>::value,
                            _pointer_iterator_,
                            _contiguous_iterator_>,
                        R>;
            };

            template<typename R>
            using _result_t =
                meta::invoke<
                    meta::conditional_t<
                        has_member_data<R>,
                        _member_data_,
                        _other_result_>,
                    R>;

        public:
            template(typename R)(
                requires has_member_data<R &> AND
                    cxx14::is_pointer<_result_t<R &>>::value)
            constexpr _result_t<R &> operator()(R & r) const
                noexcept(noexcept(r.data()))
            {
                return r.data();
            }
            template(typename R)(
                requires (!has_member_data<R &>) AND
                    cxx14::is_pointer<_begin_::_t<R>>::value)
            constexpr _result_t<R> operator()(R && r) const
                noexcept(noexcept(ranges::begin((R &&) r)))
            {
                return ranges::begin((R &&) r);
            }
            template(typename R)(
                requires (!has_member_data<R &>) AND
                    (!cxx14::is_pointer<_begin_::_t<R>>::value) AND
                    contiguous_iterator<_begin_::_t<R>>)
            constexpr _result_t<R> operator()(R && r) const
                noexcept(noexcept(
                    ranges::begin((R &&) r) == ranges::end((R &&) r)
                      ? nullptr
                      : detail::addressof(*ranges::begin((R &&) r))))
            {
                return ranges::begin((R &&) r) == ranges::end((R &&) r)
                  ? nullptr
                  : detail::addressof(*ranges::begin((R &&) r));
            }

#if RANGES_CXX_STD <= RANGES_CXX_STD_14
            template<typename charT, typename Traits, typename Alloc>
            constexpr charT * operator()(
                std::basic_string<charT, Traits, Alloc> & s) const noexcept
            {
                return const_cast<charT *>(detail::as_const(s).data());
            }
#endif
        };

        template<typename R>
        using _t = decltype(fn{}(declval(R &&)));
    }

    RANGES_INLINE_VARIABLE(_data_::fn, data)

    namespace _cdata_
    {
        struct fn
        {
            template<typename R>
            constexpr _data_::_t<R const &> operator()(R const & r) const
                noexcept(noexcept(ranges::data(r)))
            {
                return ranges::data(r);
            }
            template<typename R>
            constexpr _data_::_t<R const> operator()(R const && r) const
                noexcept(noexcept(ranges::data((R const &&)r)))
            {
                return ranges::data((R const &&)r);
            }
        };
    }

    RANGES_INLINE_VARIABLE(_cdata_::fn, cdata)

    namespace _empty_
    {
        template<typename T>
        CPP_requires(has_member_empty_,
            requires(T && t)
            (
                bool(((T &&) t).empty())
            ));
        template<typename T>
        CPP_concept has_member_empty =
            CPP_requires_ref(_empty_::has_member_empty_, T);

        template<typename T>
        CPP_requires(has_size_,
            requires(T && t)
            (
                ranges::size((T &&) t)
            ));
        template<typename T>
        CPP_concept has_size =
            CPP_requires_ref(_empty_::has_size_, T);

        struct fn
        {
            template(typename R)(
                requires has_member_empty<R>)
            constexpr bool operator()(R && r) const
                noexcept(noexcept(bool(((R &&) r).empty())))
            {
                return bool(((R &&) r).empty());
            }

            template(typename R)(
                requires (!has_member_empty<R>) AND has_size<R>)
            constexpr bool operator()(R && r) const
                noexcept(noexcept(bool(ranges::size((R &&) r) == 0)))
            {
                return bool(ranges::size((R &&) r) == 0);
            }

            template(typename R)(
                requires (!has_member_empty<R>) AND (!has_size<R>) AND
                    forward_iterator<_begin_::_t<R>>)
            constexpr bool operator()(R && r) const
                noexcept(noexcept(bool(ranges::begin((R &&) r) == ranges::end((R &&) r))))
            {
                return bool(ranges::begin((R &&) r) == ranges::end((R &&) r));
            }
        };
    }

    RANGES_INLINE_VARIABLE(_empty_::fn, empty)

    namespace cpp20
    {
        using ranges::cdata;
        using ranges::data;
        using ranges::disable_sized_range;
        using ranges::empty;
        using ranges::size;
    }
}

#include <range/v3/detail/epilogue.hpp>

#endif
