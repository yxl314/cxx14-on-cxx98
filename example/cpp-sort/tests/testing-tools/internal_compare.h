#ifndef CPPSORT_TESTSUITE_INTERNAL_COMPARE_H_
#define CPPSORT_TESTSUITE_INTERNAL_COMPARE_H_

#include <iterator>

template<typename T>
class internal_compare
{
    private:

        T value;

    public:

        internal_compare() = default;

        internal_compare(const T& value):
            value(value)
        {}

        internal_compare(const cxx14::tag<internal_compare>& other):
            value(other.get().value)
        {}

        auto operator=(const cxx14::tag<internal_compare>& other)
            -> internal_compare&
        {
            value = other.get().value;
            return *this;
        }

        auto operator=(const T& value)
            -> internal_compare&
        {
            this->value = value;
            return *this;
        }

        auto compare_to(const internal_compare& other) const
            -> bool
        {
            return value < other.value;
        }

        friend auto operator<(const internal_compare& lhs, const internal_compare& rhs)
            -> bool
        {
            return lhs.value < rhs.value;
        }

        friend auto operator>(const internal_compare& lhs, const internal_compare& rhs)
            -> bool
        {
            return lhs.value > rhs.value;
        }

        friend auto operator-(const internal_compare& value)
            -> internal_compare
        {
            return internal_compare(-value.value);
        }
};

#endif
