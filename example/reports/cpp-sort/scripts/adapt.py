#!/usr/bin/env python3
"""Hand-written source adaptations for the cpp-sort cxx14 port.

These are places where a mechanical rename is not enough: the adapted code keeps
the same behaviour but has to be spelled differently because a cxx14 facility has
a different shape or because a host-only type (std::string) crosses the boundary.
Run after transform.py.
"""
import sys
import os

NORMALIZE_BLOCK = '''    // Adapt: host std::string is kept (cxx14 has no string). Its iterators carry
    // host std tags which cxx14 tag dispatch does not recognise, so normalise
    // std tag -> cxx14 tag one-way. cxx14 container iterators already carry
    // cxx14 tags and pass through unchanged.
    template<typename Tag> struct normalize_iterator_tag { using type = Tag; };
    template<> struct normalize_iterator_tag<std::random_access_iterator_tag>
    { using type = cxx14::random_access_iterator_tag; };
    template<> struct normalize_iterator_tag<std::bidirectional_iterator_tag>
    { using type = cxx14::bidirectional_iterator_tag; };
    template<> struct normalize_iterator_tag<std::forward_iterator_tag>
    { using type = cxx14::forward_iterator_tag; };
    template<> struct normalize_iterator_tag<std::input_iterator_tag>
    { using type = cxx14::input_iterator_tag; };
    template<> struct normalize_iterator_tag<std::output_iterator_tag>
    { using type = cxx14::output_iterator_tag; };

    template<typename Iterator>
    using iterator_category_t = typename normalize_iterator_tag<
        typename cxx14::iterator_traits<Iterator>::iterator_category>::type;'''

RULES = [
    # file suffix, exact old text, new text
    ('detail/iterator_traits.h',
     "    template<typename Iterator>\n"
     "    using iterator_category_t = typename cxx14::iterator_traits<Iterator>::iterator_category;",
     NORMALIZE_BLOCK),
]


def main():
    tree = sys.argv[1]
    applied = 0
    for suffix, old, new in RULES:
        for base in ('include', 'tests'):
            root = os.path.join(tree, base)
            for dirpath, _dirs, files in os.walk(root):
                for f in files:
                    p = os.path.join(dirpath, f)
                    slash = p.replace(os.sep, '/')
                    if not slash.endswith(suffix):
                        continue
                    text = open(p, encoding='utf-8').read()
                    if old in text:
                        text = text.replace(old, new)
                        open(p, 'w', encoding='utf-8').write(text)
                        applied += 1
    print('adapt blocks applied:', applied)
    apply_extra(tree)
    write_helper(tree)



# ---- appended rules (second batch) ----
EXTRA = [
    # A-class library gap: cxx14::is_integral/is_signed/is_unsigned do not cover
    # C++11 char16_t/char32_t (see repro r_is_integral_char16.cpp). The trait
    # wrappers that exist precisely to extend the trait keep the host std base.
    ('detail/type_traits.h',
     '    struct is_integral:\n        cxx14::is_integral<T>::type',
     '    struct is_integral:\n        std::is_integral<T>::type'),
    ('detail/type_traits.h',
     '    struct is_signed:\n        cxx14::is_signed<T>::type',
     '    struct is_signed:\n        std::is_signed<T>::type'),
    ('detail/type_traits.h',
     '    struct is_unsigned:\n        cxx14::is_unsigned<T>::type',
     '    struct is_unsigned:\n        std::is_unsigned<T>::type'),
    ('testing-tools/move_only.h',
     '        // Whether the value can be read\n        bool can_read = false;',
     '        // Port adaptation: cxx14 containers own the C++98 tag/rvalue move model,\n'
     '        // so move_only additionally provides the tag entry points. Semantics are\n'
     '        // identical to the C++11 move constructor/assignment above.\n'
     '        move_only(const cxx14::tag<move_only>& other):\n'
     '            move_only(static_cast<move_only&&>(other.get()))\n'
     '        {}\n\n'
     '        auto operator=(const cxx14::tag<move_only>& other)\n'
     '            -> move_only&\n'
     '        {\n'
     '            return *this = static_cast<move_only&&>(other.get());\n'
     '        }\n\n'
     '        // Whether the value can be read\n        bool can_read = false;'),
    # test helper: span only exposes begin()/end(); cxx14::begin/end need the
    # nested iterator typedefs (A/B class gap, see repro r_begin_member_only.cpp)
    ('testing-tools/span.h',
     '        auto begin() const { return _begin; }\n        auto end() const { return _end; }',
     '        using iterator = Iterator;\n        using const_iterator = Iterator;\n\n'
     '        auto begin() const { return _begin; }\n        auto end() const { return _end; }'),
]

HELPER_H = """/*
 * Copyright (c) 2026
 * SPDX-License-Identifier: MIT
 *
 * Port adaptation: cxx14 containers are pure C++98 implementations and provide
 * no std::initializer_list constructor (C++11 language type, absent from the
 * library's C++98 surface). Tests keep their brace-init spelling through this
 * generic builder: the elements are copied from the initializer_list range into
 * the container using its iterator-pair constructor.
 */
#ifndef CPPSORT_TESTSUITE_CXX14_INIT_H_
#define CPPSORT_TESTSUITE_CXX14_INIT_H_

#include <initializer_list>

namespace cppsort_test
{
    template<typename Container>
    Container make(std::initializer_list<typename Container::value_type> init)
    {
        return Container(init.begin(), init.end());
    }

    // Same idea, but as a container *type*: used where a test lambda takes a
    // cxx14 container by value and is called with a brace list.
    template<typename Container>
    struct init: Container
    {
        using Container::Container;

        init() {}
        init(std::initializer_list<typename Container::value_type> values):
            Container(values.begin(), values.end())
        {}
    };
}

#endif // CPPSORT_TESTSUITE_CXX14_INIT_H_
"""


HELPER_RC = """/*
 * Copyright (c) 2026
 * SPDX-License-Identifier: MIT
 *
 * Port adaptation: RapidCheck only ships Arbitrary specialisations for the host
 * std containers; the tests generate cxx14 containers.  Bridge through
 * std::vector and rebuild the cxx14 container from the generated values.
 */
#ifndef CPPSORT_TESTSUITE_RAPIDCHECK_CXX14_H_
#define CPPSORT_TESTSUITE_RAPIDCHECK_CXX14_H_

#include <vector>

#include <rapidcheck.h>

#include <cxx14/cxx14.hpp>
#include <testing-tools/cxx14_init.h>

namespace cppsort_test
{
    template<typename Container>
    rc::Gen<Container> arbitrary_container_from_vector()
    {
        return rc::gen::map(rc::gen::arbitrary<std::vector<int>>(),
                            [](const std::vector<int>& values) {
                                return Container(values.begin(), values.end());
                            });
    }
}

namespace rc
{
    template<> struct Arbitrary<cxx14::vector<int>>
    { static Gen<cxx14::vector<int>> arbitrary()
      { return cppsort_test::arbitrary_container_from_vector<cxx14::vector<int>>(); } };
    template<> struct Arbitrary<cxx14::deque<int>>
    { static Gen<cxx14::deque<int>> arbitrary()
      { return cppsort_test::arbitrary_container_from_vector<cxx14::deque<int>>(); } };
    template<> struct Arbitrary<cxx14::list<int>>
    { static Gen<cxx14::list<int>> arbitrary()
      { return cppsort_test::arbitrary_container_from_vector<cxx14::list<int>>(); } };
    template<> struct Arbitrary<cxx14::forward_list<int>>
    { static Gen<cxx14::forward_list<int>> arbitrary()
      { return cppsort_test::arbitrary_container_from_vector<cxx14::forward_list<int>>(); } };
}

#endif // CPPSORT_TESTSUITE_RAPIDCHECK_CXX14_H_
"""


def write_helper(tree):
    p = os.path.join(tree, 'tests', 'testing-tools', 'cxx14_init.h')
    open(p, 'w', encoding='utf-8').write(HELPER_H)
    p2 = os.path.join(tree, 'tests', 'testing-tools', 'rapidcheck_cxx14.h')
    open(p2, 'w', encoding='utf-8').write(HELPER_RC)


def apply_extra(tree):
    n = 0
    for suffix, old, new in EXTRA:
        for base in ('include', 'tests'):
            root = os.path.join(tree, base)
            for dirpath, _dirs, files in os.walk(root):
                for f in files:
                    p = os.path.join(dirpath, f)
                    if not p.replace(os.sep, '/').endswith(suffix):
                        continue
                    t = open(p, encoding='utf-8').read()
                    if old in t:
                        open(p, 'w', encoding='utf-8').write(t.replace(old, new))
                        n += 1
    print('extra adaptations applied:', n)


if __name__ == '__main__':
    main()
