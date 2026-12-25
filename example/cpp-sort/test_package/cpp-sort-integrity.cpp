#include <algorithm>
#include <array>
#include <cassert>
#include <iostream>
#include <cpp-sort/sorters/smooth_sorter.h>

int main()
{
    std::array<int, 5> arr = { 5, 8, 3, 2, 9 };
    cppsort::smooth_sort(arr);
    assert(std::is_sorted(arr.begin(), arr.end()));

    for (int val: arr) {
        std::cout << val << ' ';
    }
}
