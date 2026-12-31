"""gate_skip：显式 SKIP 占位工具的 _emit/main 与脚本入口。

以覆盖率模块名 ``gates/common/gate_skip.py`` 加载源码，并覆盖 ``__main__`` 入口。
"""

import io
import sys

import pytest

from support import load_tool, run_as_main

gate_skip = load_tool("gate_skip.py", "gates/common/gate_skip.py")


class _BinaryStdout:
    def __init__(self):
        self.buffer = io.BytesIO()
        self.flushed = 0

    def flush(self):
        self.flushed += 1


class _TextOnlyStdout:
    """无 binary buffer 的极端 stdout（覆盖 ASCII 转义回退分支）。"""

    def __init__(self):
        self.parts = []
        self.flushed = 0

    def write(self, text):
        self.parts.append(text)

    def flush(self):
        self.flushed += 1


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


def _capture_main(monkeypatch, argv):
    stream = _BinaryStdout()
    monkeypatch.setattr(sys, "argv", ["gate_skip.py"] + list(argv))
    monkeypatch.setattr(sys, "stdout", stream)
    rc = gate_skip.main()
    return rc, stream.buffer.getvalue().decode("utf-8")


def test_main_default_skips_with_exit_77(monkeypatch):
    rc, out = _capture_main(monkeypatch,
                            ["--name", "ci_guard", "--reason", "缺工具"])
    assert rc == 77
    assert out == "SKIP ci_guard: 缺工具\n"


def test_main_without_gate_name_uses_placeholder(monkeypatch):
    rc, out = _capture_main(monkeypatch, ["--reason", "why"])
    assert rc == 77
    assert out == "SKIP (未命名): why\n"


def test_main_rejects_removed_pass_flag(monkeypatch, capsys):
    monkeypatch.setattr(sys, "argv", [
        "gate_skip.py", "--name", "x", "--reason", "r", "--pass"])
    with pytest.raises(SystemExit) as exc:
        gate_skip.main()
    assert exc.value.code == 2
    assert "--pass" in capsys.readouterr().err


def test_main_rejects_removed_gate_flag(monkeypatch, capsys):
    monkeypatch.setattr(sys, "argv", [
        "gate_skip.py", "--gate", "x", "--reason", "r"])
    with pytest.raises(SystemExit) as exc:
        gate_skip.main()
    assert exc.value.code == 2
    assert "--gate" in capsys.readouterr().err


def test_main_requires_reason(monkeypatch, capsys):
    monkeypatch.setattr(sys, "argv", ["gate_skip.py", "--name", "x"])
    with pytest.raises(SystemExit) as exc:
        gate_skip.main()
    assert exc.value.code == 2
    assert "--reason" in capsys.readouterr().err


def test_script_entrypoint_exits_with_skip_code(monkeypatch):
    stream = _BinaryStdout()
    monkeypatch.setattr(sys, "argv", [
        "gate_skip.py", "--name", "script_case", "--reason", "脚本入口"])
    monkeypatch.setattr(sys, "stdout", stream)
    code = run_as_main(gate_skip).code
    assert code == 77
    assert stream.buffer.getvalue().decode("utf-8") == (
        "SKIP script_case: 脚本入口\n")


def test_selftest_flag_passes(capsys):
    import gate_skip
    assert gate_skip.main.__name__ == "main"
    monkeypatch_argv = ["gate_skip.py", "--selftest"]
    import sys
    old = sys.argv
    sys.argv = monkeypatch_argv
    try:
        assert gate_skip.main() == 0
    finally:
        sys.argv = old
    assert "SELFTEST PASS" in capsys.readouterr().out
