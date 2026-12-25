#include "unit/chrono/support_chrono_shared.hpp"

namespace cxx14_test_chrono
{

const cxx14::intmax_t *ratio_num_address()
{
  return &cxx14::ratio<1, 2>::num;
}

const cxx14::intmax_t *ratio_den_address()
{
  return &cxx14::nano::den;
}

cxx14::intmax_t ratio_num_value()
{
  return cxx14::ratio<1, 2>::num;
}

}
