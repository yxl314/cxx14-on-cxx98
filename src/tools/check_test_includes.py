#!/usr/bin/env python3
"""测试包含粒度守卫：测试只允许包含伞头或模块聚合头（task-27 收紧）。

规则（用户要求 + task-27）：
  * 允许 `<cxx14/cxx14.hpp>`（伞头，引入整个项目）；
  * 允许 `<cxx14/<模块>/<模块>.hpp>`（模块级聚合头）；
  * **禁止** `<cxx14/<模块>/<细头>.hpp>` 与 `<cxx14/detail/...>`（更细粒度头）；
  * 禁止测试源码位于 `detail/` 目录（detail 测试一律不得存在）。

范围：src/tests/**/*.{cpp,hpp,in}（negative/gcc/msvc 等 infra 适配目录同样适用）。
已删除的历史例外：`src/tests/integration/composite/cross/` 原先整目录跳过，
允许 `repro_ext_shim_first.cpp.in` 直接 include `detail/ext_shim.hpp`；该 detail
测试已删除、例外取消（cross 目录内的公共头探针仍按同一规则检查）。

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
            # 规则 0：测试源码不得位于 detail/ 目录（detail 测试一律禁止）。
            if "/detail/" in "/" + rel:
                bad.append((rel, 0, "<测试位于 detail/ 目录>"))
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
            if lineno:
                print("  FAIL %s:%d: %s（只允许伞头或模块聚合头）" %
                      (rel, lineno, hdr))
            else:
                print("  FAIL %s（%s）" % (rel, hdr))
        print("小结：FAIL %d 条" % len(bad))
        return 1
    print("小结：PASS（0 条细粒度/detail include，0 个 detail 测试目录）")
    return 0


if __name__ == "__main__":
    sys.exit(main())
