#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""validate_matrix_plan.py —— task-26 矩阵清单 dry-run 校验器（不构建/不跑测试）。

校验 tools/cross_matrix/matrix_plan.json 与 matrix_plan.md：
  * 数字自洽：有效 92 + 排除 20 = 理论 112；(另有 MSVC 2 单列，不混入 92)
  * 每台设备/编译器/位宽/优化档的分项数量与排除项一致；
  * 组合 id 唯一、必填字段齐全、命令模板完整（无未解析占位符）；
  * 构建方式计数：CMake 60、run_group.py 32；
  * MD 中存在 92 个组合 id 与 112/92/20/2 等关键数字。

用法：
  python3 tools/cross_matrix/validate_matrix_plan.py [--print]

退出码：0 = 全部通过；1 = 不一致。
"""
import json
import os
import re
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
PLAN = os.path.join(HERE, "matrix_plan.json")
MD = os.path.join(HERE, "matrix_plan.md")
ORDER = ["ubuntu26", "ubuntu22", "ubuntu16", "centos6", "win11", "macos", "honor"]
OPT = ["Debug", "O1", "O2", "O3"]
REQUIRED = ["id", "host", "os", "arch", "compiler", "compiler_version", "cxx",
            "bits", "opt", "build_type", "build_method", "build_dir",
            "result_dir", "jobs", "lock", "commands"]
EXCLUDE_EXPECT = {"win11": 4, "macos": 8, "honor": 8}
METHOD_EXPECT = {"cmake": 60, "run_group.py": 32}
PLACEHOLDER = re.compile(r"<[^>\n]{1,60}>|\{[a-zA-Z_][a-zA-Z0-9_]*\}")

errors = []
checks = []


def check(cond, msg):
    checks.append(msg)
    if not cond:
        errors.append(msg)


def main():
    with open(PLAN, "r", encoding="utf-8") as fp:
        p = json.load(fp)
    combos = p["combos"]
    excluded = p["excluded"]
    msvc = p["msvc"]
    md = open(MD, "r", encoding="utf-8").read()

    check(p["theory_combos"] == 112, "理论组合数 = 112")
    check(p["effective_combos"] == 92, "有效组合数 = 92")
    check(p["excluded_combos"] == 20, "排除组合数 = 20")
    check(p["msvc_combos"] == 2, "MSVC 单列 = 2")
    check(len(combos) == 92, "manifest combos 实际 92 条")
    check(len(excluded) == 20, "manifest excluded 实际 20 条")
    check(len(msvc) == 2, "manifest msvc 实际 2 条")
    check(p["effective_combos"] + p["excluded_combos"] == p["theory_combos"],
          "92 + 20 = 112 自洽")
    check(len(combos) + len(excluded) == p["theory_combos"],
          "combos(92)+excluded(20) = 理论(112)")

    # 组合唯一性与分项
    ids = [c["id"] for c in combos]
    check(len(ids) == len(set(ids)), "组合 id 唯一")
    per = {}
    for host in ORDER:
        for comp in ("gcc", "clang"):
            for bits in (64, 32):
                for opt in OPT:
                    per[(host, comp, bits, opt)] = 0
    for c in combos:
        key = (c["host"], c["compiler"], c["bits"], c["opt"])
        check(key in per, "组合在理论网格内：%s" % c["id"])
        if key in per:
            per[key] += 1
    exc = [(e["host"], e["compiler"], e["bits"], e["opt"]) for e in excluded]
    check(len(exc) == len(set(exc)), "排除项唯一")
    for key, n in per.items():
        want = 0 if key in exc else 1
        check(n == want, "格 %s 数量 %d（期望 %d）" % (str(key), n, want))

    # 每台设备排除数一致
    for host, want in EXCLUDE_EXPECT.items():
        got = len([e for e in excluded if e["host"] == host])
        check(got == want, "%s 排除 %d（期望 %d）" % (host, got, want))
    check(sum(EXCLUDE_EXPECT.values()) == 20, "排除分项合计 20")

    # 方法计数 + 必填/命令完整性
    methods = {}
    for c in combos:
        methods[c["build_method"]] = methods.get(c["build_method"], 0) + 1
        for f in REQUIRED:
            check(f in c, "组合 %s 含字段 %s" % (c.get("id", "?"), f))
        cmds = c.get("commands") or {}
        need = ["stage", "lock", "configure", "build", "test", "collect"] \
            if c["build_method"] == "cmake" else ["stage", "lock", "run", "test", "collect"]
        for k in need:
            v = cmds.get(k)
            check(bool(v), "组合 %s 有命令 %s" % (c["id"], k))
            if isinstance(v, list):
                check(all(isinstance(x, str) and x for x in v),
                      "组合 %s 命令列表 %s 非空" % (c["id"], k))
                v = " ".join(v)
            if isinstance(v, str) and v:
                m = PLACEHOLDER.search(v)
                check(m is None, "组合 %s 命令 %s 无未解析占位符（发现 %r）"
                      % (c["id"], k, m.group(0) if m else ""))
        # 关键字段口径
        check(c["bits"] in (64, 32), "组合 %s 位宽合法" % c["id"])
        check(c["opt"] in OPT, "组合 %s 优化档合法" % c["id"])
        check((c["build_type"] == "Debug") == (c["opt"] == "Debug"),
              "组合 %s 构建类型与优化档一致" % c["id"])
        check(c["cxx"] in ("g++", "clang++") or c["cxx"].endswith(("g++", "g++.exe", "clang++", "clang++.exe", "g++-14")),
              "组合 %s cxx 可执行名合法" % c["id"])
    for m, want in METHOD_EXPECT.items():
        check(methods.get(m, 0) == want, "构建方式 %s 数量 %d（期望 %d）" % (m, methods.get(m, 0), want))

    # 排除原因非空且与 P28 一致（关键词）
    for e in excluded:
        check(bool(e.get("reason")), "排除 %s 有原因" % e["id"])
        if "win11" == e["host"]:
            check("clang" in e["reason"] and ("32" in e["reason"] or "-m32" in e["reason"]), "win11 排除原因=clang32")
        elif "macos" == e["host"]:
            check("i386" in e["reason"] or "32" in e["reason"], "macos 排除原因=32 位不存在")
        elif "honor" == e["host"]:
            check("m32" in e["reason"] or "32" in e["reason"], "honor 排除原因=aarch64 无 32 位")

    # MSVC 单列
    check({m["id"] for m in msvc} == {"win11-msvc-x64", "win11-msvc-x86"}, "MSVC id = win11-msvc-x64/x86")
    for m in msvc:
        check(m.get("commands", {}).get("run"), "MSVC %s 有命令" % m["id"])
        check("不混入" in m.get("reason", ""), "MSVC %s 注明不混入 92" % m["id"])

    # MD 一致性：92 个 id、关键数字
    missing = [i for i in ids if ("`%s`" % i) not in md]
    check(not missing, "MD 逐项列出全部 92 个组合 id（缺 %d 个）" % len(missing))
    for token in ("112", "92", "20", "2"):
        check(token in md, "MD 含关键数字 %s" % token)
    check("run_group.py" in md and "Unix Makefiles" in md and "aarch64" in md,
          "MD 含 run_group/macOS Unix Makefiles/honor aarch64 说明")
    check(md.count("| `") >= 92, "MD 表格行 >= 92（实际 %d）" % md.count("| `"))
    check("flock" in md, "MD 含每机锁与串行规则")

    # 汇总
    print("== 矩阵清单 dry-run 校验 ==")
    print("理论 %d = 有效 %d + 排除 %d（MSVC 单列 %d，不混入）"
          % (p["theory_combos"], len(combos), len(excluded), len(msvc)))
    print("构建方式：CMake %d + run_group.py %d = %d"
          % (methods.get("cmake", 0), methods.get("run_group.py", 0),
             methods.get("cmake", 0) + methods.get("run_group.py", 0)))
    print("各设备有效组合：" + "，".join(
        "%s=%d" % (h, len([c for c in combos if c["host"] == h])) for h in ORDER))
    print("校验项 %d，失败 %d" % (len(checks), len(errors)))
    if errors:
        print("\nFAIL 明细：")
        for e in errors[:40]:
            print("  - " + e)
        return 1
    print("PASS：命令模板完整、数字自洽、排除原因与 P28 一致（未构建/未跑测试）")

    if "--print" in sys.argv:
        print("\n== dry-run 示例命令（仅打印，不执行）==")
        seen = set()
        for c in combos:
            if c["build_method"] in seen:
                continue
            seen.add(c["build_method"])
            print("[%s] %s" % (c["build_method"], c["id"]))
            for k, v in c["commands"].items():
                if isinstance(v, list):
                    for x in v:
                        print("  %s: %s" % (k, x))
                else:
                    print("  %s: %s" % (k, v))
            print("")
        print("[msvc] %s\n  %s" % (msvc[0]["id"], msvc[0]["commands"]["run"]))
    return 0


if __name__ == "__main__":
    sys.exit(main())
