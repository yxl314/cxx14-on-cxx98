#include <cxx14/cxx14.hpp>
#include <string>

int main()
{
    cxx14::vector<std::string> src, dst(3);
    src.push_back("a"); src.push_back("b"); src.push_back("c");
    cxx14::move(src.begin(), src.end(), dst.begin());
}
