#include "conformance_shim.hpp"
int main() {
    cf::chrono::milliseconds ms(1500);
    cf::chrono::seconds s = cf::chrono::duration_cast<cf::chrono::seconds>(ms);
    std::cout << s.count() << " " << ms.count() << "\n";
    return 0;
}
