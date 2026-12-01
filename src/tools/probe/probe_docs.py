#!/usr/bin/env python3
"""探测项 10：文档-实现一致性抽查（README / 三端验证 / 分支矩阵 / 工具链文档）。

机器校验的「承诺」（main = e6563d6 收尾口径；最终 HEAD 含交付报告提交）：

  * README 行数映射：type_traits/atomic/move 的「旧 → 新 行」与当前头文件实际行数一致；
  * 布局：44 个 .hpp / 6 个模块聚合头 / 伞头只包含 6 个模块；
  * 计数：自测 TU 54、ctest 57（54 自测 + 3 gate：gcc_tests / layout_guard / negative_tests）、
    负向 84；
  * GCC 原生测试：README 的 137 = PASS 72 / FAIL-LIB 0 / SKIP-TESTCXX11 32 / SKIP-HARD 33
    与实测 report.json 一致（--gcc-report；缺省时尝试 build/gcc-tests/cxx98/report.json）；
  * 保真度：README 的逐字保留率区间 = port_audit 实测 min/max，结构覆盖 4/4；
  * 三端 0 警告：本机可用编译器（g++ / clang++ / g++9…）× 全部自测 -fsyntax-only 0 warning；
  * 新增文档清单：5 份容器 C++14 分支矩阵 + 跨平台构建 + cxx_tools 工具链 + 三端验证报告，
    均存在且含必需锚点；README 给出全部文档索引；
  * 分支矩阵计数：tree 33 / vector+array 67 / deque 43 / list 44 / 适配器 23（对 GCC 源 grep 复核）；
  * 文档无过期内容：README/docs 不得出现禁用串（el6-only、/home/wpx、honor@、PASS 68、
    负向 57、自测 39、ctest 41、14 自测）；docs 中不得出现低于当前值的 ctest/负向横向量；
  * README/对齐文档点名的关键 API 在头文件中存在。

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
# 收尾口径常量（改代码/文档前先跑本脚本；这些值必须与 README 的承诺一致）
# ---------------------------------------------------------------------------
EXPECT_TESTS = 78            # src/tests/*.cpp（顶层自测 TU）
EXPECT_CTEST_GATES = 4       # gcc_tests / layout_guard / negative_tests / std_deps_guard
EXPECT_NEGATIVE = 216         # src/tests/negative/*.cpp
EXPECT_HEADERS = 86          # src/include/cxx14/**/*.hpp
EXPECT_AGGREGATES = 17        # 模块聚合头
EXPECT_GCC = (137, 72, 0, 32, 33)  # total / PASS / FAIL-LIB / SKIP-CXX11 / SKIP-HARD
EXPECT_RETENTION = (59.7, 84.3)    # port_audit 逐字保留率 min% / max%
EXPECT_AUDIT_OK = 4               # 结构覆盖 OK 的源文件数

# 本轮新增/必须存在的文档 → 必需锚点（用于校验"文档不是空壳且写到了点子上"）
REQUIRED_DOCS = {
    "容器_tree_C++14分支矩阵.md":
        ["stl_tree.h", "__cplusplus", "落地位置", "排版范围：手写代码"],
    "容器_vector_array_C++14分支矩阵.md":
        ["stl_vector.h", "stl_bvector.h", "落地位置", "排版范围：手写代码"],
    "容器_deque_C++14分支矩阵.md":
        ["stl_deque.h", "deque.tcc", "落地位置", "排版范围：手写代码"],
    "容器_list_C++14分支矩阵.md":
        ["stl_list.h", "forward_list.h", "落地位置", "排版范围：手写代码"],
    "容器_stack_queue_C++14分支矩阵.md":
        ["stl_stack.h", "stl_queue.h", "落地位置", "排版范围：手写代码"],
    "跨平台构建_现代编译器兼容.md":
        ["MSYS2", "g++ 16.2", "0 警告", "sys/socket.h", "functional_hash.hpp"],
    "工具链_cxx_tools接入.md":
        ["cxx-ci", "cxx-audit", "cxx-standardize", "config/", "standardize"],
    "el6_gcc44验证.md":
        ["三端", "Windows", "GCC 4.4.7", "g++ 15.2", "124/124"],
    "移植说明.md": ["三端", "排版范围", "third_party 兼容垫片"],
    "负向测试.md": ["124", "NEG-EXPECT", "NEG-LINE"],
    "容器基础设施.md": ["支撑层", "三端"],
    "容器底层结构.md": ["_Rb_tree", "_Hashtable", "三端"],
    "缺陷排查与修复_汇总.md": ["第三轮", "4.1", "vector<bool>"],
    "标准库依赖与可移植性.md":
        ["C++98 标准库", "编译器内建", "libstdc++", "_GLIBCXX_", "__GTHREAD_",
         "CXX14_HAS_ITANIUM_EH", "probe_std_deps.py"],
    "异常传播_ItaniumABI自包含.md":
        ["Itanium", "CXX14_HAS_ITANIUM_EH", "__cxa_", "exception_ptr"],
    "待办事项.md": ["e6563d6", "三端", "本轮收尾完成"],
}

# 文档禁用串（这些是"旧口径/失效路径/旧计数"，任何 README/docs 出现都算文档漂移）
FORBIDDEN_STRINGS = [
    "el6-only", "/home/wpx", "honor@", "PASS 68", "负向 57",
    "自测 39", "ctest 41", "14 自测",
]

# 分支矩阵覆盖的 GCC 源文件 → (含 __cplusplus 的条件数, 文档名)
MATRIX_SOURCES = {
    "bits/stl_tree.h": (33, "容器_tree_C++14分支矩阵.md"),
    "bits/stl_vector.h": (30, "容器_vector_array_C++14分支矩阵.md"),
    "bits/vector.tcc": (12, "容器_vector_array_C++14分支矩阵.md"),
    "bits/stl_bvector.h": (24, "容器_vector_array_C++14分支矩阵.md"),
    "array": (1, "容器_vector_array_C++14分支矩阵.md"),
    "bits/stl_deque.h": (30, "容器_deque_C++14分支矩阵.md"),
    "bits/deque.tcc": (13, "容器_deque_C++14分支矩阵.md"),
    "bits/stl_list.h": (35, "容器_list_C++14分支矩阵.md"),
    "bits/list.tcc": (9, "容器_list_C++14分支矩阵.md"),
    "bits/forward_list.h": (0, "容器_list_C++14分支矩阵.md"),
    "bits/forward_list.tcc": (0, "容器_list_C++14分支矩阵.md"),
    "bits/stl_stack.h": (7, "容器_stack_queue_C++14分支矩阵.md"),
    "bits/stl_queue.h": (12, "容器_stack_queue_C++14分支矩阵.md"),
    "bits/stl_heap.h": (1, "容器_stack_queue_C++14分支矩阵.md"),
}

# 适配器矩阵的"条件项"总数（含 3 个非 __cplusplus 的 include guard）
EXPECT_ADAPTOR_CONDS = 23


def read(p: Path) -> str:
    return p.read_text(encoding="utf-8", errors="replace")


def line_no(text: str, pos: int) -> int:
    return text.count("\n", 0, pos) + 1


def main() -> int:
    ap = argparse.ArgumentParser(description="文档-实现一致性抽查")
    add_common_args(ap)
    ap.add_argument("--gcc-report", default=None,
                    help="GCC 原生测试 report.json（用于核对 137/72/0/32/33）")
    args = ap.parse_args()

    src = Path(args.repo).resolve()
    repo = src.parent
    include, _ = repo_paths(args.repo)
    readme = read(repo / "README.md")
    docs_dir = repo / "docs"
    docs = {p.name: read(p) for p in sorted(docs_dir.glob("*.md"))}
    gcc_source_dir = src / "third_party" / "gcc-6.4" / "include" / "c++" / "6"
    result = ProbeResult("探测项 10：文档-实现一致性（三端 + C++14 分支矩阵收尾口径）")

    # 1. 行数映射：README 的「旧 → 新 行」与当前头文件实际行数
    targets = re.findall(r"(\d+)\s*→\s*\*{0,2}(\d+)\*{0,2}\s*行", readme)
    modules = ["type_traits/type_traits.hpp", "atomic/atomic.hpp", "move/move.hpp"]
    got_lines = []
    for idx, rel in enumerate(modules):
        p = include / "cxx14" / rel
        got = sum(1 for _ in p.open(encoding="utf-8", errors="replace"))
        got_lines.append(got)
        claim = int(targets[idx][1]) if idx < len(targets) else None
        ok = claim is not None and got == claim
        result.add("行数映射", "%s = %d 行（README 承诺 %s）" % (rel, got, claim), ok,
                   "" if ok else "README 行数映射未随代码更新")
    if len(targets) < 3:
        result.add("行数映射", "README 三段「旧→新 行」", False,
                   "只解析到 %d 段（需 type_traits/atomic/move 三段）" % len(targets))

    # 2. 布局：头文件数 / 模块聚合头 / 伞头模块数
    headers = sorted((include / "cxx14").rglob("*.hpp"))
    result.add("布局", "头文件总数 = %d" % EXPECT_HEADERS, len(headers) == EXPECT_HEADERS,
               "实际 %d 个 .hpp" % len(headers))
    aggregates = [p for p in headers
                  if p.parent.name == p.stem and p.parent.name not in ("detail", "cxx14")]
    result.add("布局", "17 个模块聚合头", len(aggregates) == EXPECT_AGGREGATES,
               "实际 %d 个：%s" % (len(aggregates),
                                  [str(p.relative_to(include)) for p in aggregates]))
    umbrella = read(include / "cxx14" / "cxx14.hpp")
    inc_mods = re.findall(r"#include <cxx14/([^/]+)/[^>]+>", umbrella)
    result.add("布局", "伞头只包含 17 个模块（+version）",
               len(set(inc_mods)) == 17, "实际：%s" % sorted(set(inc_mods)))
    result.add("布局", "README 声明「86 个 .hpp」", "86 个 `.hpp`" in readme,
               "" if "86 个 `.hpp`" in readme else "README 未声明头文件总数")

    # 3. 计数：自测 TU / ctest / 负向
    tests = sorted((src / "tests").glob("*.cpp"))
    result.add("计数", "自测 TU = %d" % EXPECT_TESTS, len(tests) == EXPECT_TESTS,
               "实际 %d 个" % len(tests))
    cmake = read(src / "CMakeLists.txt")
    gates = [g for g in ("gcc_tests", "layout_guard", "negative_tests",
                     "std_deps_guard")
             if "add_test(NAME %s" % g in cmake]
    expected_ctest = len(tests) + EXPECT_CTEST_GATES
    result.add("计数", "4 个 ctest gate 齐备", len(gates) == EXPECT_CTEST_GATES,
               "实际：%s" % gates)
    m = re.search(r"ctest[^\n]*?(\d+)/(\d+)", readme)
    readme_ctest = int(m.group(2)) if m else None
    result.add("计数", "README ctest %s vs 实际 %d/%d" %
               (readme_ctest, expected_ctest, expected_ctest),
               readme_ctest == expected_ctest,
               "" if readme_ctest == expected_ctest else "README ctest 数字未同步")
    neg = sorted((src / "tests" / "negative").glob("*.cpp"))
    result.add("计数", "负向用例 = %d" % EXPECT_NEGATIVE, len(neg) == EXPECT_NEGATIVE,
               "实际 %d 个" % len(neg))
    m = re.search(r"negative/`? \*\*(\d+)\*\*", readme)
    readme_neg = int(m.group(1)) if m else None
    result.add("计数", "README 负向 %s vs 实际 %d" % (readme_neg, len(neg)),
               readme_neg == len(neg),
               "" if readme_neg == len(neg) else "README 负向数字未同步")

    # 4. GCC 原生测试四元组：README 承诺 vs 实测 report.json
    m = re.search(r"(\d+) 个测试：PASS (\d+) / FAIL-LIB (\d+) / "
                  r"SKIP（测试源码 C\+\+11）(\d+) / SKIP（硬边界）(\d+)", readme)
    claim = tuple(int(m.group(i)) for i in range(1, 6)) if m else None
    report_path = None
    if args.gcc_report:
        report_path = Path(args.gcc_report)
    elif (repo / "build" / "gcc-tests" / "cxx98" / "report.json").is_file():
        report_path = repo / "build" / "gcc-tests" / "cxx98" / "report.json"
    if claim is None:
        result.add("GCC 原生测试", "README 137 四元组可解析", False,
                   "未找到「137 个测试：PASS 72 / FAIL-LIB 0 / SKIP…」行")
    elif claim[0] != EXPECT_GCC[0]:
        result.add("GCC 原生测试", "README 总数 = 137", False, "解析到 %s" % (claim,))
    elif report_path and report_path.is_file():
        s = json.loads(read(report_path))["summary"]
        actual = (s["total"], s["pass"], s["fail_lib"],
                  s["skip_test_cxx11"], s["skip_hard"])
        result.add("GCC 原生测试",
                   "README %s vs 实测 %s" % (claim, actual),
                   claim == actual,
                   "" if claim == actual else "README 四元组与 report.json 不一致")
    else:
        result.add("GCC 原生测试", "README 四元组 = %s（格式/关系校验）" % (claim,),
                   claim == EXPECT_GCC,
                   "" if claim == EXPECT_GCC else "README 四元组不是收尾基线 %s" % (EXPECT_GCC,))

    # 5. 保真度审计：README 区间 = port_audit 实测 min/max，结构覆盖 4/4
    rc, audit_out = run([sys.executable, str(src / "tools" / "port_audit.py")], timeout=300)
    pcts = [float(x) for x in re.findall(r"(\d+\.\d)%", audit_out)]
    ok_count = audit_out.count(" OK")
    mrange = re.search(r"逐字保留率\s*\*{0,2}([\d.]+)%?~([\d.]+)%", readme)
    claim_lo = float(mrange.group(1)) if mrange else None
    claim_hi = float(mrange.group(2)) if mrange else None
    claim_ok = (rc == 0 and pcts and claim_lo == min(pcts) and claim_hi == max(pcts)
                and ok_count == EXPECT_AUDIT_OK
                and (claim_lo, claim_hi) == EXPECT_RETENTION)
    result.add("保真度审计", "README %s~%s%%、结构覆盖 4/4" % (claim_lo, claim_hi),
               claim_ok, "实测：min=%s max=%s OK=%d rc=%d"
               % (min(pcts) if pcts else None, max(pcts) if pcts else None, ok_count, rc))

    # 6. 三端 0 警告：本机可用编译器 × 全部自测（-fsyntax-only）
    cxxs = compilers()
    def warn_job(item):
        t, cname = item
        rc, out = run([cxxs[cname], "-std=c++98", "-Wall", "-Wextra", "-pedantic",
                       "-I", str(include), "-fsyntax-only", str(t)], timeout=300)
        return t.name, cname, rc, out.count("warning:")
    wrows = parallel_map(warn_job, [(t, c) for c in cxxs for t in tests], args.jobs)
    bad = [r for r in wrows if r[2] != 0 or r[3] != 0]
    result.add("三端 0 警告", "%d 个自测 × %d 编译器（%s）"
               % (len(tests), len(cxxs), ",".join(sorted(cxxs))),
               not bad, "" if not bad else str(bad[:3]))

    # 7. 新增文档清单：存在 + 非空 + 必需锚点
    missing_docs = [n for n in REQUIRED_DOCS if not (docs_dir / n).is_file()]
    result.add("文档清单", "本轮新增/关键文档 %d 份存在" % len(REQUIRED_DOCS),
               not missing_docs, "缺失：%s" % missing_docs if missing_docs else "")
    bad_anchor = []
    for name, anchors in REQUIRED_DOCS.items():
        p = docs_dir / name
        if not p.is_file():
            continue
        txt = docs[name]
        lack = [a for a in anchors if a not in txt]
        if lack or len(txt) < 800:
            bad_anchor.append((name, lack, len(txt)))
    result.add("文档清单", "文档锚点与篇幅", not bad_anchor,
               "；".join("%s 缺 %s（%d 字节）" % b for b in bad_anchor[:4]) if bad_anchor else "")
    index_missing = [n for n in list(REQUIRED_DOCS) if n not in readme]
    result.add("文档清单", "README 文档索引覆盖全部关键文档", not index_missing,
               "README 未索引：%s" % index_missing if index_missing else "")

    # 8. 分支矩阵计数：对 GCC 源 grep 复核，并要求矩阵文档写明该计数
    bad_counts, total_cplusplus = [], {}
    for rel, (expected, doc_name) in MATRIX_SOURCES.items():
        p = gcc_source_dir / rel
        actual = read(p).count("__cplusplus") if p.is_file() else -1
        total_cplusplus.setdefault(doc_name, 0)
        total_cplusplus[doc_name] += max(actual, 0)
        if actual != expected:
            bad_counts.append("%s: 期望 %d 实测 %d" % (rel, expected, actual))
    result.add("分支矩阵", "GCC 源 __cplusplus 计数与矩阵口径", not bad_counts,
               "；".join(bad_counts) if bad_counts else "tree=33 vector+array=67 deque=43 list=44")
    docs_missing_count = []
    for doc_name, total in total_cplusplus.items():
        if total and str(total) not in docs[doc_name]:
            docs_missing_count.append("%s 未写明 %d" % (doc_name, total))
    result.add("分支矩阵", "矩阵文档写明覆盖总数", not docs_missing_count,
               "；".join(docs_missing_count) if docs_missing_count else "")
    # 适配器：23 个条件项（20 个 __cplusplus + 3 个 include guard）
    stack_q = docs["容器_stack_queue_C++14分支矩阵.md"]
    hit = "23" in stack_q and "20" in stack_q
    result.add("分支矩阵", "适配器 23 个条件项（20 __cplusplus + 3 guard）",
               hit, "" if hit else "适配器矩阵未写明 23/20 统计")

    # 9. 文档无过期内容：禁用串 + 低于当前值的 ctest/负向横向量
    hits = []
    scan = {"README.md": readme, **docs}
    for name, txt in scan.items():
        for bad in FORBIDDEN_STRINGS:
            if bad in txt:
                hits.append("%s：禁用串 %r" % (name, bad))
    result.add("文档一致性", "无禁用串（el6-only//home/wpx/旧计数等）", not hits,
               "；".join(hits[:6]) if hits else "")
    stale = []
    for name, txt in docs.items():
        for lineno, line in enumerate(txt.splitlines(), 1):
            if any(w in line for w in ("历史", "当时", "快照", "基线", "改造前")):
                continue
            for pat, cur, kind in ((r"ctest[^|\n]*?(\d+)/(\d+)", expected_ctest, "ctest"),
                                   (r"负向[^|\n]*?(\d+)/(\d+)", len(neg), "负向")):
                for m in re.finditer(pat, line):
                    a, b = int(m.group(1)), int(m.group(2))
                    if a == b and a < cur:
                        stale.append("%s:%d %s 声称 %d/%d < 当前 %d"
                                     % (name, lineno, kind, a, b, cur))
    result.add("文档一致性", "docs 无低于当前值的 ctest/负向横向量", not stale,
               "；".join(stale[:6]) if stale else "")

    # 10. 三端口径与 pad 纪律确实写进文档
    env_tokens = ["g++ 15.2", "g++ 16.2", "GCC 4.4.7", "GCC 9.1.1", "pad"]
    miss_env = [t for t in env_tokens if t not in readme]
    result.add("三端口径", "README 含三端环境与 pad(git-only)", not miss_env,
               "缺：%s" % miss_env if miss_env else "")
    tools_tokens = ["cxx-ci", "cxx-audit", "cxx-standardize", "config/"]
    miss_tools = [t for t in tools_tokens if t not in readme]
    result.add("三端口径", "README 含 cxx_tools 命令与 config/", not miss_tools,
               "缺：%s" % miss_tools if miss_tools else "")
    layout_tokens = ["排版范围", "移植头", "逐字保留率"]
    miss_layout = [t for t in layout_tokens if t not in readme]
    result.add("三端口径", "README 写明排版范围取舍（移植头不重排）", not miss_layout,
               "缺：%s" % miss_layout if miss_layout else "")

    # 11. README/对齐文档点名的关键 API 在头文件中存在
    api_names = [
        "unique_ptr", "shared_ptr", "weak_ptr", "enable_shared_from_this",
        "owner_less", "default_delete", "bad_weak_ptr", "make_shared",
        "allocate_shared", "make_unique", "move_if_noexcept", "exchange",
        "CXX14_ATOMIC_SEQ_CST_ONLY", "compare_exchange_strong", "atomic_flag",
        "atomic_fetch_add", "CXX14_TYPELIST", "typelist", "construct",
        "is_convertible", "_Rb_tree", "_Hashtable", "priority_queue",
        "unordered_map", "forward_list",
    ]
    all_header_text = "\n".join(read(p) for p in headers)
    missing = [n for n in api_names if n not in all_header_text]
    result.add("API 名抽查", "%d 个关键 API/容器名" % len(api_names), not missing,
               "缺失：%s" % missing if missing else "")

    result.print(show_pass=False)
    if not result.failures():
        print("\n结论：README/docs 与实现一致（三端 + C++14 分支矩阵收尾口径，抽查范围内）。")
    return result.exit_code()


if __name__ == "__main__":
    main_guard(main)
