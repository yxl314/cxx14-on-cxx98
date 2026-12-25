#ifndef CPPSORT_TESTSUITE_NO_POST_ITERATOR_H_
#define CPPSORT_TESTSUITE_NO_POST_ITERATOR_H_

#include <utility>
#include <cpp-sort/detail/iterator_traits.h>
#include <cpp-sort/utility/iter_move.h>
#include <cxx14/cxx14.hpp>

template<typename Iterator>
class no_post_iterator
{
    public:

        using iterator_category = cppsort::detail::iterator_category_t<Iterator>;
        using iterator_type     = Iterator;
        using value_type        = cppsort::detail::value_type_t<Iterator>;
        using difference_type   = cppsort::detail::difference_type_t<Iterator>;
        using pointer           = cppsort::detail::pointer_t<Iterator>;
        using reference         = cppsort::detail::reference_t<Iterator>;

        no_post_iterator() = default;

        explicit no_post_iterator(Iterator it):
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
            -> no_post_iterator&
        {
            ++_it;
            return *this;
        }

        auto operator--()
            -> no_post_iterator&
        {
            --_it;
            return *this;
        }

        auto operator+=(difference_type increment)
            -> no_post_iterator&
        {
            _it += increment;
            return *this;
        }

        auto operator-=(difference_type increment)
            -> no_post_iterator&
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
        friend auto operator==(const no_post_iterator& lhs, const no_post_iterator& rhs)
            -> bool
        {
            return lhs.base() == rhs.base();
        }

        CPPSORT_ATTRIBUTE_NODISCARD
        friend auto operator!=(const no_post_iterator& lhs, const no_post_iterator& rhs)
            -> bool
        {
            return lhs.base() != rhs.base();
        }

        CPPSORT_ATTRIBUTE_NODISCARD
        friend auto operator<(const no_post_iterator& lhs, const no_post_iterator& rhs)
            -> bool
        {
            return lhs.base() < rhs.base();
        }

        CPPSORT_ATTRIBUTE_NODISCARD
        friend auto operator<=(const no_post_iterator& lhs, const no_post_iterator& rhs)
            -> bool
        {
            return lhs.base() <= rhs.base();
        }

        CPPSORT_ATTRIBUTE_NODISCARD
        friend auto operator>(const no_post_iterator& lhs, const no_post_iterator& rhs)
            -> bool
        {
            return lhs.base() > rhs.base();
        }

        CPPSORT_ATTRIBUTE_NODISCARD
        friend auto operator>=(const no_post_iterator& lhs, const no_post_iterator& rhs)
            -> bool
        {
            return lhs.base() >= rhs.base();
        }

        CPPSORT_ATTRIBUTE_NODISCARD
        friend auto operator+(no_post_iterator it, difference_type size)
            -> no_post_iterator
        {
            it += size;
            return it;
        }

        CPPSORT_ATTRIBUTE_NODISCARD
        friend auto operator+(difference_type size, no_post_iterator it)
            -> no_post_iterator
        {
            it += size;
            return it;
        }

        CPPSORT_ATTRIBUTE_NODISCARD
        friend auto operator-(no_post_iterator it, difference_type size)
            -> no_post_iterator
        {
            it -= size;
            return it;
        }

        CPPSORT_ATTRIBUTE_NODISCARD
        friend auto operator-(const no_post_iterator& lhs, const no_post_iterator& rhs)
            -> difference_type
        {
            return lhs.base() - rhs.base();
        }

        friend auto iter_swap(no_post_iterator lhs, no_post_iterator rhs)
            -> void
        {
            using cppsort::utility::iter_swap;
            iter_swap(lhs.base(), rhs.base());
        }

    private:

        Iterator _it;
};

template<typename Iterator>
auto make_no_post_iterator(Iterator it)
    -> no_post_iterator<Iterator>
{
    return no_post_iterator<Iterator>(static_cast<typename std::remove_reference<decltype((it))>::type&&>(it));
}

#endif
