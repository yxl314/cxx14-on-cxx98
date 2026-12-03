// P102 owner public-contract smoke TU.
//
// Exercises the three owner contracts introduced by P102:
//   container  -> cxx14::container::{allocator,new_allocator,__alloc_*,
//                                  less,__hash_base,_Hash_impl}
//   atomic     -> cxx14::atomic_contract::{atomic_ref_*, futex state type}
//   functional -> cxx14::functional_contract::{result_of,_Weak_has}
//
// It also exercises public smart-pointer/container types whose ABI is checked
// by layout_probe.cpp.  The program is compiled and run in C++98/11/14/17 with
// both g++ and clang++ by public_contract_abi_layout.py.
#include <cxx14/cxx14.hpp>

#include <cstdio>

namespace {

struct AddOne
{
    typedef int result_type;
    int operator()(int x) const { return x + 1; }
};

struct NoResult
{
};

} // namespace

int main()
{
    int failures = 0;

    // ---- container owner contract -------------------------------------
    cxx14::container::allocator<int> alloc;
    int *ap = alloc.allocate(3);
    for (int i = 0; i < 3; ++i)
        ap[i] = i + 10;
    if (ap[0] != 10 || ap[1] != 11 || ap[2] != 12)
        ++failures;
    alloc.deallocate(ap, 3);

    cxx14::container::new_allocator<int> nalloc;
    int *np = nalloc.allocate(1);
    *np = 7;
    if (*np != 7)
        ++failures;
    nalloc.deallocate(np, 1);

    typedef cxx14::container::__alloc_rebind<
        cxx14::container::allocator<int>, long>::type rebind_type;
    typedef cxx14::container::__alloc_traits<
        cxx14::container::allocator<int> > traits_type;
    typedef cxx14::container::__alloc_rebind_traits<
        cxx14::container::allocator<int>, long> rebind_traits_type;
    if (sizeof(rebind_type) == 0 || sizeof(traits_type) == 0 ||
        sizeof(rebind_traits_type) == 0)
        ++failures;

    cxx14::container::less<int> less;
    if (!less(1, 2) || less(2, 1))
        ++failures;

    typedef cxx14::container::__hash_base<
        ::std::size_t, int> hash_base_type;
    hash_base_type hb;
    (void)hb;
    const char bytes[] = "cxx14-contract";
    const ::std::size_t h1 = cxx14::container::_Hash_impl::hash(
        bytes, sizeof(bytes) - 1);
    const ::std::size_t h2 = cxx14::container::_Hash_impl::hash(
        bytes, sizeof(bytes) - 1);
    if (h1 != h2 || h1 == 0)
        ++failures;

    // ---- atomic owner contract ----------------------------------------
    int word = 0;
    cxx14::atomic_contract::atomic_ref_add(&word, 3);
    if (word != 3)
        ++failures;
    const int old = cxx14::atomic_contract::atomic_ref_exchange_add(&word, 4);
    if (old != 3 || word != 7)
        ++failures;
    if (cxx14::atomic_contract::atomic_ref_load_relaxed(&word) != 7)
        ++failures;
    int expected = 7;
    if (!cxx14::atomic_contract::atomic_ref_compare_exchange(
            &word, expected, 9))
        ++failures;
    if (word != 9)
        ++failures;
    cxx14::atomic_contract::atomic_ref_fence_acq_rel();

    typedef cxx14::atomic_contract::CXX14_ATOMIC_FUTEX_UNSIGNED<> futex_type;
    if (sizeof(futex_type) == 0 || sizeof(cxx14::atomic<int>) == 0)
        ++failures;

    // ---- functional owner contract ------------------------------------
    if (!cxx14::functional_contract::_Weak_has<AddOne>::value)
        ++failures;
    if (cxx14::functional_contract::_Weak_has<NoResult>::value)
        ++failures;
    typedef cxx14::functional_contract::result_of<AddOne(int)>::type result_type;
    result_type result = AddOne()(41);
    if (result != 42)
        ++failures;

    // ---- public types covered by the layout probe ---------------------
    cxx14::shared_ptr<int> sp(new int(42));
    cxx14::weak_ptr<int> wp(sp);
    if (!sp || sp.use_count() != 1 || *wp.lock() != 42)
        ++failures;

    cxx14::unique_ptr<int> up(new int(11));
    if (!up || *up != 11)
        ++failures;

    cxx14::unordered_map<int, int> map;
    map[1] = 10;
    map[2] = 20;
    if (map.size() != 2 || map[2] != 20)
        ++failures;

    cxx14::list<int> lst;
    lst.push_back(3);
    lst.push_back(4);
    if (lst.size() != 2 || lst.front() != 3)
        ++failures;

    cxx14::forward_list<int> flst;
    flst.push_front(5);
    flst.push_front(6);
    if (flst.empty() || flst.front() != 6)
        ++failures;

    if (failures != 0)
    {
        std::printf("CONTRACT_ABI_FAIL failures=%d\n", failures);
        return 1;
    }
    std::printf("CONTRACT_ABI_OK shared=%lu weak=%lu unique=%lu "
                "umap=%lu list=%lu flist=%lu\n",
                (unsigned long)sizeof(cxx14::shared_ptr<int>),
                (unsigned long)sizeof(cxx14::weak_ptr<int>),
                (unsigned long)sizeof(cxx14::unique_ptr<int>),
                (unsigned long)sizeof(cxx14::unordered_map<int, int>),
                (unsigned long)sizeof(cxx14::list<int>),
                (unsigned long)sizeof(cxx14::forward_list<int>));
    return 0;
}
