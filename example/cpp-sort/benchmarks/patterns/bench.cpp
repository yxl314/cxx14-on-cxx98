#include <algorithm>
#include <cassert>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <ctime>
#include <iostream>
#include <iterator>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>
#include <cpp-sort/sorters.h>
#include "../benchmarking-tools/cpu_cycles.h"
#include "../benchmarking-tools/distributions.h"

using value_t = double;
using collection_t = std::vector<value_t>;

using distr_f = void (*)(std::back_insert_iterator<collection_t>, long long int);
using sort_f = void (*)(collection_t&);

int main()
{
    using namespace std::chrono_literals;

    using clock_type = std::conditional_t<
        std::chrono::high_resolution_clock::is_steady,
        std::chrono::high_resolution_clock,
        std::chrono::steady_clock
    >;

    std::pair<std::string, distr_f> distributions[] = {
        { "shuffled",               dist::shuffled()            },
        { "shuffled_16_values",     dist::shuffled_16_values()  },
        { "all_equal",              dist::all_equal()           },
        { "ascending",              dist::ascending()           },
        { "descending",             dist::descending()          },
        { "pipe_organ",             dist::pipe_organ()          },
        { "push_front",             dist::push_front()          },
        { "ascending_sawtooth",     dist::ascending_sawtooth()  },
        { "descending_sawtooth",    dist::descending_sawtooth() },
        { "alternating",            dist::alternating()         },
    };

    std::pair<std::string, sort_f> sorts[] = {
        { "heap_sort",  cppsort::heap_sort  },
        { "pdq_sort",   cppsort::pdq_sort   },
        { "quick_sort", cppsort::quick_sort },
        { "ska_sort",   cppsort::ska_sort   },
        { "spin_sort",   cppsort::spin_sort   },
        { "std_sort",   cppsort::std_sort   },
    };

    std::size_t sizes[] = { 1'000'000 };

    std::uint_fast32_t seed = std::time(nullptr);
    std::cerr << "SEED: " << seed << '\n';

    for (auto& distribution: distributions) {
        for (auto& sort: sorts) {
            distributions_prng.seed(seed);

            for (auto size: sizes) {
                std::vector<std::uint64_t> cycles_per_element;

                auto total_start = clock_type::now();
                auto total_end = clock_type::now();
                while (total_end - total_start < 5s) {
                    collection_t collection;
                    distribution.second(std::back_inserter(collection), size);
                    auto do_sort = cpu_cycles<sort_f>(sort.second);
                    auto nb_cycles = do_sort(collection);
                    assert(std::is_sorted(std::begin(collection), std::end(collection)));
                    cycles_per_element.push_back(double(nb_cycles.value()) / size + 0.5);
                    total_end = clock_type::now();
                }

                for (std::ostream* stream: {&std::cout, &std::cerr}) {
                    (*stream) << size << ", " << distribution.first << ", " << sort.first << ", ";
                    auto it = cycles_per_element.begin();
                    (*stream) << *it;
                    while (++it != cycles_per_element.end()) {
                        (*stream) << ", " << *it;
                    }
                    (*stream) << std::endl;
                }
            }
        }
    }
}
