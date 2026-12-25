#include "unit/chrono/support_chrono_shared.hpp"

namespace cxx14_test_chrono
{

const bool *system_clock_steady_address()
{
  return &cxx14::chrono::system_clock::is_steady;
}

bool system_clock_steady_value()
{
  return cxx14::chrono::system_clock::is_steady;
}

const bool *steady_clock_steady_address()
{
  return &cxx14::chrono::steady_clock::is_steady;
}

bool steady_clock_steady_value()
{
  return cxx14::chrono::steady_clock::is_steady;
}

}
