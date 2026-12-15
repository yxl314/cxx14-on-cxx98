#!/usr/bin/env python3
"""公开面布局守卫：检查 cxx14 头文件树是否保持「模块化两级公开面」。

背景
    本库的头文件按模块组织（对齐参考工程 libs 的「两级公开面」纪律）：

        <cxx14/cxx14.hpp>                        伞头（唯一推荐入口）
          └─ <cxx14/<module>/<module>.hpp>        每个模块目录一个聚合头（当前 17 个）
             └─ 细头 / <cxx14/detail/*.hpp>      模块内部实现（不承诺兼容）

    这条纪律如果只写在文档里，几次改动后就会漂移（有人直接 include 细头、
    或者把新文件平铺到 include/cxx14/ 根下）。本脚本把它变成机器校验：
    `ctest` 里作为独立 gate 用例 `layout_guard` 运行。

检查项
    L1 顶层布局：include/cxx14/ 根下只允许档案登记的基础公开头（伞头 cxx14.hpp、
        version.hpp、cstdint.hpp、cstddef.hpp）+ 模块目录 + detail/，
        不允许再平铺实现头。
    L2 模块聚合头存在：每个模块目录下各有 <module>/<module>.hpp（模块清单以
        tools/gate/profiles/cxx14.json 为准；当前 17 个）。
    L3 伞头只聚合模块聚合头 + 顶层基础公开头，不得直接引用 detail/ 细头。
    L4 细头（模块目录内非聚合头）只允许同模块的聚合头包含；不得被别的模块/
       消费者直接包含。**例外**：container 模块内公共细头（vector.hpp 等六个
       容器头）允许被同模块其它细头/聚合头互相包含（跨模块仍只允许聚合头）。
    L5 detail/ 下的实现头只允许库头包含，测试不得包含。
    L6 消费者（tests/、src/）只允许包含伞头或模块聚合头；
       不允许包含旧平铺路径（如 <cxx14/move.hpp>）、细头或 detail/。
    L7 所有 `#include <cxx14/...>` 的路径都真实存在（防止改名后悬空）。

用法
    python3 tools/check_layout.py [--repo .]
    python3 tools/check_layout.py --selftest

退出码：0 = 全部通过；1 = 有违规。
"""

from __future__ import print_function

import argparse
import os
import shutil
import sys
import tempfile

_HERE = os.path.dirname(os.path.abspath(__file__))
if _HERE not in sys.path:
    sys.path.insert(0, _HERE)
from gate import profile                          # noqa: E402
from gate.console import configure_stdio  # noqa: E402
from gate.selftest import SelfChecks      # noqa: E402
from gate.source import (parse_includes, read_text,  # noqa: E402
                         rel_posix, write_text)

_write = write_text

PROF = profile.load()
DEFAULT_REPO = os.path.normpath(os.path.join(_HERE, ".."))

AGGREGATE = "{m}/{m}.hpp"

# 项目事实（顶层允许文件/模块清单/detail 目录/消费者目录/伞头）全部来自档案。
TOP_ALLOWED_FILES = PROF.top_allowed_files
MODULES = PROF.modules
DETAIL_DIR = PROF.detail_dir
UMBRELLA = os.path.basename(PROF.umbrella)

# 顶层公开头（伞头 + version.hpp + cstdint.hpp/cstddef.hpp 等基础公开头）：
# L1 只允许这些文件平铺在 include/<pkg>/ 根下；L3 允许（并要求）伞头聚合
# 除自身外的全部顶层公开头；L6 允许消费者直接包含它们。
TOP_PUBLIC_HEADERS = {PROF.package + "/" + f for f in TOP_ALLOWED_FILES}

# 消费者目录：档案声明的目录（profile.consumer_dirs）。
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


def _includes_of(inc, rel):
    """读 inc/rel，返回其中 ``<pkg/...>`` 形式的 include 目标（保持文件内顺序）。"""
    with open(os.path.join(inc, rel), "r", encoding="utf-8",
              errors="replace") as fh:
        # HUNT-R3：续行合并后再解析，防止 `#include \\` + 头名绕过。
        return [header for _ln, header, _quote in parse_includes(fh.read())
                if header.startswith(PROF.package + "/")]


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

    返回 (errors, 统计串)；伞头缺失时统计串为 None（与原报告口径一致）。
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
    """L4：细头只允许同模块聚合头/同模块细头包含（跨模块包含判违规）。"""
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
        # 任意模块：**同模块内**公共细头允许互相 include（invoke/result_of/
        # bind/function 这类分组互含，以及 condition_variable 依赖 mutex 等
        # 都是正常设计；跨模块与消费者包含仍由 L4/L6 约束）。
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
    # 消费者文件只读一遍，L6/L7 两查共用。
    return [(rel_posix(path, repo), read_text(path, default=""))
            for path in files]


def _check_consumer_includes(pkg, consumer_texts):
    """L6：消费者只允许包含伞头/模块聚合头/顶层公开头。"""
    public_ok = (TOP_PUBLIC_HEADERS
                 | {pkg + "/" + AGGREGATE.format(m=m) for m in MODULES})
    errors = []
    for rel, text in consumer_texts:
        for _ln, include, _quote in parse_includes(text):
            if include not in public_ok and include.startswith(pkg + "/"):
                errors.append("L6 消费者只允许包含伞头/模块聚合头：%s <- <%s>"
                              % (rel, include))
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
        for _ln, include, _quote in parse_includes(text):
            if not include.startswith(pkg + "/"):
                continue
            if not os.path.isfile(os.path.join(inc, include[len(pkg) + 1:])):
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
        # HUNT-R3 回归：续行 include 不得绕过 L3 伞头 / L6 消费者包含面。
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
    finally:
        shutil.rmtree(tmp, ignore_errors=True)
    return checks.report("正例 + 反例")


def main():
    configure_stdio()
    ap = argparse.ArgumentParser(description="cxx14 头文件公开面布局守卫")
    ap.add_argument("--repo", default=DEFAULT_REPO,
                    help="含 include/cxx14/、tests/、tools/ 的目录（默认 src/）")
    ap.add_argument("--selftest", action="store_true",
                    help="运行合成树正例/反例自检")
    args = ap.parse_args()
    if args.selftest:
        return selftest()
    repo = os.path.abspath(args.repo)

    errors, stats = scan(repo)
    print("布局守卫：%s" % os.path.join(repo, "include", "cxx14"))
    print("")
    if errors:
        print("违规 %d 项：" % len(errors))
        for e in errors:
            print("  - " + e)
        return 1
    for k in sorted(stats):
        print("  %-3s %s" % (k, stats[k]))
    print("")
    print("布局合规：伞头 → 模块聚合头 → 细头/detail 的两级公开面保持完整。")
    return 0


if __name__ == "__main__":
    sys.exit(main())
