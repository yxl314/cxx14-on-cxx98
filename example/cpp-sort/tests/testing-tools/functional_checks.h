#ifndef CPPSORT_TESTSUITE_FUNCTIONAL_CHECKS_H_
#define CPPSORT_TESTSUITE_FUNCTIONAL_CHECKS_H_

#include <stdexcept>
#include <utility>
#include <cxx14/cxx14.hpp>

struct move_check_compare
{
    public:
        move_check_compare() = default;
        move_check_compare(const move_check_compare&) = default;
        move_check_compare& operator=(const move_check_compare&) = default;

        move_check_compare(move_check_compare&& other):
            valid(other.valid)
        {
            other.valid = false;
        }

        auto operator=(move_check_compare&& other)
            -> move_check_compare&
        {
            valid = other.valid;
            other.valid = false;
            return *this;
        }

        template<typename T, typename U>
        auto operator()(T&& lhs, U&& rhs)
            -> decltype(static_cast<T&&>(lhs) < static_cast<U&&>(rhs))
        {
            if (not valid) {
                throw std::logic_error("illegal use of a moved-from comparison");
            }
            return static_cast<T&&>(lhs) < static_cast<U&&>(rhs);
        }

    private:
        bool valid = true;
};

struct move_check_projection
{
    public:
        move_check_projection() = default;
        move_check_projection(const move_check_projection&) = default;
        move_check_projection& operator=(const move_check_projection&) = default;

        move_check_projection(move_check_projection&& other):
            valid(other.valid)
        {
            other.valid = false;
        }

        auto operator=(move_check_projection&& other)
            -> move_check_projection&
        {
            valid = other.valid;
            other.valid = false;
            return *this;
        }

        template<typename T>
        auto operator()(T&& value) const
            -> T&&
        {
            if (not valid) {
                throw std::logic_error("illegal use of a moved-from projection");
            }
            return static_cast<T&&>(value);
        }

        private:
            bool valid = true;
};

#endif
