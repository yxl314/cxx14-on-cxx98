# -*- coding: utf-8 -*-
"""`tools/api_inventory_gate.py` 单元测试。

依赖 api_inventory / api_diff 的模块对象以 monkeypatch 替换；
JSON 清单文件全部为合成 payload，不调用真实 clang。
"""

from __future__ import print_function

import builtins
import importlib.util
import json
import os
import sys
import types

import pytest

import api_inventory


def _load_tool(filename, module_name):
    """按 coverage 的 `--cov=tools/<file>.py` 模块名加载工具源码。

    coverage 7.18 会把非目录的 --cov 值当作模块名；用该模块名加载后，
    给定覆盖率命令才能匹配并统计到本文件。
    """

    root = os.path.dirname(os.path.dirname(os.path.dirname(
        os.path.abspath(__file__))))
    path = os.path.join(root, filename)
    spec = importlib.util.spec_from_file_location(module_name, path)
    module = importlib.util.module_from_spec(spec)
    sys.modules[module_name] = module
    spec.loader.exec_module(module)
    return module


def _run_as_main(module, module_name):
    path = module.__file__
    with open(path, "r", encoding="utf-8") as handle:
        source = handle.read()
    namespace = {
        "__name__": "__main__",
        "__file__": path,
        "__spec__": types.SimpleNamespace(name=module_name),
    }
    with pytest.raises(SystemExit) as exc:
        exec(compile(source, path, "exec"), namespace)
    return exc.value


# 先以 coverage 兼容模块名加载 api_diff，避免后续普通 import 抢先，
# 使给定 --cov=tools/api_diff.py 命令仍能统计到该文件。
_MEASURED_API_DIFF = _load_tool("api_diff.py", "tools/api_diff.py")

import api_diff  # noqa: E402

gate = _load_tool("api_inventory_gate.py", "tools/api_inventory_gate.py")


def _write_json(path, payload):
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text(json.dumps(payload, ensure_ascii=False),
                    encoding="utf-8")


# ---------------------------------------------------------------------------
# CLI 参数 / CXX 驱动
# ---------------------------------------------------------------------------


def test_args_defaults():
    args = gate._args([])
    assert args.repo == "."
    assert args.out_dir == os.path.join("build", "api-inventory")
    assert args.list_modules is False


def test_args_explicit():
    args = gate._args([
        "--repo", "/repo", "--out-dir", "custom/out", "--list-modules"])
    assert args.repo == "/repo"
    assert args.out_dir == "custom/out"
    assert args.list_modules is True


def test_cxx_driver_defaults(monkeypatch):
    monkeypatch.delenv("CXX", raising=False)
    assert gate._cxx_driver() == "clang++"


def test_cxx_driver_uses_first_shlex_word(monkeypatch):
    monkeypatch.setenv("CXX", "ccache clang++-15")
    assert gate._cxx_driver() == "ccache"


def test_cxx_driver_strips_and_falls_back_for_blank(monkeypatch):
    monkeypatch.setenv("CXX", "  g++  ")
    assert gate._cxx_driver() == "g++"
    monkeypatch.setenv("CXX", "   ")
    assert gate._cxx_driver() == "clang++"


def test_cxx_driver_falls_back_on_bad_shell_quoting(monkeypatch):
    monkeypatch.setenv("CXX", "'")
    assert gate._cxx_driver() == "'"


def test_cxx_driver_falls_back_for_empty_split(monkeypatch):
    monkeypatch.setenv("CXX", "weird")
    monkeypatch.setattr(gate.shlex, "split", lambda raw: [])
    assert gate._cxx_driver() == "clang++"


# ---------------------------------------------------------------------------
# 依赖探测
# ---------------------------------------------------------------------------


def test_missing_dependency_import_error(monkeypatch):
    monkeypatch.setitem(sys.modules, "api_inventory", None)
    assert gate._missing_dependency() == "模块 api_inventory 不可导入"


def test_missing_dependency_when_libclang_missing(monkeypatch):
    monkeypatch.setattr(api_inventory, "_ci", None)
    message = gate._missing_dependency()
    assert "libclang" in message


def test_missing_dependency_when_cxx_not_executable(monkeypatch):
    monkeypatch.setattr(api_inventory, "_ci", object())
    monkeypatch.setattr(gate, "_cxx_driver", lambda: "clang++")
    monkeypatch.setattr(gate.shutil, "which", lambda name: None)
    message = gate._missing_dependency()
    assert "clang++ 不可执行" in message


def test_missing_dependency_available(monkeypatch):
    checked = []
    monkeypatch.setattr(api_inventory, "_ci", object())
    monkeypatch.setattr(gate, "_cxx_driver", lambda: "ccache-clang")
    monkeypatch.setattr(gate.shutil, "which",
                        lambda name: checked.append(name) or "/usr/bin/x")
    assert gate._missing_dependency() == ""
    assert checked == ["ccache-clang"]


# ---------------------------------------------------------------------------
# 清单 JSON 读取 / 计数
# ---------------------------------------------------------------------------


def test_load_surface_missing_and_valid(tmp_path):
    out_dir = str(tmp_path / "out")
    assert gate._load_surface(out_dir, "m-target") is None
    path = tmp_path / "out" / "m-target.json"
    _write_json(path, {"count": 2, "symbols": [{"qualname": "x"}]})
    assert gate._load_surface(out_dir, "m-target") == {
        "count": 2, "symbols": [{"qualname": "x"}]}


def test_load_surface_corrupt_json_returns_none(tmp_path):
    out_dir = str(tmp_path / "out")
    path = tmp_path / "out" / "m-target.json"
    path.parent.mkdir(parents=True)
    path.write_text("{bad", encoding="utf-8")
    assert gate._load_surface(out_dir, "m-target") is None


def test_load_surface_oserror_returns_none(tmp_path, monkeypatch):
    out_dir = str(tmp_path / "out")
    path = tmp_path / "out" / "m-target.json"
    _write_json(path, {"count": 1})
    real_open = builtins.open

    def fake_open(target, *open_args, **open_kwargs):
        if str(target) == str(path):
            raise OSError("denied")
        return real_open(target, *open_args, **open_kwargs)

    monkeypatch.setattr(builtins, "open", fake_open)
    assert gate._load_surface(out_dir, "m-target") is None


@pytest.mark.parametrize("payload,expected", [
    (None, 0),
    ([], 0),
    ({}, 0),
    ({"count": "5"}, 0),
    ({"count": 3, "symbols": [{"qualname": "x"}]}, 3),
    ({"count": 0, "symbols": [{"qualname": "x"}]}, 0),
    ({"symbols": [{"qualname": "x"}, {"qualname": "y"}]}, 2),
    ({"symbols": []}, 0),
    ({"symbols": "not-a-list"}, 0),
    ({"count": -1}, -1),
])
def test_surface_count(payload, expected):
    assert gate._surface_count(payload) == expected


# ---------------------------------------------------------------------------
# 模块清单完整性
# ---------------------------------------------------------------------------


def _patched_loader(monkeypatch, payloads):
    calls = []

    def fake_load(out_dir, name):
        calls.append(name)
        return payloads.get(name)

    monkeypatch.setattr(gate, "_load_surface", fake_load)
    return calls


def test_check_module_surfaces_ok(monkeypatch):
    calls = _patched_loader(monkeypatch, {
        "m-target": {"count": 2},
        "m-reference": {"count": 3},
    })
    assert gate._check_module_surfaces(
        "m", {"std": ["vector"]}, "out") == []
    assert calls == ["m-target", "m-reference"]


def test_check_module_surfaces_missing_target_without_std(monkeypatch):
    calls = _patched_loader(monkeypatch, {})
    assert gate._check_module_surfaces("m", {}, "out") == [
        "m: 缺少 target 清单"]
    assert calls == ["m-target"]


def test_check_module_surfaces_empty_target_and_missing_reference(
        monkeypatch):
    _patched_loader(monkeypatch, {"m-target": {"count": 0}})
    assert gate._check_module_surfaces(
        "m", {"std": ["vector"]}, "out") == [
            "m: target 清单为空", "m: 缺少 reference 清单"]


def test_check_module_surfaces_empty_reference(monkeypatch):
    _patched_loader(monkeypatch, {
        "m-target": {"symbols": [{"qualname": "x"}]},
        "m-reference": {"symbols": []},
    })
    assert gate._check_module_surfaces(
        "m", {"std": ["vector"]}, "out") == ["m: reference 清单为空"]


def test_check_module_surfaces_empty_std_list_skips_reference(monkeypatch):
    calls = _patched_loader(monkeypatch, {
        "m-target": {"symbols": [{"qualname": "x"}]},
    })
    assert gate._check_module_surfaces("m", {"std": []}, "out") == []
    assert calls == ["m-target"]


# ---------------------------------------------------------------------------
# 清单整体校验
# ---------------------------------------------------------------------------


def _write_gate_config(tmp_path, payload):
    path = tmp_path / "api_inventory.json"
    path.write_text(json.dumps(payload), encoding="utf-8")
    return path


def test_check_inventory_reports_missing_empty_and_umbrella(tmp_path,
                                                            monkeypatch):
    cfg_path = _write_gate_config(tmp_path, {"modules": {
        "ext": None,
        "skip": {"skip": True},
        "m": {"std": []},
        "n": {"std": ["vector"]},
    }})
    monkeypatch.setattr(api_inventory, "DEFAULT_CONFIG", str(cfg_path))
    out_dir = tmp_path / "out"
    out_dir.mkdir()

    errors = gate._check_inventory(str(out_dir))
    assert errors == [
        "m: 缺少 target 清单",
        "n: 缺少 target 清单",
        "n: 缺少 reference 清单",
        "缺少 umbrella-target 清单",
    ]

    _write_json(out_dir / "m-target.json", {"count": 0})
    _write_json(out_dir / "n-target.json", {"symbols": [{"qualname": "x"}]})
    _write_json(out_dir / "n-reference.json", {"symbols": []})
    _write_json(out_dir / "umbrella-target.json", {"symbols": []})
    errors = gate._check_inventory(str(out_dir))
    assert errors == [
        "m: target 清单为空",
        "n: reference 清单为空",
        "umbrella-target 清单为空",
    ]

    _write_json(out_dir / "m-target.json", {"count": 1})
    _write_json(out_dir / "n-reference.json", {"count": 2})
    _write_json(out_dir / "umbrella-target.json", {"count": 1})
    assert gate._check_inventory(str(out_dir)) == []


def test_check_inventory_config_without_modules_key(tmp_path, monkeypatch):
    cfg_path = _write_gate_config(tmp_path, {})
    monkeypatch.setattr(api_inventory, "DEFAULT_CONFIG", str(cfg_path))
    out_dir = tmp_path / "out"
    _write_json(out_dir / "umbrella-target.json", {"count": 1})
    assert gate._check_inventory(str(out_dir)) == []


@pytest.mark.parametrize("content", [None, "{bad json"])
def test_check_inventory_config_unreadable(tmp_path, monkeypatch, content):
    cfg_path = tmp_path / "api_inventory.json"
    if content is not None:
        cfg_path.write_text(content, encoding="utf-8")
    monkeypatch.setattr(api_inventory, "DEFAULT_CONFIG", str(cfg_path))
    errors = gate._check_inventory(str(tmp_path / "out"))
    assert len(errors) == 1
    assert "无法读取清单配置" in errors[0]


# ---------------------------------------------------------------------------
# 调用 inventory / diff
# ---------------------------------------------------------------------------


def test_run_inventory_runs_both_phases(monkeypatch):
    calls = []
    monkeypatch.setattr(
        api_inventory, "main",
        lambda argv: calls.append(list(argv)) or 0)
    assert gate._run_inventory("/repo", "/out") == 0
    assert calls == [
        ["--repo", "/repo", "--out-dir", "/out"],
        ["--repo", "/repo", "--out-dir", "/out", "--umbrella"],
    ]


def test_run_inventory_stops_on_failure(monkeypatch):
    calls = []
    monkeypatch.setattr(
        api_inventory, "main",
        lambda argv: calls.append(list(argv)) or 3)
    assert gate._run_inventory("/repo", "/out") == 3
    assert len(calls) == 1


def test_run_diff_passes_expected_arguments(monkeypatch):
    calls = []
    monkeypatch.setattr(
        api_diff, "main",
        lambda argv: calls.append(list(argv)) or 5)
    assert gate._run_diff("/repo", "/out") == 5
    assert calls == [[
        "--repo", "/repo", "--out-dir", "/out", "--umbrella", "--gate",
        "--report", api_diff.REPORT_REL, "--check-report",
    ]]


# ---------------------------------------------------------------------------
# main 分支
# ---------------------------------------------------------------------------


def _patch_main(monkeypatch, **overrides):
    defaults = {
        "_missing_dependency": lambda: "",
        "_run_inventory": lambda repo, out_dir: 0,
        "_check_inventory": lambda out_dir: [],
        "_run_diff": lambda repo, out_dir: 0,
    }
    defaults.update(overrides)
    for name, function in defaults.items():
        monkeypatch.setattr(gate, name, function)


def _fail(*args, **kwargs):
    pytest.fail("不应执行到这里")


def test_main_list_modules(monkeypatch, capsys):
    calls = []
    monkeypatch.setattr(api_inventory, "main",
                        lambda argv: calls.append(list(argv)) or 3)
    monkeypatch.setattr(gate, "_missing_dependency", _fail)
    monkeypatch.setattr(gate, "_run_inventory", _fail)
    monkeypatch.setattr(gate, "_check_inventory", _fail)
    monkeypatch.setattr(gate, "_run_diff", _fail)
    assert gate.main(["--list-modules", "--repo", "."]) == 3
    assert calls == [["--repo", os.path.abspath("."), "--list-modules"]]
    assert capsys.readouterr().out == ""


def test_main_dependency_missing_skips(monkeypatch, capsys):
    _patch_main(monkeypatch, _missing_dependency=lambda: "libclang missing",
                _run_inventory=_fail, _check_inventory=_fail, _run_diff=_fail)
    assert gate.main(["--repo", "/repo"]) == 77
    assert "SKIP: libclang missing" in capsys.readouterr().out


def test_main_success_relative_out_dir(monkeypatch, tmp_path, capsys):
    calls = {}

    def run_inventory(repo, out_dir):
        calls["inventory"] = (repo, out_dir)
        return 0

    def check_inventory(out_dir):
        calls["check"] = out_dir
        return []

    def run_diff(repo, out_dir):
        calls["diff"] = (repo, out_dir)
        return 0

    _patch_main(monkeypatch, _run_inventory=run_inventory,
                _check_inventory=check_inventory, _run_diff=run_diff)
    repo = os.path.abspath(str(tmp_path / "repo"))
    assert gate.main(["--repo", repo, "--out-dir", "custom/out"]) == 0
    assert calls == {
        "inventory": (repo, os.path.join(repo, "custom/out")),
        "check": os.path.join(repo, "custom/out"),
        "diff": (repo, os.path.join(repo, "custom/out")),
    }
    assert "API INVENTORY GATE PASS" in capsys.readouterr().out


def test_main_success_absolute_out_dir(monkeypatch, tmp_path):
    calls = {}

    def run_inventory(repo, out_dir):
        calls["inventory"] = out_dir
        return 0

    def check_inventory(out_dir):
        calls["check"] = out_dir
        return []

    def run_diff(repo, out_dir):
        calls["diff"] = out_dir
        return 0

    _patch_main(monkeypatch, _run_inventory=run_inventory,
                _check_inventory=check_inventory, _run_diff=run_diff)
    abs_out = str(tmp_path / "abs-out")
    assert gate.main(["--repo", str(tmp_path / "repo"),
                      "--out-dir", abs_out]) == 0
    assert calls == {"inventory": abs_out, "check": abs_out, "diff": abs_out}


def test_main_inventory_failure(monkeypatch, capsys):
    _patch_main(monkeypatch, _run_inventory=lambda repo, out_dir: 3,
                _check_inventory=_fail, _run_diff=_fail)
    assert gate.main(["--repo", "/repo"]) == 2
    assert "api_inventory rc=3" in capsys.readouterr().err


def test_main_inventory_errors_fail(monkeypatch, capsys):
    _patch_main(monkeypatch,
                _check_inventory=lambda out_dir: [
                    "a: target 清单为空", "b: 缺少 reference 清单"],
                _run_diff=_fail)
    assert gate.main(["--repo", "/repo"]) == 2
    err = capsys.readouterr().err
    assert "API 清单数据异常" in err
    assert "  - a: target 清单为空" in err
    assert "  - b: 缺少 reference 清单" in err


def test_main_diff_failure(monkeypatch, capsys):
    _patch_main(monkeypatch, _run_diff=lambda repo, out_dir: 1)
    assert gate.main(["--repo", "/repo"]) == 1
    captured = capsys.readouterr()
    assert "API INVENTORY GATE PASS" not in captured.out
    assert "API INVENTORY GATE FAIL" in captured.err


def test_main_system_exit_is_internal_error(monkeypatch, capsys):
    def boom(repo, out_dir):
        raise SystemExit(4)

    _patch_main(monkeypatch, _run_inventory=boom, _check_inventory=_fail,
                _run_diff=_fail)
    assert gate.main(["--repo", "/repo"]) == 2
    assert "api gate SystemExit: 4" in capsys.readouterr().err


@pytest.mark.parametrize("error", [ImportError("no module"),
                                   OSError("no driver")])
def test_main_optional_dependency_errors_skip(monkeypatch, capsys, error):
    def boom(repo, out_dir):
        raise error

    _patch_main(monkeypatch, _run_inventory=boom, _check_inventory=_fail,
                _run_diff=_fail)
    assert gate.main(["--repo", "/repo"]) == 77
    assert "SKIP: 工具环境不可用" in capsys.readouterr().out


def test_main_internal_error_fails_not_skips(monkeypatch, capsys):
    def boom(repo, out_dir):
        raise RuntimeError("boom")

    _patch_main(monkeypatch, _run_inventory=boom, _check_inventory=_fail,
                _run_diff=_fail)
    assert gate.main(["--repo", "/repo"]) == 2
    captured = capsys.readouterr()
    assert "内部错误（boom）" in captured.err
    assert "SKIP:" not in captured.out
    assert "SKIP:" not in captured.err


def test_main_uses_sys_argv_when_argv_falsy(monkeypatch, tmp_path):
    _patch_main(monkeypatch)
    monkeypatch.setattr(
        sys, "argv", ["api_inventory_gate.py", "--repo", str(tmp_path)])
    assert gate.main([]) == 0


def test_module_main_guard_inserts_tools_dir(monkeypatch):
    calls = []
    monkeypatch.setattr(api_inventory, "main",
                        lambda argv: calls.append(list(argv)) or 0)
    monkeypatch.setattr(sys, "argv",
                        ["api_inventory_gate.py", "--list-modules"])
    tools_dir = os.path.dirname(os.path.abspath(gate.__file__))
    monkeypatch.setattr(sys, "path", [
        entry for entry in sys.path
        if os.path.abspath(entry) != tools_dir])
    code = _run_as_main(gate, "tools/api_inventory_gate.py").code
    assert code == 0
    assert calls and calls[0][-1] == "--list-modules"
