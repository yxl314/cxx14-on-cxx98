# -*- coding: utf-8 -*-
"""gate.cli：guard_main 共享 CLI 骨架（进程内 argv 驱动）。"""

import sys

import pytest

from gate import cli


class _Guard(object):
    def __init__(self, repo, args, run_result=0, run_error=None):
        self.repo = repo
        self.args = args
        self.run_result = run_result
        self.run_error = run_error
        self.run_calls = 0
        self.cleanup_calls = 0

    def run(self):
        self.run_calls += 1
        if self.run_error is not None:
            raise self.run_error
        return self.run_result

    def cleanup(self):
        self.cleanup_calls += 1


@pytest.fixture
def stdio_calls(monkeypatch):
    calls = []
    monkeypatch.setattr(cli, "configure_stdio", lambda: calls.append(1))
    return calls


def _fail_default_repo():
    raise AssertionError("显式 --repo 时不应调用 default_repo")


def test_guard_main_selftest_short_circuits(monkeypatch, stdio_calls):
    selftest_calls = []

    def make_guard(repo, args):
        raise AssertionError("--selftest 不应构造 Guard")

    def selftest():
        selftest_calls.append(1)
        return 5

    monkeypatch.setattr(sys, "argv", ["guard-tool", "--selftest"])
    assert cli.guard_main("描述", make_guard, selftest) == 5
    assert selftest_calls == [1]
    assert stdio_calls == [1]


def test_guard_main_defaults_to_default_repo(monkeypatch, stdio_calls):
    monkeypatch.setattr(sys, "argv", ["guard-tool"])
    monkeypatch.setattr(cli, "default_repo", lambda: "/default/repo")
    guards = []

    def make_guard(repo, args):
        guard = _Guard(repo, args, run_result=7)
        guards.append(guard)
        return guard

    assert cli.guard_main("描述", make_guard, lambda: 0) == 7
    guard = guards[0]
    assert guard.repo == "/default/repo"
    assert guard.args.repo is None
    assert guard.args.build_dir is None
    assert guard.args.cxx == "g++"
    assert guard.args.gate is False
    assert guard.args.selftest is False
    assert guard.run_calls == 1
    assert guard.cleanup_calls == 1


def test_guard_main_custom_setup_and_explicit_args(monkeypatch, stdio_calls):
    monkeypatch.setattr(sys, "argv", [
        "guard-tool", "--repo", "/explicit/repo", "--build-dir", "/fake/build",
        "--cxx", "clang++", "--gate", "--no-build"])
    monkeypatch.setattr(cli, "default_repo", _fail_default_repo)
    guards = []

    def setup(parser):
        parser.add_argument("--no-build", action="store_true")

    def make_guard(repo, args):
        guard = _Guard(repo, args, run_result=0)
        guards.append(guard)
        return guard

    assert cli.guard_main("描述", make_guard, lambda: 1, setup) == 0
    guard = guards[0]
    assert guard.repo == "/explicit/repo"
    assert guard.args.repo == "/explicit/repo"
    assert guard.args.build_dir == "/fake/build"
    assert guard.args.cxx == "clang++"
    assert guard.args.gate is True
    assert guard.args.no_build is True
    assert guard.run_calls == 1
    assert guard.cleanup_calls == 1


def test_guard_main_cleanup_runs_on_run_error(monkeypatch, stdio_calls):
    monkeypatch.setattr(sys, "argv", ["guard-tool", "--repo", "/r"])
    guards = []

    def make_guard(repo, args):
        guard = _Guard(repo, args, run_error=RuntimeError("run boom"))
        guards.append(guard)
        return guard

    with pytest.raises(RuntimeError, match="run boom"):
        cli.guard_main("描述", make_guard, lambda: 0)
    assert guards[0].run_calls == 1
    assert guards[0].cleanup_calls == 1


def test_guard_main_help_exits_zero(capsys, monkeypatch, stdio_calls):
    monkeypatch.setattr(sys, "argv", ["guard-tool", "--help"])
    with pytest.raises(SystemExit) as exc:
        cli.guard_main("自定义描述文本", lambda repo, args: None, lambda: 0)
    assert exc.value.code == 0
    out = capsys.readouterr().out
    assert "自定义描述文本" in out
    for option in ("--repo", "--build-dir", "--cxx", "--gate", "--selftest"):
        assert option in out
