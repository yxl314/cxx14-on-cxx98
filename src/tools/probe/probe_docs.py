#!/usr/bin/env python3
"""探测项 10：文档-实现一致性抽查（README / 三份对齐文档 / 负向测试文档）。

机器校验的「承诺」：
  * README 行数映射：type_traits 704→1704、atomic 1229→2566、move 565→838；
  * README：18+ 个头文件 / 6 个模块聚合头（含 container） / 两级公开面；
  * README：ctest 17/17 = 14 自测 + GCC 测试集 gate + 负向 gate + 布局 gate；
  * README：负向 48 例；
  * README：GCC 原生测试 137 = PASS 68 / FAIL-LIB 0 / SKIP-TESTCXX11 35 / SKIP-HARD 34
    （可用 --gcc-report 提供实测 report.json；缺省时只校验格式/数量关系）；
  * README：port_audit 保留率 60.5%~84.3%、结构覆盖 4/4；
  * README：C++98 三端 0 警告（g++ / clang++ / gcc44 编译 14 个自测）；
  * 对齐文档里过期的横向量（如 ctest 14/14、负向 36/36/41/41）→ 列文档漂移清单；
  * 关键 API 名在头文件中存在（README/对齐文档点名的一批）。

复跑：
    python3 src/tools/probe/probe_docs.py --repo src [--gcc-report <report.json>]
退出码：0 = 文档与实现一致；1 = 有不一致项。
"""

from __future__ import annotations

import argparse
import re
import sys
from pathlib import Path

from common import (ProbeResult, add_common_args, compilers, main_guard,
                    parallel_map, repo_paths, run)


def read(p: Path) -> str:
    return p.read_text(encoding="utf-8", errors="replace")


def main() -> int:
    ap = argparse.ArgumentParser(description="文档-实现一致性抽查")
    add_common_args(ap)
    ap.add_argument("--gcc-report", default=None,
                    help="GCC 原生测试 report.json（用于核对 137/68/0/35/34）")
    args = ap.parse_args()

    src = Path(args.repo).resolve()
    repo = src.parent
    include, _ = repo_paths(args.repo)
    readme = read(repo / "README.md")
    docs = {p.name: read(p) for p in (repo / "docs").glob("*.md")}
    result = ProbeResult("探测项 10：文档-实现一致性")

    # 1. 行数映射
    # README 里三行分别给出 type_traits/atomic/move 的「旧→新」行数；以 README 数字
    # 为“承诺”，与当前实际行数对照（main 合并后代码增长，属 F9 文档同步项）。
    targets = re.findall(r"(\d+)\s*→\s*(\d+)\s*行", readme)
    modules = ["type_traits/type_traits.hpp", "atomic/atomic.hpp", "move/move.hpp"]
    for idx, rel in enumerate(modules):
        claim = int(targets[idx][1]) if idx < len(targets) else None
        p = include / "cxx14" / rel
        got = sum(1 for _ in p.open(encoding="utf-8", errors="replace"))
        ok = claim is not None and got == claim
        result.add("行数", "%s = %d 行（README 承诺 %s）" % (rel, got, claim), ok,
                   "" if ok else "README 行数未随 main 更新（F9，lead 统一处理）")

    # 2. 头文件数量/两级公开面
    headers = sorted((include / "cxx14").rglob("*.hpp"))
    result.add("布局", "头文件数量（main 合并后含新增 detail 头）",
               len(headers) >= 18, "实际 %d 个 .hpp" % len(headers))
    aggregates = [p for p in headers
                  if p.parent.name == p.stem and p.parent.name != "detail"
                  and p.parent.name != "cxx14"]
    result.add("布局", "6 个模块聚合头", len(aggregates) == 6,
               "实际 %d 个：%s" % (len(aggregates), [str(p.relative_to(include)) for p in aggregates]))
    umbrella = read(include / "cxx14" / "cxx14.hpp")
    inc_mods = re.findall(r"#include <cxx14/([^/]+)/[^>]+>", umbrella)
    result.add("布局", "伞头只包含 6 个模块（+version）",
               len(set(inc_mods)) == 6, "实际：%s" % sorted(set(inc_mods)))

    # 3. ctest = 自测数 + 3 个 gate（README 数字只做对照；main 合并后自测数量已增长）
    tests = sorted((src / "tests").glob("*.cpp"))
    cmake = read(src / "CMakeLists.txt")
    gates = [g for g in ("gcc_tests", "layout_guard", "negative_tests")
             if "add_test(NAME %s" % g in cmake]
    expected = len(tests) + len(gates)
    m = re.search(r"ctest[^\n]*?(\d+)/(\d+)", readme)
    readme_ctest = int(m.group(2)) if m else None
    result.add("ctest", "README %s vs 实际 %d/%d" % (readme_ctest, expected, expected),
               readme_ctest == expected,
               "" if readme_ctest == expected else
               "README ctest 数字未随 main 合并更新（F9，lead 统一处理）")

    # 4. 负向用例数（README 对照）
    neg = list((src / "tests" / "negative").glob("*.cpp"))
    m = re.search(r"negative/`? \*\*(\d+)\*\*", readme)
    readme_neg = int(m.group(1)) if m else None
    result.add("负向测试", "README %s vs 实际 %d" % (readme_neg, len(neg)),
               readme_neg == len(neg),
               "" if readme_neg == len(neg) else "README 负向数字未随 main 合并更新（F9）")

    # 5. GCC 原生测试 137/68/0/35/34
    m = re.search(r"(\d+) 个测试：\*\*PASS (\d+) / FAIL-LIB (\d+)\*\* / SKIP（测试源码 C\+\+11）(\d+) / SKIP（硬边界）(\d+)", readme)
    claim = (int(m.group(2)), int(m.group(3)), int(m.group(4)), int(m.group(5))) if m else None
    if claim and args.gcc_report:
        rep = __import__("json").loads(read(Path(args.gcc_report)))
        s = rep["summary"]
        actual = (s["pass"], s["fail_lib"], s["skip_test_cxx11"], s["skip_hard"])
        result.add("GCC 原生测试", "README %s vs 实测 %s" % (claim, actual),
                   claim == actual, "" if claim == actual else
                   "README 未含 F3-F5 运行器修复后的新分类（lead 统一更新）")
    elif claim:
        result.add("GCC 原生测试", "README 数字格式 %s（未提供 --gcc-report，仅格式校验）"
                   % (claim,), True, "")
    else:
        result.add("GCC 原生测试", "README 数字行可解析", False, "未找到 137 个测试那行")

    # 6. port_audit 60.5%~84.3%、4/4 OK
    rc, audit_out = run([sys.executable, str(src / "tools" / "port_audit.py")], timeout=300)
    pcts = [float(x) for x in re.findall(r"(\d+\.\d)%", audit_out)]
    ok_count = audit_out.count(" OK")
    mrange = re.search(r"逐字保留率\s*([\d.]+)%~([\d.]+)%", readme)
    claim_lo = float(mrange.group(1)) if mrange else None
    claim_hi = float(mrange.group(2)) if mrange else None
    claim_ok = (pcts and claim_lo is not None and claim_hi is not None
                and min(pcts) == claim_lo and max(pcts) == claim_hi and ok_count == 4)
    result.add("保真度审计", "README %s~%s%%、结构覆盖 4/4" % (claim_lo, claim_hi),
               claim_ok, "实测：min=%s max=%s OK=%d rc=%d（main 合并后代码增长，F9）"
               % (min(pcts) if pcts else None, max(pcts) if pcts else None,
                  ok_count, rc))

    # 7. C++98 三端 0 警告（14 个自测）
    cxxs = compilers()
    def warn_job(item):
        t, cname = item
        rc, out = run([cxxs[cname], "-std=c++98", "-Wall", "-Wextra", "-pedantic",
                       "-I", str(include), "-fsyntax-only", str(t)], timeout=300)
        return t.name, cname, rc, out.count("warning:")
    wrows = parallel_map(warn_job, [(t, c) for c in cxxs for t in tests], args.jobs)
    bad = [r for r in wrows if r[2] != 0 or r[3] != 0]
    result.add("三端 0 警告", "%d 个自测 × %d 编译器" % (len(tests), len(cxxs)),
               not bad, "" if not bad else str(bad[:3]))

    # 8. 对齐文档里的过期横向量（文档漂移）
    stale_patterns = [
        (r"ctest[^|\n]*?(\d+)/(\d+)", "ctest"),
        (r"负向[^|\n]*?(\d+)/(\d+)", "负向"),
    ]
    stale = []
    for name, text in docs.items():
        for pat, kind in stale_patterns:
            for m in re.finditer(pat, text):
                a, b = int(m.group(1)), int(m.group(2))
                if kind == "ctest" and b != 0 and a == b and a < expected:
                    stale.append((name, m.group(0).strip(),
                                  "当前 ctest %d/%d" % (expected, expected)))
                elif kind == "负向" and b != 0 and a == b and a < len(neg):
                    stale.append((name, m.group(0).strip(),
                                  "当前负向 %d/%d" % (len(neg), len(neg))))
    result.add("对齐文档横向量", "无过期 ctest/负向数字", not stale,
               "；".join("%s: %s（%s）" % s for s in stale[:6]))

    # 9. README/对齐文档点名的关键 API 在头文件中存在
    api_names = [
        "unique_ptr", "shared_ptr", "weak_ptr", "enable_shared_from_this",
        "owner_less", "default_delete", "bad_weak_ptr", "make_shared",
        "allocate_shared", "make_unique", "move_if_noexcept", "exchange",
        "atomic_thread_fence", "atomic_signal_fence", "memory_order",
        "CXX14_TYPELIST", "typelist", "construct", "atomic_flag",
        "is_convertible",
    ]
    all_header_text = "\n".join(read(p) for p in headers)
    missing = [n for n in api_names if n not in all_header_text]
    result.add("API 名抽查", "%d 个关键 API 名" % len(api_names), not missing,
               "缺失：%s" % missing if missing else "")

    result.print(show_pass=False)
    if not result.failures():
        print("\n结论：README/对齐文档与实现一致（抽查范围内）。")
    return result.exit_code()


if __name__ == "__main__":
    main_guard(main)
