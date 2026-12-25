#include <cxx14/smart_ptr/smart_ptr.hpp>

#include "unit/cxx14/support_selfsuff.hpp"

namespace cxx14_test_selfsuff
{

int smart_ptr_probe()
{
  cxx14::unique_ptr<int> owner(new int(3));
  cxx14::shared_ptr<int> shared = cxx14::make_shared<int>(2);
  return *owner == 3 && *shared == 2 ? 1 : 0;
}

}
