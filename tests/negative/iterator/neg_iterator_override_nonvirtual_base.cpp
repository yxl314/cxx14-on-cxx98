#include <cxx14/iterator/iterator.hpp>

struct neg_iterator_override_nonvirtual : cxx14::reverse_iterator<int*>
{
  int* base() const override { return 0; }
};

int main()
{
  neg_iterator_override_nonvirtual probe;
  return probe.base() == 0 ? 0 : 1;
}
