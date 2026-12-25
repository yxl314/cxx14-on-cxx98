#include <cxx14/container/container.hpp>

class MoveOnly
{
public:
  explicit MoveOnly(int) { }
private:
  MoveOnly(const MoveOnly&);
  MoveOnly& operator=(const MoveOnly&);
};

int main()
{
  cxx14::vector<MoveOnly> v;
  MoveOnly x(1);
  v.push_back(x);
  return 0;
}
