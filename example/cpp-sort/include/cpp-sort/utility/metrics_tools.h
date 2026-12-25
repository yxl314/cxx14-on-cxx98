#ifndef CPPSORT_UTILITY_METRICS_TOOLS_H_
#define CPPSORT_UTILITY_METRICS_TOOLS_H_

#include <ostream>
#include <tuple>
#include <type_traits>
#include <utility>
#include "../detail/type_traits.h"
#include <cxx14/cxx14.hpp>

namespace cppsort
{
namespace utility
{

    template<typename T, typename Tag>
    class metric
    {
        private:

            T _value;

        public:

            metric() = default;
            metric(const metric&) = default;
            metric(metric&&) = default;

            constexpr explicit metric(const T& value)
                noexcept(cxx14::is_nothrow_copy_constructible<T>::value):
                _value(value)
            {}

            constexpr explicit metric(T&& value)
                noexcept(cxx14::is_nothrow_move_constructible<T>::value):
                _value(static_cast<typename std::remove_reference<decltype((value))>::type&&>(value))
            {}

            constexpr explicit operator T() const
            {
                return _value;
            }

            constexpr auto value() const
                -> T
            {
                return _value;
            }

            metric& operator=(const metric&) = default;
            metric& operator=(metric&&) = default;

            constexpr auto operator=(const T& other)
                noexcept(cxx14::is_nothrow_copy_assignable<T>::value)
                -> metric&
            {
                _value = other;
                return *this;
            }

            constexpr auto operator=(T&& other)
                noexcept(cxx14::is_nothrow_move_assignable<T>::value)
                -> metric&
            {
                _value = static_cast<typename std::remove_reference<decltype((other))>::type&&>(other);
                return *this;
            }

            template<typename U>
            constexpr auto operator=(const metric<U, Tag>& other)
                noexcept(cxx14::is_nothrow_assignable<T&, const U&>::value)
                -> metric&
            {
                _value = other._value;
                return *this;
            }

            template<typename U>
            constexpr auto operator=(metric<U, Tag>&& other)
                noexcept(cxx14::is_nothrow_assignable<T&, U>::value)
                -> metric&
            {
                _value = static_cast<typename std::remove_reference<decltype((other._value))>::type&&>(other._value);
                return *this;
            }

            template<typename U>
            friend constexpr auto operator==(const metric& lhs, const metric<U, Tag>& rhs)
                -> bool
            {
                return lhs._value == rhs.value();
            }

            friend constexpr auto operator==(const metric& lhs, const T& rhs)
                -> bool
            {
                return lhs._value == rhs;
            }

            friend constexpr auto operator==(const T& lhs, const metric& rhs)
                -> bool
            {
                return lhs == rhs._value;
            }

            template<typename U>
            friend constexpr auto operator!=(const metric& lhs, const metric<U, Tag>& rhs)
                -> bool
            {
                return lhs._value != rhs.value();
            }

            friend constexpr auto operator!=(const metric& lhs, const T& rhs)
                -> bool
            {
                return lhs._value != rhs;
            }

            friend constexpr auto operator!=(const T& lhs, const metric& rhs)
                -> bool
            {
                return lhs != rhs._value;
            }

            template<typename U>
            friend constexpr auto operator<(const metric& lhs, const metric<U, Tag>& rhs)
                -> bool
            {
                return lhs._value < rhs.value();
            }

            friend constexpr auto operator<(const metric& lhs, const T& rhs)
                -> bool
            {
                return lhs._value < rhs;
            }

            friend constexpr auto operator<(const T& lhs, const metric& rhs)
                -> bool
            {
                return lhs < rhs._value;
            }

            template<typename U>
            friend constexpr auto operator<=(const metric& lhs, const metric<U, Tag>& rhs)
                -> bool
            {
                return lhs._value <= rhs.value();
            }

            friend constexpr auto operator<=(const metric& lhs, const T& rhs)
                -> bool
            {
                return lhs._value <= rhs;
            }

            friend constexpr auto operator<=(const T& lhs, const metric& rhs)
                -> bool
            {
                return lhs <= rhs._value;
            }

            template<typename U>
            friend constexpr auto operator>(const metric& lhs, const metric<U, Tag>& rhs)
                -> bool
            {
                return lhs._value > rhs.value();
            }

            friend constexpr auto operator>(const metric& lhs, const T& rhs)
                -> bool
            {
                return lhs._value > rhs;
            }

            friend constexpr auto operator>(const T& lhs, const metric& rhs)
                -> bool
            {
                return lhs > rhs._value;
            }

            template<typename U>
            friend constexpr auto operator>=(const metric& lhs, const metric<U, Tag>& rhs)
                -> bool
            {
                return lhs._value >= rhs.value();
            }

            friend constexpr auto operator>=(const metric& lhs, const T& rhs)
                -> bool
            {
                return lhs._value >= rhs;
            }

            friend constexpr auto operator>=(const T& lhs, const metric& rhs)
                -> bool
            {
                return lhs >= rhs._value;
            }

            template<typename U=T>
            friend auto operator<<(std::ostream& stream, const metric& met)
                -> decltype(stream << cxx14::declval<U&>())
            {
                stream << met.value();
                return stream;
            }
    };

    template<typename... Args>
    class metrics;

    template<typename... TT, typename... Tags>
    class metrics<metric<TT, Tags>...>
    {
        private:

            cxx14::tuple<metric<TT, Tags>...> metrics_;

        public:

            metrics() = default;
            metrics(const metrics&) = default;
            metrics(metrics&&) = default;

            template<typename... Args>
            constexpr explicit metrics(Args&&... args):
                metrics_(static_cast<Args&&>(args)...)
            {}

            metrics& operator=(const metrics&) = default;
            metrics& operator=(metrics&&) = default;

            template<std::size_t Idx>
            friend constexpr auto get(metrics& mm)
                -> typename cxx14::tuple_element<Idx, cxx14::tuple<metric<TT, Tags>...>>::type&
            {
                return cxx14::get<Idx>(mm.metrics_);
            }

            template<std::size_t Idx>
            friend constexpr auto get(const metrics& mm)
                -> const typename cxx14::tuple_element<Idx, cxx14::tuple<metric<TT, Tags>...>>::type&
            {
                return cxx14::get<Idx>(mm.metrics_);
            }

            template<std::size_t Idx>
            friend constexpr auto get(metrics&& mm)
                -> typename cxx14::tuple_element<Idx, cxx14::tuple<metric<TT, Tags>...>>::type&&
            {
                return cxx14::get<Idx>(static_cast<typename std::remove_reference<decltype((mm))>::type&&>(mm).metrics_);
            }

            template<std::size_t Idx>
            friend constexpr auto get(const metrics&& mm)
                -> const typename cxx14::tuple_element<Idx, cxx14::tuple<metric<TT, Tags>...>>::type&&
            {
                return cxx14::get<Idx>(static_cast<typename std::remove_reference<decltype((mm))>::type&&>(mm).metrics_);
            }

            template<typename Tag, std::size_t Idx=cppsort::detail::index_of<Tag, Tags...>>
            friend constexpr auto get(metrics& mm)
                -> typename cxx14::tuple_element<Idx, cxx14::tuple<metric<TT, Tags>...>>::type&
            {
                return cxx14::get<Idx>(mm.metrics_);
            }

            template<typename Tag, std::size_t Idx=cppsort::detail::index_of<Tag, Tags...>>
            friend constexpr auto get(const metrics& mm)
                -> const typename cxx14::tuple_element<Idx, cxx14::tuple<metric<TT, Tags>...>>::type&
            {
                return cxx14::get<Idx>(mm.metrics_);
            }

            template<typename Tag, std::size_t Idx=cppsort::detail::index_of<Tag, Tags...>>
            friend constexpr auto get(metrics&& mm)
                -> typename cxx14::tuple_element<Idx, cxx14::tuple<metric<TT, Tags>...>>::type&&
            {
                return cxx14::get<Idx>(static_cast<typename std::remove_reference<decltype((mm))>::type&&>(mm).metrics_);
            }

            template<typename Tag, std::size_t Idx=cppsort::detail::index_of<Tag, Tags...>>
            friend constexpr auto get(const metrics&& mm)
                -> const typename cxx14::tuple_element<Idx, cxx14::tuple<metric<TT, Tags>...>>::type&&
            {
                return cxx14::get<Idx>(static_cast<typename std::remove_reference<decltype((mm))>::type&&>(mm).metrics_);
            }
    };
}}

#endif
