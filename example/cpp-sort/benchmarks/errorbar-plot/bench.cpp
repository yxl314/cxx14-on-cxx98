#include <algorithm>
#include <cassert>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <ctime>
#include <fstream>
#include <iostream>
#include <iterator>
#include <ratio>
#include <sstream>
#include <string>
#include <utility>
#include <vector>
#include <cpp-sort/metrics/running_time.h>
#include <cpp-sort/sorters.h>
#include "../benchmarking-tools/distributions.h"
#include "../benchmarking-tools/filesystem.h"
#include "../benchmarking-tools/statistics.h"

using namespace std::chrono_literals;

using value_t = int;
using collection_t = std::vector<value_t>;

using sort_f = void (*)(collection_t&);
std::pair<std::string, sort_f> sorts[] = {
    { "heap_sort",      cppsort::heap_sort      },
    { "poplar_sort",    cppsort::poplar_sort    },
    { "smooth_sort",    cppsort::smooth_sort    },
};

auto distribution = dist::shuffled{};

std::uint64_t size_min = 1u << 1;
std::uint64_t size_max = 1u << 22;

auto max_run_time = 60s;
std::size_t max_runs_per_size = 25;


int main(int argc, char** argv)
{
    std::string output_directory = ".";
    if (argc > 1) {
        output_directory = argv[1];
    }

    using clock_type = std::conditional_t<
        std::chrono::high_resolution_clock::is_steady,
        std::chrono::high_resolution_clock,
        std::chrono::steady_clock
    >;

    std::uint_fast32_t seed = std::time(nullptr);
    std::cout << "SEED: " << seed << '\n';

    for (auto& sort: sorts) {
        std::string output_filename = output_directory + '/' + safe_file_name(sort.first) + ".csv";
        std::ofstream output_file(output_filename);
        output_file << sort.first << '\n';
        std::cout << sort.first << '\n';

        distributions_prng.seed(seed);

        std::uint64_t pow_of_2 = 0;
        for (auto size = size_min ; size <= size_max ; size <<= 1) {
            std::vector<double> times;

            auto total_start = clock_type::now();
            auto total_end = clock_type::now();
            while (total_end - total_start < max_run_time && times.size() < max_runs_per_size) {
                collection_t collection;
                distribution(std::back_inserter(collection), size);
                auto do_sort = cppsort::metrics::running_time<sort_f>(sort.second);
                auto duration = do_sort(collection);
                assert(std::is_sorted(std::begin(collection), std::end(collection)));
                times.push_back(duration.value().count());
                total_end = clock_type::now();
            }

            double avg = average(times);

            std::ostringstream ss;
            ss << ++pow_of_2 << ", "
               << size << ", "
               << avg << ", "
               << standard_deviation(times, avg) << '\n';
            output_file << ss.str();
            std::cout << ss.str();

            if (times.size() < 2) break;
        }
    }
}
