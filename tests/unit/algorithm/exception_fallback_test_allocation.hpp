#ifndef CXX14_TESTS_UNIT_ALGORITHM_EXCEPTION_FALLBACK_TEST_ALLOCATION_HPP
#define CXX14_TESTS_UNIT_ALGORITHM_EXCEPTION_FALLBACK_TEST_ALLOCATION_HPP 1

#include <cstddef>

namespace algorithm_test_allocation
{

bool& failure_enabled();

std::size_t& failure_min_bytes();

}

#endif
