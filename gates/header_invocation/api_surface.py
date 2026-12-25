#!/usr/bin/env python3
"""API 公开面抽取：reference（GCC 6.4）与 target（cxx14）两份表单。

用法
    python3 gates/header_invocation/api_surface.py --repo .
    python3 gates/header_invocation/api_surface.py --repo . --surface reference
    python3 gates/header_invocation/api_surface.py --repo . --surface target --module type_traits
    python3 gates/header_invocation/api_surface.py --repo . --reference-std c++98
    python3 gates/header_invocation/api_surface.py --repo . --classify-cxx98
    python3 gates/header_invocation/api_surface.py --repo . --selftest

输出
    docs/API分析/api-surface/{reference,target}.csv
    docs/API分析/api-surface/{reference,target}/<module>.md
    docs/API分析/api-surface/summary.md
    data/api/surface/{reference,target}.jsonl
    --reference-std c++98：同列/同模块映射的 reference-cxx98.*
    --classify-cxx98：classification/cxx98-inherited.csv 与
        classification-cxx98-baseline.md

本工具只做抽取/报表，不改库代码，也暂不注册为强制门禁。
"""

from __future__ import print_function

import argparse
import os
import shutil
import sys
import tempfile

_HERE = os.path.dirname(os.path.abspath(__file__))
sys.path[:0] = [_HERE, os.path.join(_HERE, "..", "common")]

from api_surface_lib import common, cxx98, decl, macros, render


def _args(argv):
    parser = argparse.ArgumentParser(description="API 公开面抽取（reference/target）")
    parser.add_argument("--repo", default=".", help="仓库根目录")
    parser.add_argument("--surface", default="all",
                        choices=("all", "reference", "target"))
    parser.add_argument("--module", action="append", default=[],
                        help="只输出指定模块（可重复）")
    parser.add_argument("--out-dir", default=os.path.join("docs", "API分析",
                                                          "api-surface"),
                        help="CSV/Markdown 输出目录（相对 repo）")
    parser.add_argument("--data-dir", default=os.path.join("data", "api",
                                                           "surface"),
                        help="JSONL 输出目录（相对 repo）")
    parser.add_argument("--formats", default="csv,jsonl,md")
    parser.add_argument("--reference-std", default="c++14",
                        choices=("c++14", "c++98"),
                        help="reference 面使用的标准；c++98 输出 "
                             "reference-cxx98.*（默认 c++14，行为不变）")
    parser.add_argument("--classify-cxx98", action="store_true",
                        help="读取 reference-cxx98/differences/分类产物，"
                             "输出 inherited/delta 标注与基线报告")
    parser.add_argument("--include-unmapped", action="store_true",
                        help="保留未映射到模块的行（默认过滤，只在摘要计数）")
    parser.add_argument("--selftest", action="store_true")
    return parser.parse_args(argv)


def _write(path, text):
    parent = os.path.dirname(path)
    if parent:
        os.makedirs(parent, exist_ok=True)
    with open(path, "w", encoding="utf-8", newline="") as handle:
        handle.write(text)


def _extraction_selftest(repo):
    tmp = tempfile.mkdtemp(prefix="api-surface-selftest-")
    _write(os.path.join(tmp, "include", "cxx14", "cxx14.hpp"), """
#ifndef CXX14_CXX14_HPP
#define CXX14_CXX14_HPP
#define CXX14_FEATURE 1
namespace cxx14 {
template <bool, typename T = void> struct enable_if {};
template <typename T> struct enable_if<true, T> { typedef T type; };
template <typename T> struct is_integral { static const bool value = true; };
struct Base { virtual ~Base() {} virtual int f() = 0; };
struct Derived : public Base { int f() { return 0; } };
template <typename T, typename = typename enable_if<is_integral<T>::value>::type>
void g(T) {}
void g(double) {}
enum E { A = 1, B = 2 };
typedef int alias_t;
struct S { int x; void m(int v = 1); };
}
#endif
""")
    checks = []
    try:
        inventory = common.load_inventory(repo)
        config = common.load_surface_config(repo)
        hub = decl.build_hub(tmp, "target", inventory, config)
        rows = decl.extract(tmp, hub)
        by_name = {}
        for row in rows:
            by_name.setdefault(row["name"], []).append(row)
        g_rows = by_name.get("g", [])
        checks.append(("overloads", len(g_rows) >= 2))
        checks.append(("constraint", any(row["constraints"] for row in g_rows)))
        base = (by_name.get("Base") or [{}])[0]
        checks.append(("abstract", bool(base.get("abstract"))))
        derived = (by_name.get("Derived") or [{}])[0]
        checks.append(("bases", any("Base" in item.get("name", "")
                                    for item in derived.get("bases", []))))
        checks.append(("pure", any(row.get("pure") for row in by_name.get("f", []))))
        enum_row = (by_name.get("E") or [{}])[0]
        checks.append(("enum_values", len(enum_row.get("enum_values", [])) == 2))
        checks.append(("field", any(row.get("name") == "x"
                                    for row in by_name.get("S", []))
                       or any(row.get("kind") == "field" for row in rows)))
        m_row = (by_name.get("m") or [{}])[0]
        checks.append(("default_arg", "v" in (m_row.get("default_args") or {})))
        clang = macros._clang()
        args = macros._base_args(tmp, "target")
        active = macros._active_macros(macros._run(
            clang, args, "#include <cxx14/cxx14.hpp>\n", "-dM"))
        checks.append(("macro", active.get("CXX14_FEATURE", {}).get("value")
                       == "1"))
    finally:
        shutil.rmtree(tmp, ignore_errors=True)
    return checks


def _selftest(repo):
    checks = []
    template = common.template_params(
        "template <typename T, typename = typename enable_if<is_integral<T>::value>::type> "
        "void f(T)")
    checks.append(("template_params", "typename T" in template))
    constraints = common.enable_if_constraints(
        "template <class T> typename enable_if<is_integral<T>::value, T>::type f(T)")
    checks.append(("enable_if", len(constraints) == 1
                   and "is_integral" in constraints[0]))
    checks.append(("split_top_level", common.split_top_level(
        "int, pair<int, int>, double") == ["int", "pair<int, int>", "double"]))
    active = macros._active_macros(
        "#define FOO 1\n#define BAR(x) ((x) + 1)\n")
    checks.append(("macro_active",
                   active.get("FOO", {}).get("value") == "1"
                   and active.get("BAR", {}).get("params") == "x"))
    defs = macros._definitions(
        '# 1 "a.hpp"\n#define FOO 1\n# 2 "b.hpp"\n#define BAR(x) \\\n  ((x) + 1)\n')
    checks.append(("macro_origin", defs.get("BAR", {}).get("file", "").endswith(
        "b.hpp")))
    rows = []
    row = common.base_row("target", "demo")
    row.update({"kind": "function", "name": "f", "qualname": "cxx14::f",
                "signature": "void (int)"})
    rows.append(row)
    common.write_csv(os.path.join(common.HERE, "..", "..", "build",
                                  "api-surface-selftest.csv"), rows)
    checks.append(("csv_roundtrip", os.path.isfile(os.path.join(
        common.HERE, "..", "..", "build", "api-surface-selftest.csv"))))
    checks.extend(_extraction_selftest(repo))
    inventory = common.load_inventory(repo)
    probed = macros.cxx98_header_set(
        repo, inventory, probe=lambda clang, args, header: header != "typeinfo")
    checks.append(("cxx98_headers", "new" in probed
                   and "typeinfo" not in probed and probed == sorted(probed)))
    for name, ok in checks:
        print("  %-24s %s" % (name, "PASS" if ok else "FAIL"))
    bad = [name for name, ok in checks if not ok]
    print("api_surface selftest: %d/%d" % (len(checks) - len(bad), len(checks)))
    return 0 if not bad else 1


def _surface_plan(args):
    """返回 [(输出面名, 基础面, reference_std)]，默认行为与旧版完全一致。"""
    names = ["reference", "target"] if args.surface == "all" else [args.surface]
    plan = []
    for name in names:
        if name == "reference" and args.reference_std == "c++98":
            plan.append(("reference-cxx98", "reference", "c++98"))
        elif name == "reference":
            plan.append(("reference", "reference", "c++14"))
        else:
            plan.append(("target", "target", None))
    return plan


def _extract_one(repo, base_surface, inventory, config, modules,
                 include_unmapped=False, reference_std=None,
                 include_headers=None):
    headers = include_headers if base_surface == "reference" else None
    hub = decl.build_hub(repo, base_surface, inventory, config,
                         std=reference_std, includes=headers)
    rows = decl.extract(repo, hub)
    rows.extend(macros.extract(repo, base_surface, inventory,
                               common.surface_cfg(config, base_surface),
                               include_headers=headers))
    if modules:
        rows = [row for row in rows if row.get("module") in modules]
    unmapped = sum(1 for row in rows if row.get("module") == "unmapped")
    if unmapped and not include_unmapped:
        rows = [row for row in rows if row.get("module") != "unmapped"]
    rows.sort(key=common.sort_key)
    return rows, unmapped


def _write_outputs(repo, name, rows, args, formats):
    out_dir = args.out_dir if os.path.isabs(args.out_dir) else \
        os.path.join(repo, args.out_dir)
    data_dir = args.data_dir if os.path.isabs(args.data_dir) else \
        os.path.join(repo, args.data_dir)
    os.makedirs(out_dir, exist_ok=True)
    if "csv" in formats:
        common.write_csv(os.path.join(out_dir, name + ".csv"), rows)
    if "jsonl" in formats:
        common.write_jsonl(os.path.join(data_dir, name + ".jsonl"), rows)
    if "md" in formats:
        render.write_markdown(name, rows, out_dir)
    return out_dir


def _run_surfaces(repo, args, inventory, config, formats):
    plan = _surface_plan(args)
    reference_std = next((item[2] for item in plan if item[1] == "reference"),
                         None)
    headers = None
    if reference_std == "c++98":
        headers = macros.cxx98_header_set(repo, inventory)
        print("== C++98 reference headers: %d（-std=c++98 可编译子集）"
              % len(headers))
    all_rows = {}
    unmapped_counts = {}
    for name, base_surface, std in plan:
        print("== API surface: %s" % name)
        rows, unmapped = _extract_one(repo, base_surface, inventory, config,
                                      args.module, args.include_unmapped,
                                      std, headers)
        all_rows[name] = rows
        unmapped_counts[name] = unmapped
        out_dir = _write_outputs(repo, name, rows, args, formats)
        print("   rows=%d (unmapped filtered=%d) -> %s"
              % (len(rows), unmapped, out_dir))
    if "md" in formats:
        out_dir = args.out_dir if os.path.isabs(args.out_dir) else \
            os.path.join(repo, args.out_dir)
        render.write_summary(os.path.join(out_dir, "summary.md"), all_rows,
                             unmapped_counts)
    return 0


def main(argv=None):
    args = _args(argv or sys.argv[1:])
    if args.selftest:
        return _selftest(os.path.abspath(args.repo))
    repo = os.path.abspath(args.repo)
    if args.classify_cxx98:
        return cxx98.run(repo)
    inventory = common.load_inventory(repo)
    config = common.load_surface_config(repo)
    formats = {item.strip() for item in args.formats.split(",") if item.strip()}
    return _run_surfaces(repo, args, inventory, config, formats)


if __name__ == "__main__":
    sys.exit(main())
