#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""run_all.py —— 零容忍门禁统一运行器（一条命令跑全部 gate 与 selftest）。

背景
    零存量 / 零白名单 / 零藏身点：门禁只有一条可执行命令才有意义。本运行器把
    现有门禁脚本聚合起来，逐个真实执行、逐项输出 PASS/FAIL 与违规数；任何一项
    违规、未覆盖平台、缺工具、缺门禁脚本、超时、输出无法确认通过，总退出码一律
    为 1。当前 main 仍有存量违规，本命令必须真实 FAIL（不得退出 0）。

聚合的门禁（固定清单）
    src/tools/platform_guard.py            --gate
    src/tools/layer_guard.py               --gate
    src/tools/api_guard.py                 --gate
    src/tools/cpd_guard.py                 --gate
    src/tools/guards/module_guard.py       --gate
    src/tools/guards/raw_guard.py          --gate
    src/tools/guards/config_check.py       --gate（配置盘点/零白名单一致性）
    src/tools/check_layout.py              --repo <repo>/src
    另外：src/tools/**/*_guard.py 中尚未列入固定清单的门禁脚本（例如
    module_api_guard.py）会被自动发现并纳入。module_api_guard 属于必纳入的
    自动门禁：脚本缺失、缺工具、未验证一律 FAIL，不能 N/A PASS。纳入的门禁
    同样零容忍，必须有明确 PASS 摘要，否则判 FAIL（不静默当 PASS）。

零容忍口径（无 allow/baseline/skip 参数，本文件也不读取任何豁免文件）
    * 任一门禁非 0 退出：FAIL；
    * 门禁退出 0 但输出报告违规数 > 0 或未覆盖平台 > 0：FAIL（不一致按 FAIL）；
    * 门禁退出 0 但输出没有明确 PASS 证据（无法确认真的检查过）：FAIL；
    * 门禁脚本不存在 / 解释器无法启动 / 超时：FAIL；
    * 缺 clang-query、pmd 等外部工具时门禁自身退出 2（环境失败）：FAIL。

用法
    python3 src/tools/guards/run_all.py
    python3 src/tools/guards/run_all.py --selftest
    python3 src/tools/guards/run_all.py --repo . --json /tmp/gates.json

    --repo 接受仓库根或 src 目录；缺省按本脚本位置自动推导仓库根。
    --selftest 只跑各门禁的合成自检（gate 的 --selftest 接口）以及运行器自身的
    零容忍负向自检（config_check 失败注入 / 缺脚本 / 缺工具 / 未覆盖平台 /
    无 PASS 证据 / 无放行参数），不跑真实扫描。

退出码
    0 = 全部门禁真实 PASS / 自检全部通过；
    1 = 任一 FAIL（违规 / 未覆盖平台 / 缺工具 / 缺脚本 / 超时 / 无法确认）；
    2 = 用法错误或无法定位仓库（不产生任何“通过”结论）。
"""

from __future__ import print_function

import argparse
import glob
import json
import os
import re
import shutil
import subprocess
import sys
import tempfile
import time

HERE = os.path.dirname(os.path.abspath(__file__))
DEFAULT_REPO = os.path.normpath(os.path.join(HERE, "..", "..", ".."))

GATE_TIMEOUT = 1800      # 单个门禁上限（秒）
SELFTEST_TIMEOUT = 1800  # 单个 selftest 上限（秒）

# argparse 未知参数（例如 --allow/--baseline/--skip/--waiver）直接报错退出 2：
# 运行器不提供任何放行参数。


# ---------------------------------------------------------------------------
# 解析各门禁输出：违规数 / 未覆盖平台数 / 是否有明确 PASS 证据
# ---------------------------------------------------------------------------
class ParseResult(object):
    def __init__(self, violations=None, parts=None, evidence_ok=False,
                 uncovered=0, note=""):
        self.violations = violations      # 主违规数；None = 无法解析
        self.parts = parts or []          # [(标签, 数字), ...] 明细
        self.evidence_ok = bool(evidence_ok)  # 输出里是否有明确 PASS 证据
        self.uncovered = uncovered        # 未覆盖平台规则数（>0 必须 FAIL）
        self.note = note


def _search_int(pattern, text):
    m = re.search(pattern, text)
    return int(m.group(1)) if m else None


def parse_platform_guard(out):
    """platform_guard：违规合计 N 处 / 小结：K 项，FAIL M 项。"""
    violations = _search_int(r"违规合计\s+(\d+)\s*处", out)
    summary_pass = re.search(r"小结：\d+ 项，FAIL 0 项", out) is not None
    parts = [("违规", violations)] if violations is not None else []
    return ParseResult(violations, parts,
                       evidence_ok=(summary_pass and violations == 0))


def parse_layer_guard(out):
    """layer_guard：小结：PASS/FAIL（头文件 N，违规 M，悬空 K）。"""
    m = re.search(r"小结：(PASS|FAIL)（头文件\s*(\d+)，违规\s*(\d+)，"
                  r"悬空\s*(\d+)）", out)
    if not m:
        return ParseResult()
    violations, missing = int(m.group(3)), int(m.group(4))
    total = violations + missing
    return ParseResult(total, [("违规", violations), ("悬空", missing)],
                       evidence_ok=(m.group(1) == "PASS" and total == 0))


def parse_api_guard(out):
    """api_guard：小结：PASS/FAIL（违规 M，未覆盖平台规则 K）。"""
    m = re.search(r"小结：(PASS|FAIL)（违规\s*(\d+)，未覆盖平台规则\s*"
                  r"(\d+)）", out)
    if not m:
        return ParseResult()
    violations, uncovered = int(m.group(2)), int(m.group(3))
    return ParseResult(violations,
                       [("违规", violations), ("未覆盖平台", uncovered)],
                       evidence_ok=(m.group(1) == "PASS" and violations == 0
                                    and uncovered == 0),
                       uncovered=uncovered)


def parse_cpd_guard(out):
    """cpd_guard：小结：PASS/FAIL（克隆组 N，actionable M）。"""
    m = re.search(r"小结：(PASS|FAIL)（克隆组\s*(\d+)，actionable\s*(\d+)）",
                  out)
    if not m:
        return ParseResult()
    groups, actionable = int(m.group(2)), int(m.group(3))
    return ParseResult(actionable,
                       [("actionable", actionable), ("克隆组", groups)],
                       evidence_ok=(m.group(1) == "PASS" and actionable == 0))


def parse_summary_guard(out):
    """module_guard/raw_guard/module_api_guard：SUMMARY violations=N + GATE PASS。"""
    violations = _search_int(r"SUMMARY violations=(\d+)", out)
    parts = [("违规", violations)] if violations is not None else []
    return ParseResult(violations, parts,
                       evidence_ok=("GATE PASS" in out and violations == 0))


def parse_check_layout(out):
    """check_layout：PASS 时输出「布局合规」；FAIL 时输出「违规 N 项」。"""
    violations = _search_int(r"违规\s+(\d+)\s*项", out)
    if violations is None and "布局合规" in out:
        violations = 0
    parts = [("违规", violations)] if violations is not None else []
    return ParseResult(violations, parts,
                       evidence_ok=("布局合规" in out and violations == 0))


def parse_config_check(out):
    """config_check：配置盘点/零白名单一致性门禁。

    PASS 输出「[config_check] PASS：N 项检查；...」；
    FAIL 输出「[config_check] FAIL：N 项检查，M 个不一致」。
    无法解析出统计时按 FAIL 处理（不当作 PASS）。
    """
    m = re.search(r"\[config_check\] FAIL：(\d+) 项检查，(\d+) 个不一致", out)
    if m:
        checks, bad = int(m.group(1)), int(m.group(2))
        return ParseResult(bad, [("不一致", bad), ("检查项", checks)],
                           evidence_ok=False)
    m = re.search(r"\[config_check\] PASS：(\d+) 项检查", out)
    if m:
        return ParseResult(0, [("不一致", 0), ("检查项", int(m.group(1)))],
                           evidence_ok=True)
    if re.search(r"\[config_check\] PASS", out):
        return ParseResult(0, [], evidence_ok=True)
    m = re.search(r"\[config_check\] FAIL：(\d+) 项检查", out)
    if m:
        return ParseResult(None, [("检查项", int(m.group(1)))])
    return ParseResult()


def parse_discovered_guard(out):
    """自动纳入口径：SUMMARY violations=N / GATE PASS / 小结：PASS。

    没有明确 PASS 摘要或统计数字的“退出 0”不当作通过——无法确认即 FAIL。
    """
    violations = _search_int(r"SUMMARY violations=(\d+)", out)
    if violations is None:
        violations = _search_int(r"(?:违规合计|违规命中|违规数|violations)"
                                 r"[^0-9]{0,6}(\d+)", out)
    uncovered = _search_int(r"未覆盖平台规则\s*[:：]?\s*(\d+)", out)
    if uncovered is None:
        uncovered = 0
    evidence = (("GATE PASS" in out) or ("小结：PASS" in out)
                or ("SELFTEST PASS" in out))
    parts = [("违规", violations)] if violations is not None else []
    return ParseResult(violations, parts,
                       evidence_ok=(evidence and violations == 0),
                       uncovered=uncovered)


# ---------------------------------------------------------------------------
# 门禁清单：固定 8 项 + 自动发现其它 *_guard.py（module_api_guard 必纳入）
# ---------------------------------------------------------------------------
def _gate(name, script_rel, repo_kind, parser, gate_args=None,
          selftest_args=None):
    return {
        "name": name,
        "script": os.path.normpath(script_rel),
        "repo_kind": repo_kind,             # "src" = --repo <repo>/src
        "gate_args": gate_args or [],
        "selftest_args": selftest_args,
        "parser": parser,
        "required": True,
        "auto": False,
    }


REQUIRED_GATES = [
    _gate("platform_guard", "tools/platform_guard.py", "src",
          parse_platform_guard, ["--gate"], ["--selftest"]),
    _gate("layer_guard", "tools/layer_guard.py", "src",
          parse_layer_guard, ["--gate"], ["--selftest"]),
    _gate("api_guard", "tools/api_guard.py", "src",
          parse_api_guard, ["--gate"], ["--selftest"]),
    _gate("cpd_guard", "tools/cpd_guard.py", "src",
          parse_cpd_guard, ["--gate"], ["--selftest"]),
    _gate("module_guard", "tools/guards/module_guard.py", "root",
          parse_summary_guard, ["--gate"], ["--selftest"]),
    _gate("raw_guard", "tools/guards/raw_guard.py", "root",
          parse_summary_guard, ["--gate"], ["--selftest"]),
    # config_check：配置盘点/零白名单一致性（--gate；repo 根传参）。
    # 任何不一致即 FAIL，不能因“整改期工具”被排除或 N/A 放行。
    _gate("config_check", "tools/guards/config_check.py", "root",
          parse_config_check, ["--gate"], None),
    # check_layout 没有 --gate（默认即门禁）也没有 --selftest，按正确参数调用。
    _gate("check_layout", "tools/check_layout.py", "src",
          parse_check_layout, [], None),
]

# 必纳入的自动发现门禁：存在则自动发现；缺失也必须补 FAIL 记录（不能 N/A PASS）。
REQUIRED_AUTO_GATES = [
    {
        "name": "module_api_guard",
        "script": "tools/guards/module_api_guard.py",
        "repo_kind": "root",
        "gate_args": ["--gate"],
        "selftest_args": ["--selftest"],
        "parser": parse_discovered_guard,
        "required": False,
        "auto": True,
    },
]


def discover_extra_gates(src_root):
    """自动发现固定清单之外的 *_guard.py（含 module_api_guard.py）。

    搜索 src/tools/*_guard.py 与 src/tools/guards/*_guard.py：
      * src/tools/ 下的一级工具约定 --repo <repo>/src；
      * src/tools/guards/ 下的守卫约定 --repo <repo>。
    """
    known = set()
    for spec in REQUIRED_GATES:
        known.add(os.path.normpath(os.path.join(src_root, spec["script"])))
    extras = []
    for sub_rel, repo_kind in (("tools", "src"),
                               ("tools/guards", "root")):
        sub = os.path.join(src_root, sub_rel)
        if not os.path.isdir(sub):
            continue
        for path in sorted(glob.glob(os.path.join(sub, "*_guard.py"))):
            path = os.path.normpath(path)
            if path in known:
                continue
            known.add(path)
            name = os.path.splitext(os.path.basename(path))[0]
            extras.append({
                "name": name,
                "script": os.path.relpath(path, src_root),
                "repo_kind": repo_kind,
                "gate_args": ["--gate"],
                "selftest_args": ["--selftest"],
                "parser": parse_discovered_guard,
                "required": False,
                "auto": True,
            })
    return extras


def ensure_required_auto_gates(extras):
    """必纳入自动门禁缺失时补一个“缺脚本”条目：缺失=FAIL，绝不静默或 N/A PASS。

    脚本存在性由 evaluate_gate/evaluate_selftest 统一判定，这里只负责登记。
    """
    names = set(spec["name"] for spec in extras)
    for spec in REQUIRED_AUTO_GATES:
        if spec["name"] in names:
            continue
        extras.append(dict(spec))
    return extras


# ---------------------------------------------------------------------------
# 执行
# ---------------------------------------------------------------------------
def child_env():
    env = dict(os.environ)
    env.setdefault("PYTHONIOENCODING", "utf-8")
    env.setdefault("PYTHONUTF8", "1")
    return env


def run_command(cmd, cwd, timeout):
    """执行命令，返回 (rc 或 None, 合并输出, 耗时秒)。rc=None 表示没跑起来/超时。"""
    t0 = time.time()
    try:
        proc = subprocess.run(
            cmd, cwd=cwd, stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
            timeout=timeout, env=child_env())
        rc = proc.returncode
        out = proc.stdout.decode("utf-8", "replace")
    except subprocess.TimeoutExpired as exc:
        rc = None
        out = "TIMEOUT after %ss: %s\n%s" % (
            timeout, " ".join(cmd),
            (exc.output or b"").decode("utf-8", "replace")
            if isinstance(exc.output, bytes) else (exc.output or ""))
    except OSError as exc:
        rc = None
        out = "OSError: %s\n命令：%s" % (exc, " ".join(cmd))
    return rc, out, time.time() - t0


def evaluate_gate(spec, src_root, repo_root):
    """真实执行一个门禁并给出零容忍判定。"""
    script = os.path.normpath(os.path.join(src_root, spec["script"]))
    repo_arg = repo_root if spec["repo_kind"] == "root" else src_root
    result = {
        "name": spec["name"],
        "script": os.path.relpath(script, repo_root),
        "auto": bool(spec.get("auto")),
        "status": "FAIL",
        "reason": "",
        "rc": None,
        "violations": None,
        "parts": [],
        "uncovered": 0,
        "seconds": 0.0,
        "cmd": "",
        "output": "",
    }

    if not os.path.isfile(script):
        result["reason"] = "缺门禁脚本：%s（不当作 PASS）" % result["script"]
        result["cmd"] = "(missing) %s" % result["script"]
        result["status"] = "FAIL"
        return result

    cmd = [sys.executable, script, "--repo", repo_arg] + spec["gate_args"]
    result["cmd"] = " ".join(
        [os.path.basename(sys.executable)] + cmd[1:])
    rc, out, seconds = run_command(cmd, repo_root, GATE_TIMEOUT)
    result["rc"] = rc
    result["output"] = out
    result["seconds"] = round(seconds, 2)

    parsed = spec["parser"](out)
    result["violations"] = parsed.violations
    result["parts"] = parsed.parts
    result["uncovered"] = parsed.uncovered

    if rc is None:
        result["status"] = "FAIL"
        result["reason"] = "无法执行或超时（缺工具/缺环境不当作 PASS）"
        return result
    if rc != 0:
        result["status"] = "FAIL"
        if rc == 2:
            result["reason"] = ("环境/用法失败 rc=2（缺工具或输入错误，"
                                "不当作 PASS）")
        else:
            result["reason"] = "门禁失败 rc=%d" % rc
        if parsed.violations is not None and parsed.violations > 0:
            result["reason"] += "；违规 %d" % parsed.violations
        if parsed.uncovered > 0:
            result["reason"] += "；未覆盖平台规则 %d（必须 FAIL）" % (
                parsed.uncovered)
        return result

    # rc == 0：仍要做零容忍一致性校验，任一不满足都 FAIL。
    if parsed.violations is None:
        result["status"] = "FAIL"
        result["reason"] = "退出 0 但输出无违规统计，无法确认通过（不当作 PASS）"
        return result
    if parsed.violations > 0:
        result["status"] = "FAIL"
        result["reason"] = ("退出 0 但报告违规 %d > 0（不一致按 FAIL）"
                            % parsed.violations)
        return result
    if parsed.uncovered > 0:
        result["status"] = "FAIL"
        result["reason"] = "退出 0 但存在未覆盖平台规则 %d（必须 FAIL）" % (
            parsed.uncovered)
        return result
    if not parsed.evidence_ok:
        result["status"] = "FAIL"
        result["reason"] = ("退出 0 但输出没有明确 PASS 证据，无法确认真的检查过"
                            "（不当作 PASS）")
        return result

    result["status"] = "PASS"
    result["reason"] = "真实 PASS"
    return result


def evaluate_selftest(spec, src_root, repo_root):
    """执行一个门禁的 --selftest；仅 rc==0 且输出有自检通过证据才算 PASS。"""
    script = os.path.normpath(os.path.join(src_root, spec["script"]))
    result = {
        "name": spec["name"],
        "script": os.path.relpath(script, repo_root),
        "auto": bool(spec.get("auto")),
        "status": "FAIL",
        "reason": "",
        "rc": None,
        "violations": None,
        "parts": [],
        "uncovered": 0,
        "seconds": 0.0,
        "cmd": "",
        "output": "",
    }
    if not os.path.isfile(script):
        result["reason"] = "缺门禁脚本：%s" % result["script"]
        result["cmd"] = "(missing) %s" % result["script"]
        return result

    cmd = [sys.executable, script] + list(spec["selftest_args"])
    result["cmd"] = " ".join([os.path.basename(sys.executable)] + cmd[1:])
    rc, out, seconds = run_command(cmd, repo_root, SELFTEST_TIMEOUT)
    result["rc"] = rc
    result["output"] = out
    result["seconds"] = round(seconds, 2)

    if rc is None:
        result["reason"] = "无法执行或超时（缺工具不当作 PASS）"
        return result
    if rc == 2:
        result["reason"] = "环境/用法失败 rc=2（缺工具或输入错误）"
        return result
    if rc != 0:
        result["reason"] = "selftest 失败 rc=%d" % rc
        return result
    if re.search(r"SELFTEST PASS|\bPASS\b", out) is None:
        result["reason"] = ("selftest 退出 0 但输出没有 PASS 证据，"
                            "无法确认通过（不当作 PASS）")
        return result
    result["status"] = "PASS"
    result["reason"] = "自检 PASS"
    return result


# ---------------------------------------------------------------------------
# 运行器零容忍负向自检（--selftest 的一部分）
# ---------------------------------------------------------------------------
def _write_text(path, text):
    parent = os.path.dirname(path)
    if parent and not os.path.isdir(parent):
        os.makedirs(parent)
    with open(path, "w", encoding="utf-8") as fh:
        fh.write(text)


def _fake_gate_spec(name, script):
    return {
        "name": name,
        "script": os.path.normpath(script),
        "repo_kind": "root",
        "gate_args": ["--gate"],
        "selftest_args": None,
        "parser": parse_discovered_guard,
        "required": False,
        "auto": True,
    }


def _rejects_forbidden_args():
    """运行器不得接受任何放行参数：传入必须被 argparse 拒绝（退出 2）。"""
    for bad in ("--" + "allow", "--" + "baseline", "--" + "skip",
                "--" + "waiver", "--" + "exempt"):
        try:
            main([bad, "x"])
        except SystemExit as exc:
            if exc.code != 2:
                return False
        else:
            return False
    return True


def run_runner_selftests(src_root, repo_root):
    """零容忍负向自检：证明失败注入/缺脚本/缺工具/未覆盖/无证据/放行参数都 FAIL。

    用临时合成树把失败注入到与真实门禁相同的执行（evaluate_gate）和判定路径，
    断言运行器一律 FAIL；任何一项被当成 PASS 都说明存在放行分支。
    """
    checks = []
    tmp = tempfile.mkdtemp(prefix="run-all-selftest-")
    try:
        # A) config_check 失败注入：临时仓库缺配置文件 -> 真实 config_check rc=1
        bad_repo = os.path.join(tmp, "bad-repo")
        os.makedirs(os.path.join(bad_repo, "src", "include", "cxx14"))
        config_spec = {
            "name": "config_check(失败注入)",
            "script": "tools/guards/config_check.py",
            "repo_kind": "root",
            "gate_args": ["--gate"],
            "selftest_args": None,
            "parser": parse_config_check,
            "required": True,
            "auto": False,
        }
        res = evaluate_gate(config_spec, src_root, bad_repo)
        checks.append((
            "config_check 失败注入必须判 FAIL",
            res["status"] == "FAIL" and res["rc"] == 1
            and (res["violations"] or 0) > 0,
            "status=%s rc=%s 不一致=%s reason=%s"
            % (res["status"], res["rc"], res["violations"], res["reason"])))

        # B) 缺脚本注入：config_check 脚本不存在 -> FAIL（不是 N/A/PASS）
        fake_src = os.path.join(tmp, "fake-src")
        os.makedirs(fake_src)
        res = evaluate_gate(config_spec, fake_src, bad_repo)
        checks.append((
            "缺门禁脚本必须判 FAIL",
            res["status"] == "FAIL" and "缺门禁脚本" in res["reason"],
            "status=%s reason=%s" % (res["status"], res["reason"])))

        # C) 缺工具/环境失败注入：合成 guard 以 rc=2 退出 -> FAIL
        tool_missing = os.path.join(tmp, "fake-tools",
                                    "tool_missing_guard.py")
        _write_text(tool_missing,
                    "import sys\n"
                    "print('[fake] ERROR: 未找到 clang-query/pmd（环境失败）')\n"
                    "sys.exit(2)\n")
        res = evaluate_gate(_fake_gate_spec("缺工具注入", tool_missing), tmp, tmp)
        checks.append((
            "缺工具/环境失败必须判 FAIL",
            res["status"] == "FAIL" and res["rc"] == 2,
            "status=%s rc=%s reason=%s"
            % (res["status"], res["rc"], res["reason"])))

        # D) 未覆盖平台注入：rc=0 但输出「未覆盖平台规则：1」-> FAIL
        uncovered_gate = os.path.join(tmp, "uncovered_guard.py")
        _write_text(uncovered_gate,
                    "print('SUMMARY violations=0')\n"
                    "print('GATE PASS: 0 violation(s)')\n"
                    "print('未覆盖平台规则：1')\n"
                    "raise SystemExit(0)\n")
        res = evaluate_gate(_fake_gate_spec("未覆盖注入", uncovered_gate),
                            tmp, tmp)
        checks.append((
            "未覆盖平台即使退出 0 也必须 FAIL",
            res["status"] == "FAIL" and res["uncovered"] == 1,
            "status=%s uncovered=%s reason=%s"
            % (res["status"], res["uncovered"], res["reason"])))

        # E) 无 PASS 证据注入：rc=0 但输出无统计/无 PASS 摘要 -> FAIL
        silent_gate = os.path.join(tmp, "silent_guard.py")
        _write_text(silent_gate, "raise SystemExit(0)\n")
        res = evaluate_gate(_fake_gate_spec("无证据注入", silent_gate), tmp, tmp)
        checks.append((
            "退出 0 但无 PASS 证据必须 FAIL",
            res["status"] == "FAIL",
            "status=%s reason=%s" % (res["status"], res["reason"])))

        # F) config_check PASS 注入：同步完成后必须能识别为 PASS（不永久红）
        pass_gate = os.path.join(tmp, "config_pass_guard.py")
        _write_text(pass_gate,
                    "print('[config_check] PASS：6878 项检查；18 模块 / 158 头；"
                    "放行机制已全部拆除')\n"
                    "raise SystemExit(0)\n")
        pass_spec = {
            "name": "config_check(PASS注入)",
            "script": pass_gate,
            "repo_kind": "root",
            "gate_args": ["--gate"],
            "selftest_args": None,
            "parser": parse_config_check,
            "required": False,
            "auto": True,
        }
        res = evaluate_gate(pass_spec, tmp, tmp)
        checks.append((
            "config_check PASS 输出必须识别为 PASS",
            res["status"] == "PASS",
            "status=%s reason=%s" % (res["status"], res["reason"])))

        # G) 无放行参数：--allow/--baseline/--skip/--waiver/--exempt 必须被拒绝
        checks.append((
            "无 allow/baseline/skip 放行参数",
            _rejects_forbidden_args(), "放行参数未被 argparse 拒绝"))
    finally:
        shutil.rmtree(tmp, ignore_errors=True)

    print("")
    print("=" * 72)
    print("运行器零容忍负向自检（失败注入；任一项被当 PASS => 总 rc=1）")
    failed = 0
    for name, ok, detail in checks:
        print("  %-42s %s" % (name, "PASS" if ok else "FAIL"))
        if not ok:
            failed += 1
            print("     %s" % detail)
    print("  合计：PASS %d / FAIL %d" % (len(checks) - failed, failed))
    return checks


# ---------------------------------------------------------------------------
# 输出 / 汇总
# ---------------------------------------------------------------------------
def format_parts(parts):
    if not parts:
        return ""
    return "，".join("%s %s" % (label, ("?" if value is None else value))
                    for label, value in parts)


def print_gate_block(spec, result, index, total):
    print("")
    print("-" * 72)
    print("[%d/%d] %s%s" % (index, total, result["name"],
                           "（自动纳入）" if result["auto"] else ""))
    print("  命令：%s" % result["cmd"])
    status = result["status"]
    detail = format_parts(result["parts"])
    line = "  状态：%s" % status
    if detail:
        line += "  （%s）" % detail
    line += "  rc=%s  耗时 %ss" % (result["rc"], result["seconds"])
    print(line)
    if status != "PASS":
        print("  原因：%s" % result["reason"])
    print("  --- 门禁真实输出 ---")
    for line in (result["output"] or "(无输出)").splitlines():
        print("  " + line)
    print("  --- 输出结束 ---")


def execute_all(specs, src_root, repo_root, mode):
    results = []
    total = len(specs)
    for i, spec in enumerate(specs, 1):
        if mode == "selftest" and not spec.get("selftest_args"):
            print("")
            print("-" * 72)
            print("[%d/%d] %s" % (i, total, spec["name"]))
            print("  状态：N/A（该门禁未提供 --selftest 接口，不参与自检聚合；"
                  "N/A 不计 PASS，配置类失败路径由运行器负向自检覆盖）")
            results.append({
                "name": spec["name"],
                "script": os.path.relpath(
                    os.path.join(src_root, spec["script"]), repo_root),
                "auto": bool(spec.get("auto")),
                "status": "N/A",
                "reason": "无 --selftest 接口",
                "rc": None,
                "violations": None,
                "parts": [],
                "uncovered": 0,
                "seconds": 0.0,
                "cmd": "",
                "output": "",
            })
            continue
        if mode == "selftest":
            result = evaluate_selftest(spec, src_root, repo_root)
        else:
            result = evaluate_gate(spec, src_root, repo_root)
        results.append(result)
        print_gate_block(spec, result, i, total)
        sys.stdout.flush()
    return results


def summarize(results, mode, extras, notes, runner_checks=None):
    print("")
    print("=" * 72)
    if mode == "selftest":
        print("自检汇总（零容忍；任一门禁自检失败 => 总 rc=1）")
    else:
        print("门禁汇总（零容忍；任一 FAIL/未覆盖/缺工具 => 总 rc=1）")
    print("  %-22s %-5s %-22s %s" % ("门禁", "状态", "违规统计", "原因"))
    for result in results:
        stats = format_parts(result["parts"]) if mode != "selftest" else ""
        print("  %-22s %-5s %-22s %s" % (
            result["name"], result["status"], stats,
            "" if result["status"] in ("PASS", "N/A") else result["reason"]))
    if mode != "selftest":
        for note in notes:
            print("  说明：%s" % note)
        if extras:
            print("  自动纳入：%s" % "、".join(e["name"] for e in extras))
    parsed = [r for r in results if r["violations"] is not None]
    unknown = [r for r in results if r["status"] != "N/A"
               and r["violations"] is None and mode != "selftest"]
    fail_count = len([r for r in results if r["status"] == "FAIL"])
    pass_count = len([r for r in results if r["status"] == "PASS"])
    na_count = len([r for r in results if r["status"] == "N/A"])
    if mode == "selftest":
        checks = list(runner_checks or [])
        check_failed = [c for c in checks if not c[1]]
        print("  合计：PASS %d / FAIL %d / N/A %d；运行器负向自检 %d/%d" % (
            pass_count, fail_count, na_count,
            len(checks) - len(check_failed), len(checks)))
        print("  说明：N/A 表示该门禁未提供 --selftest 接口，不计作 PASS；"
              "config_check 的失败路径由运行器负向自检覆盖")
        for name, _ok, detail in check_failed:
            print("  负向自检失败：%s（%s）" % (name, detail))
        ok = fail_count == 0 and not check_failed
        print("  结论：%s" % ("PASS" if ok else "FAIL"))
        return ok
    violation_total = sum(r["violations"] for r in parsed)
    uncovered_total = sum(r["uncovered"] for r in results)
    line = "  合计：PASS %d / FAIL %d；已解析违规合计 %d" % (
        pass_count, fail_count, violation_total)
    if unknown:
        line += "；无法解析违规数 %d 项（按 FAIL 计）" % len(unknown)
    if uncovered_total:
        line += "；未覆盖平台规则合计 %d" % uncovered_total
    print(line)
    ok = fail_count == 0
    print("  结论：%s" % ("PASS" if ok else "FAIL"))
    return ok


# ---------------------------------------------------------------------------
# main
# ---------------------------------------------------------------------------
def resolve_repo(repo_arg):
    cand = os.path.abspath(repo_arg) if repo_arg else DEFAULT_REPO
    if os.path.isdir(os.path.join(cand, "src", "include", "cxx14")):
        return cand, os.path.join(cand, "src")
    if (os.path.basename(cand) == "src"
            and os.path.isdir(os.path.join(cand, "include", "cxx14"))):
        return os.path.dirname(cand), cand
    return None, None


def main(argv=None):
    ap = argparse.ArgumentParser(
        description="零容忍门禁统一运行器（无 allow/baseline/skip 参数）")
    ap.add_argument("--repo", default=None,
                    help="仓库根或 src 目录（默认按脚本位置推导）")
    ap.add_argument("--selftest", action="store_true",
                    help="聚合运行各门禁的 --selftest 自检")
    ap.add_argument("--json", default="", help="可选：汇总结果写 JSON 文件")
    args = ap.parse_args(argv)

    repo_root, src_root = resolve_repo(args.repo)
    if repo_root is None:
        print("[run_all] ERROR: 无法从 %r 定位仓库（需要 src/include/cxx14）"
              % (args.repo or DEFAULT_REPO))
        return 2

    extras = ensure_required_auto_gates(discover_extra_gates(src_root))
    specs = list(REQUIRED_GATES) + extras
    notes = [
        "固定门禁 %d 项 + 自动纳入 %d 项；本运行器不接受任何放行参数"
        % (len(REQUIRED_GATES), len(extras)),
        "module_api_guard 为必纳入自动门禁：脚本缺失/缺工具/无法确认均 FAIL，"
        "不 N/A、不当 PASS",
    ]

    mode = "selftest" if args.selftest else "gates"
    print("=" * 72)
    print("零容忍门禁统一运行器（run_all.py）")
    print("  模式：%s" % ("selftest（各门禁合成自检聚合）" if args.selftest
                         else "gate（真实扫描）"))
    print("  仓库根：%s" % repo_root)
    print("  src：%s" % src_root)
    print("  解释器：%s" % sys.executable)
    print("  门禁：%d 项（固定 %d + 自动纳入 %d）" % (
        len(specs), len(REQUIRED_GATES), len(extras)))
    print("  自动纳入门禁：%s" % (
        "、".join(e["name"] for e in extras) if extras else "无"))
    for note in notes:
        print("  说明：%s" % note)

    results = execute_all(specs, src_root, repo_root, mode)
    runner_checks = None
    if mode == "selftest":
        runner_checks = run_runner_selftests(src_root, repo_root)
    ok = summarize(results, mode, extras,
                   notes if mode != "selftest" else [], runner_checks)

    if args.json:
        payload = {
            "tool": "run_all",
            "mode": mode,
            "repo": repo_root,
            "src": src_root,
            "status": "PASS" if ok else "FAIL",
            "fixed_gates": [s["name"] for s in REQUIRED_GATES],
            "auto_gates": [e["name"] for e in extras],
            "gates": results,
            "runner_selftest": [
                {"name": name, "ok": bool(ok_item), "detail": detail}
                for name, ok_item, detail in (runner_checks or [])],
        }
        try:
            with open(args.json, "w", encoding="utf-8") as fh:
                json.dump(payload, fh, ensure_ascii=False, indent=2)
            print("  JSON：%s" % args.json)
        except OSError as exc:
            print("  ERROR: 写 JSON 失败：%s" % exc)
            return 2
    return 0 if ok else 1


if __name__ == "__main__":
    sys.exit(main())
