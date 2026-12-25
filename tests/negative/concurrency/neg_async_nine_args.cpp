#include <cxx14/concurrency/concurrency.hpp>

int nine_args(int, int, int, int, int, int, int, int, int)
{
  return 0;
}

int main()
{
  cxx14::future<int> f =
      cxx14::async(nine_args, 0, 1, 2, 3, 4, 5, 6, 7, 8);
  return f.get();
}
