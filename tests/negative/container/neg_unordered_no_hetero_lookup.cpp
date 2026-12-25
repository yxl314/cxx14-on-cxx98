#include <cxx14/container/container.hpp>

struct strict_key
{
};

int main()
{
  cxx14::unordered_map<strict_key, int, cxx14::hash<strict_key> > m;
  const char *probe = "x";
  return m.find(probe) == m.end() ? 0 : 1;
}
