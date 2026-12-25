#ifndef RANGES_V3_UTILITY_BOX_HPP
#define RANGES_V3_UTILITY_BOX_HPP

#include <range/v3/detail/cxx14_compat.hpp>

#include <cstdlib>
#include <type_traits>
#include <utility>

#include <meta/meta.hpp>

#include <concepts/concepts.hpp>

#include <range/v3/range_fwd.hpp>

#include <range/v3/utility/get.hpp>

#include <range/v3/detail/prologue.hpp>

RANGES_DIAGNOSTIC_PUSH
RANGES_DIAGNOSTIC_IGNORE_DEPRECATED_DECLARATIONS

namespace ranges
{

    template<typename T>
    struct RANGES_DEPRECATED("The ranges::mutable_ class template is deprecated") mutable_
    {
        mutable T value;

        CPP_member
        constexpr CPP_ctor(mutable_)()(
            requires ranges::cxx14_port::is_default_constructible<T>::value)
          : value{}
        {}
        constexpr explicit mutable_(T const & t)
          : value(t)
        {}
        constexpr explicit mutable_(T && t)
          : value(detail::move(t))
        {}
        mutable_ const & operator=(T const & t) const
        {
            value = t;
            return *this;
        }
        mutable_ const & operator=(T && t) const
        {
            value = detail::move(t);
            return *this;
        }
        constexpr operator T &() const &
        {
            return value;
        }
    };

    template<typename T, T v>
    struct RANGES_DEPRECATED("The ranges::constant class template is deprecated") constant
    {
        constant() = default;
        constexpr explicit constant(T const &)
        {}
        constant & operator=(T const &)
        {
            return *this;
        }
        constant const & operator=(T const &) const
        {
            return *this;
        }
        constexpr operator T() const
        {
            return v;
        }
        constexpr T exchange(T const &) const
        {
            return v;
        }
    };

    namespace detail
    {
        enum class box_compress
        {
            none,
            ebo,
            coalesce
        };

        template<typename Fn>
        using could_be_lambda = meta::bool_<!ranges::cxx14_port::is_default_constructible<Fn>::value &&
                                            !ranges::cxx14_port::is_copy_assignable<Fn>::value>;

        template<typename>
        constexpr box_compress box_compression_(...)
        {
            return box_compress::none;
        }
        template<typename T, typename = meta::if_<meta::strict_and<
                                 cxx14::is_empty<T>,
                                 meta::bool_<!detail::is_final_v<T>>
#if defined(__GNUC__) && !defined(__clang__) && __GNUC__ == 6 && __GNUC_MINOR__ < 2
                                 ,
                                 meta::not_<could_be_lambda<T>>
#endif
                                 >>>
        constexpr box_compress box_compression_(long)
        {
            return box_compress::ebo;
        }
#ifndef RANGES_WORKAROUND_MSVC_249830
        template<typename T,
                 typename =
                     meta::if_<meta::strict_and<cxx14::is_empty<T>, detail::is_trivial<T>>>>
        constexpr box_compress box_compression_(int)
        {
            return box_compress::coalesce;
        }
#endif
        template<typename T>
        constexpr box_compress box_compression()
        {
            return box_compression_<T>(0);
        }
    }

    template<typename Element, typename Tag = void,
             detail::box_compress = detail::box_compression<Element>()>
    class box
    {
        Element value;

    public:
        CPP_member
        constexpr CPP_ctor(box)()(
            noexcept(ranges::cxx14_port::is_nothrow_default_constructible<Element>::value)
                requires ranges::cxx14_port::is_default_constructible<Element>::value)
          : value{}
        {}
#if defined(__cpp_conditional_explicit) && __cpp_conditional_explicit > 0
        template(typename E)(
            requires (!same_as<box, detail::decay_t<E>>) AND
                constructible_from<Element, E>)
        constexpr explicit(!convertible_to<E, Element>) box(E && e)
            noexcept(ranges::cxx14_port::is_nothrow_constructible<Element, E>::value)
          : value(static_cast<E &&>(e))
        {}
#else
        template(typename E)(
            requires (!same_as<box, detail::decay_t<E>>) AND
                constructible_from<Element, E> AND
                convertible_to<E, Element>)
        constexpr box(E && e)
            noexcept(ranges::cxx14_port::is_nothrow_constructible<Element, E>::value)
          : value(static_cast<E &&>(e))
        {}
        template(typename E)(
            requires (!same_as<box, detail::decay_t<E>>) AND
                constructible_from<Element, E> AND
                (!convertible_to<E, Element>))
        constexpr explicit box(E && e)
            noexcept(ranges::cxx14_port::is_nothrow_constructible<Element, E>::value)
          : value(static_cast<E &&>(e))
        {}
#endif

        constexpr Element & get() & noexcept
        {
            return value;
        }
        constexpr Element const & get() const & noexcept
        {
            return value;
        }
        constexpr Element && get() && noexcept
        {
            return detail::move(value);
        }
        constexpr Element const && get() const && noexcept
        {
            return detail::move(value);
        }
    };

    template<typename Element, typename Tag>
    class box<Element, Tag, detail::box_compress::ebo> : Element
    {
    public:
        CPP_member
        constexpr CPP_ctor(box)()(
            noexcept(ranges::cxx14_port::is_nothrow_default_constructible<Element>::value)
                requires ranges::cxx14_port::is_default_constructible<Element>::value)
          : Element{}
        {}
#if defined(__cpp_conditional_explicit) && __cpp_conditional_explicit > 0
        template(typename E)(
            requires (!same_as<box, detail::decay_t<E>>) AND
                constructible_from<Element, E>)
        constexpr explicit(!convertible_to<E, Element>) box(E && e)
            noexcept(ranges::cxx14_port::is_nothrow_constructible<Element, E>::value)
          : Element(static_cast<E &&>(e))
        {}
#else
        template(typename E)(
            requires (!same_as<box, detail::decay_t<E>>) AND
                constructible_from<Element, E> AND
                convertible_to<E, Element>)
        constexpr box(E && e)
            noexcept(ranges::cxx14_port::is_nothrow_constructible<Element, E>::value)
          : Element(static_cast<E &&>(e))
        {}
        template(typename E)(
            requires (!same_as<box, detail::decay_t<E>>) AND
                constructible_from<Element, E> AND
                (!convertible_to<E, Element>))
        constexpr explicit box(E && e)
            noexcept(ranges::cxx14_port::is_nothrow_constructible<Element, E>::value)
          : Element(static_cast<E &&>(e))
        {}
#endif

        constexpr Element & get() & noexcept
        {
            return *this;
        }
        constexpr Element const & get() const & noexcept
        {
            return *this;
        }
        constexpr Element && get() && noexcept
        {
            return detail::move(*this);
        }
        constexpr Element const && get() const && noexcept
        {
            return detail::move(*this);
        }
    };

    template<typename Element, typename Tag>
    class box<Element, Tag, detail::box_compress::coalesce>
    {
        static Element value;

    public:
        constexpr box() noexcept = default;

#if defined(__cpp_conditional_explicit) && __cpp_conditional_explicit > 0
        template(typename E)(
            requires (!same_as<box, detail::decay_t<E>>) AND
                constructible_from<Element, E>)
        constexpr explicit(!convertible_to<E, Element>) box(E &&) noexcept
        {}
#else
        template(typename E)(
            requires (!same_as<box, detail::decay_t<E>>) AND
                constructible_from<Element, E> AND
                convertible_to<E, Element>)
        constexpr box(E &&) noexcept
        {}
        template(typename E)(
            requires (!same_as<box, detail::decay_t<E>>) AND
                constructible_from<Element, E> AND
                (!convertible_to<E, Element>))
        constexpr explicit box(E &&) noexcept
        {}
#endif

        constexpr Element & get() & noexcept
        {
            return value;
        }
        constexpr Element const & get() const & noexcept
        {
            return value;
        }
        constexpr Element && get() && noexcept
        {
            return detail::move(value);
        }
        constexpr Element const && get() const && noexcept
        {
            return detail::move(value);
        }
    };

    template<typename Element, typename Tag>
    Element box<Element, Tag, detail::box_compress::coalesce>::value{};

    namespace _get_
    {
        template<typename Tag, typename Element, detail::box_compress BC>
        constexpr Element & get(box<Element, Tag, BC> & b) noexcept
        {
            return b.get();
        }
        template<typename Tag, typename Element, detail::box_compress BC>
        constexpr Element const & get(box<Element, Tag, BC> const & b) noexcept
        {
            return b.get();
        }
        template<typename Tag, typename Element, detail::box_compress BC>
        constexpr Element && get(box<Element, Tag, BC> && b) noexcept
        {
            return detail::move(b).get();
        }
        template<std::size_t I, typename Element, detail::box_compress BC>
        constexpr Element & get(box<Element, meta::size_t<I>, BC> & b) noexcept
        {
            return b.get();
        }
        template<std::size_t I, typename Element, detail::box_compress BC>
        constexpr Element const & get(
            box<Element, meta::size_t<I>, BC> const & b) noexcept
        {
            return b.get();
        }
        template<std::size_t I, typename Element, detail::box_compress BC>
        constexpr Element && get(box<Element, meta::size_t<I>, BC> && b) noexcept
        {
            return detail::move(b).get();
        }
    }
}

RANGES_DIAGNOSTIC_POP

#include <range/v3/detail/epilogue.hpp>

#endif
