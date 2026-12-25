#include <cstddef>
#include <cstdint>
#include <ctime>
#include <iostream>
#include <iterator>
#include <vector>
#include <cpp-sort/probes.h>
#include "../benchmarking-tools/distributions.h"

using dist_t = dist::runs;

auto mop = cppsort::probe::runs;

constexpr std::size_t size = 1'000'000;

int main()
{
    std::uint_fast32_t seed = std::time(nullptr);
    distributions_prng.seed(seed);

    std::cout << dist_t::name << ','
              << size << ','
              << mop.max_for_size(size) << ','
              << seed << std::endl;

    for (int idx = 0; idx <= 100; ++idx) {
        double factor = 0.01 * idx;
        auto distribution = dist_t(factor);

        std::vector<int> collection;
        collection.reserve(size);
        distribution(std::back_inserter(collection), size);
        auto presortedness = mop(collection);

        std::cout << idx << ',' << presortedness << std::endl;
    }
}
