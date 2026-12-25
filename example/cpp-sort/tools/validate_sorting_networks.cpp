#include <algorithm>
#include <array>
#include <atomic>
#include <cstddef>
#include <exception>
#include <functional>
#include <iostream>
#include <iterator>
#include <thread>
#include <type_traits>
#include <utility>
#include <vector>
#include <cpp-sort/detail/bitops.h>
#include <cpp-sort/fixed/sorting_network_sorter.h>
#include <cpp-sort/sort.h>

#define CPPSORT_LIKELY(x) __builtin_expect((x), 1)
#define CPPSORT_UNLIKELY(x) __builtin_expect((x), 0)

template<typename RandomAccessIterator, typename T, std::size_t N, typename Function>
auto for_each_gray_permutation_inner(RandomAccessIterator first, RandomAccessIterator last,
                                     std::array<T, N>& collection, Function func)
    -> bool
{
    using unsigned_t = std::make_unsigned_t<
        cppsort::detail::difference_type_t<RandomAccessIterator>
    >;
    unsigned_t counter = 0u;

    unsigned_t end = 1 << (last - first);
    for (unsigned_t nb_permutations = 0 ; nb_permutations != end ; nb_permutations += 2) {

        if (CPPSORT_UNLIKELY(not func(collection))) {
            return false;
        }
        counter ^= 1u;
        first[0u] = 1 - first[0u];

        if (CPPSORT_UNLIKELY(not func(collection))) {
            return false;
        }
        auto y = counter & -counter;
        counter ^= (y << 1);
        auto to_flip = cppsort::detail::log2(y) + 1;
        first[to_flip] = 1 - first[to_flip];
    }
    return true;
}

template<typename T, std::size_t N, typename Function>
auto for_each_gray_permutation(std::array<T, N>& collection, Function func)
    -> void
{
    using iterator = typename std::array<T, N>::iterator;
    using unsigned_t = std::make_unsigned_t<
        cppsort::detail::difference_type_t<iterator>
    >;

    unsigned_t size = collection.size();
    unsigned_t header_size = cppsort::detail::log2(std::thread::hardware_concurrency());

    if (size <= 20 || size < header_size) {
        for_each_gray_permutation_inner(collection.begin(), collection.end(),
                                        collection, std::move(func));
    } else {
        std::vector<std::thread> jobs;

        auto first = collection.begin();
        for_each_gray_permutation_inner(first, first + header_size, collection, [&](std::array<T, N> arr) {
            jobs.emplace_back(for_each_gray_permutation_inner<iterator, T, N, Function&>,
                              arr.begin() + header_size, arr.end(),
                              std::ref(arr), std::ref(func));
            return true;
        });

        for (auto& job: jobs) {
            job.join();
        }
    }
}

template<typename T, std::size_t N>
auto validate_sorting_network()
    -> void
{
    if (N < 2) return;

    std::cout << "sorting network of size " << N << ": ";

    cppsort::sorting_network_sorter<N> sorter;
    std::array<T, N> collection;
    std::fill(collection.begin(), collection.end(), 0);

    std::atomic<bool> error_occurred(false);
    bool expected = false;
    for_each_gray_permutation(collection, [&](const std::array<T, N>& arr) {
        std::array<int, N> to_sort = arr;
        sorter(to_sort);

        if (not std::is_sorted(std::begin(to_sort), std::end(to_sort))) {
            if (error_occurred.compare_exchange_strong(expected, true)) {
                std::cout << "\n  failed to sort the following input:\n  ";
                for (const auto& value: arr) {
                    std::cout << value << ' ';
                }
                std::cout << "\n  got the following output:\n  ";
                for (const auto& value: to_sort) {
                    std::cout << value << ' ';
                }
                std::cout << '\n';
            }
            return false;
        }
        return true;
    });
    std::cout << "ok\n";
}

template<typename T, std::size_t... Indices>
auto validate_sorting_networks(std::index_sequence<Indices...>)
    -> void
{
    int dummy[] = {
        (validate_sorting_network<T, Indices + 1>(), 0)...
    };
    (void) dummy;
}

int main()
{

    using indices = std::make_index_sequence<26>;

    validate_sorting_networks<int>(indices{});
}
