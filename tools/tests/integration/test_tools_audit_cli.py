# -*- coding: utf-8 -*-
"""Integration CLI tests for ``tools/tools_audit.py`` (CPD + PMD-lite).

CPD external tools are fake executables; synthetic repos contain only small
Python files, so the audit runs fast and deterministically.
"""
from __future__ import print_function

import os
import sys

TOOLS_DIR = os.path.dirname(os.path.dirname(os.path.dirname(
    os.path.abspath(__file__))))


def _write(path, text):
    path = str(path)
    parent = os.path.dirname(path)
    if parent:
        os.makedirs(parent, exist_ok=True)
    with open(path, "w", encoding="utf-8") as handle:
        handle.write(text)
    return path


def _executable(path, text):
    _write(path, text)
    os.chmod(str(path), 0o755)
    return str(path)


def _synthetic_repo(tmp_path, bad=False):
    # resolve_repo() treats ``<repo>/cxx14`` as the new-layout marker, so the
    # synthetic repository root is the tmp_path itself (tools/ + include/).
    root = tmp_path
    # resolve_repo() uses the default "cmake" marker to recognise a new-layout
    # repository root; without it the parent directory would be used.
    (root / "cmake").mkdir(exist_ok=True)
    _write(root / "include" / "cxx14" / "cxx14.hpp", "// x\n")
    _write(root / "tools" / "good.py",
           '"""good."""\n\n\ndef add(a, b):\n    return a + b\n')
    if bad:
        _write(root / "tools" / "bad.py",
               '"""bad."""\n\n\ndef bad(x):\n'
               "    try:\n        return x\n    except:\n        return 0\n\n"
               "LONG = '" + "y" * 130 + "'\n")
    return str(root)


def _fake_cpd(tmp_path, mode="clean"):
    fakebin = tmp_path / "fakebin"
    fakebin.mkdir()
    _executable(fakebin / "jscpd", "\n".join([
        "#!%s" % sys.executable,
        "import sys",
        "mode = %r" % mode,
        "if mode == 'clones':",
        "    print('\\x1b[31mFound 2 clones\\x1b[0m')",
        "    sys.exit(1)",
        "print('Found 0 clones')",
        "sys.exit(0)",
    ]))
    return str(fakebin)


def _run(run_cli, repo, extra=(), path=""):
    return run_cli(
        [os.path.join(TOOLS_DIR, "tools_audit.py"), "--repo", repo]
        + list(extra),
        cwd=repo, env={"PATH": path})


def test_tools_audit_cli_clean_repo_passes(run_cli, tmp_path):
    repo = _synthetic_repo(tmp_path)
    fakebin = _fake_cpd(tmp_path)
    result = _run(run_cli, repo, ["--gate"], path=fakebin)
    assert result.returncode == 0, result.stderr + result.stdout
    assert "小结：PASS" in result.stdout
    assert "CPD 跨文件重复块" in result.stdout


def test_tools_audit_cli_pmd_violation_fails_gate(run_cli, tmp_path):
    repo = _synthetic_repo(tmp_path, bad=True)
    fakebin = _fake_cpd(tmp_path)
    result = _run(run_cli, repo, ["--gate"], path=fakebin)
    assert result.returncode == 1
    assert "PMD-BARE-EXCEPT" in result.stdout
    assert "PMD-LONG-LINE" in result.stdout
    assert "小结：FAIL" in result.stdout


def test_tools_audit_cli_report_profile_does_not_fail(run_cli, tmp_path):
    repo = _synthetic_repo(tmp_path, bad=True)
    fakebin = _fake_cpd(tmp_path)
    result = _run(run_cli, repo, ["--profile", "report"], path=fakebin)
    assert result.returncode == 0
    assert "PMD-BARE-EXCEPT" in result.stdout


def test_tools_audit_cli_cpd_missing_exit_codes(run_cli, tmp_path):
    repo = _synthetic_repo(tmp_path)
    result = _run(run_cli, repo, ["--gate"],
                  path=str(tmp_path / "empty-path"))
    assert result.returncode == 77
    assert "小结：SKIP" in result.stdout

    result = _run(run_cli, repo, ["--gate", "--cpd-missing-ok"],
                  path=str(tmp_path / "empty-path"))
    assert result.returncode == 0
    assert "--cpd-missing-ok" in result.stdout


def test_tools_audit_cli_jscpd_clones_fail(run_cli, tmp_path):
    repo = _synthetic_repo(tmp_path)
    fakebin = _fake_cpd(tmp_path, mode="clones")
    result = _run(run_cli, repo, ["--gate"], path=fakebin)
    assert result.returncode == 1
    assert "jscpd 发现 2 处重复块" in result.stdout


def test_tools_audit_cli_selftest(run_cli, tmp_path):
    repo = _synthetic_repo(tmp_path)
    result = _run(run_cli, repo, ["--selftest"],
                  path=str(tmp_path / "empty-path"))
    assert result.returncode == 0, result.stderr + result.stdout
    assert "SELFTEST PASS" in result.stdout
