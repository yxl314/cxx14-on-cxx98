#include <cxx14/functional/functional.hpp>

namespace
{

struct alignas(64) over_aligned_noncallable
{
  int value;

  explicit over_aligned_noncallable(int __v = 0) : value(__v) {}
};

}

int main()
{
  over_aligned_noncallable __n(1);
  cxx14::function<int()> __fn(__n);
  return __fn ? 1 : 0;
}
