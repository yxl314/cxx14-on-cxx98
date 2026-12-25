#include <cxx14/functional/functional.hpp>

namespace
{

struct alignas(64) over_aligned_private_copy
{
  int base;

  explicit over_aligned_private_copy(int __b = 0) : base(__b) {}

  int operator()() const { return this->base; }

private:
  over_aligned_private_copy(const over_aligned_private_copy&);
  over_aligned_private_copy& operator=(const over_aligned_private_copy&);
};

}

int main()
{
  over_aligned_private_copy __f(1);
  cxx14::function<int()> __fn(__f);
  return __fn ? 1 : 0;
}
