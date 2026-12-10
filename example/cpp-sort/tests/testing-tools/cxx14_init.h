/*
 * Copyright (c) 2026
 * SPDX-License-Identifier: MIT
 *
 * Port adaptation: cxx14 containers are pure C++98 implementations and provide
 * no std::initializer_list constructor (C++11 language type, absent from the
 * library's C++98 surface). Tests keep their brace-init spelling through this
 * generic builder: the elements are copied from the initializer_list range into
 * the container using its iterator-pair constructor.
 */
#ifndef CPPSORT_TESTSUITE_CXX14_INIT_H_
#define CPPSORT_TESTSUITE_CXX14_INIT_H_

#include <initializer_list>

namespace cppsort_test
{
    template<typename Container>
    Container make(std::initializer_list<typename Container::value_type> init)
    {
        return Container(init.begin(), init.end());
    }

    // Same idea, but as a container *type*: used where a test lambda takes a
    // cxx14 container by value and is called with a brace list.
    template<typename Container>
    struct init: Container
    {
        using Container::Container;

        init() {}
        init(std::initializer_list<typename Container::value_type> values):
            Container(values.begin(), values.end())
        {}
    };
}

#endif // CPPSORT_TESTSUITE_CXX14_INIT_H_
