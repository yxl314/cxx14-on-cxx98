#!/usr/bin/env python3
"""探测项 10：文档-实现一致性（当前口径：五域差分/模拟 10 份 + 兼容说明）。

团队合规轮后的文档结构：
    docs/cxx14兼容说明.md          —— 总纲（P0–P6、语言特性映射、各域实现要点、红线、验证方法）
    docs/cxx14差分-0{1..5}-<域>.md —— 逐条差分清单（五域）
    docs/cxx14模拟-0{1..5}-<域>.md —— 逐条 模拟/边界/不提供 判定（五域）

本探测校验「文档承诺 ↔ 仓库现实」：
  1. 计数：自测 TU / ctest 用例 / 负向用例 / 头文件 / 模块聚合头，与 README 承诺一致；
  2. 文档清单：全部文档（五域差分/模拟 10 份 + 兼容说明 + 测试审计/收敛报告）存在、篇幅达标、五域文档保持纯表格格式；
  3. 链接：README 与文档中的 `docs/*.md` 引用全部可解析，README 索引覆盖全部文档；
  4. 禁用串：旧口径计数/已删除文档名/失效路径不得残留（文档漂移）；
  5. API 存在性：文档点名的关键接口在其头文件中真实存在（不空口承诺）；
  6. 兼容说明章节完整性；
  7. 本机可用编译器 × 全部自测 TU 的 `-fsyntax-only` 0 告警。

复跑：
    python3 src/tools/probe/probe_docs.py --repo src [--gcc-report <report.json>]
退出码：0 = 文档与实现一致；1 = 有不一致项。
"""

from __future__ import annotations

import argparse
import json
import re
import sys
from pathlib import Path

from common import (ProbeResult, add_common_args, compilers, main_guard,
                    parallel_map, repo_paths, run)

# ---------------------------------------------------------------------------
# 当前口径（改代码/文档后先跑本脚本；须与 README 承诺一致）
# ---------------------------------------------------------------------------
EXPECT_TESTS = 89        # src/tests/{unit,integration}/**/*_test.cpp
EXPECT_CTEST = 104       # 89 gtest + 7 cross 探针 + 8 gate
EXPECT_GATES = 8
EXPECT_NEGATIVE = 216    # src/tests/negative/*.cpp
EXPECT_HEADERS = 107     # src/include/cxx14/**/*.hpp
EXPECT_AGGREGATES = 19   # 模块聚合头
EXPECT_UMBRELLA_MODULES = 17  # 伞头直接 include 的模块聚合头
EXPECT_GCC = (137, 71, 0, 32, 34)  # total / PASS / FAIL-LIB / SKIP-CXX11 / SKIP-HARD

DOMAIN_DOCS = [
    "cxx14差分-01-类型萃取.md", "cxx14差分-02-STL.md", "cxx14差分-03-智能指针.md",
    "cxx14差分-04-并发套件.md", "cxx14差分-05-时间.md",
    "cxx14模拟-01-类型萃取.md", "cxx14模拟-02-STL.md", "cxx14模拟-03-智能指针.md",
    "cxx14模拟-04-并发套件.md", "cxx14模拟-05-时间.md",
]
COMPAT_DOC = "cxx14兼容说明.md"
REPORT_DOCS = ["test_scope_audit.md", "底层穿透与重复造轮子收敛报告.md"]
ALL_DOCS = DOMAIN_DOCS + [COMPAT_DOC] + REPORT_DOCS

# 旧口径/失效路径禁用串（出现即文档漂移）
FORBIDDEN_STRINGS = [
    "docs/原子单序与去volatile_规格.md", "docs/atomic_GCC源改造.md",
    "docs/类型萃取_C++14对齐.md", "docs/移动语义_C++14能力对齐.md",
    "docs/容器_tree_C++14分支矩阵.md", "docs/STL与并发_缺口盘点.md",
    "docs/缺陷排查与修复_汇总.md", "docs/负向测试.md",
    "负向 124", "负向 84", "自测 71/71", "自测 54/54",
    "ctest **78/78**（74", "137 个测试：PASS 72", "SKIP（硬边界）33",
    "/home/wpx", "honor@192",
]

# 文档点名的关键 API → 必须在其头文件中出现（文字级存在性）
KEY_APIS = {
    "container/container.hpp": ["unordered_multimap", "unordered_multiset"],
    "concurrency/concurrency.hpp": ["shared_mutex"],
    "concurrency/shared_mutex.hpp": ["shared_timed_mutex", "shared_lock"],
    "chrono/chrono.hpp": ["CXX14_CHRONO_HAS_STEADY_CLOCK", "steady_clock",
                          "common_type"],
    "type_traits/type_traits.hpp": ["is_union", "is_constructible",
                                    "has_virtual_destructor", "underlying_type",
                                    "is_trivially_copyable", "is_nothrow_move_constructible"],
    "smart_ptr/unique_ptr.hpp": ["make_unique", "default_delete"],
    "smart_ptr/shared_ptr.hpp": ["make_shared", "allocate_shared"],
    "utility/utility.hpp": ["piecewise_construct"],
}

COMPAT_SECTIONS = [
    "## 1. 总则与判定口径", "## 2. 语言特性", "## 3. 移动语义",
    "## 4. 可变参数模板", "## 5. 类型萃取", "## 6. STL",
    "## 7. 智能指针", "## 8. 并发套件", "## 9. 时间",
    "## 10. 平台、特性宏与包含顺序", "## 11. C/D 类不提供总表",
    "## 12. 验证与门禁",
]


def read(p: Path) -> str:
    return p.read_text(encoding="utf-8", errors="replace")


def main() -> int:
    ap = argparse.ArgumentParser(description="文档-实现一致性抽查")
    add_common_args(ap)
    ap.add_argument("--gcc-report", default=None,
                    help="GCC 原生测试 report.json（用于核对 137/71/0/32/34）")
    args = ap.parse_args()

    src = Path(args.repo).resolve()
    repo = src.parent
    include, _ = repo_paths(args.repo)
    readme = read(repo / "README.md")
    docs_dir = repo / "docs"
    docs = {p.name: read(p) for p in sorted(docs_dir.glob("*.md"))}
    result = ProbeResult("探测项 10：文档-实现一致性（五域 10 份 + 兼容说明）")

    # ---------------- 1. 计数一致性 ----------------
    tests = sorted(list((src / "tests" / "unit").rglob("*_test.cpp"))
                   + list((src / "tests" / "integration").rglob("*_test.cpp")))
    negs = sorted((src / "tests" / "negative").glob("*.cpp"))
    headers = sorted((include / "cxx14").rglob("*.hpp"))
    aggregates = [p for p in headers
                  if p.parent.name == p.stem and p.parent.name not in ("detail", "cxx14")]
    um = read(include / "cxx14" / "cxx14.hpp")
    inc_mods = set(re.findall(r"#include <cxx14/([^/]+)/[^>]+>", um))

    result.add("计数", "自测 TU = %d" % EXPECT_TESTS, len(tests) == EXPECT_TESTS,
               "实际 %d" % len(tests))
    result.add("计数", "负向用例 = %d" % EXPECT_NEGATIVE, len(negs) == EXPECT_NEGATIVE,
               "实际 %d" % len(negs))
    result.add("计数", "头文件 = %d / 模块聚合头 = %d" % (EXPECT_HEADERS, EXPECT_AGGREGATES),
               len(headers) == EXPECT_HEADERS and len(aggregates) == EXPECT_AGGREGATES,
               "实际 %d / %d" % (len(headers), len(aggregates)))
    result.add("计数", "伞头包含 %d 个模块" % EXPECT_UMBRELLA_MODULES,
               len(inc_mods) == EXPECT_UMBRELLA_MODULES, "实际 %d" % len(inc_mods))
    claims = {
        "%d 个 gtest 用例" % EXPECT_TESTS: "README gtest 用例计数",
        "%d/%d" % (EXPECT_CTEST, EXPECT_CTEST): "README ctest 计数",
        "%d" % EXPECT_NEGATIVE: "README 负向计数",
        "137": "README GCC 套件总数",
        "PASS 71": "README GCC PASS 计数",
    }
    for token, what in claims.items():
        result.add("计数", what, token in readme, "README 缺少 %r" % token)

    gcc_report = args.gcc_report
    if not gcc_report:
        cand = repo / "build" / "gcc-tests" / "cxx98" / "report.json"
        gcc_report = str(cand) if cand.is_file() else ""
    if gcc_report and Path(gcc_report).is_file():
        try:
            data = json.loads(read(Path(gcc_report)))
            cases = data.get("cases") or data.get("results") or []
            from collections import Counter
            buckets = Counter(c.get("bucket") or c.get("status") for c in cases)
            got = (len(cases), buckets.get("PASS", 0), buckets.get("FAIL-LIB", 0),
                   buckets.get("SKIP-TESTCXX11", 0), buckets.get("SKIP-HARD", 0))
            result.add("计数", "GCC 6.4 原生套件 %d/PASS %d/FAIL-LIB %d/SKIP %d+%d" % got,
                       got == EXPECT_GCC, "实际 %s，期望 %s" % (got, EXPECT_GCC))
        except (ValueError, KeyError) as exc:
            result.add("计数", "GCC report.json 可解析", False, str(exc))
    else:
        result.add("计数", "GCC report.json", True, "未提供（跳过实测核对）")

    # ---------------- 2. 文档清单与格式 ----------------
    actual_docs = set(docs)
    missing = [n for n in ALL_DOCS if n not in actual_docs]
    extra = sorted(actual_docs - set(ALL_DOCS))
    result.add("文档清单", "%d 份文档齐备（五域差分/模拟 + 兼容说明 + 测试审计/收敛报告）" % len(ALL_DOCS),
               not missing and not extra,
               "缺失 %s / 多余 %s" % (missing, extra) if (missing or extra) else "")
    thin = [n for n in ALL_DOCS if n in docs and len(docs[n]) < 600]
    result.add("文档清单", "文档篇幅达标（>=600 字符）", not thin, "过短：%s" % thin)
    non_table = []
    for name in DOMAIN_DOCS:
        txt = docs.get(name, "")
        for lineno, line in enumerate(txt.splitlines(), 1):
            s = line.strip()
            if not s or s.startswith("#") or s.startswith("|"):
                continue
            if re.match(r"^\|?[-:| ]+$", s):
                continue
            non_table.append("%s:%d" % (name, lineno))
    result.add("文档清单", "五域 10 份文档纯表格格式", not non_table,
               "非表格行：%s" % non_table[:5] if non_table else "")
    pair_ok = all(
        ("cxx14差分-" + n.split("cxx14差分-")[1]) in docs and
        ("cxx14模拟-" + n.split("cxx14差分-")[1]) in docs
        for n in DOMAIN_DOCS if n.startswith("cxx14差分-"))
    result.add("文档清单", "差分/模拟按五域成对", pair_ok, "")

    # ---------------- 3. 链接可解析 ----------------
    scan = {"README.md": readme, **docs}
    broken = []
    for name, txt in scan.items():
        for m in re.finditer(r"docs/([^ )`（）()\s]+?\.md)", txt):
            ref = m.group(1)
            if any(ch in ref for ch in "{}*<>"):
                continue  # 文档里的占位/通配写法，不是真实链接
            if not (docs_dir / ref).is_file():
                broken.append("%s -> %s" % (name, ref))
    result.add("链接", "docs/ 引用全部可解析", not broken,
               "断链：%s" % broken[:6] if broken else "")
    index_missing = [n for n in ALL_DOCS if n not in readme]
    result.add("链接", "README 索引覆盖全部 %d 份文档" % len(ALL_DOCS), not index_missing,
               "未索引：%s" % index_missing if index_missing else "")

    # ---------------- 4. 文档漂移（禁用串） ----------------
    hits = []
    for name, txt in scan.items():
        for bad in FORBIDDEN_STRINGS:
            if bad in txt:
                hits.append("%s：%r" % (name, bad))
    result.add("文档漂移", "无旧口径/失效路径/已删除文档引用", not hits,
               "；".join(hits[:6]) if hits else "")

    # ---------------- 5. 关键 API 存在性 ----------------
    missing_api = []
    for rel, names in KEY_APIS.items():
        p = include / "cxx14" / rel
        if not p.is_file():
            missing_api.append("%s 头缺失" % rel)
            continue
        txt = read(p)
        for n in names:
            if n not in txt:
                missing_api.append("%s 缺 %s" % (rel, n))
    result.add("关键 API", "%d 组文档点名接口在头文件中存在" % len(KEY_APIS),
               not missing_api, "；".join(missing_api[:6]) if missing_api else "")

    # ---------------- 6. 兼容说明章节完整 ----------------
    compat = docs.get(COMPAT_DOC, "")
    lack = [s for s in COMPAT_SECTIONS if s not in compat]
    result.add("兼容说明", "%d 个章节完整（写法对照表）" % len(COMPAT_SECTIONS),
               not lack, "缺：%s" % lack if lack else "")

    # ---------------- 7. 本机编译器 × 自测 0 告警 ----------------
    cxxs = compilers()
    if cxxs:
        def warn_job(item):
            t, cname = item
            rc, out = run([cxxs[cname], "-std=c++98", "-Wall", "-Wextra", "-pedantic",
                           "-I", str(include), "-fsyntax-only", str(t)], timeout=300)
            return t.name, cname, rc, out.count("warning:")
        wrows = parallel_map(warn_job, [(t, c) for c in cxxs for t in tests], args.jobs)
        bad = [r for r in wrows if r[2] != 0 or r[3] != 0]
        result.add("告警", "%d 自测 × %d 编译器 -fsyntax-only 0 告警"
                   % (len(tests), len(cxxs)), not bad,
                   "" if not bad else str(bad[:3]))
    else:
        result.add("告警", "本机编译器发现", False, "无可用编译器")

    result.print()
    return result.exit_code()


if __name__ == "__main__":
    main_guard(main)
