#ifndef CPPSORT_TESTSUITE_MOVE_ONLY_H_
#define CPPSORT_TESTSUITE_MOVE_ONLY_H_

#include <stdexcept>
#include <unordered_set>
#include <utility>
#include <cxx14/cxx14.hpp>

inline namespace i_need_a_namespace_for_proper_adl
{
    template<typename T>
    struct move_only
    {
        static cxx14::unordered_set<move_only*> instances;


        move_only() = delete;

        move_only(const move_only&) = delete;
        move_only& operator=(const move_only&) = delete;

        move_only(const T& value):
            can_read(true),
            value(value)
        {
            instances.insert(this);
        }

        move_only(move_only&& other):
            can_read(true),
            value(static_cast<typename std::remove_reference<decltype((other.value))>::type&&>(other.value))
        {
            if (instances.find(&other) == instances.end()) {
                throw std::logic_error("read from a ghost move_only instance");
            }
            if (not cxx14::exchange(other.can_read, false)) {
                throw std::logic_error("illegal read from a moved-from value");
            }
            instances.insert(this);
        }

        ~move_only()
        {
            instances.erase(this);
        }

        auto operator=(move_only&& other)
            -> move_only&
        {
            if (instances.find(this) == instances.end()) {
                throw std::logic_error("write to a ghost move_only instance");
            }
            if (instances.find(&other) == instances.end()) {
                throw std::logic_error("read from a ghost move_only instance");
            }

            if (&other == this && can_read) {
                throw std::logic_error("illegal self-move was performed");
            }

            can_read = other.can_read;
            value = static_cast<typename std::remove_reference<decltype((other.value))>::type&&>(other.value);

            if (not cxx14::exchange(other.can_read, false) && &other != this) {
                throw std::logic_error("illegal read from a moved-from value");
            }

            return *this;
        }

        move_only(const cxx14::tag<move_only>& other):
            move_only(static_cast<move_only&&>(other.get()))
        {}

        auto operator=(const cxx14::tag<move_only>& other)
            -> move_only&
        {
            return *this = static_cast<move_only&&>(other.get());
        }

        bool can_read = false;
        T value;
    };

    template<typename T>
    cxx14::unordered_set<move_only<T>*> move_only<T>::instances;

    template<typename T>
    auto operator<(const move_only<T>& lhs, const move_only<T>& rhs)
        -> bool
    {
        return lhs.value < rhs.value;
    }

    template<typename T>
    auto swap(move_only<T>& lhs, move_only<T>& rhs)
        -> void
    {

        if (move_only<T>::instances.find(&lhs) == move_only<T>::instances.end()) {
            throw std::logic_error("write to a ghost move_only instance");
        }
        if (move_only<T>::instances.find(&rhs) == move_only<T>::instances.end()) {
            throw std::logic_error("write a ghost move_only instance");
        }

        if (not (lhs.can_read || rhs.can_read)) {
            throw std::logic_error("illegal read from a moved-from value");
        }

        using std::swap;
        swap(lhs.value, rhs.value);
    }
}

#endif
