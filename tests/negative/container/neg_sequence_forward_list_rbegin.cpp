#include <cxx14/container/container.hpp>

int main()
{
  cxx14::forward_list<int> fl;
  fl.push_front(1);
  (void)fl.rbegin();
  return 0;
}
