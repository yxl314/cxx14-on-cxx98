// probe_extremes.cpp —— max_size 口径 / 极端 reserve/rehash 入参（B-01/B-02 证据）
// 编译：g++ -std=c++14 -O2 -I include probe_extremes.cpp -o pe -pthread
// 32 位：加 -m32（需 gcc-multilib）
#include <cstdio>
#include <cstddef>
#include <new>
#include <stdexcept>
#include <unordered_map>
#include <vector>
#include <cxx14/container/container.hpp>

template <class F>
static int cat(F f) {
  try { f(); return 0; }
  catch (const std::length_error&) { return 2; }
  catch (const std::bad_alloc&) { return 3; }
  catch (...) { return 4; }
}

int main() {
  printf("sizeof(size_t)=%zu\n", sizeof(std::size_t));
  printf("max_size: std_vec=%zu cc_vec=%zu std_umap=%zu cc_umap=%zu\n",
         std::vector<int>().max_size(), cxx14::vector<int>().max_size(),
         std::unordered_map<int, int>().max_size(),
         cxx14::unordered_map<int, int>().max_size());
  std::vector<int> sv;
  cxx14::vector<int> cv;
  printf("vector reserve(SIZE_MAX): std=%d cc=%d\n",
         cat([&] { sv.reserve((std::size_t)-1); }),
         cat([&] { cv.reserve((std::size_t)-1); }));
  std::unordered_map<int, int> sm;
  cxx14::unordered_map<int, int> cm;
  printf("umap reserve(SIZE_MAX): std=%d bc=%zu cc=%d bc=%zu\n",
         cat([&] { sm.reserve((std::size_t)-1); }), sm.bucket_count(),
         cat([&] { cm.reserve((std::size_t)-1); }), cm.bucket_count());
  std::unordered_map<int, int> sm2;
  cxx14::unordered_map<int, int> cm2;
  printf("umap rehash(SIZE_MAX): std=%d bc=%zu cc=%d bc=%zu\n",
         cat([&] { sm2.rehash((std::size_t)-1); }), sm2.bucket_count(),
         cat([&] { cm2.rehash((std::size_t)-1); }), cm2.bucket_count());
  return 0;
}
