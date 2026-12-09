#!/usr/bin/env python3
"""把 cpp-sort 中 C++14 alias template / 变量模板拼写改写为 cxx14 的 ::type / ::value 形态。

统一移植口径：功能模块（type_traits/tuple 等）使用本库；alias template 是 C++98
无法提供的语法糖，语义等价改写为 `typename cxx14::X<...>::type` / `cxx14::X<...>::value`。
无法等价提供的（void_t / invoke_result_t / is_invocable* 属于 C++17 设施）保持宿主。
"""
import re
import sys
from pathlib import Path

TYPE_ALIASES = {
    "decay_t": "decay",
    "enable_if_t": "enable_if",
    "conditional_t": "conditional",
    "make_unsigned_t": "make_unsigned",
    "remove_cv_t": "remove_cv",
    "remove_reference_t": "remove_reference",
    "common_type_t": "common_type",
    "tuple_element_t": "tuple_element",
}
VALUE_ALIASES = {
    "is_same_v": "is_same",
    "is_base_of_v": "is_base_of",
    "is_nothrow_default_constructible_v": "is_nothrow_default_constructible",
}


def find_close(s, start):
    """start 指向 '<' 之后第一个字符；返回匹配的 '>' 下标。"""
    depth = 1
    paren = 0
    i = start
    while i < len(s):
        c = s[i]
        if c == "(":
            paren += 1
        elif c == ")":
            paren -= 1
        elif c == "<" and paren == 0:
            depth += 1
        elif c == ">" and paren == 0:
            # 跳过 -> 与 >> 里的第一个 '>'（逐个处理即可）
            depth -= 1
            if depth == 0:
                return i
        elif c == '"' or c == "'":
            q = c
            i += 1
            while i < len(s) and s[i] != q:
                if s[i] == "\\":
                    i += 1
                i += 1
        i += 1
    raise ValueError("unbalanced '<'")


def rewrite(text):
    counts = {}
    for alias, base in {**TYPE_ALIASES, **VALUE_ALIASES}.items():
        needle = "std::" + alias + "<"
        out = []
        i = 0
        n = 0
        while True:
            j = text.find(needle, i)
            if j < 0:
                out.append(text[i:])
                break
            out.append(text[i:j])
            args_start = j + len(needle)
            close = find_close(text, args_start)
            args = text[args_start:close]
            if alias in TYPE_ALIASES:
                out.append("typename cxx14::%s<%s>::type" % (base, args))
            else:
                out.append("cxx14::%s<%s>::value" % (base, args))
            n += 1
            i = close + 1
        text = "".join(out)
        if n:
            counts[alias] = n
    return text, counts


def main(root):
    root = Path(root)
    total = {}
    for p in sorted(root.rglob("*.h")):
        s = p.read_text(encoding="utf-8")
        new, counts = rewrite(s)
        if counts:
            p.write_text(new, encoding="utf-8")
            for k, v in counts.items():
                total[k] = total.get(k, 0) + v
            print("%s: %s" % (p, counts))
    print("TOTAL:", total)


if __name__ == "__main__":
    main(sys.argv[1] if len(sys.argv) > 1 else ".")
