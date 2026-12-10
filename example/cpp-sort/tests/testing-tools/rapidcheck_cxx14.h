/*
 * Copyright (c) 2026
 * SPDX-License-Identifier: MIT
 *
 * Port adaptation: RapidCheck only ships Arbitrary specialisations for the host
 * std containers; the tests generate cxx14 containers.  Bridge through
 * std::vector and rebuild the cxx14 container from the generated values.
 */
#ifndef CPPSORT_TESTSUITE_RAPIDCHECK_CXX14_H_
#define CPPSORT_TESTSUITE_RAPIDCHECK_CXX14_H_

#include <vector>

#include <rapidcheck.h>

#include <cxx14/cxx14.hpp>
#include <testing-tools/cxx14_init.h>

namespace cppsort_test
{
    template<typename Container>
    rc::Gen<Container> arbitrary_container_from_vector()
    {
        return rc::gen::map(rc::gen::arbitrary<std::vector<int>>(),
                            [](const std::vector<int>& values) {
                                return Container(values.begin(), values.end());
                            });
    }
}

namespace rc
{
    template<> struct Arbitrary<cxx14::vector<int>>
    { static Gen<cxx14::vector<int>> arbitrary()
      { return cppsort_test::arbitrary_container_from_vector<cxx14::vector<int>>(); } };
    template<> struct Arbitrary<cxx14::deque<int>>
    { static Gen<cxx14::deque<int>> arbitrary()
      { return cppsort_test::arbitrary_container_from_vector<cxx14::deque<int>>(); } };
    template<> struct Arbitrary<cxx14::list<int>>
    { static Gen<cxx14::list<int>> arbitrary()
      { return cppsort_test::arbitrary_container_from_vector<cxx14::list<int>>(); } };
    template<> struct Arbitrary<cxx14::forward_list<int>>
    { static Gen<cxx14::forward_list<int>> arbitrary()
      { return cppsort_test::arbitrary_container_from_vector<cxx14::forward_list<int>>(); } };
}

#endif // CPPSORT_TESTSUITE_RAPIDCHECK_CXX14_H_
