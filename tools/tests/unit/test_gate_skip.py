# -*- coding: utf-8 -*-
"""gate_skip：显式 SKIP 占位工具的 _emit/main 与脚本入口。

注意：任务规定的覆盖率命令写作 ``--cov=tools/gate_skip.py``，coverage 会把
非目录的 source 当作**可导入模块名**（而不是文件路径）。为了让该命令能度量
本文件，这里用同名模块名 ``tools/gate_skip.py`` 加载同一份源码（行为完全
不变），脚本入口也用相同的 ``__spec__`` 执行，从而覆盖 ``__main__`` 块。
"""

import importlib.util
import io
import os
import sys

import pytest

GATE_SKIP_MODULE = "tools/gate_skip.py"
REPO_ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__),
                                         "..", "..", ".."))
GATE_SKIP_SCRIPT = os.path.join(REPO_ROOT, "tools", "gate_skip.py")


def _load_gate_skip():
    spec = importlib.util.spec_from_file_location(GATE_SKIP_MODULE,
                                                  GATE_SKIP_SCRIPT)
    module = importlib.util.module_from_spec(spec)
    sys.modules[GATE_SKIP_MODULE] = module
    spec.loader.exec_module(module)
    return module


gate_skip = _load_gate_skip()


class _BinaryStdout(object):
    def __init__(self):
        self.buffer = io.BytesIO()
        self.flushed = 0

    def flush(self):
        self.flushed += 1


class _TextOnlyStdout(object):
    """无 binary buffer 的极端 stdout（覆盖 ASCII 转义回退分支）。"""

    def __init__(self):
        self.parts = []
        self.flushed = 0

    def write(self, text):
        self.parts.append(text)

    def flush(self):
        self.flushed += 1


# -- _emit -----------------------------------------------------------------

def test_emit_writes_utf8_bytes_to_buffer(monkeypatch):
    stream = _BinaryStdout()
    monkeypatch.setattr(sys, "stdout", stream)
    gate_skip._emit("SKIP 测试：中文")
    assert stream.buffer.getvalue() == "SKIP 测试：中文\n".encode("utf-8")
    assert stream.flushed == 1


def test_emit_escapes_non_ascii_when_no_binary_buffer(monkeypatch):
    stream = _TextOnlyStdout()
    monkeypatch.setattr(sys, "stdout", stream)
    gate_skip._emit("中☃")
    out = "".join(stream.parts)
    assert out == "\\xe4\\xb8\\xad\\xe2\\x98\\x83\n"
    assert stream.flushed == 1


# -- main ------------------------------------------------------------------

def _capture_main(monkeypatch, argv):
    stream = _BinaryStdout()
    monkeypatch.setattr(sys, "argv", ["gate_skip.py"] + list(argv))
    monkeypatch.setattr(sys, "stdout", stream)
    rc = gate_skip.main()
    return rc, stream.buffer.getvalue().decode("utf-8")


def test_main_default_skips_with_exit_77(monkeypatch):
    rc, out = _capture_main(monkeypatch,
                            ["--gate", "ci_guard", "--reason", "缺工具"])
    assert rc == 77
    assert out == "SKIP ci_guard: 缺工具\n"


def test_main_without_gate_name_uses_placeholder(monkeypatch):
    rc, out = _capture_main(monkeypatch, ["--reason", "why"])
    assert rc == 77
    assert out == "SKIP (未命名): why\n"


def test_main_pass_flag_exits_zero_with_legacy_note(monkeypatch):
    rc, out = _capture_main(monkeypatch, [
        "--gate", "legacy_case", "--reason", "旧平台", "--pass"])
    assert rc == 0
    assert out.splitlines() == [
        "SKIP legacy_case: 旧平台",
        "SKIP legacy_case: 旧 CTest 无 SKIP_RETURN_CODE，"
        "按项目约定退出 0（显式原因可审计）",
    ]


def test_main_requires_reason(monkeypatch, capsys):
    monkeypatch.setattr(sys, "argv", ["gate_skip.py", "--gate", "x"])
    with pytest.raises(SystemExit) as exc:
        gate_skip.main()
    assert exc.value.code == 2
    assert "--reason" in capsys.readouterr().err


# -- __main__ 脚本入口 ------------------------------------------------------

def test_script_entrypoint_exits_with_skip_code(monkeypatch):
    stream = _BinaryStdout()
    monkeypatch.setattr(sys, "argv", [
        "gate_skip.py", "--gate", "script_case", "--reason", "脚本入口"])
    monkeypatch.setattr(sys, "stdout", stream)
    spec = importlib.util.spec_from_file_location(GATE_SKIP_MODULE,
                                                  GATE_SKIP_SCRIPT)
    module_globals = {
        "__name__": "__main__",
        "__file__": GATE_SKIP_SCRIPT,
        "__spec__": spec,
    }
    with open(GATE_SKIP_SCRIPT, "r", encoding="utf-8") as fh:
        source = fh.read()
    with pytest.raises(SystemExit) as exc:
        exec(compile(source, GATE_SKIP_SCRIPT, "exec"), module_globals)
    assert exc.value.code == 77
    assert stream.buffer.getvalue().decode("utf-8") == (
        "SKIP script_case: 脚本入口\n")
