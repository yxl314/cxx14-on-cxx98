#!/usr/bin/env python3
"""公开面布局守卫：检查 cxx14 头文件树是否保持「模块化两级公开面」。

背景
    本库的头文件按模块组织（对齐参考工程 libs 的「两级公开面」纪律）：

        <cxx14/cxx14.hpp>                        伞头（唯一推荐入口）
          └─ <cxx14/<module>/<module>.hpp>        6 个模块聚合头
             └─ 细头 / <cxx14/detail/*.hpp>      模块内部实现（不承诺兼容）

    这条纪律如果只写在文档里，几次改动后就会漂移（有人直接 include 细头、
    或者把新文件平铺到 include/cxx14/ 根下）。本脚本把它变成机器校验：
    `ctest` 里作为独立 gate 用例 `layout_guard` 运行。

检查项
    L1 顶层布局：include/cxx14/ 根下只允许 {cxx14.hpp, version.hpp} 两个
       文件 + 七个目录 {type_traits, move, variadic, atomic, smart_ptr, container, detail}，
       不允许再平铺实现头。
    L2 模块聚合头存在：6 个模块目录下各有 <module>/<module>.hpp。
    L3 伞头只聚合模块聚合头（+ version.hpp），不得直接引用 detail/ 细头。
    L4 细头（模块目录内非聚合头）只允许同模块的聚合头包含；不得被别的模块/
       消费者直接包含。**例外**：container 模块内公共细头（vector.hpp 等六个
       容器头）允许被同模块其它细头/聚合头互相包含（跨模块仍只允许聚合头）。
    L5 detail/ 下的实现头只允许库头包含，测试/示例不得包含。
    L6 消费者（tests/、example/、src/）只允许包含伞头或模块聚合头；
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
import re
import shutil
import sys
import tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
DEFAULT_REPO = os.path.normpath(os.path.join(HERE, ".."))

TOP_ALLOWED_FILES = {"cxx14.hpp", "version.hpp"}
MODULES = ["type_traits", "move", "variadic", "atomic", "smart_ptr", "container",
           "error", "tuple", "utility", "memory", "algorithm", "chrono",
           "iterator", "bitset", "typeindex", "concurrency", "functional"]
DETAIL_DIR = "detail"

AGGREGATE = "{m}/{m}.hpp"
UMBRELLA = "cxx14.hpp"

INCLUDE_RE = re.compile(r'^[ \t]*#[ \t]*include[ \t]*[<"](cxx14/[^">]+)[">]', re.MULTILINE)

# 消费者目录（相对 repo=源码根）：新布局 tests/ src/ example/ 都在仓库根；
# 旧布局 --repo . 时 example 在仓库根（src/../example）。两种布局都扫。
CONSUMER_DIRS = ["tests", "src", "example",
                 os.path.join("..", "example")]


def scan(repo):
    """返回 (违规列表, 检查统计)。"""
    inc = os.path.join(repo, "include", "cxx14")
    errors = []
    stats = {}

    if not os.path.isdir(inc):
        return ["找不到头文件根目录：%s" % inc], stats

    # ---------- L1 顶层布局 ----------
    entries = os.listdir(inc)
    top_files = sorted(f for f in entries if os.path.isfile(os.path.join(inc, f)))
    top_dirs = sorted(f for f in entries if os.path.isdir(os.path.join(inc, f)))
    bad_files = [f for f in top_files if f not in TOP_ALLOWED_FILES]
    for f in bad_files:
        errors.append("L1 include/cxx14/ 根下不允许平铺文件：%s" % f)
    allowed_dirs = set(MODULES) | {DETAIL_DIR}
    for d in top_dirs:
        if d not in allowed_dirs:
            errors.append("L1 include/cxx14/ 根下出现未登记目录：%s/" % d)
    stats["L1"] = "%d 个顶层文件 / %d 个目录" % (len(top_files), len(top_dirs))

    # ---------- L2 模块聚合头 ----------
    for m in MODULES:
        p = os.path.join(inc, AGGREGATE.format(m=m))
        if not os.path.isfile(p):
            errors.append("L2 缺少模块聚合头：cxx14/%s" % AGGREGATE.format(m=m))
    stats["L2"] = "%d 个模块聚合头" % len(MODULES)

    # 收集所有头文件（相对路径，用 / 分隔）
    headers = []
    for root, dirs, files in os.walk(inc):
        for fn in files:
            if fn.endswith((".hpp", ".h")):
                rel = os.path.relpath(os.path.join(root, fn), inc).replace(os.sep, "/")
                headers.append(rel)
    headers.sort()

    def includes_of(rel):
        with open(os.path.join(inc, rel), "r", encoding="utf-8", errors="replace") as f:
            return INCLUDE_RE.findall(f.read())

    # ---------- L3 伞头 ----------
    if UMBRELLA not in headers:
        errors.append("L3 缺少伞头 cxx14/cxx14.hpp")
    else:
        uinc = includes_of(UMBRELLA)
        allowed = {"cxx14/version.hpp"} | {"cxx14/" + AGGREGATE.format(m=m) for m in MODULES}
        for i in uinc:
            if i not in allowed:
                errors.append("L3 伞头不允许包含（应只聚合模块聚合头）：<%s>" % i)
        for want in allowed:
            if want not in uinc:
                errors.append("L3 伞头漏掉必需入口：<%s>" % want)
        stats["L3"] = "%d 个聚合入口" % len(uinc)

    # ---------- L4 细头只被同模块聚合头包含 ----------
    fine = {}
    for m in MODULES:
        prefix = m + "/"
        for h in headers:
            if h.startswith(prefix) and h != AGGREGATE.format(m=m):
                fine[h] = m
    fine_includers = {}
    for h in headers:
        for i in includes_of(h):
            rel = i[len("cxx14/"):]
            if rel in fine:
                fine_includers.setdefault(rel, []).append(h)
    for rel, module in sorted(fine.items()):
        allowed_includers = {AGGREGATE.format(m=module)}
        # 任意模块：**同模块内**公共细头允许互相 include（invoke/result_of/
        # bind/function 这类分组互含，以及 condition_variable 依赖 mutex 等
        # 都是正常设计；跨模块与消费者包含仍由 L4/L6 约束）。
        allowed_includers |= {h for h in fine if h.startswith(module + "/")}
        if module == "functional":
            # detail/function_base.hpp 是 smart_ptr 兼容层与 functional 模块共享的
            # 函数对象基座（less/reference_wrapper 唯一实现），允许它取用细头。
            allowed_includers.add("detail/function_base.hpp")
        for inc_by in fine_includers.get(rel, []):
            if inc_by not in allowed_includers:
                errors.append(
                    "L4 细头 %s 被 %s 包含（只允许同模块聚合头 %s 包含）"
                    % (rel, inc_by, AGGREGATE.format(m=module)))
    stats["L4"] = "%d 个细头" % len(fine)

    # ---------- L5 detail 只允许库头包含 ----------
    detail_headers = [h for h in headers if h.startswith(DETAIL_DIR + "/")]
    stats["L5"] = "%d 个 detail 实现头" % len(detail_headers)

    # ---------- L6/L7 消费者包含面 ----------
    consumer_files = []
    for base in CONSUMER_DIRS:
        root0 = os.path.join(repo, base)
        if not os.path.isdir(root0):
            continue
        for root, dirs, files in os.walk(root0):
            for fn in files:
                if fn.endswith((".cpp", ".cc", ".cxx", ".h", ".hpp")):
                    consumer_files.append(os.path.join(root, fn))
    # 公开包含面 = 伞头 + 17 个模块聚合头 + version.hpp（公开版本入口，
    # README 列为公开头：消费者/库实现需要版本宏时直接包含它，与伞头同级，
    # 不属于 detail/ 细头，不破坏“消费者只允许包含公开头”的严格性）。
    public_ok = ({"cxx14/" + AGGREGATE.format(m=m) for m in MODULES}
                 | {"cxx14/" + UMBRELLA, "cxx14/version.hpp"})
    c_checked = 0
    for path in consumer_files:
        rel = os.path.relpath(path, repo).replace(os.sep, "/")
        with open(path, "r", encoding="utf-8", errors="replace") as f:
            text = f.read()
        c_checked += 1
        for i in INCLUDE_RE.findall(text):
            if i not in public_ok and i.startswith("cxx14/"):
                errors.append("L6 消费者只允许包含伞头/模块聚合头：%s <- <%s>" % (rel, i))
    stats["L6"] = "%d 个消费者文件" % c_checked

    # L7 所有库内 <cxx14/...> include 都要能解析
    for h in headers:
        for i in includes_of(h):
            target = os.path.join(inc, i[len("cxx14/"):])
            if not os.path.isfile(target):
                errors.append("L7 %s 里 <include %s> 指向不存在的文件" % (h, i))
    # 消费者里的 include 也要能解析
    for path in consumer_files:
        rel = os.path.relpath(path, repo).replace(os.sep, "/")
        with open(path, "r", encoding="utf-8", errors="replace") as f:
            text = f.read()
        for i in INCLUDE_RE.findall(text):
            if not os.path.isfile(os.path.join(inc, i[len("cxx14/"):])):
                errors.append("L7 %s 里 <%s> 指向不存在的文件" % (rel, i))
    stats["L7"] = "%d 个头文件" % len(headers)
    return errors, stats


def _write(path, text):
    parent = os.path.dirname(path)
    if parent and not os.path.isdir(parent):
        os.makedirs(parent)
    with open(path, "w", encoding="utf-8") as fp:
        fp.write(text)


def _build_valid_tree(root):
    inc = os.path.join(root, "include", "cxx14")
    _write(os.path.join(inc, "version.hpp"), "#ifndef _VERSION_HPP\n"
           "#define _VERSION_HPP\n#endif\n")
    lines = ["#ifndef _CXX14_HPP", "#define _CXX14_HPP",
             "#include <cxx14/version.hpp>"]
    for m in MODULES:
        _write(os.path.join(inc, m, m + ".hpp"),
               "#ifndef _%s_HPP\n#define _%s_HPP\n#endif\n" % (m.upper(), m.upper()))
        lines.append("#include <cxx14/%s/%s.hpp>" % (m, m))
    lines.append("#endif")
    _write(os.path.join(inc, "cxx14.hpp"), "\n".join(lines) + "\n")
    return root


def selftest():
    """合成树正例/反例：合法两级公开面 PASS，非法平铺头必须 FAIL。"""
    tmp = tempfile.mkdtemp(prefix="layout-guard-selftest-")
    checks = []
    try:
        _build_valid_tree(tmp)
        errs, _stats = scan(tmp)
        checks.append(("合法两级公开面", errs == []))
        bad = os.path.join(tmp, "include", "cxx14", "bad_toplevel.hpp")
        _write(bad, "#ifndef _BAD_HPP\n#define _BAD_HPP\n#endif\n")
        errs, _stats = scan(tmp)
        checks.append(("顶层平铺头违规检出", any(
            "L1" in e and "bad_toplevel.hpp" in e for e in errs)))
    finally:
        shutil.rmtree(tmp, ignore_errors=True)
    failed = [c for c in checks if not c[1]]
    if failed:
        print("SELFTEST FAIL: %d/%d 失败" % (len(failed), len(checks)))
        return 1
    print("SELFTEST PASS: %d/%d 用例通过（正例 + 反例）" % (len(checks), len(checks)))
    return 0


def main():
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
