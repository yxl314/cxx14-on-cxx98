#!/usr/bin/env python3
"""公开面布局守卫：检查 cxx14 头文件树是否保持两级公开面。

头文件布局：
    <cxx14/cxx14.hpp>                      伞头（唯一推荐入口）
      └─ <cxx14/<module>/<module>.hpp>     模块聚合头
         └─ 细头 / <cxx14/detail/*.hpp>    模块内部实现

检查项：
    L1 顶层布局：include/cxx14/ 根下只允许档案登记的基础公开头、模块目录与 detail/；
    L2 模块聚合头：每个模块目录下存在 <module>/<module>.hpp（模块清单来自项目档案）；
    L3 伞头只聚合顶层基础公开头与模块聚合头，且不漏掉必需入口；
    L4 细头只允许同模块聚合头或同模块细头包含，跨模块包含违规；
    L5 detail/ 实现头仅库内使用，测试/消费者不得包含（由 L6 校验）；
    L6 消费者（档案 consumer_dirs）只允许包含伞头、顶层基础公开头或模块聚合头；
    L7 所有 <cxx14/...> include 目标必须真实存在。

用法
    python3 gates/header_invocation/check_layout.py [--repo .]
    python3 gates/header_invocation/check_layout.py --selftest

退出码：0 = 全部通过；1 = 有违规。
"""


import argparse
import os
import posixpath
import shutil
import sys
import tempfile

_HERE = os.path.dirname(os.path.abspath(__file__))
sys.path[:0] = [_HERE, os.path.join(_HERE, "..", "common")]
from gate import profile
from gate.console import configure_stdio
from gate.layout import default_repo
from gate.selftest import SelfChecks
from gate.source import (parse_includes, read_text,
                         rel_posix, write_text)

_write = write_text

PROF = profile.load()

AGGREGATE = "{m}/{m}.hpp"

TOP_ALLOWED_FILES = PROF.top_allowed_files
MODULES = PROF.modules
DETAIL_DIR = PROF.detail_dir
UMBRELLA = os.path.basename(PROF.umbrella)

TOP_PUBLIC_HEADERS = {PROF.package + "/" + f for f in TOP_ALLOWED_FILES}

CONSUMER_DIRS = PROF.consumer_dirs


def _iter_headers(inc):
    """收集 inc 下全部头文件的相对路径（POSIX 风格，排序）。"""
    headers = []
    for root, _dirs, files in os.walk(inc):
        for fn in files:
            if fn.endswith((".hpp", ".h")):
                rel = os.path.relpath(os.path.join(root, fn), inc)
                headers.append(rel.replace(os.sep, "/"))
    headers.sort()
    return headers


def _resolve_library_include(rel, header, quote):
    """库内 include 目标归一化为包内相对路径（支持 quoted 相对路径）。"""
    pkg = PROF.package
    if header.startswith(pkg + "/"):
        return header
    if quote != '"':
        return None
    base = posixpath.dirname(posixpath.join(pkg, rel))
    target = posixpath.normpath(posixpath.join(
        base, header.replace("\\", "/")))
    return target if target.startswith(pkg + "/") else None


def _includes_of(inc, rel):
    """读 inc/rel，返回其中解析到 ``<pkg/...>`` 的 include 目标（保持顺序）。"""
    with open(os.path.join(inc, rel), "r", encoding="utf-8",
              errors="replace") as fh:
        out = []
        for _ln, header, quote in parse_includes(fh.read()):
            target = _resolve_library_include(rel, header, quote)
            if target:
                out.append(target)
        return out


def _check_top_layout(inc, pkg):
    """L1：include/<pkg>/ 根下只允许登记的基础公开头、模块目录与 detail/。"""
    entries = os.listdir(inc)
    top_files = sorted(f for f in entries
                       if os.path.isfile(os.path.join(inc, f)))
    top_dirs = sorted(f for f in entries
                      if os.path.isdir(os.path.join(inc, f)))
    errors = ["L1 include/%s/ 根下不允许平铺文件：%s" % (pkg, f)
              for f in top_files if f not in TOP_ALLOWED_FILES]
    allowed_dirs = set(MODULES) | {DETAIL_DIR}
    errors += ["L1 include/%s/ 根下出现未登记目录：%s/" % (pkg, d)
               for d in top_dirs if d not in allowed_dirs]
    return errors, "%d 个顶层文件 / %d 个目录" % (len(top_files), len(top_dirs))


def _check_module_aggregates(inc, pkg):
    """L2：每个模块目录下必须有 <module>/<module>.hpp。"""
    errors = []
    for module in MODULES:
        path = os.path.join(inc, AGGREGATE.format(m=module))
        if not os.path.isfile(path):
            errors.append("L2 缺少模块聚合头：%s/%s"
                          % (pkg, AGGREGATE.format(m=module)))
    return errors


def _check_umbrella(inc, pkg, headers):
    """L3：伞头只聚合模块聚合头 + 顶层公开头，且不得漏掉必需入口。

    返回 (errors, 统计串)；伞头缺失时统计串为 None。
    """
    if UMBRELLA not in headers:
        return ["L3 缺少伞头 %s/%s" % (pkg, UMBRELLA)], None
    includes = _includes_of(inc, UMBRELLA)
    allowed = (TOP_PUBLIC_HEADERS - {pkg + "/" + UMBRELLA}) | {
        pkg + "/" + AGGREGATE.format(m=m) for m in MODULES}
    errors = ["L3 伞头不允许包含（应只聚合模块聚合头）：<%s>" % header
              for header in includes if header not in allowed]
    errors += ["L3 伞头漏掉必需入口：<%s>" % header
               for header in sorted(allowed) if header not in includes]
    return errors, "%d 个聚合入口" % len(includes)


def _check_fine_headers(inc, pkg, headers):
    """L4：细头只允许同模块聚合头或同模块细头包含，跨模块包含违规。"""
    fine = {}
    for module in MODULES:
        prefix = module + "/"
        for header in headers:
            if header.startswith(prefix) and header != AGGREGATE.format(m=module):
                fine[header] = module
    fine_includers = {}
    for header in headers:
        for include in _includes_of(inc, header):
            rel = include[len(pkg) + 1:]
            if rel in fine:
                fine_includers.setdefault(rel, []).append(header)
    errors = []
    for rel, module in sorted(fine.items()):
        allowed_includers = {AGGREGATE.format(m=module)}
        allowed_includers |= {h for h in fine if h.startswith(module + "/")}
        for inc_by in fine_includers.get(rel, []):
            if inc_by not in allowed_includers:
                errors.append(
                    "L4 细头 %s 被 %s 包含（只允许同模块聚合头 %s 包含）"
                    % (rel, inc_by, AGGREGATE.format(m=module)))
    return errors, len(fine)


def _iter_consumer_texts(repo):
    """消费者目录（档案 consumer_dirs：tests/、src/ 等）下的源码文本。"""
    files = []
    for base in CONSUMER_DIRS:
        root0 = os.path.join(repo, base)
        if not os.path.isdir(root0):
            continue
        for root, _dirs, filenames in os.walk(root0):
            for fn in filenames:
                if fn.endswith((".cpp", ".cc", ".cxx", ".h", ".hpp")):
                    files.append(os.path.join(root, fn))
    return [(rel_posix(path, repo), read_text(path, default=""))
            for path in files]


def _resolve_consumer_include(rel, header, quote):
    """消费者 include 归一化为包内路径（识别相对路径指向 include/<pkg>）。"""
    pkg = PROF.package
    if header.startswith(pkg + "/"):
        return header
    if quote != '"':
        return None
    joined = posixpath.normpath(posixpath.join(
        posixpath.dirname(rel), header.replace("\\", "/")))
    prefix = "include/" + pkg + "/"
    if joined.startswith(prefix):
        return pkg + "/" + joined[len(prefix):]
    return None


def _check_consumer_includes(pkg, consumer_texts):
    """L6：消费者只允许包含伞头/模块聚合头/顶层公开头。"""
    public_ok = (TOP_PUBLIC_HEADERS
                 | {pkg + "/" + AGGREGATE.format(m=m) for m in MODULES})
    errors = []
    for rel, text in consumer_texts:
        for _ln, include, quote in parse_includes(text):
            target = _resolve_consumer_include(rel, include, quote)
            if target and target not in public_ok:
                errors.append("L6 消费者只允许包含伞头/模块聚合头：%s <- <%s>"
                              % (rel, target))
    return errors, len(consumer_texts)


def _check_missing_targets(inc, pkg, headers, consumer_texts):
    """L7：库内与消费者里的 ``<pkg/...>`` include 目标必须真实存在。"""
    errors = []
    for rel in headers:
        for include in _includes_of(inc, rel):
            target = os.path.join(inc, include[len(pkg) + 1:])
            if not os.path.isfile(target):
                errors.append("L7 %s 里 <include %s> 指向不存在的文件"
                              % (rel, include))
    for rel, text in consumer_texts:
        for _ln, include, quote in parse_includes(text):
            target = _resolve_consumer_include(rel, include, quote)
            if not target:
                continue
            if not os.path.isfile(os.path.join(inc, target[len(pkg) + 1:])):
                errors.append("L7 %s 里 <%s> 指向不存在的文件"
                              % (rel, include))
    return errors


def scan(repo):
    """返回 (违规列表, 检查统计)；规则 L1–L7 见模块 docstring。"""
    pkg = PROF.package
    inc = os.path.join(repo, "include", pkg)
    if not os.path.isdir(inc):
        return ["找不到头文件根目录：%s" % inc], {}
    headers = _iter_headers(inc)
    errors, stats = [], {}

    errors_l1, stats["L1"] = _check_top_layout(inc, pkg)
    errors += errors_l1
    errors += _check_module_aggregates(inc, pkg)
    stats["L2"] = "%d 个模块聚合头" % len(MODULES)

    errors_l3, l3_stat = _check_umbrella(inc, pkg, headers)
    errors += errors_l3
    if l3_stat is not None:
        stats["L3"] = l3_stat

    errors_l4, fine_count = _check_fine_headers(inc, pkg, headers)
    errors += errors_l4
    stats["L4"] = "%d 个细头" % fine_count
    stats["L5"] = "%d 个 detail 实现头" % len(
        [h for h in headers if h.startswith(DETAIL_DIR + "/")])

    consumer_texts = _iter_consumer_texts(repo)
    errors_l6, consumer_count = _check_consumer_includes(pkg, consumer_texts)
    errors += errors_l6
    stats["L6"] = "%d 个消费者文件" % consumer_count
    errors += _check_missing_targets(inc, pkg, headers, consumer_texts)
    stats["L7"] = "%d 个头文件" % len(headers)
    return errors, stats

def _build_valid_tree(root):
    inc = os.path.join(root, "include", PROF.package)
    lines = ["#ifndef _CXX14_HPP", "#define _CXX14_HPP"]
    for name in sorted(TOP_ALLOWED_FILES):
        if name == UMBRELLA:
            continue
        guard = "_" + name.replace(".", "_").upper() + "_"
        _write(os.path.join(inc, name),
               "#ifndef %s\n#define %s\n#endif\n" % (guard, guard))
        lines.append("#include <%s/%s>" % (PROF.package, name))
    for m in MODULES:
        _write(os.path.join(inc, m, m + ".hpp"),
               "#ifndef _%s_HPP\n#define _%s_HPP\n#endif\n" % (m.upper(), m.upper()))
        lines.append("#include <%s/%s/%s.hpp>" % (PROF.package, m, m))
    lines.append("#endif")
    _write(os.path.join(inc, UMBRELLA), "\n".join(lines) + "\n")
    return root


def selftest():
    """合成树正例/反例：合法两级公开面 PASS，非法平铺头必须 FAIL。"""
    tmp = tempfile.mkdtemp(prefix="layout-guard-selftest-")
    checks = SelfChecks()
    try:
        _build_valid_tree(tmp)
        errs, _stats = scan(tmp)
        checks.expect("合法两级公开面", errs == [])
        bad = os.path.join(tmp, "include", PROF.package, "bad_toplevel.hpp")
        _write(bad, "#ifndef _BAD_HPP\n#define _BAD_HPP\n#endif\n")
        errs, _stats = scan(tmp)
        checks.expect("顶层平铺头违规检出", any(
            "L1" in e and "bad_toplevel.hpp" in e for e in errs))
        inc = os.path.join(tmp, "include", PROF.package)
        fine_mod = MODULES[0]
        fine_rel = "%s/%s/%s_fine.hpp" % (PROF.package, fine_mod, fine_mod)
        _write(os.path.join(inc, fine_mod, fine_mod + "_fine.hpp"),
               "#ifndef _FINE_HPP\n#define _FINE_HPP\n#endif\n")
        _write(os.path.join(inc, UMBRELLA),
               open(os.path.join(inc, UMBRELLA), encoding="utf-8").read()
               + "#include \\\n<%s>\n" % fine_rel)
        errs, _stats = scan(tmp)
        checks.expect("伞头续行 include 细头违规检出", any(
            "L3" in e and "_fine.hpp" in e for e in errs))
        cons_root = os.path.join(tmp, "tests")
        _write(os.path.join(cons_root, "cont_consumer.cpp"),
               "#include \\\n<%s>\n" % fine_rel)
        _write(os.path.join(cons_root, "macro_consumer.cpp"),
               "#define CONT_HDR <%s>\n#include CONT_HDR\n" % fine_rel)
        errs, _stats = scan(tmp)
        checks.expect("消费者续行 include 细头违规检出", any(
            "L6" in e and "_fine.hpp" in e for e in errs))
        checks.expect("消费者宏间接 include 细头违规检出", any(
            "L6" in e and "_fine.hpp" in e for e in errs))
        rel_consumer = os.path.join(cons_root, "rel_consumer.cpp")
        _write(rel_consumer,
               '#include "../include/%s/%s/%s_fine.hpp"\n'
               % (PROF.package, fine_mod, fine_mod))
        errs, _stats = scan(tmp)
        checks.expect("消费者相对路径 include 细头违规检出", any(
            "L6" in e and "rel_consumer.cpp" in e for e in errs))
        other_mod = MODULES[1] if len(MODULES) > 1 else fine_mod
        if other_mod != fine_mod:
            _write(os.path.join(inc, other_mod, other_mod + ".hpp"),
                   "#ifndef _OTHER_HPP\n#define _OTHER_HPP\n"
                   '#include "../%s/%s_fine.hpp"\n#endif\n'
                   % (fine_mod, fine_mod))
            errs, _stats = scan(tmp)
            checks.expect("库内相对路径跨模块 include 细头违规检出", any(
                "L4" in e and other_mod in e for e in errs))
    finally:
        shutil.rmtree(tmp, ignore_errors=True)
    return checks.report("正例 + 反例")


def main():
    configure_stdio()
    ap = argparse.ArgumentParser(description="cxx14 头文件公开面布局守卫")
    ap.add_argument("--repo", default=None,
                    help="仓库根（默认：本工具上一级）")
    ap.add_argument("--selftest", action="store_true",
                    help="运行合成树正例/反例自检")
    args = ap.parse_args()
    if args.selftest:
        return selftest()
    repo = os.path.abspath(args.repo or default_repo())

    errors, stats = scan(repo)
    print("布局守卫：%s" % os.path.join(repo, "include", "cxx14"))
    print("")
    if errors:
        print("违规 %d 项：" % len(errors))
        for e in errors:
            print("  - " + e)
        if all(e.startswith("找不到头文件根目录") for e in errors):
            return 2
        return 1
    for k in sorted(stats):
        print("  %-3s %s" % (k, stats[k]))
    print("")
    print("布局合规：伞头 → 模块聚合头 → 细头/detail 的两级公开面保持完整。")
    return 0


if __name__ == "__main__":
    sys.exit(main())
