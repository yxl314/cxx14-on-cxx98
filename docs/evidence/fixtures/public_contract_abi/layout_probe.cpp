// Public type ABI/layout probe for the P102 contract verification.
//
// This TU intentionally uses only stable public/known types (plus the internal
// aligned_buffer that the task calls out).  The same source is compiled twice:
//   * against the pre-P102 headers (eeacab3^) -> known ABI values;
//   * against the current tree -> must match byte-for-byte.
// It is also compiled under C++98/11/14/17 with g++ and clang++ to show that
// the contract headers do not change layout in any supported language mode.
#include <cxx14/cxx14.hpp>

#include <cstdio>

#if __cplusplus >= 201103L
# define ABI_ALIGNOF(T) alignof(T)
#else
# define ABI_ALIGNOF(T) __alignof__(T)
#endif

struct OverAligned
{
    long double value;
} __attribute__((aligned(64)));

template <typename T>
static void dump(const char *name)
{
    std::printf("%s|%lu|%lu\n", name,
                (unsigned long)sizeof(T), (unsigned long)ABI_ALIGNOF(T));
}

int main()
{
    dump< cxx14::shared_ptr<int> >("shared_ptr<int>");
    dump< cxx14::weak_ptr<int> >("weak_ptr<int>");
    dump< cxx14::unique_ptr<int> >("unique_ptr<int>");
    dump< cxx14::unique_ptr<int[]> >("unique_ptr<int[]>");
    dump< cxx14::unordered_map<int, int> >("unordered_map<int,int>");
    dump< cxx14::list<int> >("list<int>");
    dump< cxx14::forward_list<int> >("forward_list<int>");
    dump< cxx14::vector<int> >("vector<int>");
    dump< cxx14::detail::aligned_buffer<int> >("detail::aligned_buffer<int>");
    dump< cxx14::detail::aligned_buffer<double> >("detail::aligned_buffer<double>");
    dump< cxx14::detail::aligned_buffer<OverAligned> >(
        "detail::aligned_buffer<OverAligned>");
    dump< cxx14::move_detail::aligned_buffer<int> >(
        "move_detail::aligned_buffer<int>");
    dump< cxx14::move_detail::aligned_buffer<double> >(
        "move_detail::aligned_buffer<double>");
    dump< cxx14::atomic<int> >("atomic<int>");
    dump< cxx14::atomic_flag >("atomic_flag");
    dump< cxx14::tuple<int, long> >("tuple<int,long>");
    dump< cxx14::function<void()> >("function<void()>");
    dump< cxx14::chrono::duration<long, cxx14::ratio<1> > >(
        "chrono::duration<long,ratio<1>>");
    return 0;
}
