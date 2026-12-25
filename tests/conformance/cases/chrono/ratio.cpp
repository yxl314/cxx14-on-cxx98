#include "conformance_shim.hpp"
int main() {
    std::cout << cf::ratio<2, 4>::num << "/" << cf::ratio<2, 4>::den << "\n";
    return 0;
}
