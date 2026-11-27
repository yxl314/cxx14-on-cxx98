#!/usr/bin/env python3
"""探测项 8：GCC 6.4 原生测试集 SKIP 边界挖掘（假 SKIP / 适配器漏改 / 负向缺口）。

做法
    1. 用运行器自身做正常分类，得到 137 个测试的四态；
    2. **强制运行全部 69 个被 SKIP 的测试**（直接调用运行器的 adapt_source +
       run_test，绕过 classify 的 SKIP），观察它们的真实状态：
         - 强制 PASS  → 假 SKIP 候选（C++98 可表达/库已支持，运行器分类过保守）；
         - 强制 FAIL  → 真 C++11 依赖或编译错误（需看错误是否可再机械适配）；
         - 强制 SKIP  → 编译错误被 classify_compile_failure 判为 C++11（真 C++11）。
       对 dg-error 负向测试，强制 PASS（编译通过）意味着「应拒绝却接受」的负向缺口。
    3. 复核 `--no-auto-skip` 是否生效（比较 --list 与 --list --no-auto-skip 输出）。

复跑：
    python3 src/tools/probe/probe_gcc_tests.py --repo src
退出码：0 = 未发现假 SKIP / 负向缺口；1 = 发现（证据打印）。
"""

from __future__ import annotations

import argparse
import importlib.util
import json
import sys
import tempfile
from collections import Counter, OrderedDict
from pathlib import Path

from common import add_common_args, main_guard, run


def load_runner(tools_dir: Path):
    path = tools_dir / "run_gcc_tests.py"
    spec = importlib.util.spec_from_file_location("cxx14_run_gcc_tests", str(path))
    mod = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(mod)
    return mod


def main() -> int:
    ap = argparse.ArgumentParser(description="GCC 原生测试集 SKIP 边界挖掘")
    add_common_args(ap)
    ap.add_argument("--report", default=None,
                    help="已有的 report.json（缺省时现场完整跑一遍运行器）")
    ap.add_argument("--runner-cxx", default="g++",
                    help="运行器/挖掘使用的编译器（el6 可传 g++ 或 /usr/local/bin/g++-9）")
    ap.add_argument("--json-out", default=None, help="挖掘结果 JSON 输出路径")
    args = ap.parse_args()

    src = Path(args.repo).resolve()
    tools_dir = src / "tools"
    mod = load_runner(tools_dir)

    build_root = Path(tempfile.mkdtemp(prefix="cxx14mine-"))
    report = None
    if args.report:
        report = json.loads(Path(args.report).read_text(encoding="utf-8"))
    else:
        rc, out = run([sys.executable, str(tools_dir / "run_gcc_tests.py"),
                       "--profile", "cxx98", "--jobs", str(args.jobs),
                       "--cxx", args.runner_cxx,
                       "--build-dir", str(build_root), "--quiet"], timeout=3600)
        report_path = build_root / "cxx98" / "report.json"
        if not report_path.is_file():
            print("错误：运行器未生成 report.json：\n%s" % out[-1500:], file=sys.stderr)
            return 2
        report = json.loads(report_path.read_text(encoding="utf-8"))

    print("=" * 100)
    print("探测项 8：GCC 6.4 原生测试集 SKIP 边界挖掘")
    print("=" * 100)
    print("正常分类 summary：%s" % report["summary"])

    # ---- 强制运行全部 SKIP 测试 ----
    cases = mod.discover(mod.TESTS_ROOT, mod.DEFAULT_TEST_DIRS, ())
    for c in cases:
        mod.classify(c, auto_skip=True)
    flags = mod.profile_flags("cxx98", args.runner_cxx)
    ctx_build = Path(tempfile.mkdtemp(prefix="cxx14mine-run-"))
    util = mod.build_util_objects("cxx98", flags, args.runner_cxx, ctx_build)
    support = mod.build_support_objects("cxx98", flags, args.runner_cxx, ctx_build)
    ctx = mod.RunContext(args.runner_cxx, flags, util, support, ctx_build, 120)

    rows = []
    for c in cases:
        if not c.skip_category:
            continue
        former_cat, former_reason = c.skip_category, c.skip_reason
        had_dg_error = c.has_dg_error
        c.skip_category = None
        c.skip_reason = None
        r = mod.run_test(c, ctx)
        rows.append({
            "id": c.id,
            "former_cat": former_cat,
            "former_reason": former_reason,
            "mode": c.mode,
            "had_dg_error": had_dg_error,
            "status": r["status"],
            "skip_cat": r.get("skip_category"),
            "detail": (r.get("detail") or "")[:500],
        })
    if args.json_out:
        Path(args.json_out).write_text(json.dumps(rows, ensure_ascii=False, indent=1),
                                       encoding="utf-8")

    by = Counter((r["former_cat"], r["status"]) for r in rows)
    print("\n强制运行 %d 个 SKIP 测试的真实状态：" % len(rows))
    for (cat, status), n in sorted(by.items()):
        print("  %-22s %-8s %d" % (cat, status, n))

    policy_skip = [r for r in rows if "固定 SKIP 并记录" in (r["former_reason"] or "")]
    false_soft = [r for r in rows if r["status"] == "PASS"
                  and not r["had_dg_error"]
                  and r["former_cat"] not in mod.HARD_SKIP_CATEGORIES
                  and r not in policy_skip]
    false_hard = [r for r in rows if r["status"] == "PASS"
                  and not r["had_dg_error"]
                  and r["former_cat"] in mod.HARD_SKIP_CATEGORIES]
    negative_gap = [r for r in rows if r["status"] == "PASS" and r["had_dg_error"]]
    forced_fail = [r for r in rows if r["status"] == "FAIL"]

    def dump(title, items):
        print("\n" + "-" * 100)
        print(title)
        print("-" * 100)
        if not items:
            print("  （无）")
            return
        for r in items:
            print("  %-42s former=%s status=%s" % (r["id"], r["former_cat"], r["status"]))
            if r["detail"]:
                print("      %s" % r["detail"].replace("\n", " ")[:220])

    dump("策略性 SKIP（非假 SKIP，三端一致策略）", policy_skip)
    dump("假 SKIP：软分类（test-cxx11-*）强制运行 PASS", false_soft)
    dump("假 SKIP：硬分类（hard）强制运行 PASS", false_hard)
    dump("负向缺口：dg-error 负向测试强制编译却通过", negative_gap)
    dump("真 C++11 / 其它 FAIL（供边界评估）", forced_fail)

    # ---- --no-auto-skip 是否生效 ----
    print("\n" + "-" * 100)
    print("复核：--no-auto-skip 是否生效（--list 输出对比）")
    print("-" * 100)
    runner = str(tools_dir / "run_gcc_tests.py")
    rc1, list_normal = run([sys.executable, runner, "--list",
                            "--cxx", args.runner_cxx], timeout=300)
    rc2, list_forced = run([sys.executable, runner, "--list", "--no-auto-skip",
                            "--cxx", args.runner_cxx], timeout=300)
    same = list_normal == list_forced
    print("  --list 与 --list --no-auto-skip 输出相同：%s" % same)
    if not same:
        for line in list_forced.splitlines():
            pass
    print("  结论：%s" % ("`--no-auto-skip` 当前不起作用（classify 的所有 SKIP 分支都在"
                         "清除逻辑之前 return，软 SKIP 无法被放行）" if same
                         else "`--no-auto-skip` 生效"))

    findings = false_soft + false_hard + negative_gap
    print("\n" + "=" * 100)
    print("小结：假 SKIP %d 个（软 %d / 硬 %d），负向缺口 %d 个；--no-auto-skip %s。"
          % (len(false_soft) + len(false_hard), len(false_soft), len(false_hard),
             len(negative_gap), "无效" if same else "有效"))
    print("=" * 100)
    return 1 if findings or same else 0


if __name__ == "__main__":
    main_guard(main)
