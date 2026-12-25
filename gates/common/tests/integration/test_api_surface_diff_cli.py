"""gates/header_invocation/api_surface_diff.py 端到端 CLI 测试。

用合成 reference/target CSV 跑完整流程：产物写出、逐字节可复现、
`--check` 通过/失败、输入缺失退出码 2；并校验仓库内已提交产物不陈旧。
"""

from __future__ import print_function

import csv
import io
import json
import os

import api_surface_diff as mod
from support import write_text

SCRIPT = os.path.join("header_invocation", "api_surface_diff.py")
REL_DIR = os.path.join("docs", "API分析", "api-surface")


def _csv_text(rows):
    buffer = io.StringIO()
    writer = csv.DictWriter(buffer, fieldnames=list(mod._ROW_DEFAULTS),
                            extrasaction="ignore", lineterminator="\n")
    writer.writeheader()
    for row in rows:
        writer.writerow(row)
    return buffer.getvalue()


def _write_csv(repo, name, rows):
    return write_text(os.path.join(repo, REL_DIR, name), _csv_text(rows))


def _prepare_repo(tmp_path):
    repo = str(tmp_path / "repo")
    reference = [
        mod._row(qualname="std::kept", line="1"),
        mod._row(qualname="KEPT_MACRO", kind="macro",
                 signature="KEPT_MACRO", macro_value="1", line="2"),
        mod._row(qualname="std::gone", line="3"),
    ]
    target = [
        mod._row(qualname="cxx14::kept", signature="void(int) noexcept",
                 line="1"),
        mod._row(qualname="KEPT_MACRO", kind="macro",
                 signature="KEPT_MACRO", macro_value="1", line="2"),
        mod._row(qualname="cxx14::extra", line="3"),
    ]
    _write_csv(repo, "reference.csv", reference)
    _write_csv(repo, "target.csv", target)
    return repo


def _run(run_cli, tools_dir, repo, *extra):
    script = os.path.join(tools_dir, SCRIPT)
    return run_cli([script, "--repo", repo] + list(extra), cwd=repo)


def _read_bytes(out_dir, names):
    result = {}
    for name in names:
        with open(os.path.join(out_dir, name), "rb") as handle:
            result[name] = handle.read()
    return result


def test_cli_writes_stable_outputs_and_check(tmp_path, run_cli, tools_dir):
    repo = _prepare_repo(tmp_path)
    out_dir = os.path.join(repo, REL_DIR, "diff")
    result = _run(run_cli, tools_dir, repo, "--json")
    assert result.returncode == 0, result.stderr
    assert "matched=2" in result.stdout
    names = (mod.SUMMARY_NAME, mod.CSV_NAME, mod.JSON_NAME)
    for name in names:
        assert os.path.isfile(os.path.join(out_dir, name))
    with open(os.path.join(out_dir, mod.SUMMARY_NAME), encoding="utf-8") as h:
        text = h.read()
    assert "reference 3 / target 3" in text
    with open(os.path.join(out_dir, mod.CSV_NAME), encoding="utf-8") as h:
        diff_rows = list(csv.DictReader(h))
    assert {(row["diff_type"], row["qualname"]) for row in diff_rows} == {
        ("reference_only", "std::gone"), ("target_only", "cxx14::extra")}
    with open(os.path.join(out_dir, mod.JSON_NAME),
              encoding="utf-8") as handle:
        payload = json.load(handle)
    assert payload["schema"] == mod.SCHEMA
    assert payload["rows"]["classified"] == 6
    first = _read_bytes(out_dir, names)
    again = _run(run_cli, tools_dir, repo, "--json")
    assert again.returncode == 0, again.stderr
    assert _read_bytes(out_dir, names) == first
    check = _run(run_cli, tools_dir, repo, "--json", "--check")
    assert check.returncode == 0, check.stderr
    assert "DIFF CHECK PASS" in check.stdout


def test_cli_check_detects_stale_and_missing_input(tmp_path, run_cli,
                                                   tools_dir):
    repo = _prepare_repo(tmp_path)
    assert _run(run_cli, tools_dir, repo).returncode == 0
    summary = os.path.join(repo, REL_DIR, "diff", mod.SUMMARY_NAME)
    write_text(summary, "stale")
    check = _run(run_cli, tools_dir, repo, "--check")
    assert check.returncode == 1
    assert "DIFF CHECK FAIL" in check.stderr
    os.unlink(os.path.join(repo, REL_DIR, "target.csv"))
    broken = _run(run_cli, tools_dir, repo)
    assert broken.returncode == 2
    assert "ERROR" in broken.stderr


def test_cli_selftest_and_committed_artifacts(repo_root, run_cli, tools_dir):
    script = os.path.join(tools_dir, SCRIPT)
    selftest = run_cli([script, "--selftest"], cwd=repo_root)
    assert selftest.returncode == 0, selftest.stderr
    assert "selftest: 11/11" in selftest.stdout
    check = run_cli([script, "--repo", repo_root, "--json", "--check"],
                    cwd=repo_root)
    assert check.returncode == 0, check.stderr
    assert "DIFF CHECK PASS" in check.stdout
