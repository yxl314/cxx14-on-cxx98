#include <algorithm>
#include <cassert>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <ctime>
#include <fstream>
#include <iostream>
#include <iterator>
#include <string>
#include <utility>
#include <vector>
#include <cpp-sort/adapters.h>
#include <cpp-sort/probes.h>
#include <cpp-sort/sorters.h>
#include "../benchmarking-tools/cpu_cycles.h"
#include "../benchmarking-tools/distributions.h"
#include "../benchmarking-tools/filesystem.h"

using namespace std::chrono_literals;

using value_t = int;
using collection_t = std::vector<value_t>;

using sort_f = void (*)(collection_t&);
std::pair<std::string, sort_f> sorts[] = {
    { "heap_sort",                      cppsort::heap_sort                                  },
    { "drop_merge_adapter(heap_sort)",  cppsort::drop_merge_adapter<cppsort::heap_sorter>{} },
    { "split_adapter(heap_sort)",       cppsort::split_adapter<cppsort::heap_sorter>{}      },
};

constexpr std::size_t size = 1'000'000;

auto max_run_time = 5s;
std::size_t max_runs_per_size = 25;


int main(int argc, char* argv[])
{
    std::string output_directory = ".";
    if (argc > 1) {
        output_directory = argv[1];
    }

    using clock_type = std::chrono::steady_clock;

    std::uint_fast32_t seed = std::time(nullptr);
    std::cout << "SEED: " << seed << '\n';

    int sort_number = 0;
    for (auto& sort: sorts) {
        auto sort_number_str = std::to_string(sort_number);
        auto output_filename =
            std::string(3 - sort_number_str.size(), '0') +
            std::move(sort_number_str) +
            '-' + safe_file_name(sort.first) + ".csv";
        std::string output_path = output_directory + '/' + output_filename;
        std::ofstream output_file(output_path);

        output_file << sort.first << ",Inv," << size << '\n';
        std::cout << sort.first << ",Inv," << size << '\n';

        distributions_prng.seed(seed);

        for (int idx = 0; idx <= 100; ++idx) {
            double factor = 0.01 * idx;
            auto distribution = dist::inv(factor);

            collection_t collection;
            distribution(std::back_inserter(collection), size);
            auto presortedness = cppsort::probe::inv(collection);

            std::vector<std::uint64_t> cycles;
            auto total_start = clock_type::now();
            auto total_end = clock_type::now();
            while (total_end - total_start < max_run_time && cycles.size() < max_runs_per_size) {
                collection_t collection;
                distribution(std::back_inserter(collection), size);
                auto do_sort = cpu_cycles<sort_f>(sort.second);
                auto nb_cycles = do_sort(collection);
                assert(std::is_sorted(std::begin(collection), std::end(collection)));
                cycles.push_back(double(nb_cycles.value()) / size + 0.5);
                total_end = clock_type::now();
            }

            output_file << presortedness << ",";
            std::cout << presortedness << ",";
            auto it = cycles.begin();
            output_file << *it;
            std::cout << *it;
            while (++it != cycles.end()) {
                output_file << "," << *it;
                std::cout << "," << *it;
            }
            output_file << '\n';
            std::cout << std::endl;
        }
        ++sort_number;
    }
}
