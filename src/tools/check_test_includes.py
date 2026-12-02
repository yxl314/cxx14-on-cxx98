#!/usr/bin/env python3
"""测试包含粒度守卫：测试只允许包含伞头或模块聚合头。

规则（用户要求）：
  * 允许 `<cxx14/cxx14.hpp>`（伞头，引入整个项目）；
  * 允许 `<cxx14/<模块>/<模块>.hpp>`（模块级聚合头）；
  * **禁止** `<cxx14/<模块>/<细头>.hpp>` 与 `<cxx14/detail/...>`（更细粒度头），
    测试需要具体设施时通过模块聚合头传递获得。

范围：src/tests/**/*.{cpp,hpp}（negative/platform 适配目录同样适用）。
例外：src/tests/integration/composite/cross/ 是故意针对 detail/ 内部头做包含顺序/
失败门禁的对抗性编译探针（repro_ext_shim_first.cpp.in 必须先 include detail 头才能
复现 ext_shim 未配对边界），不属于普通测试，跳过该目录。
用法：python3 src/tools/check_test_includes.py --repo src
退出码：0 = 合规；1 = 有违规。
"""
from __future__ import print_function

import argparse
import os
import re
import sys

INCLUDE_RE = re.compile(r'^\s*#\s*include\s*<([^>]+)>')


def allowed_headers(include_root):
    allowed = {"cxx14/cxx14.hpp"}
    mod_root = os.path.join(include_root, "cxx14")
    if os.path.isdir(mod_root):
        for name in os.listdir(mod_root):
            aggregate = os.path.join(mod_root, name, name + ".hpp")
            if os.path.isfile(aggregate):
                allowed.add("cxx14/%s/%s.hpp" % (name, name))
    return allowed


def main():
    ap = argparse.ArgumentParser(description="测试包含粒度守卫")
    ap.add_argument("--repo", default="src", help="项目 src 目录（默认 src）")
    args = ap.parse_args()
    root = os.path.abspath(args.repo)
    include_root = os.path.join(root, "include")
    tests_root = os.path.join(root, "tests")
    allowed = allowed_headers(include_root)
    bad = []
    total = 0
    for dirpath, dirnames, filenames in os.walk(tests_root):
        dirnames.sort()
        for fn in sorted(filenames):
            if not fn.endswith((".cpp", ".hpp", ".in")):
                continue
            path = os.path.join(dirpath, fn)
            rel = os.path.relpath(path, root).replace(os.sep, "/")
            if "/integration/composite/cross/" in "/" + rel:
                continue
            for lineno, line in enumerate(open(path, encoding="utf-8",
                                               errors="replace"), 1):
                m = INCLUDE_RE.match(line)
                if not m:
                    continue
                hdr = m.group(1)
                if not hdr.startswith("cxx14/"):
                    continue
                total += 1
                if hdr not in allowed:
                    bad.append((rel, lineno, hdr))
    print("== 测试包含粒度守卫：检查 %d 条 cxx14 include，允许 %d 个头" %
          (total, len(allowed)))
    if bad:
        for rel, lineno, hdr in bad:
            print("  FAIL %s:%d: %s（只允许伞头或模块聚合头）" % (rel, lineno, hdr))
        print("小结：FAIL %d 条" % len(bad))
        return 1
    print("小结：PASS（0 条细粒度 include）")
    return 0


if __name__ == "__main__":
    sys.exit(main())
