#!/usr/bin/env python3
"""Structural adaptations for the cpp-sort cxx14 port (run after transform+adapt+initlist).

Every rule here is a *consumer-side* adaptation for a cxx14 boundary that a
mechanical rename cannot express.  Each one is documented in PORTING.md.
"""
import sys
import os
import re

RULES_TEXT = []  # (suffix, old, new)


def add(suffix, old, new):
    RULES_TEXT.append((suffix, old, new))


# --- 1. cpp-sort's internal sized_range: needs nested iterator typedefs because
#        cxx14::begin/end require them (A/B gap: std::begin accepts member-only).
add('detail/sized_range.h',
    '        public:\n\n            constexpr sized_range(',
    '        public:\n\n            // Port adaptation: cxx14::begin/end require the nested iterator\n'
    '            // typedefs (std::begin accepts member-only ranges).\n'
    '            using iterator = ForwardIterator;\n'
    '            using const_iterator = ForwardIterator;\n\n'
    '            constexpr sized_range(')

# --- 2. fixed_size_list is move-only and stored in cxx14::vector: cxx14
#        containers need the tag entry points (rvalue-reference move ctor cannot
#        be consumed by the C++98 container).
add('detail/fixed_size_list.h',
    '                return *this;\n'
    '            }\n'
    '\n'
    '            ////////////////////////////////////////////////////////////\n'
    '            // Destructor',
    '                return *this;\n'
    '            }\n'
    '\n'
    '            // Port adaptation: cxx14 containers own the tag/rvalue move model;\n'
    '            // provide the tag entry points in addition to the C++11 ones.\n'
    '            fixed_size_list(const cxx14::tag<fixed_size_list>& other) noexcept:\n'
    '                fixed_size_list(static_cast<fixed_size_list&&>(other.get()))\n'
    '            {}\n'
    '\n'
    '            auto operator=(const cxx14::tag<fixed_size_list>& other) noexcept\n'
    '                -> fixed_size_list&\n'
    '            {\n'
    '                return *this = static_cast<fixed_size_list&&>(other.get());\n'
    '            }\n'
    '\n'
    '            ////////////////////////////////////////////////////////////\n'
    '            // Destructor')

# --- 3. move into cxx14::vector must use the tag entry point.
add('detail/melsort.h',
    'lists.push_back(static_cast<typename std::remove_reference<decltype((edges))>::type&&>(edges));',
    'lists.push_back(cxx14::move(edges));')

# --- 4. ska: cxx14::tuple is not variadic (8 defaulted params padded with
#        null_type), so the std-style `tuple<Args...>` partial specialization is
#        impossible.  Spell the arity out and treat null_type padding as sortable.
add('detail/ska_sort.h',
    '    template<typename... Args>\n'
    '    struct is_ska_sortable<cxx14::tuple<Args...>>:\n'
    '        conjunction<\n'
    '            is_ska_sortable<Args>...\n'
    '        >\n'
    '    {};',
    '    // Port adaptation: cxx14::tuple is not a variadic template (the pure C++98\n'
    '    // port uses 8 defaulted parameters padded with null_type), so the std-style\n'
    '    // `tuple<Args...>` partial specialization cannot be expressed.  Spell the\n'
    '    // fixed arity and treat null_type padding as trivially ska-sortable.\n'
    '    template<>\n'
    '    struct is_ska_sortable<cxx14::null_type>:\n'
    '        cxx14::true_type\n'
    '    {};\n'
    '\n'
    '    template<>\n'
    '    struct is_ska_sortable<cxx14::tuple<>>:\n'
    '        cxx14::true_type\n'
    '    {};\n'
    '\n'
    '    template<typename T0, typename T1, typename T2, typename T3,\n'
    '             typename T4, typename T5, typename T6, typename T7>\n'
    '    struct is_ska_sortable<cxx14::tuple<T0, T1, T2, T3, T4, T5, T6, T7>>:\n'
    '        conjunction<\n'
    '            is_ska_sortable<T0>, is_ska_sortable<T1>,\n'
    '            is_ska_sortable<T2>, is_ska_sortable<T3>,\n'
    '            is_ska_sortable<T4>, is_ska_sortable<T5>,\n'
    '            is_ska_sortable<T6>, is_ska_sortable<T7>\n'
    '        >\n'
    '    {};')

# --- 5. test distributions write raw values through output iterators.  The
#        cxx14 back_insert_iterator does not accept C++11 rvalues; route element
#        construction through the tag move entry point.

# --- 6. cxx14::vector::emplace_back takes const references (0~8 fixed arity
#        overloads), so it cannot forward a non-const node pool reference into
#        fixed_size_list's constructor.  Construct the list explicitly and hand
#        it over through the tag move entry point.
add('detail/melsort.h',
    'lists.emplace_back(node_pool);',
    '{ fixed_size_list<node_type> new_list(node_pool); lists.push_back(cxx14::move(new_list)); }')
add('detail/slabsort.h',
    'lists.emplace_back(node_pool, destroy_node_contents<BidirectionalIterator, node_type, &node_type::it>);',
    '{ fixed_size_list<node_type> new_list(node_pool, destroy_node_contents<BidirectionalIterator, node_type, &node_type::it>); lists.push_back(cxx14::move(new_list)); }')


# --- 7. cpp-sort render helpers in as_function: cxx14::mem_fn is not
#        SFINAE-friendly (its operator() accepts any arity and hard-errors), which
#        breaks the detection idioms in sorter_facade and mis-selects overloads.
#        Keep the mem_fn facility on host std for this file.
add('utility/as_function.h',
    'cxx14::mem_fn',
    'std::mem_fn')

# --- 8. move-only association types stored in cxx14 containers need tag entry points.
add('detail/associate_iterator.h',
    '        auto operator=(association&& other) noexcept',
    '        // Port adaptation: cxx14 containers own the tag/rvalue move model.\n'
    '        association(const cxx14::tag<association>& other):\n'
    '            it(other.get().it),\n'
    '            data(static_cast<Data&&>(other.get().data))\n'
    '        {}\n\n'
    '        auto operator=(association&& other) noexcept')
add('detail/associate_iterator.h',
    '        auto operator=(associated_value&& other)',
    '        // Port adaptation: cxx14 containers own the tag/rvalue move model.\n'
    '        associated_value(const cxx14::tag<associated_value>& other):\n'
    '            associated_value(static_cast<associated_value&&>(other.get()))\n'
    '        {}\n\n'
    '        auto operator=(associated_value&& other)')

# --- 9. spear exhaustive test: lambda parameter is a by-value cxx14 container
#        called with a brace list; use the init-list capable wrapper.
add('probes/spear.cpp',
    '[](cxx14::vector<int> vec)',
    '[](cppsort_test::init<cxx14::vector<int>> vec)')

# --- 10. RapidCheck has Arbitrary specialisations for std containers only; the
#         test arms feed cxx14 containers, so bridge through std::vector.
add('distributions/rapidcheck.cpp',
    '#include <cxx14/cxx14.hpp>',
    '#include <cxx14/cxx14.hpp>\n'
    '#include <vector>\n'
    '\n'
    'namespace cppsort_test\n'
    '{\n'
    '    template<typename Container>\n'
    '    rc::Gen<Container> arbitrary_container_from_vector()\n'
    '    {\n'
    '        return rc::gen::map(rc::gen::arbitrary<std::vector<int>>(),\n'
    '                            [](const std::vector<int>& values) {\n'
    '                                return Container(values.begin(), values.end());\n'
    '                            });\n'
    '    }\n'
    '}\n'
    '\n'
    'namespace rc\n'
    '{\n'
    '    template<> struct Arbitrary<cxx14::vector<int>>\n'
    '    { static Gen<cxx14::vector<int>> arbitrary()\n'
    '      { return cppsort_test::arbitrary_container_from_vector<cxx14::vector<int>>(); } };\n'
    '    template<> struct Arbitrary<cxx14::deque<int>>\n'
    '    { static Gen<cxx14::deque<int>> arbitrary()\n'
    '      { return cppsort_test::arbitrary_container_from_vector<cxx14::deque<int>>(); } };\n'
    '    template<> struct Arbitrary<cxx14::list<int>>\n'
    '    { static Gen<cxx14::list<int>> arbitrary()\n'
    '      { return cppsort_test::arbitrary_container_from_vector<cxx14::list<int>>(); } };\n'
    '    template<> struct Arbitrary<cxx14::forward_list<int>>\n'
    '    { static Gen<cxx14::forward_list<int>> arbitrary()\n'
    '      { return cppsort_test::arbitrary_container_from_vector<cxx14::forward_list<int>>(); } };\n'
    '}')


# --- 11. cxx14::make_unique returns a factory carrier (rvalue<unique_ptr<T>>),
#         not a unique_ptr; with `auto` the carrier type leaks.  Spell the type.
add('probes/inv.h',
    'auto iterators = cxx14::make_unique<ForwardIterator[]>(size);\n'
    '            auto buffer = cxx14::make_unique<ForwardIterator[]>(size);',
    'cxx14::unique_ptr<ForwardIterator[]> iterators(cxx14::make_unique<ForwardIterator[]>(size));\n'
    '            cxx14::unique_ptr<ForwardIterator[]> buffer(cxx14::make_unique<ForwardIterator[]>(size));')

# --- 12. internal_compare test helper: cxx14::move (3-arg) is not used anymore, but
#         cxx14 containers/iterators still need tag entry points for the element type.
add('testing-tools/internal_compare.h',
    '        auto operator=(const T& value)',
    '        // Port adaptation: cxx14 tag/rvalue move entry points.\n'
    '        internal_compare(const cxx14::tag<internal_compare>& other):\n'
    '            value(other.get().value)\n'
    '        {}\n\n'
    '        auto operator=(const cxx14::tag<internal_compare>& other)\n'
    '            -> internal_compare&\n'
    '        {\n'
    '            value = other.get().value;\n'
    '            return *this;\n'
    '        }\n\n'
    '        auto operator=(const T& value)')


# --- 13. cxx14 sorters/algorithms use the tag move model for element types, so
#         test wrapper types need tag move entry points too.
TAG_WRAP = ('        // Port adaptation: cxx14 tag/rvalue move entry points.\n'
            '        {name}(const cxx14::tag<{name}>& other):\n'
            '            {name}(static_cast<{name}&&>(other.get()))\n'
            '        {{}}\n\n'
            '        auto operator=(const cxx14::tag<{name}>& other)\n'
            '            -> {name}&\n'
            '        {{\n'
            '            return *this = static_cast<{name}&&>(other.get());\n'
            '        }}\n\n')
for nm, anchor in (
        ('generic_wrapper', '    generic_wrapper& operator=(generic_wrapper&&) = default;'),
        ('generic_stable_wrapper', '    generic_stable_wrapper& operator=(generic_stable_wrapper&&) = default;')):
    add('testing-tools/wrapper.h', anchor,
        anchor + '\n\n' + TAG_WRAP.format(name=nm))

add('sorters/every_sorter_throwing_moves.cpp',
    '        throw_on_move(throw_on_move&& other):',
    '        // Port adaptation: cxx14 tag/rvalue move entry points.\n'
    '        throw_on_move(const cxx14::tag<throw_on_move>& other):\n'
    '            throw_on_move(static_cast<throw_on_move&&>(other.get()))\n'
    '        {}\n\n'
    '        auto operator=(const cxx14::tag<throw_on_move>& other)\n'
    '            -> throw_on_move&\n'
    '        {\n'
    '            return *this = static_cast<throw_on_move&&>(other.get());\n'
    '        }\n\n'
    '        throw_on_move(throw_on_move&& other):')

add('detail/associate_iterator.h',
    '        auto operator=(associated_value&& other)',
    '        // Port adaptation: cxx14 containers own the tag/rvalue move model.\n'
    '        auto operator=(const cxx14::tag<associated_value>& other)\n'
    '            -> associated_value&\n'
    '        {\n'
    '            return *this = static_cast<associated_value&&>(other.get());\n'
    '        }\n\n'
    '        auto operator=(associated_value&& other)')

# --- 14. cxx14 list::merge takes a tag carrier for the C++11 merge(list&&) form.
add('detail/container_aware/merge_sort.h',
    'collection.merge(static_cast<typename std::remove_reference<decltype((left))>::type&&>(left),',
    'collection.merge(cxx14::move(left),')

# --- 15. RapidCheck Arbitrary bridge for cxx14 containers (shared helper).
add('probes/every_probe_common.cpp',
    '#include <cxx14/cxx14.hpp>',
    '#include <cxx14/cxx14.hpp>\n'
    '#include <testing-tools/rapidcheck_cxx14.h>')


# --- 16. cxx14 containers accept tag values, not C++11 rvalues.  Provide a
#         bridge from a C++11 rvalue reference (iter_move's result) to tag<T>.
add('detail/type_traits.h',
    'namespace cppsort\n{\nnamespace detail\n{\n',
    'namespace cppsort\n{\nnamespace detail\n{\n'
    '// Port adaptation: bridge a C++11 rvalue reference (e.g. the result of\n'
    '// iter_move) into the cxx14 tag/rvalue model used by cxx14 containers.\n'
    'template<typename T>\n'
    'auto tag_of(T&& value)\n'
    '    -> cxx14::tag<typename std::remove_reference<T>::type>\n'
    '{\n'
    '    return cxx14::tag<typename std::remove_reference<T>::type>(value);\n'
    '}\n\n'
    '////////////////////////////////////////////////////////////\n// move\n')

# --- 17. constexpr test: cxx14 comparators are not constexpr; keep the explicit
#         host std comparator in the test-local constexpr sorter implementation.
add('sorter_facade_constexpr.cpp',
    'typename Compare = cxx14::less<>',
    'typename Compare = std::less<>')

# --- 18. RapidCheck: tests using rc::prop with cxx14 containers need the
#         Arbitrary bridge.
for f in ('probes/ham.cpp', 'probes/relations.cpp'):
    add(f, '#include <cxx14/cxx14.hpp>',
        '#include <cxx14/cxx14.hpp>\n#include <testing-tools/rapidcheck_cxx14.h>')


# --- 19. cxx14 list/forward_list splice: tag/lvalue forms only.
add('detail/container_aware/mel_sort.h',
    'collection.splice(collection.begin(), static_cast<typename std::remove_reference<decltype((lists.front()))>::type&&>(lists.front()));',
    'collection.splice(collection.begin(), lists.front());')

# --- 20. constexpr test helper: cxx14 comparators are not constexpr.
add('testing-tools/algorithm.h',
    'typename Compare = cxx14::less<>',
    'typename Compare = std::less<>')

# --- 21. fixed_size_list is used with cxx14 tag values (push_back(tag_of(...)));
#         add the tag entry points and dispatch element construction on the tag
#         constructor availability.
add('detail/fixed_size_list.h',
    '            auto insert_node_(list_node_base* pos, const value_type& value)',
    '            // Port adaptation: cxx14 tag move entry points.\n'
    '            auto insert_node_(list_node_base* pos, const cxx14::tag<value_type>& tag)\n'
    '                -> node_type*\n'
    '            {\n'
    '                node_type* new_node = node_pool_->next_free_node();\n'
    '                construct_node_value_(new_node, tag,\n'
    '                    cxx14::integral_constant<bool,\n'
    '                        cxx14::move_detail::has_tag_ctor<value_type>::value>{});\n'
    '                link_node_before_(new_node, pos);\n'
    '                return new_node;\n'
    '            }\n\n'
    '            auto push_back(const cxx14::tag<value_type>& tag)\n'
    '                -> void\n'
    '            {\n'
    '                insert_node_(&sentinel_node_, tag);\n'
    '            }\n\n'
    '            auto push_front(const cxx14::tag<value_type>& tag)\n'
    '                -> void\n'
    '            {\n'
    '                insert_node_(sentinel_node_.next, tag);\n'
    '            }\n\n'
    '            static void construct_node_value_(node_type* node,\n'
    '                                              const cxx14::tag<value_type>& tag,\n'
    '                                              cxx14::true_type)\n'
    '            {\n'
    '                ::new (&node->value) value_type(tag);\n'
    '            }\n\n'
    '            static void construct_node_value_(node_type* node,\n'
    '                                              const cxx14::tag<value_type>& tag,\n'
    '                                              cxx14::false_type)\n'
    '            {\n'
    '                ::new (&node->value) value_type(tag.get());\n'
    '            }\n\n'
    '            auto insert_node_(list_node_base* pos, const value_type& value)')


# --- 22. forward_list container-aware merge: splice_after takes the list directly.
add('detail/container_aware/mel_sort.h',
    'collection.splice_after(collection.before_begin(), static_cast<typename std::remove_reference<decltype((lists.front().list))>::type&&>(lists.front().list));',
    'collection.splice_after(collection.before_begin(), lists.front().list);')

# --- 23. test_vector: cxx14 back_insert_iterator assigns through const&.
add('testing-tools/test_vector.h',
    '        auto push_back(T& value)\n        -> void',
    '        auto push_back(const T& value)\n            -> void\n        {\n            emplace_back(value);\n        }\n\n'
    '        auto push_back(T& value)\n        -> void')


# --- 24. iter_swap test helpers: custom iterators need the nested typedefs that
#         cxx14::iterator_traits requires (std::iterator_traits is not used).
ITER_TYPEDEFS = (
    '            // Port adaptation: cxx14::iterator_traits requires nested typedefs.\n'
    '            using iterator_category = cxx14::input_iterator_tag;\n'
    '            using value_type = typename cxx14::remove_reference<decltype(*base)>::type;\n'
    '            using difference_type = std::ptrdiff_t;\n'
    '            using pointer = value_type*;\n'
    '            using reference = decltype(*base);\n\n')
add('utility/iter_swap.cpp',
    '        struct iterator\n        {\n            Iterator base;\n\n',
    '        struct iterator\n        {\n            Iterator base;\n\n' + ITER_TYPEDEFS)



# --- 26. iter_swap fallback: for cxx14 class iterators the host std generic
#         swap collides with cxx14::swap via ADL; use std::swap explicitly here.
add('utility/iter_move.h',
    '            using std::swap;\n            swap(*lhs, *rhs);',
    '            cppsort::utility::swap_adl_or_std(*lhs, *rhs);')


# --- 27. test_vector: the const& push_back overload was inserted with the wrong
#         indentation; place it before the T& overload.
add('testing-tools/test_vector.h',
    '        auto push_back(T& value)\n            -> void',
    '        auto push_back(const T& value)\n            -> void\n        {\n            emplace_back(value);\n        }\n\n'
    '        auto push_back(T& value)\n            -> void')

# --- 28. swap_ranges_overlap swaps dereferenced values of heterogeneous
#         iterators; the cxx14/host generic iter_swap templates are ambiguous via
#         ADL, so perform the value swap directly.
add('detail/swap_ranges.h',
    '    template<typename ForwardIterator1, typename ForwardIterator2>\n'
    '    auto swap_ranges_overlap(ForwardIterator1 first1, ForwardIterator1 last1, ForwardIterator2 first2)\n'
    '        -> ForwardIterator2\n'
    '    {\n'
    '        while (first1 != last1) {\n'
    '            using utility::iter_swap;\n'
    '            iter_swap(first1, first2);\n'
    '\n'
    '            ++first1;\n'
    '            ++first2;\n'
    '        }\n'
    '        return first2;\n'
    '    }',
    '    // Port adaptation: for heterogeneous iterator pairs the host std and cxx14\n'
    '    // generic iter_swap templates are ambiguous under ADL (cxx14 iterators vs\n'
    '    // std::reverse_iterator); use the ADL-customisation path for homogeneous\n'
    '    // pairs and a direct value swap for heterogeneous ones.\n'
    '    template<typename It1, typename It2>\n'
    '    auto swap_ranges_overlap_swap(It1 a, It2 b, cxx14::true_type)\n'
    '        -> void\n'
    '    {\n'
    '        using utility::iter_swap;\n'
    '        iter_swap(a, b);\n'
    '    }\n'
    '\n'
    '    template<typename It1, typename It2>\n'
    '    auto swap_ranges_overlap_swap(It1 a, It2 b, cxx14::false_type)\n'
    '        -> void\n'
    '    {\n'
    '        cppsort::utility::swap_adl_or_std(*a, *b);\n'
    '    }\n'
    '\n'
    '    template<typename ForwardIterator1, typename ForwardIterator2>\n'
    '    auto swap_ranges_overlap(ForwardIterator1 first1, ForwardIterator1 last1, ForwardIterator2 first2)\n'
    '        -> ForwardIterator2\n'
    '    {\n'
    '        while (first1 != last1) {\n'
    '            swap_ranges_overlap_swap(first1, first2,\n'
    '                cxx14::is_same<ForwardIterator1, ForwardIterator2>{});\n'
    '\n'
    '            ++first1;\n'
    '            ++first2;\n'
    '        }\n'
    '        return first2;\n'
    '    }')

# --- 29. iter_swap fallback: prefer an ADL-found swap (custom element types,
#         cxx14 class iterators), fall back to host std::swap for scalars.  A
#         plain "using std::swap; swap(a, b)" is ambiguous for cxx14 class types.
add('utility/iter_move.h',
    '            // While this overload is not strictly needed, it\n'
    '            // ensures that an ADL-found swap is used when the\n'
    '            // iterator type does not have a dedicated iter_move\n'
    '            // ADL-found overload\n'
    '            using std::swap;\n'
    '            swap(*lhs, *rhs);',
    '            // Port adaptation: a plain "using std::swap; swap(a, b)" is\n'
    '            // ambiguous for cxx14 class types (cxx14::swap is found through\n'
    '            // ADL). Prefer an ADL-found swap, fall back to host std::swap.\n'
    '            cppsort::detail::swap_adl_or_std(*lhs, *rhs);')


# --- 30. helper: ADL-first swap used by the iter_swap fallback.
add('utility/iter_move.h',
    '        ////////////////////////////////////////////////////////////\n        // Generic iter_move and iter_swap\n',
    '        // Port adaptation: ADL-first swap used by the iter_swap fallback.\n'
    '        // (a plain "using std::swap; swap(a, b)" is ambiguous for cxx14\n'
    '        // class types because cxx14::swap is found through ADL)\n'
    '        template<typename T>\n'
    '        auto swap_adl_or_std_test(T& a, T& b, int)\n'
    '            -> decltype(swap(a, b))\n'
    '        {\n'
    '            return swap(a, b);\n'
    '        }\n'
    '\n'
    '        template<typename T>\n'
    '        auto swap_adl_or_std_test(T& a, T& b, ...)\n'
    '            -> void\n'
    '        {\n'
    '            std::swap(a, b);\n'
    '        }\n'
    '\n'
    '        template<typename T>\n'
    '        auto swap_adl_or_std(T& a, T& b)\n'
    '            -> void\n'
    '        {\n'
    '            swap_adl_or_std_test(a, b, 0);\n'
    '        }\n\n'
    '        ////////////////////////////////////////////////////////////\n        // Generic iter_move and iter_swap\n')


# --- 31. associate_iterator's ADL iter_swap must reach association's own swap;
#         with cxx14 iterators the inner unqualified iter_swap resolves to
#         cxx14::iter_swap (different tag semantics for proxy types), which sorts
#         wrongly.  Call association's swap directly.
add('detail/associate_iterator.h',
    '            friend auto iter_swap(associate_iterator lhs, associate_iterator rhs)\n'
    '                -> void\n'
    '            {\n'
    '                using utility::iter_swap;\n'
    '                iter_swap(lhs.base(), rhs.base());\n'
    '            }',
    '            friend auto iter_swap(associate_iterator lhs, associate_iterator rhs)\n'
    '                -> void\n'
    '            {\n'
    '                // Port adaptation: the inner call must reach association ADL swap;\n'
    '                // cxx14::iter_swap would be selected through ADL for cxx14\n'
    '                // iterators and has different (tag) semantics for proxy types.\n'
    '                using cppsort::detail::swap;\n'
    '                swap(*lhs.base(), *rhs.base());\n'
    '            }')


# --- 32. container-aware mel_sort's flist owns a forward_list plus an iterator
#         into that list.  A copy would copy nodes while `last` still points into
#         the source list (use-after-free after vector reallocation).  Provide the
#         cxx14 tag move entry points so relocations steal the nodes.
add('detail/container_aware/mel_sort.h',
    '                flist():\n                    list(),\n                    last(list.begin())\n                {}\n\n'
    '                cxx14::forward_list<Args...> list;\n'
    '                typename cxx14::forward_list<Args...>::iterator last;',
    '                flist():\n                    list(),\n                    last(list.begin())\n                {}\n\n'
    '                // Port adaptation: cxx14 containers only provide the tag move\n'
    '                // entry points; a plain copy of flist would copy the list nodes\n'
    '                // while `last` keeps pointing into the source list.\n'
    '                flist(const cxx14::tag<flist>& other):\n'
    '                    list(cxx14::move(other.get().list)),\n'
    '                    last(other.get().last)\n'
    '                {}\n\n'
    '                auto operator=(const cxx14::tag<flist>& other)\n'
    '                    -> flist&\n'
    '                {\n'
    '                    list = cxx14::move(other.get().list);\n'
    '                    last = other.get().last;\n'
    '                    return *this;\n'
    '                }\n\n'
    '                cxx14::forward_list<Args...> list;\n'
    '                typename cxx14::forward_list<Args...>::iterator last;')


# --- 33. cxx14::pair's constructor is a non-template C++98 one, so returning
#         vector::size() (size_type, unsigned) in a braced pair is flagged as a
#         narrowing conversion (std::pair's template ctor was not).  Cast it.
add('detail/longest_non_descending_subsequence.h',
    '        return { stack_tops.size(), size };',
    '        return { static_cast<difference_type_t<ForwardIterator>>(stack_tops.size()), size };')

ASSIGN_HELPER = '''namespace hasard // Blame POSIX for picking the good name
{'''

ASSIGN_FN = '''    // Port adaptation: cxx14 containers (and their back_insert_iterator) only
    // accept the tag/rvalue move spelling; C++11 prvalues would require a copy.
    // Construct the element first, then hand it over as a tag value.
    namespace detail
    {
        template<typename OutputIterator, typename U>
        auto assign_out(OutputIterator& out, U&& value)
            -> decltype(*out = static_cast<U&&>(value))
        {
            return *out = static_cast<U&&>(value);
        }

        template<typename Container, typename U>
        auto assign_out(cxx14::back_insert_iterator<Container>& out, U&& value)
            -> void
        {
            typename Container::value_type elem(static_cast<U&&>(value));
            out = cxx14::move(elem);
        }

        template<typename Container, typename U>
        auto assign_out(cxx14::front_insert_iterator<Container>& out, U&& value)
            -> void
        {
            typename Container::value_type elem(static_cast<U&&>(value));
            out = cxx14::move(elem);
        }
    }

    template<typename OutputIterator, typename U>
    auto assign_out(OutputIterator& out, U&& value)
        -> void
    {
        detail::assign_out(out, static_cast<U&&>(value));
    }
'''


def apply(tree):
    applied = 0
    for suffix, old, new in RULES_TEXT:
        for base in ('include', 'tests'):
            root = os.path.join(tree, base)
            for dirpath, _dirs, files in os.walk(root):
                for f in files:
                    p = os.path.join(dirpath, f)
                    if not p.replace(os.sep, '/').endswith(suffix):
                        continue
                    t = open(p, encoding='utf-8').read()
                    if old in t:
                        open(p, "w", encoding="utf-8").write(t.replace(old, new))
                        applied += 1
    # hybrid_adapter: the sorter-pack flattening relies on C++11 rvalue-reference
    # tuples (tuple<T&&...>, forward_as_tuple, tuple_cat); cxx14::tuple is the
    # C++98 fixed-arity model and cannot hold rvalue references -> keep this file
    # on host std tuple.
    hp = os.path.join(tree, 'include/cpp-sort/adapters/hybrid_adapter.h')
    t = open(hp, encoding='utf-8').read()
    t = t.replace('cxx14::tuple', 'std::tuple')
    t = t.replace('cxx14::forward_as_tuple', 'std::forward_as_tuple')
    t = t.replace('cxx14::tuple_cat', 'std::tuple_cat')
    t = t.replace('cxx14::get<', 'std::get<')
    open(hp, 'w', encoding='utf-8').write(t)
    applied += 1
    # push_back(iter_move(x)) -> push_back(tag_of(iter_move(x))) for every header
    rng = os.path.join(tree, 'include')
    for dirpath, _dirs, files in os.walk(rng):
        for f in files:
            if not f.endswith('.h'):
                continue
            p = os.path.join(dirpath, f)
            t = open(p, encoding='utf-8').read()
            nt = re.sub(r'\.push_back\(iter_move\((.*?)\)\);',
                        r'.push_back(cppsort::detail::tag_of(iter_move(\1)));', t)
            if nt != t:
                open(p, 'w', encoding='utf-8').write(nt)
                applied += 1
    # assign_out helper + rewrites in the two distribution helpers
    files = {}
    for suffix in ('testing-tools/random.h', 'testing-tools/distributions.h'):
        p = os.path.join(tree, 'tests', suffix)
        files[p] = open(p, encoding='utf-8').read()
    for p, t in files.items():
        def repl_inc(m):
            return 'hasard::assign_out(out, ' + m.group(1) + '); ++out;'
        t = re.sub(r'\*out\+\+\s*=\s*([^;]+);', repl_inc, t)
        def repl_plain(m):
            return 'hasard::assign_out(out, ' + m.group(1) + ');'
        t = re.sub(r'\*out\s*=\s*([^;]+);', repl_plain, t)
        files[p] = t
    # helper goes into random.h (before fill_with_shuffle)
    rp = os.path.join(tree, 'tests', 'testing-tools', 'random.h')
    t = files[rp]
    if 'assign_out(OutputIterator' not in t:
        t = t.replace(ASSIGN_HELPER, ASSIGN_HELPER + '\n' + ASSIGN_FN, 1)
    files[rp] = t
    for p, t in files.items():
        open(p, 'w', encoding='utf-8').write(t)
        applied += 1
    print('fixups applied:', applied)


if __name__ == '__main__':
    apply(sys.argv[1])
