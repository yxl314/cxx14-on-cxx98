#include <cxx14/concurrency/concurrency.hpp>

namespace cxx14_test_concurrency_link
{

cxx14::thread::id
thread_id_from_other_tu()
{
  cxx14::thread::id captured;
  cxx14::thread t([&captured]() { captured = cxx14::this_thread::get_id(); });
  t.join();
  return captured;
}

unsigned int
hardware_concurrency_from_other_tu()
{
  return cxx14::thread::hardware_concurrency();
}

}
