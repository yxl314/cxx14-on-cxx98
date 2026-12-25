#include <cxx14/error/error.hpp>

namespace {

void thread_local_abstract_category()
{
  thread_local cxx14::error_category category;
  (void)category;
}

}

int main()
{
  thread_local_abstract_category();
  return 0;
}
