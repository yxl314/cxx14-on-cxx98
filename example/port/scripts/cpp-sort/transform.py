#!/usr/bin/env python3
"""cpp-sort 1.17.3 port transform: internal std -> cxx14 (semantics-preserving subset).

Applied to include/cpp-sort/**.h only (project library headers; tests remain
unmodified consumers). Adds #include <cxx14/cxx14.hpp> to each modified header.

Replaced (semantics equivalent, verified by full test-suite run):
  * type_traits: is_*/remove_*/add_*/decay/conditional/enable_if/common_type/... -> cxx14
  * iterator functions next/prev/distance/advance -> cxx14
  * std::declval -> cxx14::declval
  * std::exchange -> cxx14::exchange
  * std::addressof -> cxx14::addressof

Kept host std (documented boundaries; see reports/cpp-sort.md):
  move/forward/swap, begin/end, iterator_traits/tags, move_iterator/
  reverse_iterator (type names), less<>/greater<> sentinels, pair/tuple/get,
  unique_ptr/shared_ptr/allocator, alias templates (_t/_v).
"""
import os
import sys
import re
import glob
import collections
import json

# 用法（在 example/cpp-sort 目录下执行；把基线 include/ 树原地变换为移植版）：
#   cd example/cpp-sort && python3 ../port/scripts/cpp-sort/transform.py [include/cpp-sort]
# 说明：本脚本是 patch 的“生成过程留档”，交付物仍是
#       example/port/patches/cpp-sort/0001-internal-std-to-cxx14.patch；
#       两者从同一基线出发结果逐字节一致（见报告 §7）。
HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = sys.argv[1] if len(sys.argv) > 1 else 'include/cpp-sort'
STATS_PATH = os.path.join(HERE, '..', '..', 'logs', 'cpp-sort-replace-stats.json')

# type traits provided by cxx14 (all present; verified by probe).
# NOTE: integral_constant / true_type / false_type deliberately kept host:
# cxx14's C++98 integral_constant has no constexpr operator()/conversion, and
# cpp-sort evaluates `Trait{}()` in constant expressions (detail/raw_checkers.h,
# detail/checkers.h) -> see report "C++11 semantics boundary".
TRAITS = [
    'is_arithmetic', 'is_array', 'is_base_of', 'is_class', 'is_const',
    'is_convertible', 'is_default_constructible', 'is_destructible',
    'is_empty', 'is_enum', 'is_floating_point', 'is_function',
    'is_integral', 'is_member_function_pointer', 'is_member_object_pointer',
    'is_member_pointer', 'is_move_assignable', 'is_move_constructible',
    'is_nothrow_assignable', 'is_nothrow_constructible',
    'is_nothrow_copy_assignable', 'is_nothrow_copy_constructible',
    'is_nothrow_default_constructible', 'is_nothrow_destructible',
    'is_nothrow_move_assignable', 'is_nothrow_move_constructible',
    'is_pointer', 'is_reference', 'is_same', 'is_signed', 'is_unsigned',
    'is_void', 'is_volatile', 'is_trivially_copyable',
    'is_trivially_copy_constructible', 'is_trivially_copy_assignable',
    'is_trivially_destructible', 'is_trivially_move_assignable',
    'is_trivially_move_constructible', 'is_scalar', 'is_union',
    'is_abstract', 'is_polymorphic', 'is_copy_constructible',
    'is_copy_assignable', 'remove_reference', 'remove_cv', 'remove_const',
    'remove_volatile', 'remove_pointer', 'remove_extent',
    'remove_all_extents', 'add_pointer', 'add_const', 'add_volatile',
    'add_lvalue_reference', 'add_rvalue_reference', 'make_signed',
    'make_unsigned', 'decay', 'conditional', 'enable_if',
    'rank', 'extent', 'underlying_type', 'alignment_of', 'aligned_storage',
    'common_type',
]

REGEX_RULES = [
    ('type_traits', re.compile(r'\bstd::(' + '|'.join(TRAITS) + r')\b'),
     r'cxx14::\1'),
    ('iterator_funcs',
     re.compile(r'\bstd::(next|prev|distance|advance)\b'),
     r'cxx14::\1'),
    ('declval', re.compile(r'\bstd::declval\b'), 'cxx14::declval'),
    ('exchange', re.compile(r'\bstd::exchange\b'), 'cxx14::exchange'),
    ('addressof', re.compile(r'\bstd::addressof\b'), 'cxx14::addressof'),
]

UMBRELLA = '#include <cxx14/cxx14.hpp>'

# 定向回退（库能力边界的规避；最小复现在 reports/cpp-sort.md）：
# cxx14::is_integral 按 C++98 基线未覆盖 C++11 的 char16_t/char32_t（实测
#   std::is_integral<char16_t> == true, cxx14::is_integral<char16_t> == false），
# 而 cpp-sort 的 detail::is_integral 包装（__int128 扩展）与 is_ska_sortable
# 依赖 char16_t/char32_t 可排序判定 -> 该包装的基类保留宿主 std trait。
REVERTS = {
    'include/cpp-sort/detail/type_traits.h': [
        ('cxx14::is_integral<T>::type', 'std::is_integral<T>::type'),
        ('cxx14::is_signed<T>::type', 'std::is_signed<T>::type'),
        ('cxx14::is_unsigned<T>::type', 'std::is_unsigned<T>::type'),
    ],
}


def add_include(text):
    if UMBRELLA in text:
        return text, False
    lines = text.split('\n')
    idx = -1
    for i, line in enumerate(lines[:120]):
        if re.match(r'^#include\s+[<"]', line):
            idx = i
    if idx < 0:
        for i, line in enumerate(lines[:60]):
            if re.match(r'^#define\s+\w+', line):
                idx = i
                break
    if idx < 0:
        idx = 0
    lines.insert(idx + 1, UMBRELLA)
    return '\n'.join(lines), True


def main():
    files = sorted(glob.glob(ROOT + '/**/*.h', recursive=True))
    per_facility = collections.Counter()
    per_file = {}
    changed = []
    for path in files:
        with open(path, encoding='utf-8') as f:
            text = f.read()
        orig = text
        local = collections.Counter()
        for label, rx, repl in REGEX_RULES:
            new, n = rx.subn(repl, text)
            if n:
                text = new
                local[label] += n
                per_facility[label] += n
        for old, new in REVERTS.get(path, ()):
            n = text.count(old)
            if n:
                text = text.replace(old, new)
                local['revert_is_integral_char_types'] += n
        if text != orig:
            text, added = add_include(text)
            if added:
                local['include'] += 1
            with open(path, 'w', encoding='utf-8') as f:
                f.write(text)
            changed.append(path)
            per_file[path] = dict(local)
    print('changed files:', len(changed), '/', len(files))
    reverts = sum(1 for d in per_file.values()
                  for k, v in d.items() if k.startswith('revert'))
    print('per facility:', dict(per_facility))
    print('targeted reverts:', reverts)
    with open(STATS_PATH, 'w') as f:
        json.dump({'per_facility': dict(per_facility),
                   'per_file': per_file,
                   'changed': changed,
                   'total_files': len(files)}, f, indent=1, ensure_ascii=False)


if __name__ == '__main__':
    main()
