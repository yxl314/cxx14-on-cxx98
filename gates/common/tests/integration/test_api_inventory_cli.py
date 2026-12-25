"""端到端 CLI 测试：`gates/header_invocation/api_inventory.py`。

通过临时目录中的假 `clang.cindex` 包 + 假 `CXX` 驱动隔离真实 libclang 与预处理。
"""

from __future__ import print_function

import json
import os
import stat

import clang_fixture
from support import write_json as _write_json

def _write_fake_clang(tmp_path):
    fake_site = tmp_path / "fake-site"
    package = fake_site / "clang"
    package.mkdir(parents=True)
    (package / "__init__.py").write_text(
        "# fake clang package for integration tests\n", encoding="utf-8")
    with open(clang_fixture.__file__, encoding="utf-8") as handle:
        source = handle.read()
    (package / "cindex.py").write_text(source, encoding="utf-8")
    return str(fake_site)


def _write_fake_driver(tmp_path):
    driver = tmp_path / "fake-clang++"
    driver.write_text(
        "#!/bin/sh\n"
        "echo '#include <...> search starts here:' >&2\n"
        "echo ' /usr/include' >&2\n"
        "echo 'End of search list.' >&2\n"
        "exit 0\n",
        encoding="utf-8")
    driver.chmod(driver.stat().st_mode | stat.S_IXUSR | stat.S_IXGRP
                 | stat.S_IXOTH)
    return str(driver)


def _script(tools_dir):
    return os.path.join(tools_dir, "header_invocation", "api_inventory.py")


def test_api_inventory_cli_list_modules(tmp_path, run_cli, tools_dir):
    config_path = tmp_path / "config.json"
    _write_json(config_path, {"modules": {
        "standard": {"std": ["vector"]},
        "extension": None,
    }})
    result = run_cli([
        _script(tools_dir), "--config", str(config_path), "--list-modules",
    ], cwd=str(tmp_path))
    assert result.returncode == 0, result.stderr
    assert "extension" in result.stdout
    assert "standard" in result.stdout
    assert "extension    extension" in result.stdout
    assert "standard     standard" in result.stdout


def _demo_config_path(tmp_path):
    """写 demo 模块的合成清单配置，返回路径。"""
    config_path = tmp_path / "config.json"
    _write_json(config_path, {
        "reference": {
            "std": "c++14",
            "namespace": "std",
            "stdlib": "gcc64",
            "inline_namespaces": [],
        },
        "target": {"std": "c++98", "namespace": "cxx14"},
        "filters": {
            "skip_segment_prefixes": ["_", "__"],
            "skip_segments": ["detail"],
        },
        "reference_exclude": [],
        "modules": {
            "demo": {
                "std": ["vector"],
                "target": ["cxx14/demo.hpp"],
                "files": ["vector$"],
            },
        },
    })
    return config_path


def _extract_cli(run_cli, tools_dir, repo, config_path, env, *args):
    """在临时仓库里跑 api_inventory.py 的抽取子命令。"""
    return run_cli([
        _script(tools_dir), "--repo", str(repo), "--config",
        str(config_path), "--out-dir", "data/api"] + list(args),
        cwd=str(repo), env=env)


def _demo_surface(repo, surface):
    """读 demo-<surface>.json 为 dict。"""
    path = repo / "data" / "api" / ("demo-%s.json" % surface)
    return json.loads(path.read_text(encoding="utf-8"))


def _assert_reference_surface(reference):
    assert reference == {
        "module": "demo",
        "surface": "reference",
        "count": 1,
        "symbols": [{
            "qualname": "std::foo",
            "kind": "function",
            "signature": "int()",
            "file": "/usr/include/c++/6/vector",
            "line": 3,
            "inherited": False,
        }],
    }


def _assert_target_surface(target):
    assert target["module"] == "demo"
    assert target["surface"] == "target"
    assert target["count"] == 2
    assert target["symbols"] == [
        {
            "qualname": "cxx14::bar",
            "kind": "function",
            "signature": "void()",
            "file": "include/cxx14/demo.hpp",
            "line": 6,
            "inherited": False,
        },
        {
            "qualname": "cxx14::foo",
            "kind": "function",
            "signature": "int()",
            "file": "include/cxx14/demo.hpp",
            "line": 5,
            "inherited": False,
        },
    ]


def test_api_inventory_cli_extracts_with_fake_libclang(tmp_path, run_cli,
                                                       tools_dir):
    repo = tmp_path / "repo"
    (repo / "include").mkdir(parents=True)
    env = {"PYTHONPATH": _write_fake_clang(tmp_path),
           "CXX": _write_fake_driver(tmp_path)}
    config_path = _demo_config_path(tmp_path)
    result = _extract_cli(run_cli, tools_dir, repo, config_path, env,
                          "--module", "demo")
    assert result.returncode == 0, result.stderr
    assert "demo" in result.stdout
    assert "reference" in result.stdout
    assert "target" in result.stdout
    _assert_reference_surface(_demo_surface(repo, "reference"))
    _assert_target_surface(_demo_surface(repo, "target"))

    umbrella = _extract_cli(run_cli, tools_dir, repo, config_path, env,
                            "--umbrella")
    assert umbrella.returncode == 0, umbrella.stderr
    payload = json.loads(
        (repo / "data" / "api" / "umbrella-target.json").read_text(
            encoding="utf-8"))
    assert payload["module"] == "__umbrella__"
    assert payload["surface"] == "target"
    assert [symbol["qualname"] for symbol in payload["symbols"]] == [
        "cxx14::bar", "cxx14::foo"]
