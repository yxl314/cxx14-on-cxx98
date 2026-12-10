#!/usr/bin/env python3
"""Rewrite brace-initialised cxx14 containers (no initializer_list ctor in cxx14)
into `cppsort_test::make<...>({...})` which builds them from the element range."""
import sys, os, re

CONTAINERS = ('vector|list|forward_list|deque|map|multimap|set|multiset|'
              'unordered_map|unordered_multimap|unordered_set|unordered_multiset')
# optional const, container, <balanced args>, name, =, {balanced}, ;
PAT = re.compile(r'(?P<const>const\s+)?cxx14::(?P<cont>' + CONTAINERS + r')<')
HELPER_INC = '#include <testing-tools/cxx14_init.h>'

def find_match(text, start, open_ch, close_ch):
    depth = 0
    i = start
    while i < len(text):
        c = text[i]
        if c == open_ch:
            depth += 1
        elif c == close_ch:
            depth -= 1
            if depth == 0:
                return i + 1
        i += 1
    return -1

def process(text):
    out = []
    i = 0
    n = len(text)
    changed = 0
    while True:
        m = PAT.search(text, i)
        if not m:
            out.append(text[i:])
            break
        # container template args
        tstart = m.end() - 1
        tend = find_match(text, tstart, '<', '>')
        if tend < 0:
            out.append(text[i:m.end()]); i = m.end(); continue
        # expect: name = { ... };
        j = tend
        while j < n and text[j] in ' \t':
            j += 1
        name_m = re.match(r'[A-Za-z_]\w*', text[j:])
        if not name_m:
            out.append(text[i:tend]); i = tend; continue
        name = name_m.group(0)
        k = j + len(name)
        while k < n and text[k] in ' \t':
            k += 1
        if k >= n or text[k] != '=':
            out.append(text[i:tend]); i = tend; continue
        k += 1
        while k < n and text[k] in ' \t\n':
            k += 1
        if k >= n or text[k] != '{':
            out.append(text[i:tend]); i = tend; continue
        bend = find_match(text, k, '{', '}')
        if bend < 0:
            out.append(text[i:tend]); i = tend; continue
        # require ';' after
        e = bend
        while e < n and text[e] in ' \t\n':
            e += 1
        if e >= n or text[e] != ';':
            out.append(text[i:tend]); i = tend; continue
        container = 'cxx14::' + m.group('cont') + text[tstart:tend]
        init = text[k:bend]
        const = m.group('const') or ''
        out.append(text[i:m.start()])
        out.append('{}auto {} = cppsort_test::make<{}>({});'.format(
            const, name, container, init))
        changed += 1
        i = e + 1
    return ''.join(out), changed


def main():
    tree = sys.argv[1]
    total = 0
    for dirpath, _dirs, files in os.walk(os.path.join(tree, 'tests')):
        for f in files:
            if not f.endswith(('.cpp', '.h')):
                continue
            p = os.path.join(dirpath, f)
            t = open(p, encoding='utf-8').read()
            nt, c = process(t)
            if c:
                if HELPER_INC not in nt:
                    # insert after first include line
                    lines = nt.split('\n')
                    for idx, ln in enumerate(lines):
                        if ln.startswith('#include'):
                            lines.insert(idx + 1, HELPER_INC)
                            break
                    else:
                        lines.insert(0, HELPER_INC)
                    nt = '\n'.join(lines)
                open(p, 'w', encoding='utf-8').write(nt)
                total += c
    print('initializer-list rewrites:', total)

if __name__ == '__main__':
    main()
