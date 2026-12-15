# -*- coding: utf-8 -*-
"""gate.proc：可执行文件查找、cmake 版本/configure 兼容与子进程执行。"""

import subprocess

from gate import proc


class _FakeProc(object):
    def __init__(self, returncode, stdout):
        self.returncode = returncode
        self.stdout = stdout


def test_find_tool_returns_first_available(monkeypatch):
    found = {"cmake3": "/opt/bin/cmake3"}
    seen = []

    def which(name):
        seen.append(name)
        return found.get(name)

    monkeypatch.setattr(proc.shutil, "which", which)
    assert proc.find_tool(("cmake", "cmake3")) == "/opt/bin/cmake3"
    assert seen == ["cmake", "cmake3"]


def test_find_tool_returns_none_when_all_missing(monkeypatch):
    monkeypatch.setattr(proc.shutil, "which", lambda name: None)
    assert proc.find_tool(("nope1", "nope2")) is None


def test_find_cmake_prefers_cmake_then_cmake3(monkeypatch):
    seen = []

    def which(name):
        seen.append(name)
        return "/usr/bin/cmake3" if name == "cmake3" else None

    monkeypatch.setattr(proc.shutil, "which", which)
    assert proc.find_cmake() == "/usr/bin/cmake3"
    assert seen == ["cmake", "cmake3"]


def test_cmake_version_parses_major_minor_with_explicit_cmake(monkeypatch):
    calls = []

    def fake_run(cmd, timeout=300, cwd=None, env=None):
        calls.append((cmd, timeout))
        return 0, "cmake version 3.28.3\n\nCMake suite maintained by Kitware"

    monkeypatch.setattr(proc, "run", fake_run)
    assert proc.cmake_version("/usr/bin/cmake") == (3, 28)
    assert calls == [(["/usr/bin/cmake", "--version"], 120)]


def test_cmake_version_falls_back_to_find_cmake(monkeypatch):
    monkeypatch.setattr(proc, "find_cmake", lambda: "/opt/cmake")
    calls = []

    def fake_run(cmd, timeout=300):
        calls.append(cmd)
        return 0, "cmake version 2.8.12"

    monkeypatch.setattr(proc, "run", fake_run)
    assert proc.cmake_version() == (2, 8)
    # 空字符串同样走 find_cmake 回退
    assert proc.cmake_version("") == (2, 8)
    assert calls == [["/opt/cmake", "--version"], ["/opt/cmake", "--version"]]


def test_cmake_version_returns_zeros_when_cmake_missing(monkeypatch):
    called = []
    monkeypatch.setattr(proc, "find_cmake", lambda: None)
    monkeypatch.setattr(proc, "run", lambda *args, **kwargs: called.append(1))
    assert proc.cmake_version() == (0, 0)
    assert called == []


def test_cmake_version_returns_zeros_when_output_unparseable(monkeypatch):
    monkeypatch.setattr(proc, "run",
                        lambda cmd, timeout=300: (0, "not a version"))
    assert proc.cmake_version("/x/cmake") == (0, 0)


def test_cmake_configure_new_cmake_uses_source_and_binary_dirs(monkeypatch):
    monkeypatch.setattr(proc, "cmake_version", lambda cmake: (3, 13))
    extra = ["-DCMAKE_BUILD_TYPE=Debug"]
    cmd, cwd = proc.cmake_configure("/usr/bin/cmake", "/src", "/build", extra)
    assert cmd == ["/usr/bin/cmake", "-S", "/src", "-B", "/build",
                   "-DCMAKE_BUILD_TYPE=Debug"]
    assert cwd is None
    assert extra == ["-DCMAKE_BUILD_TYPE=Debug"]


def test_cmake_configure_old_cmake_uses_in_dir_build(monkeypatch):
    monkeypatch.setattr(proc, "cmake_version", lambda cmake: (3, 12))
    cmd, cwd = proc.cmake_configure("/usr/bin/cmake", "/src", "/build",
                                    ("-G", "Unix Makefiles"))
    assert cmd == ["/usr/bin/cmake", "/src", "-G", "Unix Makefiles"]
    assert cwd == "/build"


def test_run_merges_output_and_decodes_utf8(monkeypatch):
    captured = {}

    def fake_run(cmd, **kwargs):
        captured["cmd"] = cmd
        captured.update(kwargs)
        return _FakeProc(0, "输出\n".encode("utf-8"))

    monkeypatch.setattr(proc.subprocess, "run", fake_run)
    env = {"PATH": "/bin"}
    rc, text = proc.run(["my-tool", "arg"], timeout=7, cwd="/work", env=env)
    assert (rc, text) == (0, "输出\n")
    assert captured == {
        "cmd": ["my-tool", "arg"],
        "cwd": "/work",
        "env": env,
        "timeout": 7,
        "stdout": subprocess.PIPE,
        "stderr": subprocess.STDOUT,
    }


def test_run_decodes_invalid_utf8_with_replacement(monkeypatch):
    monkeypatch.setattr(proc.subprocess, "run",
                        lambda cmd, **kwargs: _FakeProc(3, b"\xffok"))
    assert proc.run(["tool"]) == (3, "\ufffdok")


def test_run_oserror_returns_127(monkeypatch):
    def boom(cmd, **kwargs):
        raise OSError("no such file")

    monkeypatch.setattr(proc.subprocess, "run", boom)
    rc, text = proc.run(["missing-tool", "x"])
    assert rc == 127
    assert text == "无法执行 missing-tool：no such file"


def test_run_timeout_returns_124(monkeypatch):
    def slow(cmd, **kwargs):
        raise subprocess.TimeoutExpired(cmd=cmd, timeout=kwargs.get("timeout"))

    monkeypatch.setattr(proc.subprocess, "run", slow)
    rc, text = proc.run(["sleep", "5"], timeout=3)
    assert rc == 124
    assert text == "超时（3s）：sleep 5"
