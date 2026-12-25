#include "conformance_shim.hpp"
int main() {
    cf::map<int, int> m;
    m[2] = 20; m[1] = 10;
    cf::set<int> s; s.insert(3); s.insert(1); s.insert(3);
    std::cout << m.size() << " " << m.begin()->first << " " << m.begin()->second
              << " " << s.size() << " " << *s.begin() << "\n";
    return 0;
}
