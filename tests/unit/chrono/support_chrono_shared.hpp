#ifndef CXX14_TEST_UNIT_CHRONO_SUPPORT_CHRONO_SHARED_HPP
#define CXX14_TEST_UNIT_CHRONO_SUPPORT_CHRONO_SHARED_HPP 1

#include <cxx14/chrono/chrono.hpp>

namespace cxx14_test_chrono
{

const cxx14::intmax_t intmax_max_value =
  (cxx14::intmax_t(1) << 62) + ((cxx14::intmax_t(1) << 62) - 1);

const cxx14::intmax_t intmax_half_max_value =
  (cxx14::intmax_t(1) << 62) - 1;

const cxx14::intmax_t *ratio_num_address();
const cxx14::intmax_t *ratio_den_address();
cxx14::intmax_t ratio_num_value();

const bool *system_clock_steady_address();
bool system_clock_steady_value();

const bool *steady_clock_steady_address();
bool steady_clock_steady_value();

}

#endif
