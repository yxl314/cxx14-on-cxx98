#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""API 公开面抽取：reference（GCC 6.4）与 target（cxx14）两份表单。

用法
    python3 tools/api_surface.py --repo .
    python3 tools/api_surface.py --repo . --surface reference
    python3 tools/api_surface.py --repo . --surface target --module type_traits
    python3 tools/api_surface.py --repo . --selftest

输出
    docs/API分析/api-surface/{reference,target}.csv
    docs/API分析/api-surface/{reference,target}/<module>.md
    docs/API分析/api-surface/summary.md
    data/api/surface/{reference,target}.jsonl

本工具只做抽取/报表，不改库代码，也暂不注册为强制门禁。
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

from api_surface_lib import common, decl, macros, render  # noqa: E402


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
    common.write_csv(os.path.join(common.HERE, "..", "build",
                                  "api-surface-selftest.csv"), rows)
    checks.append(("csv_roundtrip", os.path.isfile(os.path.join(
        common.HERE, "..", "build", "api-surface-selftest.csv"))))
    checks.extend(_extraction_selftest(repo))
    for name, ok in checks:
        print("  %-24s %s" % (name, "PASS" if ok else "FAIL"))
    bad = [name for name, ok in checks if not ok]
    print("api_surface selftest: %d/%d" % (len(checks) - len(bad), len(checks)))
    return 0 if not bad else 1


def _extract_one(repo, surface, inventory, config, modules,
                 include_unmapped=False):
    hub = decl.build_hub(repo, surface, inventory, config)
    rows = decl.extract(repo, hub)
    rows.extend(macros.extract(repo, surface, inventory,
                               common.surface_cfg(config, surface)))
    if modules:
        rows = [row for row in rows if row.get("module") in modules]
    unmapped = sum(1 for row in rows if row.get("module") == "unmapped")
    if unmapped and not include_unmapped:
        rows = [row for row in rows if row.get("module") != "unmapped"]
    rows.sort(key=common.sort_key)
    return rows, unmapped


def _write_outputs(repo, surface, rows, args, formats):
    out_dir = args.out_dir if os.path.isabs(args.out_dir) else \
        os.path.join(repo, args.out_dir)
    data_dir = args.data_dir if os.path.isabs(args.data_dir) else \
        os.path.join(repo, args.data_dir)
    os.makedirs(out_dir, exist_ok=True)
    if "csv" in formats:
        common.write_csv(os.path.join(out_dir, surface + ".csv"), rows)
    if "jsonl" in formats:
        common.write_jsonl(os.path.join(data_dir, surface + ".jsonl"), rows)
    if "md" in formats:
        render.write_markdown(surface, rows, out_dir)
    return out_dir


def main(argv=None):
    args = _args(argv or sys.argv[1:])
    if args.selftest:
        return _selftest(os.path.abspath(args.repo))
    repo = os.path.abspath(args.repo)
    inventory = common.load_inventory(repo)
    config = common.load_surface_config(repo)
    formats = {item.strip() for item in args.formats.split(",") if item.strip()}
    surfaces = ("reference", "target") if args.surface == "all" \
        else (args.surface,)
    all_rows = {}
    unmapped_counts = {}
    for surface in surfaces:
        print("== API surface: %s" % surface)
        rows, unmapped = _extract_one(repo, surface, inventory, config,
                                       args.module, args.include_unmapped)
        all_rows[surface] = rows
        unmapped_counts[surface] = unmapped
        out_dir = _write_outputs(repo, surface, rows, args, formats)
        print("   rows=%d (unmapped filtered=%d) -> %s"
              % (len(rows), unmapped, out_dir))
    if "md" in formats:
        out_dir = args.out_dir if os.path.isabs(args.out_dir) else \
            os.path.join(repo, args.out_dir)
        render.write_summary(os.path.join(out_dir, "summary.md"), all_rows,
                             unmapped_counts)
    return 0


if __name__ == "__main__":
    sys.exit(main())
