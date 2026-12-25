#include "conformance_shim.hpp"
int main() {
    cf::priority_queue<int> q;
    q.push(3); q.push(1); q.push(2);
    std::cout << q.top() << " " << q.size() << "\n";
    return 0;
}
