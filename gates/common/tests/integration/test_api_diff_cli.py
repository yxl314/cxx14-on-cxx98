"""端到端 CLI 测试：`gates/header_invocation/api_diff.py` 使用合成清单 JSON。

不启动 clang / api_inventory；通过 `--config` 指向临时配置，`--repo` 指向临时仓库。
"""

from __future__ import print_function

import json
import os
from support import (symbol as _symbol, surface_payload as _payload,
                     write_json as _write_json)


def _prepare_repo(tmp_path):
    repo = tmp_path / "repo"
    data = repo / "data" / "api"
    _write_json(data / "m-reference.json", _payload("m", "reference", [
        _symbol("std::foo", "function", "int()"),
        _symbol("std::bar", "class"),
    ]))
    _write_json(data / "m-target.json", _payload("m", "target", [
        _symbol("cxx14::foo", "function", "int()"),
    ]))
    config = {"modules": {"m": {"std": ["vector"]}}}
    config_path = repo / "config.json"
    _write_json(config_path, config)
    return repo, config_path


def _script(tools_dir, name="api_diff.py"):
    return os.path.join(tools_dir, "header_invocation", name)


def test_api_diff_cli_report_json_gate_and_umbrella(tmp_path, run_cli,
                                                    tools_dir):
    repo, config_path = _prepare_repo(tmp_path)
    script = _script(tools_dir)

    result = run_cli([
        script, "--repo", str(repo), "--config", str(config_path),
        "--out-dir", "data/api", "--report", "docs/report.md", "--json",
    ], cwd=str(repo))
    assert result.returncode == 0, result.stderr
    payload = json.loads(result.stdout)
    assert payload[0]["module"] == "m"
    assert payload[0]["missing"] == [{"qualname": "bar", "kind": "class"}]
    assert (repo / "docs" / "report.md").is_file()
    assert (repo / "docs" / "report.md").read_text(
        encoding="utf-8").startswith("# API 清单对账报告")

    check = run_cli([
        script, "--repo", str(repo), "--config", str(config_path),
        "--out-dir", "data/api", "--report", "docs/report.md",
        "--check-report",
    ], cwd=str(repo))
    assert check.returncode == 0, check.stderr
    assert "report check PASS" in check.stdout

    stale = repo / "docs" / "report.md"
    stale.write_text("stale", encoding="utf-8")
    check = run_cli([
        script, "--repo", str(repo), "--config", str(config_path),
        "--out-dir", "data/api", "--report", "docs/report.md",
        "--check-report",
    ], cwd=str(repo))
    assert check.returncode == 1
    assert "REPORT CHECK FAIL" in check.stderr

    gate = run_cli([
        script, "--repo", str(repo), "--config", str(config_path),
        "--out-dir", "data/api", "--report", "", "--gate",
    ], cwd=str(repo))
    assert gate.returncode == 1
    assert "GATE FAIL" in gate.stderr

    _write_json(repo / "data" / "api" / "umbrella-target.json",
                _payload("__umbrella__", "target", [
                    _symbol("std::foo", "function", "int()"),
                    _symbol("std::bar", "class"),
                ]))
    gate = run_cli([
        script, "--repo", str(repo), "--config", str(config_path),
        "--out-dir", "data/api", "--report", "", "--gate", "--umbrella",
    ], cwd=str(repo))
    assert gate.returncode == 0, gate.stderr
    assert "GATE PASS" in gate.stdout


def test_api_diff_cli_strict_extra_and_mismatch(tmp_path, run_cli, tools_dir):
    repo = tmp_path / "repo"
    data = repo / "data" / "api"
    _write_json(data / "clean-reference.json", _payload("clean", "reference", [
        _symbol("std::foo", "function", "int()"),
    ]))
    _write_json(data / "clean-target.json", _payload("clean", "target", [
        _symbol("cxx14::foo", "function", "int()"),
        _symbol("cxx14::extra", "function", "void()"),
    ]))
    _write_json(data / "mism-reference.json", _payload("mism", "reference", [
        _symbol("std::foo", "function", "int()"),
    ]))
    _write_json(data / "mism-target.json", _payload("mism", "target", [
        _symbol("cxx14::foo", "function", "long()"),
    ]))
    config_path = repo / "config.json"
    _write_json(config_path, {"modules": {
        "clean": {"std": ["vector"]},
        "mism": {"std": ["vector"]},
    }})
    script = _script(tools_dir)
    base = [script, "--repo", str(repo), "--config", str(config_path),
            "--out-dir", "data/api", "--report", ""]

    result = run_cli(base + ["--gate", "--module", "clean"], cwd=str(repo))
    assert result.returncode == 0, result.stderr
    assert "GATE PASS" in result.stdout

    result = run_cli(
        base + ["--gate", "--module", "clean", "--strict-extra"],
        cwd=str(repo))
    assert result.returncode == 1
    assert "顶层 extra=1" in result.stderr

    result = run_cli(
        base + ["--gate", "--module", "mism"], cwd=str(repo))
    assert result.returncode == 0, result.stderr

    result = run_cli(
        base + ["--gate", "--module", "mism", "--strict-mismatch"],
        cwd=str(repo))
    assert result.returncode == 1
    assert "顶层 mismatch=1" in result.stderr
