# -*- coding: utf-8 -*-
"""端到端 CLI 测试：`tools/api_inventory_gate.py`。

依赖探测通过子进程假 `clang` 包验证 SKIP；完整 PASS/FAIL 流程使用
monkeypatch 替换 inventory 提取（写入合成 JSON），其余检查/对账走真实代码。
"""

from __future__ import print_function

import json
import os
from pathlib import Path

import api_diff
import api_inventory
import api_inventory_gate as gate


def _write_json(path, payload):
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text(json.dumps(payload, ensure_ascii=False), encoding="utf-8")


def _symbol(qualname, kind="function", signature=""):
    return {"qualname": qualname, "kind": kind, "signature": signature}


def _payload(module, surface, symbols):
    return {"module": module, "surface": surface, "count": len(symbols),
            "symbols": symbols}


def _script(tools_dir):
    return os.path.join(tools_dir, "api_inventory_gate.py")


def _write_surfaces(out_dir, surfaces):
    _write_json(out_dir / "m-reference.json", surfaces["reference"])
    _write_json(out_dir / "m-target.json", surfaces["target"])
    _write_json(out_dir / "umbrella-target.json", surfaces["umbrella"])


def test_api_inventory_gate_cli_skips_without_libclang(tmp_path, run_cli,
                                                       tools_dir):
    repo = tmp_path / "repo"
    repo.mkdir()
    fake_site = tmp_path / "fake-site"
    package = fake_site / "clang"
    package.mkdir(parents=True)
    (package / "__init__.py").write_text(
        'raise ImportError("libclang unavailable")\n', encoding="utf-8")
    result = run_cli([
        _script(tools_dir), "--repo", str(repo),
    ], cwd=str(repo), env={"PYTHONPATH": str(fake_site)})
    assert result.returncode == 77, (result.stdout, result.stderr)
    assert "SKIP:" in result.stdout
    assert "libclang" in result.stdout


def test_api_inventory_gate_cli_list_modules(tmp_path, run_cli, tools_dir):
    result = run_cli([_script(tools_dir), "--list-modules"], cwd=str(tmp_path))
    assert result.returncode == 0, result.stderr
    assert "algorithm" in result.stdout
    assert "standard" in result.stdout


def _prepare_gate_repo(tmp_path):
    repo = tmp_path / "repo"
    repo.mkdir()
    config_path = tmp_path / "config.json"
    _write_json(config_path, {"modules": {
        "m": {"std": ["vector"]},
    }})
    surfaces = {
        "reference": _payload("m", "reference", [
            _symbol("std::foo", "function", "int()"),
            _symbol("std::bar", "class"),
        ]),
        "target": _payload("m", "target", [
            _symbol("cxx14::foo", "function", "int()"),
        ]),
        "umbrella": _payload("__umbrella__", "target", [
            _symbol("std::foo", "function", "int()"),
            _symbol("std::bar", "class"),
        ]),
    }
    return repo, config_path, surfaces


def test_api_inventory_gate_cli_pass_and_internal_error(tmp_path, monkeypatch,
                                                        capsys):
    repo, config_path, surfaces = _prepare_gate_repo(tmp_path)
    out_dir = repo / "build" / "api-inventory"
    _write_surfaces(out_dir, surfaces)
    state = dict(surfaces)

    monkeypatch.setattr(api_inventory, "DEFAULT_CONFIG", str(config_path))
    monkeypatch.setattr(api_diff, "DEFAULT_CONFIG", str(config_path))
    monkeypatch.setattr(gate, "_missing_dependency", lambda: "")

    def run_inventory(repo_arg, out_dir_arg):
        path = Path(out_dir_arg)
        _write_surfaces(path, state)
        return 0

    monkeypatch.setattr(gate, "_run_inventory", run_inventory)

    # 先按 gate 的口径（--umbrella）生成报告。
    reported = api_diff.main([
        "--repo", str(repo), "--config", str(config_path),
        "--out-dir", "build/api-inventory", "--umbrella",
        "--report", api_diff.REPORT_REL,
    ])
    assert reported == 0
    capsys.readouterr()

    assert gate.main([
        "--repo", str(repo), "--out-dir", "build/api-inventory",
    ]) == 0
    captured = capsys.readouterr()
    assert "API INVENTORY GATE PASS" in captured.out

    # 空 target 清单属于工具内部数据错误：FAIL(2)，不是 SKIP。
    state["target"] = {"module": "m", "surface": "target", "count": 0,
                       "symbols": []}
    assert gate.main([
        "--repo", str(repo), "--out-dir", "build/api-inventory",
    ]) == 2
    captured = capsys.readouterr()
    assert "API 清单数据异常" in captured.err
    assert "m: target 清单为空" in captured.err
    assert "SKIP:" not in captured.out
    assert "SKIP:" not in captured.err

    # 恢复数据后删掉报告：报告陈旧/缺失按 FAIL(1) 处理。
    state.update(surfaces)
    (repo / api_diff.REPORT_REL).unlink()
    assert gate.main([
        "--repo", str(repo), "--out-dir", "build/api-inventory",
    ]) == 1
    captured = capsys.readouterr()
    assert "API INVENTORY GATE FAIL" in captured.err


def test_api_inventory_gate_cli_inventory_failure(tmp_path, monkeypatch,
                                                  capsys):
    repo, config_path, _surfaces = _prepare_gate_repo(tmp_path)
    monkeypatch.setattr(api_inventory, "DEFAULT_CONFIG", str(config_path))
    monkeypatch.setattr(api_diff, "DEFAULT_CONFIG", str(config_path))
    monkeypatch.setattr(gate, "_missing_dependency", lambda: "")
    monkeypatch.setattr(gate, "_run_inventory", lambda repo_arg, out: 3)
    assert gate.main([
        "--repo", str(repo), "--out-dir", "build/api-inventory",
    ]) == 2
    assert "api_inventory rc=3" in capsys.readouterr().err
