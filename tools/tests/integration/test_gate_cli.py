# -*- coding: utf-8 -*-
"""CLI 入口集成测试：gate_skip 子进程与 gate.cli.guard_main 驱动脚本。

只使用 Python 解释器 + 临时目录，不依赖任何外部工具/网络。
"""

import os
import subprocess
import sys

REPO_ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__),
                                         "..", "..", ".."))
TOOLS_DIR = os.path.join(REPO_ROOT, "tools")
GATE_SKIP_SCRIPT = os.path.join(TOOLS_DIR, "gate_skip.py")


def _run(args, cwd=None, env=None, timeout=60):
    merged = dict(os.environ)
    if env:
        merged.update(env)
    return subprocess.run(
        [sys.executable] + list(args),
        cwd=cwd,
        env=merged,
        stdout=subprocess.PIPE,
        stderr=subprocess.PIPE,
        encoding="utf-8",
        timeout=timeout,
    )


# -- gate_skip.py 子进程 CLI -----------------------------------------------

def test_gate_skip_script_default_exit_77(tmp_path):
    proc = _run([GATE_SKIP_SCRIPT, "--gate", "ci_gate",
                 "--reason", "缺少外部工具（合成）"], cwd=str(tmp_path))
    assert proc.returncode == 77
    assert proc.stdout == "SKIP ci_gate: 缺少外部工具（合成）\n"
    assert proc.stderr == ""


def test_gate_skip_script_pass_exit_0(tmp_path):
    proc = _run([GATE_SKIP_SCRIPT, "--gate", "legacy", "--reason", "r",
                 "--pass"], cwd=str(tmp_path))
    assert proc.returncode == 0
    lines = proc.stdout.splitlines()
    assert lines[0] == "SKIP legacy: r"
    assert "旧 CTest 无 SKIP_RETURN_CODE" in lines[1]


def test_gate_skip_script_unnamed_gate(tmp_path):
    proc = _run([GATE_SKIP_SCRIPT, "--reason", "only reason"],
                cwd=str(tmp_path))
    assert proc.returncode == 77
    assert proc.stdout == "SKIP (未命名): only reason\n"


def test_gate_skip_script_missing_reason_exit_2(tmp_path):
    proc = _run([GATE_SKIP_SCRIPT, "--gate", "x"], cwd=str(tmp_path))
    assert proc.returncode == 2
    assert proc.stdout == ""
    assert "--reason" in proc.stderr


def test_gate_skip_script_help_exit_0(tmp_path):
    proc = _run([GATE_SKIP_SCRIPT, "--help"], cwd=str(tmp_path))
    assert proc.returncode == 0
    assert "usage:" in proc.stdout
    for option in ("--gate", "--reason", "--pass"):
        assert option in proc.stdout


# -- gate.cli.guard_main 驱动脚本 ------------------------------------------

DRIVER = '''# -*- coding: utf-8 -*-
import sys

from gate.cli import guard_main


class Guard(object):
    def __init__(self, repo, args):
        self.repo = repo
        self.args = args

    def run(self):
        print("RUN repo=%s cxx=%s build=%s gate=%s extra=%s"
              % (self.repo, self.args.cxx, self.args.build_dir,
                 self.args.gate, self.args.extra))
        return 0

    def cleanup(self):
        print("CLEANUP")


def setup(parser):
    parser.add_argument("--extra", default="none")


def selftest():
    print("SELFTEST-RAN")
    return 9


sys.exit(guard_main("driver description", lambda repo, args: Guard(repo, args),
                    selftest, setup))
'''


def _write_driver(tmp_path):
    script = tmp_path / "driver.py"
    script.write_text(DRIVER, encoding="utf-8")
    return str(script)


def _tool_env():
    return {"PYTHONPATH": TOOLS_DIR}


def test_guard_main_driver_runs_guard_and_cleanup(tmp_path):
    script = _write_driver(tmp_path)
    repo = tmp_path / "repo"
    repo.mkdir()
    proc = _run([script, "--repo", str(repo), "--build-dir", "b",
                 "--cxx", "clang++", "--gate", "--extra", "zz"],
                cwd=str(tmp_path), env=_tool_env())
    assert proc.returncode == 0, proc.stderr
    assert proc.stdout.splitlines() == [
        "RUN repo=%s cxx=clang++ build=b gate=True extra=zz" % repo,
        "CLEANUP",
    ]


def test_guard_main_driver_selftest_short_circuits(tmp_path):
    script = _write_driver(tmp_path)
    proc = _run([script, "--selftest"], cwd=str(tmp_path), env=_tool_env())
    assert proc.returncode == 9
    assert proc.stdout.strip() == "SELFTEST-RAN"
    assert "CLEANUP" not in proc.stdout


def test_guard_main_driver_default_repo(tmp_path):
    script = _write_driver(tmp_path)
    proc = _run([script], cwd=str(tmp_path), env=_tool_env())
    assert proc.returncode == 0, proc.stderr
    first = proc.stdout.splitlines()[0]
    assert first == ("RUN repo=%s cxx=g++ build=None gate=False extra=none"
                     % REPO_ROOT)


def test_guard_main_driver_cleanup_on_run_error(tmp_path):
    script = tmp_path / "driver_fail.py"
    script.write_text(DRIVER.replace(
        "return 0", "raise RuntimeError('run failed')"), encoding="utf-8")
    repo = tmp_path / "repo"
    repo.mkdir()
    proc = _run([str(script), "--repo", str(repo)], cwd=str(tmp_path),
                env=_tool_env())
    assert proc.returncode == 1
    lines = proc.stdout.splitlines()
    assert lines[0].startswith("RUN repo=%s" % repo)
    assert lines[1] == "CLEANUP"
    assert "RuntimeError: run failed" in proc.stderr


# -- gate.proc.run 真实子进程（仅 Python 解释器，无外部工具） ---------------

def test_proc_run_real_subprocess():
    from gate.proc import run

    rc, text = run([sys.executable, "-c",
                    "import sys; print('hello'); sys.exit(3)"], timeout=30)
    assert rc == 3
    assert text.strip() == "hello"


def test_proc_run_missing_executable_returns_127(tmp_path):
    from gate.proc import run

    rc, text = run([str(tmp_path / "does-not-exist")], timeout=10)
    assert rc == 127
    assert "无法执行" in text
