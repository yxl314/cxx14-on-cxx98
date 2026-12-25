#ifndef CPPSORT_DETAIL_ASSOCIATE_ITERATOR_H_
#define CPPSORT_DETAIL_ASSOCIATE_ITERATOR_H_

#include <iterator>
#include <utility>
#include <cpp-sort/utility/iter_move.h>
#include "attributes.h"
#include "iterator_traits.h"
#include <cxx14/cxx14.hpp>

namespace cppsort
{
namespace detail
{

    template<typename Iterator, typename Data>
    struct association;

    template<typename Value, typename Data>
    struct associated_value;

    template<typename Iterator, typename Data>
    struct association
    {
        using iterator_type = Iterator;
        using data_type = Data;

        Iterator it;
        Data data;

        association(const association&) = delete;
        association(association&&) = delete;
        association& operator=(const association&) = delete;

        association(Iterator it, const Data& data):
            it(static_cast<typename std::remove_reference<decltype((it))>::type&&>(it)),
            data(data)
        {}

        association(Iterator it, Data&& data):
            it(static_cast<typename std::remove_reference<decltype((it))>::type&&>(it)),
            data(static_cast<typename std::remove_reference<decltype((data))>::type&&>(data))
        {}

        association(const cxx14::tag<association>& other):
            it(other.get().it),
            data(static_cast<Data&&>(other.get().data))
        {}

        auto operator=(association&& other) noexcept
            -> association&
        {
            *it = static_cast<typename std::remove_reference<decltype((*other.it))>::type&&>(*other.it);
            data = static_cast<typename std::remove_reference<decltype((other.data))>::type&&>(other.data);
            return *this;
        }

        auto operator=(associated_value<value_type_t<Iterator>, Data>&& other)
            -> association&
        {
            *it = static_cast<typename std::remove_reference<decltype((other.value))>::type&&>(other.value);
            data = static_cast<typename std::remove_reference<decltype((other.data))>::type&&>(other.data);
            return *this;
        }

        CPPSORT_ATTRIBUTE_NODISCARD
        auto get()
            -> decltype(*it)
        {
            return *it;
        }

        CPPSORT_ATTRIBUTE_NODISCARD
        auto get() const
            -> decltype(*it)
        {
            return *it;
        }
    };

    template<typename Iterator, typename Data>
    auto swap(association<Iterator, Data>& lhs, association<Iterator, Data>& rhs)
        -> void
    {
        using std::swap;
        using utility::iter_swap;
        iter_swap(lhs.it, rhs.it);
        swap(lhs.data, rhs.data);
    }

    template<typename Value, typename Data>
    struct associated_value
    {
        Value value;
        Data data;

        associated_value(const associated_value&) = delete;
        associated_value& operator=(const associated_value&) = delete;

        associated_value(Value&& value, Data&& data):
            value(static_cast<typename std::remove_reference<decltype((value))>::type&&>(value)),
            data(static_cast<typename std::remove_reference<decltype((data))>::type&&>(data))
        {}

        associated_value(associated_value&& other):
            value(static_cast<typename std::remove_reference<decltype((other.value))>::type&&>(other.value)),
            data(static_cast<typename std::remove_reference<decltype((other.data))>::type&&>(other.data))
        {}

        associated_value(const cxx14::tag<associated_value>& other):
            associated_value(static_cast<associated_value&&>(other.get()))
        {}

        auto operator=(const cxx14::tag<associated_value>& other)
            -> associated_value&
        {
            return *this = static_cast<associated_value&&>(other.get());
        }

        auto operator=(associated_value&& other)
            -> associated_value&
        {
            value = static_cast<typename std::remove_reference<decltype((other.value))>::type&&>(other.value);
            data = static_cast<typename std::remove_reference<decltype((other.data))>::type&&>(other.data);
            return *this;
        }

        CPPSORT_ATTRIBUTE_NODISCARD
        auto get()
            -> Value&
        {
            return value;
        }

        CPPSORT_ATTRIBUTE_NODISCARD
        auto get() const
            -> const Value&
        {
            return value;
        }

        ~associated_value() noexcept {}
    };

    template<typename Iterator>
    class associate_iterator
    {
        public:

            using iterator_category = cxx14::random_access_iterator_tag;
            using iterator_type     = Iterator;
            using value_type        = value_type_t<Iterator>;
            using difference_type   = difference_type_t<Iterator>;
            using pointer           = pointer_t<Iterator>;
            using reference         = reference_t<Iterator>;

            associate_iterator() = default;

            explicit associate_iterator(Iterator it):
                _it(static_cast<typename std::remove_reference<decltype((it))>::type&&>(it))
            {}

            CPPSORT_ATTRIBUTE_NODISCARD
            auto base() const
                -> iterator_type
            {
                return _it;
            }

            CPPSORT_ATTRIBUTE_NODISCARD
            auto operator*() const
                -> decltype(*base())
            {
                return *_it;
            }

            CPPSORT_ATTRIBUTE_NODISCARD
            auto operator->() const
                -> pointer
            {
                return &(operator*());
            }

            auto operator++()
                -> associate_iterator&
            {
                ++_it;
                return *this;
            }

            auto operator--()
                -> associate_iterator&
            {
                --_it;
                return *this;
            }

            auto operator+=(difference_type increment)
                -> associate_iterator&
            {
                _it += increment;
                return *this;
            }

            auto operator-=(difference_type increment)
                -> associate_iterator&
            {
                _it -= increment;
                return *this;
            }

            CPPSORT_ATTRIBUTE_NODISCARD
            auto operator[](difference_type pos) const
                -> decltype(base()[pos])
            {
                return _it[pos];
            }

            CPPSORT_ATTRIBUTE_NODISCARD
            friend auto operator==(const associate_iterator& lhs, const associate_iterator& rhs)
                -> bool
            {
                return lhs.base() == rhs.base();
            }

            CPPSORT_ATTRIBUTE_NODISCARD
            friend auto operator!=(const associate_iterator& lhs, const associate_iterator& rhs)
                -> bool
            {
                return lhs.base() != rhs.base();
            }

            CPPSORT_ATTRIBUTE_NODISCARD
            friend auto operator<(const associate_iterator& lhs, const associate_iterator& rhs)
                -> bool
            {
                return lhs.base() < rhs.base();
            }

            CPPSORT_ATTRIBUTE_NODISCARD
            friend auto operator<=(const associate_iterator& lhs, const associate_iterator& rhs)
                -> bool
            {
                return lhs.base() <= rhs.base();
            }

            CPPSORT_ATTRIBUTE_NODISCARD
            friend auto operator>(const associate_iterator& lhs, const associate_iterator& rhs)
                -> bool
            {
                return lhs.base() > rhs.base();
            }

            CPPSORT_ATTRIBUTE_NODISCARD
            friend auto operator>=(const associate_iterator& lhs, const associate_iterator& rhs)
                -> bool
            {
                return lhs.base() >= rhs.base();
            }

            CPPSORT_ATTRIBUTE_NODISCARD
            friend auto operator+(associate_iterator it, difference_type size)
                -> associate_iterator
            {
                it += size;
                return it;
            }

            CPPSORT_ATTRIBUTE_NODISCARD
            friend auto operator+(difference_type size, associate_iterator it)
                -> associate_iterator
            {
                it += size;
                return it;
            }

            CPPSORT_ATTRIBUTE_NODISCARD
            friend auto operator-(associate_iterator it, difference_type size)
                -> associate_iterator
            {
                it -= size;
                return it;
            }

            CPPSORT_ATTRIBUTE_NODISCARD
            friend auto operator-(const associate_iterator& lhs, const associate_iterator& rhs)
                -> difference_type
            {
                return lhs.base() - rhs.base();
            }

            friend auto iter_swap(associate_iterator lhs, associate_iterator rhs)
                -> void
            {
                using cppsort::detail::swap;
                swap(*lhs.base(), *rhs.base());
            }

            CPPSORT_ATTRIBUTE_NODISCARD
            friend auto iter_move(associate_iterator it)
                -> associated_value<
                    value_type_t<typename value_type_t<Iterator>::iterator_type>,
                    typename value_type_t<Iterator>::data_type
                >
            {
                return {
                    static_cast<typename std::remove_reference<decltype((*(it->it)))>::type&&>(*(it->it)),
                    static_cast<typename std::remove_reference<decltype((it->data))>::type&&>(it->data)
                };
            }

        private:

            Iterator _it;
    };

    template<typename Iterator>
    CPPSORT_ATTRIBUTE_NODISCARD
    auto make_associate_iterator(Iterator it)
        -> associate_iterator<Iterator>
    {
        return associate_iterator<Iterator>(static_cast<typename std::remove_reference<decltype((it))>::type&&>(it));
    }
}}

#endif
