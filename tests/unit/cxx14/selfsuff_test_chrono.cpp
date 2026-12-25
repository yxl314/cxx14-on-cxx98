#include <cxx14/chrono/chrono.hpp>

#include "unit/cxx14/support_selfsuff.hpp"

namespace cxx14_test_selfsuff
{

int chrono_probe()
{
  const cxx14::chrono::milliseconds span(1500);
  return cxx14::chrono::duration_cast<cxx14::chrono::seconds>(span).count() == 1
             ? 1 : 0;
}

}
