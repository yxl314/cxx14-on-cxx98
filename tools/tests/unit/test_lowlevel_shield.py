# -*- coding: utf-8 -*-
"""底层屏蔽测试：外部进程只能经 ``tools/gate/proc.py`` 访问。

两部分：
  * 扫描 tools 下生产 ``.py``（排除唯一的 ``gate/proc.py`` 与 ``tools/tests``），
    断言没有直接 ``import subprocess`` / ``from subprocess`` / ``subprocess.*`` /
    ``os.system`` / 直接 ``Popen``；
  * 直接验证 ``gate.proc`` 新封装的关键分支：成功、超时、OSError、stdin 输入、
    stderr 分离/合并、kill 后重取输出。
"""
from __future__ import print_function

import ast
import os
import sys

import pytest

from gate import proc as gate_proc

_TOOLS_DIR = os.path.dirname(os.path.dirname(os.path.dirname(
    os.path.abspath(__file__))))
_ALLOWED = {"gate/proc.py"}
_PY = sys.executable


def _rel(path):
    return os.path.relpath(path, _TOOLS_DIR).replace(os.sep, "/")


def _production_files():
    """tools/ 下生产 .py（排除 tools/tests 与唯一允许的 gate/proc.py）。"""
    found = []
    for root, dirs, files in os.walk(_TOOLS_DIR):
        dirs[:] = [name for name in dirs if name != "__pycache__"]
        rel_root = _rel(root)
        if rel_root == "tests" or rel_root.startswith("tests/"):
            dirs[:] = []
            continue
        for name in sorted(files):
            if not name.endswith(".py"):
                continue
            rel = name if rel_root == "." else rel_root + "/" + name
            if rel not in _ALLOWED:
                found.append(rel)
    return sorted(found)


def _import_violations(node):
    """import/from import 直接引用 subprocess 的违规。"""
    if isinstance(node, ast.Import):
        return [(node.lineno, "import " + alias.name)
                for alias in node.names
                if alias.name == "subprocess"
                or alias.name.startswith("subprocess.")]
    if isinstance(node, ast.ImportFrom):
        module = node.module or ""
        if module == "subprocess" or module.startswith("subprocess."):
            return [(node.lineno, "from " + module + " import ...")]
    return []


def _attribute_violations(node):
    """subprocess.* / os.system 属性访问的违规。"""
    if not isinstance(node, ast.Attribute) or not isinstance(node.value, ast.Name):
        return []
    if node.value.id == "subprocess":
        return [(node.lineno, "subprocess." + node.attr)]
    if node.value.id == "os" and node.attr == "system":
        return [(node.lineno, "os.system")]
    return []


def _call_violations(node):
    """裸 Popen(...) 调用的违规。"""
    if isinstance(node, ast.Call) and isinstance(node.func, ast.Name) \
            and node.func.id == "Popen":
        return [(node.lineno, "Popen(...)")]
    return []


def _process_violations(source, filename):
    """返回 AST 中直接访问外部进程的违规 [(lineno, reason), ...]。"""
    bad = []
    for node in ast.walk(ast.parse(source, filename=filename)):
        bad.extend(_import_violations(node))
        bad.extend(_attribute_violations(node))
        bad.extend(_call_violations(node))
    return bad


def test_scan_detects_direct_process_access():
    """扫描器自检：所有禁止形态都必须被识别（防止扫描空转）。"""
    source = "\n".join([
        "import subprocess",
        "import subprocess as sp",
        "from subprocess import PIPE",
        "def f(cmd):",
        "    subprocess.run(cmd)",
        "    os.system('true')",
        "    return Popen(cmd)",
    ])
    reasons = [reason for _line, reason in _process_violations(source, "x.py")]
    assert len(reasons) == 6


def test_production_tools_go_through_gate_proc():
    files = _production_files()
    assert len(files) >= 20
    violations = []
    for rel in files:
        with open(os.path.join(_TOOLS_DIR, rel), encoding="utf-8") as handle:
            source = handle.read()
        for line, reason in _process_violations(source, rel):
            violations.append("%s:%d %s" % (rel, line, reason))
    assert violations == [], \
        "业务工具不得直接访问外部进程，必须经 gate.proc：\n" + \
        "\n".join(violations)


# ---------------------------------------------------------------------------
# gate.proc：Popen 风格封装（start / Proc.communicate / kill）
# ---------------------------------------------------------------------------
def _py(script):
    return [_PY, "-c", script]


def test_proc_start_merges_stderr_by_default():
    handle = gate_proc.start(_py(
        "import sys\n"
        "sys.stderr.write('err\\n')\n"
        "sys.stdout.write('out\\n')"))
    out, err = handle.communicate(timeout=60)
    assert handle.returncode == 0
    assert err is None
    text = out.decode("utf-8", "replace")
    assert "out" in text and "err" in text


def test_proc_start_separates_stderr():
    handle = gate_proc.start(_py(
        "import sys\n"
        "sys.stdout.write('out\\n')\n"
        "sys.stderr.write('err\\n')"), merge_stderr=False)
    out, err = handle.communicate(timeout=60)
    assert out == b"out\n"
    assert err == b"err\n"


def test_proc_start_oserror_propagates():
    with pytest.raises(OSError):
        gate_proc.start(["/nonexistent-lowlevel-shield-tool"])


def test_proc_communicate_timeout_then_kill_and_reap():
    handle = gate_proc.start(_py("import time; time.sleep(30)"))
    assert handle.returncode is None
    with pytest.raises(gate_proc.TimeoutExpired):
        handle.communicate(timeout=0.2)
    handle.kill()
    out, _err = handle.communicate()
    assert out == b""
    assert handle.returncode not in (0, None)


# ---------------------------------------------------------------------------
# gate.proc：run_capture / run_input
# ---------------------------------------------------------------------------
def test_run_capture_separates_stderr_and_keeps_returncode():
    result = gate_proc.run_capture(_py(
        "import sys\n"
        "sys.stdout.write('out')\n"
        "sys.stderr.write('err')\n"
        "sys.exit(3)"))
    assert result.returncode == 3
    assert result.stdout == "out"
    assert result.stderr == "err"


def test_run_capture_merges_stderr():
    result = gate_proc.run_capture(_py(
        "import sys\n"
        "sys.stdout.write('out\\n')\n"
        "sys.stderr.write('err\\n')"), merge_stderr=True)
    assert result.returncode == 0
    assert result.stderr is None
    assert "out" in result.stdout and "err" in result.stdout


def test_run_capture_oserror_propagates():
    with pytest.raises(OSError):
        gate_proc.run_capture(["/nonexistent-lowlevel-shield-tool"])


def test_run_capture_timeout_propagates():
    with pytest.raises(gate_proc.TimeoutExpired):
        gate_proc.run_capture(_py("import time; time.sleep(30)"), timeout=0.2)


def test_run_capture_passes_cwd_and_env(tmp_path):
    result = gate_proc.run_capture(
        _py("import os\n"
            "print(os.environ['LOWLEVEL_SHIELD'])\n"
            "print(os.getcwd())"),
        cwd=str(tmp_path),
        env=dict(os.environ, LOWLEVEL_SHIELD="7"))
    lines = result.stdout.splitlines()
    assert result.returncode == 0
    assert lines[0] == "7"
    assert os.path.realpath(lines[1]) == os.path.realpath(str(tmp_path))


def test_run_input_feeds_stdin():
    result = gate_proc.run_input(
        _py("import sys; sys.stdout.write(sys.stdin.read().upper())"), "abc")
    assert result.returncode == 0
    assert result.stdout == "ABC"
    assert result.stderr == ""
