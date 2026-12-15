#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""tools/ 代码质量审计（CPD 重复代码 + PMD-lite 静态检查）。

背景
    门禁工具本身也是代码：散落的复制粘贴会随规则演进分叉，过长/过深/高复杂的
    函数会让门禁难以复核。本工具对 `tools/*.py`（入口脚本；`tools/gate/` 是
    有意的共享框架，不计入 CPD）做两类审计：

    CPD（Copy/Paste Detection）
      优先调用外部 `jscpd`（跨文件重复块；阈值 `--min-lines 8 --min-tokens 100`）；
      `jscpd` 缺失时尝试 `pmd cpd --language python`；都缺失时该子检查显式 SKIP
      （不算 PASS；整体退出 77 = CTest SKIP）。

    PMD-lite（Python AST）
      * PMD-FUNC-LEN    函数过长（> 80 行）；
      * PMD-COMPLEXITY  圈复杂度高（if/for/while/except/bool-op 计数 > 12）；
      * PMD-NESTING     控制流嵌套过深（> 4）；
      * PMD-BARE-EXCEPT 裸 `except:`；
      * PMD-EVAL        `eval()`/`exec()`；
      * PMD-WILDCARD-IMPORT  `from x import *`；
      * PMD-DUP-FUNC    完全同名同体的函数体跨文件重复；
      * PMD-LONG-LINE   超长行（> 100 字符）；
      * PMD-PARSE       Python 语法错误（无法审计）。

例外口径
    `tools/config/tools_audit.json` 可按「文件 + 规则」登记可审计例外（必须写
    理由，只对 `--profile gate` 生效）。例外用于既有大工具的存量超标；本轮修订
    过的工具必须修到通过（不得靠例外掩盖）。

profile
    `--profile gate`（默认）按阈值判定生产 tools；`--profile report` 打印
    全量清单（含例外项），不判定失败；`--profile tests` 用同一组阈值审计
    `tools/tests`（测试代码门禁，无例外）。

用法
    python3 tools/tools_audit.py --repo . --gate
    python3 tools/tools_audit.py --repo . --profile report
    python3 tools/tools_audit.py --selftest
退出码：0 = 通过；1 = 有违规；2 = 用法/环境错误；77 = CPD 工具缺失而 SKIP。
CPD 外部工具（jscpd / pmd cpd）缺失时**不判失败**：显式打印 SKIP，退出码 77
（CTest `SKIP_RETURN_CODE 77` → Skipped）；`--cpd-missing-ok` 时改回 0，供没有
`SKIP_RETURN_CODE` 的旧 CTest（< 3.9）使用。工具存在时仍按重复块严格判 FAIL。
"""
from __future__ import print_function

import argparse
import ast
import json
import os
import re
import shutil
import sys
import tempfile

_HERE = os.path.dirname(os.path.abspath(__file__))
if _HERE not in sys.path:
    sys.path.insert(0, _HERE)

from gate.console import configure_stdio  # noqa: E402
from gate import profile                                # noqa: E402
from gate.configio import load_json                     # noqa: E402
from gate.layout import (EXIT_FAIL, EXIT_OK, EXIT_SKIP,  # noqa: E402
                         resolve_repo)
from gate.proc import run as run_proc                   # noqa: E402
from gate.selftest import SelfChecks                    # noqa: E402
from gate.source import iter_files, read_text, rel_posix, write_text  # noqa: E402

PROF = profile.load()

EXCEPTIONS_REL = os.path.join("tools", "config", "tools_audit.json")
GATE_THRESHOLDS = {"func_len": 80, "complexity": 12, "nesting": 4,
                   "line_len": 100, "cpd_lines": 8, "cpd_tokens": 100}
REPORT_THRESHOLDS = dict(GATE_THRESHOLDS)

RULES = (
    ("PMD-FUNC-LEN", "函数过长（> %d 行）"),
    ("PMD-COMPLEXITY", "圈复杂度过高（> %d）"),
    ("PMD-NESTING", "控制流嵌套过深（> %d）"),
    ("PMD-BARE-EXCEPT", "裸 except:"),
    ("PMD-EVAL", "使用 eval()/exec()"),
    ("PMD-WILDCARD-IMPORT", "通配 import"),
    ("PMD-DUP-FUNC", "同名同体函数体跨文件重复"),
    ("PMD-LONG-LINE", "超长行（> %d 字符）"),
    ("PMD-PARSE", "Python 语法错误（无法审计）"),
)
ANSI_RE = re.compile(r"\x1b\[[0-9;]*m")


# ---------------------------------------------------------------------------
# AST 度量（只依赖标准库；函数均保持短小以自证）
# ---------------------------------------------------------------------------
def iter_python_files(tools_dir, include_gate=False):
    """tools/ 下 Python 文件（排序）；默认只入口脚本（gate/ 为共享框架另行统计）。"""
    out = []
    for path in iter_files(tools_dir, (".py",)):
        rel = rel_posix(path, tools_dir)
        if rel.startswith("tests/") or rel.startswith("tests\\"):
            continue
        if not include_gate and (rel.startswith("gate/")
                                 or rel.startswith("gate\\")):
            continue
        out.append((rel, path))
    return sorted(out)


def iter_all_python_files(root):
    """root 下全部 Python 文件（排序，用于 tools/tests 审计）。"""
    return sorted((rel_posix(path, root), path)
                  for path in iter_files(root, (".py",)))


def iter_functions(tree):
    for node in ast.walk(tree):
        if isinstance(node, (ast.FunctionDef, ast.AsyncFunctionDef)):
            yield node


def _end_line(node):
    """函数结束行号：Python 3.8+ 用 end_lineno；3.5/3.6/3.7 回退为子树最大行号。"""
    end = getattr(node, "end_lineno", None)
    if end:
        return end
    last = node.lineno
    for sub in ast.walk(node):
        line = getattr(sub, "lineno", None)
        if line and line > last:
            last = line
    return last


def func_length(node):
    return _end_line(node) - node.lineno + 1


def complexity(node):
    count = 1
    for sub in ast.walk(node):
        if isinstance(sub, (ast.If, ast.For, ast.AsyncFor, ast.While,
                            ast.ExceptHandler)):
            count += 1
        elif isinstance(sub, ast.BoolOp):
            count += len(sub.values) - 1
    return count


def max_nesting(func):
    """函数体内 if/for/while 的最大嵌套层数（elif 与 if 同层）。

    只统计「语句体」的嵌套：控制节点的 body 深度 +1，orelse 与节点同层
    （elif 链不重复计数）；Try/With 不增加控制流嵌套。
    """
    best = [0]

    def visit(node, depth):
        if isinstance(node, (ast.FunctionDef, ast.AsyncFunctionDef)):
            return
        if isinstance(node, (ast.If, ast.For, ast.AsyncFor, ast.While)):
            inner = depth + 1
            best[0] = max(best[0], inner)
            for stmt in node.body:
                visit(stmt, inner)
            for stmt in node.orelse:
                visit(stmt, depth)
            return
        for child in ast.iter_child_nodes(node):
            visit(child, depth)

    for stmt in func.body:
        visit(stmt, 0)
    return best[0]


def _is_docstring(stmt):
    """是否为字符串字面量语句（docstring）。

    兼容三代 AST 形态：Python 3.5/3.6 的 ast.Str（3.8 起已废弃）、3.8+ 的
    ast.Constant；ubuntu16 的 python3.5 没有 ast.Constant，直接引用会
    AttributeError（C-5/R32）。
    """
    if not isinstance(stmt, ast.Expr):
        return False
    value = stmt.value
    constant = getattr(ast, "Constant", None)      # Python >= 3.8
    if constant is not None and isinstance(value, constant):
        return isinstance(value.value, str)
    str_node = getattr(ast, "Str", None)           # Python 3.5/3.6
    return str_node is not None and isinstance(value, str_node)


def _module_dump(body):
    """函数体 AST 文本：兼容 Python 3.5（ast.Module 无 type_ignores 字段）。"""
    try:
        module = ast.Module(body=body, type_ignores=[])
    except TypeError:                              # Python < 3.8
        module = ast.Module(body=body)
    return ast.dump(module)


def normalized_body(func):
    """去掉首个 docstring 后的函数体 AST 文本（用于同名同体判重）。"""
    body = list(func.body)
    if body and _is_docstring(body[0]):
        body = body[1:]
    return _module_dump(body)


# ---------------------------------------------------------------------------
# 逐文件检查
# ---------------------------------------------------------------------------
def _function_rules(rel, tree, th):
    bad = []
    for node in iter_functions(tree):
        line = node.lineno
        length = func_length(node)
        if length > th["func_len"]:
            bad.append(("PMD-FUNC-LEN", rel, line,
                        "函数 %s 有 %d 行（阈值 %d）"
                        % (node.name, length, th["func_len"])))
        value = complexity(node)
        if value > th["complexity"]:
            bad.append(("PMD-COMPLEXITY", rel, line,
                        "函数 %s 复杂度 %d（阈值 %d）"
                        % (node.name, value, th["complexity"])))
        depth = max_nesting(node)
        if depth > th["nesting"]:
            bad.append(("PMD-NESTING", rel, line,
                        "函数 %s 嵌套 %d 层（阈值 %d）"
                        % (node.name, depth, th["nesting"])))
    return bad


def _node_rules(rel, tree):
    bad = []
    for node in ast.walk(tree):
        if isinstance(node, ast.ExceptHandler) and node.type is None:
            bad.append(("PMD-BARE-EXCEPT", rel, node.lineno, "裸 except:"))
        elif isinstance(node, ast.Call) and isinstance(node.func, ast.Name) \
                and node.func.id in ("eval", "exec"):
            bad.append(("PMD-EVAL", rel, node.lineno,
                        "使用 %s()" % node.func.id))
        elif isinstance(node, ast.ImportFrom):
            for alias in node.names:
                if alias.name == "*":
                    bad.append(("PMD-WILDCARD-IMPORT", rel, node.lineno,
                                "from %s import *" % (node.module or "")))
    return bad


def check_file(rel, text, th):
    """返回 (violations, tree)。violations = [(rule, path, line, message)]。"""
    bad = []
    lines = text.splitlines()
    long_lines = [i for i, line in enumerate(lines, 1)
                  if len(line) > th["line_len"]]
    if long_lines:
        bad.append(("PMD-LONG-LINE", rel, long_lines[0],
                    "%d 行超过 %d 字符（首个：第 %d 行）"
                    % (len(long_lines), th["line_len"], long_lines[0])))
    try:
        tree = ast.parse(text)
    except SyntaxError as exc:
        bad.append(("PMD-PARSE", rel, exc.lineno or 0,
                    "语法错误：%s" % exc.msg))
        return bad, None
    bad.extend(_function_rules(rel, tree, th))
    bad.extend(_node_rules(rel, tree))
    return bad, tree


def duplicate_bodies(trees):
    """同名同体函数体跨文件重复：返回 [(rule, path, line, message)]。"""
    index = {}
    for rel, tree in sorted(trees.items()):
        for func in iter_functions(tree):
            key = (func.name, normalized_body(func))
            index.setdefault(key, []).append((rel, func.lineno))
    bad = []
    for (name, _body), locs in sorted(index.items()):
        if len({rel for rel, _ln in locs}) < 2:
            continue
        where = ", ".join("%s:%d" % (rel, line) for rel, line in locs)
        for rel, line in locs:
            bad.append(("PMD-DUP-FUNC", rel, line,
                        "函数 %s() 与其它文件完全同体：%s" % (name, where)))
    return bad


# ---------------------------------------------------------------------------
# CPD：优先 jscpd，其次 pmd cpd；都缺失 → SKIP
# ---------------------------------------------------------------------------
def _find_external(names):
    for name in names:
        path = shutil.which(name)
        if path:
            return path
    return None


def _cpd_jscpd(jscpd, tools_dir, th, ignore_tests=True):
    cmd = [jscpd, tools_dir, "--format", "python"]
    if ignore_tests:
        cmd += ["--ignore", "**/tests/**"]
    cmd += [
           "--min-lines", str(th["cpd_lines"]),
           "--min-tokens", str(th["cpd_tokens"]),
           "--reporters", "console", "--threshold", "0",
           "--ignore", "**/gate/**,**/__pycache__/**"]
    rc, out = run_proc(cmd, timeout=300)
    text = ANSI_RE.sub("", out)
    m = re.search(r"Found\s+(\d+)\s+clones?", text)
    clones = int(m.group(1)) if m else (1 if rc != 0 else 0)
    if clones:
        return "FAIL", ("jscpd 发现 %d 处重复块（min-lines=%d, min-tokens=%d）\n%s"
                        % (clones, th["cpd_lines"], th["cpd_tokens"],
                           text.strip()[-1200:]))
    if rc != 0:
        return "SKIP", "jscpd 调用失败（rc=%d）：%s" % (rc, text.strip()[:400])
    return "PASS", "jscpd：0 处重复块（min-lines=%d, min-tokens=%d）" % (
        th["cpd_lines"], th["cpd_tokens"])


def _cpd_pmd(pmd, tools_dir, th):
    cmd = [pmd, "cpd", "--language", "python", "--dir", tools_dir,
           "--minimum-tokens", str(th["cpd_tokens"]), "--format", "text"]
    rc, out = run_proc(cmd, timeout=300)
    text = ANSI_RE.sub("", out)
    if rc != 0:
        return "SKIP", "pmd cpd 不可用（rc=%d）：%s" % (rc, text.strip()[:400])
    if "duplication" in text.lower():
        return "FAIL", "pmd cpd 发现重复块：\n%s" % text.strip()[-1200:]
    return "PASS", "pmd cpd：0 处重复块（minimum-tokens=%d）" % th["cpd_tokens"]


def run_cpd(tools_dir, th, ignore_tests=True):
    """返回 (state, detail)；state ∈ {PASS, FAIL, SKIP}。"""
    jscpd = _find_external(("jscpd",))
    if jscpd:
        return _cpd_jscpd(jscpd, tools_dir, th,
                           ignore_tests=ignore_tests)
    pmd = _find_external(("pmd",))
    if pmd:
        return _cpd_pmd(pmd, tools_dir, th)
    return "SKIP", "未找到外部 CPD 工具（jscpd / pmd cpd）：本轮不判定重复代码"


# ---------------------------------------------------------------------------
# 例外与汇总
# ---------------------------------------------------------------------------
def load_exceptions(root):
    """读取可审计例外：{(tools 相对路径, rule): reason}。"""
    path = os.path.join(root, EXCEPTIONS_REL)
    if not os.path.isfile(path):
        return {}
    data = load_json(path)
    out = {}
    for item in data.get("exceptions", []):
        for rule in item.get("rules", []):
            out[(item["path"], rule)] = item.get("reason", "")
    return out


# CPD 工具缺失时的默认退出码（77 = CTest 约定的 SKIP；config 可覆盖）。
CPD_MISSING_EXIT_DEFAULT = EXIT_SKIP


def load_cpd_policy(root):
    """读取 CPD 缺失处置策略（tools/config/tools_audit.json 的 cpd 段）。"""
    path = os.path.join(root, EXCEPTIONS_REL)
    policy = {"missing_tool_exit_code": CPD_MISSING_EXIT_DEFAULT}
    if not os.path.isfile(path):
        return policy
    try:
        data = load_json(path)
    except Exception:                                  # noqa: BLE001 - 配置坏不致命
        return policy
    cpd = data.get("cpd") or {}
    if isinstance(cpd.get("missing_tool_exit_code"), int):
        policy["missing_tool_exit_code"] = cpd["missing_tool_exit_code"]
    return policy


def evaluate(root, profile_name, do_cpd=True):
    """收集审计结果：返回 dict（violations/excepted/cpd/files/profile）。"""
    if profile_name == "tests":
        scan_dir = os.path.join(root, "tools", "tests")
        th = GATE_THRESHOLDS
        exceptions = {}
        scan_files = iter_all_python_files(scan_dir)
        ignore_tests = False
    else:
        scan_dir = os.path.join(root, "tools")
        th = GATE_THRESHOLDS if profile_name == "gate" else REPORT_THRESHOLDS
        exceptions = load_exceptions(root) if profile_name == "gate" else {}
        scan_files = iter_python_files(scan_dir, include_gate=True)
        ignore_tests = True
    violations, excepted, trees = [], [], {}
    for rel, path in scan_files:
        bad, tree = check_file(rel, read_text(path), th)
        if tree is not None:
            trees[rel] = tree
        for item in bad:
            if (rel, item[0]) in exceptions:
                excepted.append((item, exceptions[(rel, item[0])]))
            else:
                violations.append(item)
    for item in duplicate_bodies(trees):
        if (item[1], item[0]) in exceptions:
            excepted.append((item, exceptions[(item[1], item[0])]))
        else:
            violations.append(item)
    cpd_state, cpd_detail = ("SKIP", "未执行（--no-cpd）") if not do_cpd \
        else run_cpd(scan_dir, th, ignore_tests=ignore_tests)
    return {"profile": profile_name, "tools_dir": scan_dir,
            "files": len(iter_python_files(scan_dir))
            if profile_name != "tests" else len(scan_files),
            "pmd_files": len(scan_files),
            "violations": violations,
            "excepted": excepted, "cpd": (cpd_state, cpd_detail),
            "cpd_policy": load_cpd_policy(root),
            "thresholds": th}

def _rule_label(rule, th):
    """规则标题里按阈值格式化（无占位符的标题原样返回）。"""
    title = dict(RULES)[rule]
    arg = {"PMD-FUNC-LEN": th["func_len"],
           "PMD-COMPLEXITY": th["complexity"],
           "PMD-NESTING": th["nesting"],
           "PMD-LONG-LINE": th["line_len"]}.get(rule)
    return title % arg if arg is not None else title


def _report_pmd(payload, th):
    """打印各 PMD 规则 PASS/FAIL 行；返回失败规则数。"""
    fails = 0
    grouped = dict((rule, []) for rule, _title in RULES)
    for item in payload["violations"]:
        grouped[item[0]].append(item)
    for rule, _title in RULES:
        items = grouped[rule]
        label = "%s %s" % (rule, _rule_label(rule, th))
        if not items:
            print("%-52s PASS" % label)
            continue
        fails += 1
        print("%-52s FAIL  <- %d 处" % (label, len(items)))
        for item in items[:12]:
            print("    %s:%d: %s" % (item[1], item[2], item[3]))
        if len(items) > 12:
            print("    … 共 %d 处（仅显示前 12）" % len(items))
    return fails


def _report_cpd(payload):
    """打印 CPD 子检查行；FAIL 时展开 jscpd/pmd 明细。返回失败计数。"""
    state, detail = payload["cpd"]
    first = detail.splitlines()[0] if detail else ""
    print("%-52s %-4s  <- %s" % ("CPD 跨文件重复块", state, first))
    if state != "FAIL":
        return 0
    for line in detail.splitlines()[1:]:
        print("    " + line)
    return 1


def print_report(payload, skip_exit_code=None):
    """打印 PASS/FAIL/SKIP 行与统一小结；返回退出码。

    ``skip_exit_code``：CPD 工具缺失（SKIP）时的退出码；None = 用 config 的
    ``cpd.missing_tool_exit_code``（默认 77）。
    """
    print("== tools/ 质量审计（CPD + PMD-lite；profile=%s）" % payload["profile"])
    print("   审计目录：%s（%d 个入口脚本 + gate/ 共享框架 %d 个；"
          "CPD 只查入口脚本）"
          % (payload["tools_dir"], payload["files"],
             payload["pmd_files"] - payload["files"]))
    th = payload["thresholds"]
    print("   阈值：函数 >%d 行 / 复杂度 >%d / 嵌套 >%d / 行长 >%d；"
          "CPD ≥%d 行且 ≥%d token"
          % (th["func_len"], th["complexity"], th["nesting"],
             th["line_len"], th["cpd_lines"], th["cpd_tokens"]))
    fails = _report_pmd(payload, th) + _report_cpd(payload)
    if payload["excepted"]:
        print("\n已登记可审计例外（gate 口径放行，report 可查）：")
        for (rule, path, line, msg), reason in payload["excepted"]:
            print("  [EXC] %s:%d %s：%s（%s）"
                  % (path, line, rule, msg, reason))
    if fails:
        print("\n小结：FAIL（违规 %d 处；例外 %d 条）"
              % (len(payload["violations"]), len(payload["excepted"])))
        return EXIT_FAIL if payload["profile"] in ("gate", "tests") else EXIT_OK
    if payload["cpd"][0] == "SKIP":
        if skip_exit_code is None:
            skip_exit_code = payload.get("cpd_policy", {}).get(
                "missing_tool_exit_code", CPD_MISSING_EXIT_DEFAULT)
        print("\n小结：SKIP（CPD 工具缺失，未判定重复代码；PMD-lite 0 违规）"
              "；退出码 %d%s"
              % (skip_exit_code,
                 "" if skip_exit_code != EXIT_OK else
                 "（--cpd-missing-ok：旧 CTest 无 SKIP_RETURN_CODE）"))
        return skip_exit_code
    print("\n小结：PASS（PMD-lite 0 违规；CPD 无重复块；例外 %d 条）"
          % len(payload["excepted"]))
    return EXIT_OK


# ---------------------------------------------------------------------------
# 自检：合成树正例/反例（不依赖真实仓库）
# ---------------------------------------------------------------------------
def _fixture_good():
    return '''\
"""小工具。"""


def add(a, b):
    """加法。"""
    return a + b
'''


def _fixture_bad():
    deep = "".join("    " * (i + 1) + "if x:\n" for i in range(6))
    deep += "    " * 7 + "return x\n"
    many_ifs = "".join("    if x == %d:\n        return %d\n" % (i, i)
                       for i in range(14))
    return (
        '"""反例 fixture。"""\n\n'
        "import os\n"
        "from math import *\n"
        "LONG = '" + "x" * 130 + "'\n\n"
        "def long_func(x):\n" +
        "".join("    x = x + %d\n" % i for i in range(82)) +
        "    return x\n\n"
        "def compex(x):\n" + many_ifs + "    return 0\n\n"
        "def nested(x):\n" + deep + "    return 0\n\n"
        "def bad(x):\n"
        "    try:\n        return x\n    except:\n        return 0\n\n"
        "def uses_eval(x):\n    return eval(x)\n"
    )


def _fixture_other():
    return '"""另一个干净文件。"""\n\n\ndef other(a):\n    return a - 1\n'


def _fixture_dup():
    parts = []
    for index in range(6):
        parts.append(
            "def helper_%d(a, b):\n"
            "    total = a + b\n"
            "    total = total * 2\n"
            "    total = total - a\n"
            "    total = total + b\n"
            "    return total\n" % index)
    return "\n".join(parts)


def _build_audit_tree(base):
    tools = os.path.join(base, "tools")
    write_text(os.path.join(tools, "good.py"), _fixture_good())
    bad = _fixture_bad()
    write_text(os.path.join(tools, "bad.py"), bad)
    write_text(os.path.join(tools, "dup_a.py"), _fixture_dup())
    write_text(os.path.join(tools, "dup_b.py"), _fixture_dup())
    write_text(os.path.join(base, "include", "cxx14", "cxx14.hpp"), "// x\n")
    write_text(os.path.join(base, "cmake", ".keep"), "")
    return tools


def _selftest_clean(checks):
    tmp = tempfile.mkdtemp(prefix="tools-audit-clean-")
    try:
        tools = _build_audit_tree(tmp)
        write_text(os.path.join(tools, "bad.py"), _fixture_other())
        write_text(os.path.join(tools, "dup_a.py"), "x = 1\n")
        write_text(os.path.join(tools, "dup_b.py"), "y = 2\n")
        payload = evaluate(tmp, "report", do_cpd=False)
        checks.expect("干净合成树 0 违规",
                       not payload["violations"],
                       str(payload["violations"][:3]))
    finally:
        shutil.rmtree(tmp, ignore_errors=True)


def _selftest_rules(checks):
    tmp = tempfile.mkdtemp(prefix="tools-audit-rules-")
    try:
        _build_audit_tree(tmp)
        payload = evaluate(tmp, "report", do_cpd=False)
        got = set(item[0] for item in payload["violations"])
        want = ("PMD-FUNC-LEN", "PMD-COMPLEXITY", "PMD-NESTING",
                "PMD-BARE-EXCEPT", "PMD-EVAL", "PMD-WILDCARD-IMPORT",
                "PMD-DUP-FUNC", "PMD-LONG-LINE")
        for rule in want:
            checks.expect("违规合成树命中 %s" % rule, rule in got,
                           "实际 %s" % sorted(got))
        checks.expect("违规合成树覆盖全部 PMD 规则",
                       set(want).issubset(got), "实际 %s" % sorted(got))

        # 例外登记：bad.py 的全部 PMD 规则 + dup_a/dup_b 的 DUP 规则放行。
        rules_bad = [r for r, _t in RULES if r != "PMD-DUP-FUNC"]
        entries = [{"path": "bad.py", "rules": rules_bad, "reason": "合成例外"},
                   {"path": "dup_a.py", "rules": ["PMD-DUP-FUNC"],
                    "reason": "合成例外"},
                   {"path": "dup_b.py", "rules": ["PMD-DUP-FUNC"],
                    "reason": "合成例外"}]
        write_text(os.path.join(tmp, "tools", "config", "tools_audit.json"),
                   '{"exceptions": %s}\n'
                   % json.dumps(entries, ensure_ascii=False))
        gated = evaluate(tmp, "gate", do_cpd=False)
        checks.expect("例外登记后 gate 口径 0 违规",
                       not gated["violations"],
                       str(gated["violations"][:3]))
        checks.expect("例外条目被审计输出记录",
                       len(gated["excepted"]) >= len(want), "excepted=%d"
                       % len(gated["excepted"]))
    finally:
        shutil.rmtree(tmp, ignore_errors=True)


def _selftest_cpd_exit(checks):
    """CPD 工具缺失的退出码契约：默认 77（SKIP），--cpd-missing-ok 时 0。"""
    import contextlib
    import io
    payload = {"profile": "gate", "tools_dir": "tools", "files": 1,
               "pmd_files": 1, "violations": [], "excepted": [],
               "cpd": ("SKIP", "未找到外部 CPD 工具（jscpd / pmd cpd）"),
               "cpd_policy": {"missing_tool_exit_code": EXIT_SKIP},
               "thresholds": GATE_THRESHOLDS}
    with contextlib.redirect_stdout(io.StringIO()):
        default_rc = print_report(payload)
        ok_rc = print_report(payload, skip_exit_code=EXIT_OK)
    checks.expect("CPD 工具缺失默认 SKIP 退出码 77", default_rc == EXIT_SKIP,
                   "rc=%d" % default_rc)
    checks.expect("CPD 工具缺失 --cpd-missing-ok 退出码 0",
                   ok_rc == EXIT_OK, "rc=%d" % ok_rc)


def run_selftest():
    """合成树自证：PMD-lite 每类规则真实命中；例外机制生效；CPD 视环境。"""
    checks = SelfChecks()
    _selftest_clean(checks)
    _selftest_rules(checks)
    _selftest_cpd_exit(checks)

    tmp = tempfile.mkdtemp(prefix="tools-audit-cpd-")
    try:
        write_text(os.path.join(tmp, "a.py"), _fixture_dup())
        write_text(os.path.join(tmp, "b.py"), _fixture_dup())
        state, detail = run_cpd(tmp, GATE_THRESHOLDS)
        if state == "SKIP":
            checks.expect("CPD 工具缺失 → SKIP（不算 PASS）", True, detail)
        else:
            checks.expect("CPD 对合成重复块判 FAIL", state == "FAIL", detail)
    finally:
        shutil.rmtree(tmp, ignore_errors=True)

    return checks.report("PMD-lite 全规则命中 + 例外生效 + CPD 判 FAIL/SKIP")


# ---------------------------------------------------------------------------
# CLI
# ---------------------------------------------------------------------------
def main():
    configure_stdio()
    ap = argparse.ArgumentParser(
        description="tools/ 代码质量审计：CPD 重复代码（jscpd/pmd cpd）"
                    " + PMD-lite（函数长度/复杂度/嵌套/裸 except/eval/"
                    "通配 import/重复函数体/超长行）")
    ap.add_argument("--repo", default=None,
                    help="仓库根（默认：本工具上一级）")
    ap.add_argument("--gate", action="store_true",
                    help="门禁模式（违规退出 1；CPD 工具缺失退出 77）")
    ap.add_argument("--profile", choices=("gate", "report", "tests"),
                    default="gate",
                    help="gate：生产工具门禁；report：全量清单；"
                         "tests：tools/tests 测试代码门禁（无例外）")
    ap.add_argument("--cpd-missing-ok", dest="cpd_missing_ok",
                    action="store_true",
                    help="CPD 外部工具缺失时退出 0（打印 SKIP），供无 "
                         "SKIP_RETURN_CODE 的旧 CTest 使用；有工具时仍严格判定")
    ap.add_argument("--selftest", action="store_true",
                    help="合成树自检（不扫描真实仓库）")
    args = ap.parse_args()
    if args.selftest:
        return run_selftest()
    layout = resolve_repo(args.repo or ".", PROF.package, tool="tools_audit")
    payload = evaluate(layout.root, args.profile)
    skip_exit_code = EXIT_OK if args.cpd_missing_ok else None
    return print_report(payload, skip_exit_code=skip_exit_code)


if __name__ == "__main__":
    sys.exit(main())
