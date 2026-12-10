#!/usr/bin/env python3
"""cpp-sort 1.17.3 std -> cxx14 mechanical transform.

Usage: python3 transform.py <tree> [--move-mode tag|drop|keep] [--dry-run]
<tree> is the cpp-sort source root (contains include/cpp-sort and tests).
"""
import re
import sys
import os
import json
from collections import Counter, defaultdict

# ---------------------------------------------------------------- name tables
TRAITS = """
 is_void is_integral is_floating_point is_array is_enum is_union is_class
 is_function is_pointer is_lvalue_reference is_rvalue_reference
 is_member_object_pointer is_member_function_pointer is_fundamental
 is_arithmetic is_scalar is_object is_compound is_reference is_member_pointer
 is_const is_volatile is_trivial is_standard_layout is_empty is_polymorphic
 is_abstract is_signed is_unsigned is_constructible is_default_constructible
 is_copy_constructible is_move_constructible is_assignable is_copy_assignable
 is_move_assignable is_destructible is_trivially_constructible
 is_trivially_default_constructible is_trivially_copy_constructible
 is_trivially_move_constructible is_trivially_assignable
 is_trivially_copy_assignable is_trivially_move_assignable
 is_trivially_destructible is_nothrow_constructible
 is_nothrow_default_constructible is_nothrow_copy_constructible
 is_nothrow_move_constructible is_nothrow_assignable is_nothrow_copy_assignable
 is_nothrow_move_assignable is_nothrow_destructible has_virtual_destructor
 alignment_of rank extent remove_cv remove_const remove_volatile add_cv
 add_const add_volatile remove_reference add_lvalue_reference
 add_rvalue_reference remove_pointer add_pointer make_signed make_unsigned
 remove_extent remove_all_extents decay enable_if conditional common_type
 integral_constant true_type false_type underlying_type aligned_storage
 aligned_union result_of is_trivially_copyable is_convertible
""".split()

FUNCTIONAL = """
 less greater less_equal greater_equal equal_to not_equal_to logical_and
 logical_or logical_not invoke mem_fn reference_wrapper ref cref function bind
 placeholders is_bind_expression is_placeholder bad_function_call
""".split()

ITERATOR = """
 iterator_traits input_iterator_tag output_iterator_tag forward_iterator_tag
 bidirectional_iterator_tag random_access_iterator_tag reverse_iterator
 move_iterator back_insert_iterator front_insert_iterator insert_iterator
 istream_iterator ostream_iterator istreambuf_iterator ostreambuf_iterator
 next prev distance advance begin end cbegin cend rbegin rend crbegin crend
 chrono steady_clock system_clock high_resolution_clock duration
 duration_cast milliseconds microseconds seconds nanoseconds minutes
 hours time_point time_point_cast ratio
 make_reverse_iterator make_move_iterator back_inserter front_inserter inserter
""".split()

ALGORITHM = """
 sort stable_sort partial_sort partial_sort_copy is_sorted is_sorted_until
 nth_element partition stable_partition partition_copy reverse rotate
 copy copy_backward move_backward fill fill_n find find_if find_if_not
 for_each count count_if min max minmax min_element max_element minmax_element
 swap_ranges iter_swap lexicographical_compare lower_bound upper_bound
 equal_range binary_search is_permutation is_heap is_heap_until push_heap
 pop_heap make_heap sort_heap merge inplace_merge set_union set_intersection
 set_difference set_symmetric_difference unique unique_copy remove remove_if
 remove_copy remove_copy_if replace replace_if replace_copy generate transform move_backward
 adjacent_find search search_n
""".split()

NUMERIC = "accumulate iota inner_product partial_sum adjacent_difference".split()

UTILITY = """
 pair make_pair get tuple_size tuple_element declval exchange addressof
 integer_sequence index_sequence make_integer_sequence make_index_sequence
 index_sequence_for piecewise_construct_t
""".split()

TUPLE = """
 tuple make_tuple tie get tuple_size tuple_element forward_as_tuple tuple_cat
 apply
""".split()

MEMORY = """
 unique_ptr shared_ptr weak_ptr make_unique make_shared allocator
 allocator_traits default_delete align destroy
""".split()

CONTAINER = """
 vector list forward_list deque array map multimap set multiset unordered_map
 unordered_multimap unordered_set unordered_multiset queue stack priority_queue
""".split()

CHRONO = """
 chrono steady_clock system_clock high_resolution_clock duration duration_cast
 milliseconds microseconds seconds nanoseconds minutes hours time_point
 time_point_cast ratio
""".split()

ERROR = """
 exception exception_ptr current_exception rethrow_exception make_exception_ptr
 error_code error_condition error_category system_error system_category
 generic_category nested_exception rethrow_nested throw_with_nested
""".split()

MISC = " type_index ".split()

# names that must stay host std even though similar facilities exist
KEEP_STD = set("""
 move forward size_t ptrdiff_t nullptr_t bad_alloc nothrow bad_array_new_length
 numeric_limits malloc free memcpy memcmp memmove memset
 string basic_string wstring string_view wstring_view to_string stoi
 locale use_facet ctype codecvt
 isfinite isinf isnan signbit sqrt log pow abs fabs floor ceil round trunc
 fpclassify nan
 ranges identity is_lt is_gt
 shuffle random_shuffle uniform_int_distribution uniform_real_distribution
 mt19937 random_device seed_seq
 logic_error invalid_argument length_error out_of_range overflow_error
 underflow_error range_error domain_error bad_cast bad_typeid
 initializer_list
 is_invocable is_invocable_r is_nothrow_invocable is_nothrow_invocable_r
 invoke_result underlying_type
 remove_cvref void_t is_bounded_array remove_cvref_t
 conjunction disjunction negation
 not_fn negate plus minus multiplies divides modulus bit_and bit_or bit_xor
 bit_not
 get_temporary_buffer return_temporary_buffer uninitialized_copy move_backward
 uninitialized_fill uninitialized_move uninitialized_default_construct
 clamp sample gcd lcm byte launder
 is_pod is_final is_nothrow_swappable is_swappable swap destroy
 integer_sequence index_sequence make_integer_sequence result_of mem_fn
 remove_reference decay add_rvalue_reference is_reference
 begin end cbegin cend rbegin rend crbegin crend
 chrono steady_clock system_clock high_resolution_clock duration
 duration_cast milliseconds microseconds seconds nanoseconds minutes
 hours time_point time_point_cast ratio
 is_lvalue_reference is_rvalue_reference
 make_index_sequence index_sequence_for
""".split())

# `_t` / `_v` alias rewrites: base name -> cxx14 template (must be in tables)
ALL_MAPPED = set(TRAITS + FUNCTIONAL + ITERATOR + ALGORITHM + NUMERIC + UTILITY + TUPLE + MEMORY + CONTAINER)

# containers that cxx14 lacks -> keep host std
KEEP_CONTAINERS = {"string", "basic_string", "wstring", "wstring_view",
                   "string_view", "initializer_list", "valarray", "tuple"}


def find_matching(text, start, open_ch, close_ch):
    """start points at open_ch; return index just past matching close_ch."""
    depth = 0
    i = start
    n = len(text)
    while i < n:
        c = text[i]
        if c == open_ch:
            depth += 1
        elif c == close_ch:
            depth -= 1
            if depth == 0:
                return i + 1
        elif c == '"' :
            # skip string literal
            i += 1
            while i < n and text[i] != '"':
                if text[i] == '\\':
                    i += 1
                i += 1
        elif c == "'":
            i += 1
            while i < n and text[i] != "'":
                if text[i] == '\\':
                    i += 1
                i += 1
        i += 1
    return -1


def split_top_level(text):
    """Split function-call argument text on top-level commas; return list."""
    args = []
    depth = 0
    cur = []
    i = 0
    n = len(text)
    while i < n:
        c = text[i]
        if c in '([{':
            depth += 1
        elif c in ')]}':
            depth -= 1
        if c == ',' and depth == 0:
            args.append(''.join(cur))
            cur = []
        else:
            cur.append(c)
        i += 1
    args.append(''.join(cur))
    return args


def rewrite_call(text, fname, mode):
    """Rewrite std::<fname>( ... ) occurrences.

    mode:
      'cast' -> move:  1 arg -> static_cast<...&&>(arg);  >1 args -> cxx14::fname(args)
                forward: -> static_cast<T&&>(arg) using the explicit template arg
      'drop' -> 1 arg -> arg ; >1 args -> cxx14::fname(args)
    """
    out = []
    i = 0
    n = len(text)
    pat = 'std::' + fname
    stats = Counter()
    while i < n:
        j = text.find(pat, i)
        if j < 0:
            out.append(text[i:])
            break
        k = j + len(pat)
        if k < n and (text[k].isalnum() or text[k] == '_'):
            out.append(text[i:k]); i = k; continue
        p = k
        while p < n and text[p] in ' \t\n':
            p += 1
        targ = None
        if p < n and text[p] == '<':
            pend = find_matching(text, p, '<', '>')
            if pend < 0:
                out.append(text[i:k]); i = k; continue
            targ = text[p + 1:pend - 1].strip()
            p = pend
            while p < n and text[p] in ' \t\n':
                p += 1
        if p >= n or text[p] != '(':
            out.append(text[i:k]); i = k; continue
        pend = find_matching(text, p, '(', ')')
        if pend < 0:
            out.append(text[i:k]); i = k; continue
        inner = text[p + 1:pend - 1]
        args = split_top_level(inner)
        out.append(text[i:j])
        if mode == 'cast' and fname == 'move' and len(args) == 1:
            arg = args[0].strip()
            out.append('static_cast<typename std::remove_reference<decltype(('
                       + arg + '))>::type&&>(' + arg + ')')
            stats['move_cast'] += 1
        elif mode == 'cast' and fname == 'forward' and targ is not None:
            arg = inner.strip()
            out.append('static_cast<' + targ + '&&>(' + arg + ')')
            stats['forward_cast'] += 1
        elif mode in ('cast', 'drop') and len(args) == 1:
            out.append(args[0].strip())
            stats['dropped'] += 1
        elif fname in ('move', 'move_backward'):
            # keep the std algorithm overload on host std: the cxx14 algorithm
            # requires tag assignment on element types (different contract)
            out.append('std::' + fname + '(' + inner + ')')
            stats['kept_std_multi'] += 1
        else:
            out.append('cxx14::' + fname + '(' + inner + ')')
            stats['mapped'] += 1
        i = pend
    return ''.join(out), stats


def rewrite_alias(text, allow):
    """std::X_t<...> -> typename cxx14::X<...>::type ; std::X_v<...> -> cxx14::X<...>::value"""
    stats = Counter()
    for base in sorted(allow, key=len, reverse=True):
        for form, repl in (('_t', '::type'), ('_v', '::value')):
            pat = 'std::' + base + form
            while True:
                j = text.find(pat)
                if j < 0:
                    break
                k = j + len(pat)
                # template argument list must follow
                p = k
                while p < len(text) and text[p] in ' \t\n':
                    p += 1
                if p >= len(text) or text[p] != '<':
                    # not this pattern; avoid infinite loop by recording
                    break
                pend = find_matching(text, p, '<', '>')
                if pend < 0:
                    break
                targ = text[p:pend]
                if form == '_t':
                    new = 'typename cxx14::' + base + targ + '::type'
                else:
                    new = 'cxx14::' + base + targ + '::value'
                text = text[:j] + new + text[pend:]
                stats[form] += 1
    return text, stats


def transform_text(text, move_mode):
    stats = Counter()
    # 0) strip std:: prefix on keep-std names? no-op.
    # 1) alias templates
    text, st = rewrite_alias(text, ALL_MAPPED - KEEP_STD)
    stats.update(st)
    # 2) move / forward
    if move_mode in ('tag', 'drop', 'cast'):
        text, st = rewrite_call(text, 'move', move_mode)
        stats.update(st)
        text, st = rewrite_call(text, 'forward', move_mode)
        stats.update(st)
    # 3) plain renames
    names = {}
    for tbl in (TRAITS, FUNCTIONAL, ITERATOR, ALGORITHM, NUMERIC,
                UTILITY, TUPLE, MEMORY, CONTAINER, CHRONO, ERROR, MISC):
        for nm in tbl:
            names[nm] = True
    for nm in KEEP_STD:
        names.pop(nm, None)
    # longer first to avoid prefix clashes
    for nm in sorted(names, key=len, reverse=True):
        pat = 'std::' + nm
        if nm in ('get', 'swap'):
            pass
        new, cnt = re.subn(r'(?<![\w:])' + re.escape(pat) + r'\b',
                           'cxx14::' + nm, text)
        if cnt:
            stats[nm] += cnt
            text = new
    # 4) move_backward etc. already covered by ALGORITHM
    return text, stats


ADAPT = [
    ('detail/checkers.h', 'typename sorter_traits<Sorters>::is_always_stable{}()', 'sorter_traits<Sorters>::is_always_stable::value'),
    ('detail/raw_checkers.h', 'typename Sorters::is_always_stable{}()', 'Sorters::is_always_stable::value'),
    ('utility/iter_move.h', 'return *it;', 'return static_cast<cppsort::detail::iter_move_t<Iterator>>(*it);'),
]


def apply_adaptations(text, path):
    for suffix, old, new in ADAPT:
        if path.replace(os.sep, '/').endswith(suffix):
            text = text.replace(old, new)
    return text


def process_file(path, move_mode, dry_run):
    with open(path, encoding='utf-8') as f:
        orig = f.read()
    text, stats = transform_text(orig, move_mode)
    text = apply_adaptations(text, path)
    # add umbrella include if anything changed and not already present
    changed = text != orig
    if changed and '<cxx14/cxx14.hpp>' not in text:
        # insert after the last #include in the first include block
        lines = text.split('\n')
        idx = None
        for i, ln in enumerate(lines):
            if ln.startswith('#include'):
                idx = i
        if idx is not None:
            lines.insert(idx + 1, '#include <cxx14/cxx14.hpp>')
        else:
            lines.insert(0, '#include <cxx14/cxx14.hpp>')
        text = '\n'.join(lines)
        stats['__include_added'] += 1
    if changed and not dry_run:
        with open(path, 'w', encoding='utf-8') as f:
            f.write(text)
    return stats, changed


def main():
    tree = sys.argv[1]
    move_mode = 'tag'
    dry = False
    for a in sys.argv[2:]:
        if a.startswith('--move-mode='):
            move_mode = a.split('=', 1)[1]
        elif a == '--dry-run':
            dry = True
    files = []
    for root, dirs, fs in os.walk(os.path.join(tree, 'include')):
        for f in fs:
            if f.endswith('.h'):
                files.append(os.path.join(root, f))
    for root, dirs, fs in os.walk(os.path.join(tree, 'tests')):
        for f in fs:
            if f.endswith(('.h', '.cpp')):
                files.append(os.path.join(root, f))
    total = Counter()
    nchanged = 0
    per_file = {}
    for p in files:
        st, changed = process_file(p, move_mode, dry)
        if changed:
            nchanged += 1
            per_file[os.path.relpath(p, tree)] = dict(st)
        total.update(st)
    print('files changed:', nchanged, '/', len(files))
    print('include added:', total.pop('__include_added', 0))
    print('total replacements:', sum(total.values()))
    for k, v in total.most_common(50):
        print('%6d  %s' % (v, k))
    out = os.environ.get('STATS_OUT')
    if out:
        with open(out, 'w') as f:
            json.dump({'per_file': per_file, 'total': dict(total)}, f,
                      indent=1, ensure_ascii=False)


if __name__ == '__main__':
    main()
