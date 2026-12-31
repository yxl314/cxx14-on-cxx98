#!/usr/bin/env python3
"""测试包含粒度守卫：测试只允许包含伞头、顶层基础公开头或模块聚合头。

规则（包名/伞头/顶层公开头来自项目档案）：
  * 允许 <pkg>/<pkg>.hpp（伞头）、<pkg>/<top_allowed_files 项>（顶层基础公开头）、
    <pkg>/<模块>/<模块>.hpp（模块聚合头）；
  * 禁止模块细头与 <...detail/...>；
  * 禁止测试源码位于 detail/ 目录。
范围：tests/**/*.{cpp,hpp,in}。

用法：python3 gates/header_invocation/check_test_includes.py --repo .
退出码：0 = 合规；1 = 有违规。
"""

import argparse
import os
import shutil
import sys
import tempfile

_HERE = os.path.dirname(os.path.abspath(__file__))
sys.path[:0] = [_HERE, os.path.join(_HERE, "..", "common")]
from gate import profile
from gate.console import configure_stdio
from gate.layout import default_repo
from gate.selftest import SelfChecks
from gate.source import iter_files, parse_includes

PROF = profile.load()


def allowed_headers(include_root, pkg):
    """伞头 + 顶层基础公开头 + 磁盘上真实存在的模块聚合头（<pkg>/<m>/<m>.hpp）。"""
    allowed = {PROF.umbrella or "%s/%s.hpp" % (pkg, pkg)}
    allowed |= {"%s/%s" % (pkg, name) for name in PROF.top_allowed_files}
    mod_root = os.path.join(include_root, pkg)
    if os.path.isdir(mod_root):
        for name in os.listdir(mod_root):
            aggregate = os.path.join(mod_root, name, name + ".hpp")
            if os.path.isfile(aggregate):
                allowed.add("%s/%s/%s.hpp" % (pkg, name, name))
    return allowed


def scan(root, include_root, tests_root):
    """返回 (违规 [(rel, lineno, 说明)], 检查条数)。"""
    pkg = PROF.package
    allowed = allowed_headers(include_root, pkg)
    bad, total = [], 0
    for path in iter_files(tests_root, (".cpp", ".hpp", ".in")):
        rel = os.path.relpath(path, root).replace(os.sep, "/")
        if "/detail/" in "/" + rel:
            bad.append((rel, 0, "<测试位于 detail/ 目录>"))
            continue
        with open(path, encoding="utf-8", errors="replace") as fp:
            for lineno, header, quote in parse_includes(fp.read()):
                if not header.startswith(pkg + "/"):
                    continue
                total += 1
                if header not in allowed:
                    bad.append((rel, lineno, header))
    return bad, total, allowed


def selftest():
    """合成树自证：聚合头 include 放行；细头 include / 续行绕过必须 FAIL。"""
    from gate.source import write_text
    tmp = tempfile.mkdtemp(prefix="test-includes-selftest-")
    checks = SelfChecks()
    try:
        pkg = PROF.package
        mod = "demo"
        inc = os.path.join(tmp, "include", pkg)
        write_text(os.path.join(inc, mod, mod + ".hpp"), "#ifndef _DEMO\n#endif\n")
        write_text(os.path.join(inc, mod, "extra.hpp"), "#ifndef _EXTRA\n#endif\n")
        tests = os.path.join(tmp, "tests")
        write_text(os.path.join(tests, "ok_test.cpp"),
                   "#include <%s/%s/%s.hpp>\n" % (pkg, mod, mod))
        write_text(os.path.join(tests, "bad_plain_test.cpp"),
                   "#include <%s/%s/extra.hpp>\n" % (pkg, mod))
        write_text(os.path.join(tests, "bad_cont_test.cpp"),
                   "#include \\\n<%s/%s/extra.hpp>\n" % (pkg, mod))
        write_text(os.path.join(tests, "bad_macro_test.cpp"),
                   "#define BAD_HDR <%s/%s/extra.hpp>\n#include BAD_HDR\n"
                   % (pkg, mod))
        write_text(os.path.join(tests, "bad_quoted_test.cpp"),
                   '#include "%s/%s/extra.hpp"\n' % (pkg, mod))
        bad, total, _allowed = scan(tmp, os.path.join(tmp, "include"), tests)
        files = [r for r, _l, _h in bad]
        checks.expect("合规聚合头 include 放行（total=%d）" % total,
                       not any("ok_test" in r for r in files))
        checks.expect("细头 include 检出", any("bad_plain_test" in r for r in files))
        checks.expect("续行 include 细头检出",
                       any("bad_cont_test" in r for r in files))
        checks.expect("一级宏间接 include 细头检出",
                       any("bad_macro_test" in r for r in files))
        checks.expect("quoted include 细头检出",
                       any("bad_quoted_test" in r for r in files))
    finally:
        shutil.rmtree(tmp, ignore_errors=True)
    return checks.report("正例 + 反例 + 续行回归")


def main():
    configure_stdio()
    ap = argparse.ArgumentParser(description="测试包含粒度守卫")
    ap.add_argument("--repo", default=None,
                    help="仓库根（默认：本工具上一级）")
    ap.add_argument("--selftest", action="store_true",
                    help="运行合成树正例/反例自检")
    args = ap.parse_args()
    if args.selftest:
        return selftest()
    root = os.path.abspath(args.repo or default_repo())
    inc_root = os.path.join(root, "include")
    tests_root = os.path.join(root, "tests")
    if not os.path.isdir(os.path.join(inc_root, PROF.package)):
        print("check_test_includes: ERROR: 找不到头文件根目录：%s"
              % os.path.join(inc_root, PROF.package))
        return 2
    if not os.path.isdir(tests_root):
        print("check_test_includes: ERROR: 找不到测试根目录：%s" % tests_root)
        return 2
    bad, total, allowed = scan(root, inc_root, tests_root)
    print("== 测试包含粒度守卫：检查 %d 条 %s include，允许 %d 个头"
          % (total, PROF.package, len(allowed)))
    if bad:
        for rel, lineno, hdr in bad:
            if lineno:
                print("  FAIL %s:%d: %s（只允许伞头或模块聚合头）"
                      % (rel, lineno, hdr))
            else:
                print("  FAIL %s（%s）" % (rel, hdr))
        print("小结：FAIL %d 条" % len(bad))
        return 1
    print("小结：PASS（0 条细粒度/detail include，0 个 detail 测试目录）")
    return 0


if __name__ == "__main__":
    sys.exit(main())
