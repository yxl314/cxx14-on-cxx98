# -*- coding: utf-8 -*-
"""Integration CLI tests for ``tools/api_guard.py`` (fake clang-query).

The synthetic repo contains no real headers; ``clang-query`` and the Windows
``clang`` driver are tiny fake executables, so no compiler is required.
"""
from __future__ import print_function

import json
import os
import sys

TOOLS_DIR = os.path.dirname(os.path.dirname(os.path.dirname(
    os.path.abspath(__file__))))

RULE = {
    "version": 1,
    "compile": {"std": "c++98", "extra_args": []},
    "rules": [{
        "id": "os_clock_direct",
        "symbol": "gettimeofday",
        "reason": "integration-test",
        "owner_paths": ["cxx14/detail/platform/os/"],
        "queries": [{"label": "gettimeofday",
                     "matcher": "callExpr(callee(functionDecl("
                                "hasName(\"gettimeofday\"))))"}],
    }],
}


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


def _synthetic_repo(tmp_path):
    repo = tmp_path / "repo"
    (repo / "include").mkdir(parents=True)
    _write(repo / "include" / "cxx14" / "cxx14.hpp", "// umbrella\n")
    _write(repo / "include" / "cxx14" / "public.hpp", "// public\n")
    rules = _write(tmp_path / "api_rules.json", json.dumps(RULE))
    return str(repo), rules


def _fake_toolchain(tmp_path):
    fakebin = tmp_path / "fakebin"
    fakebin.mkdir()
    script = "\n".join([
        "#!%s" % sys.executable,
        "import os, sys",
        "args = sys.argv[1:]",
        "mode = os.environ.get('FAKE_CQ_MODE', 'clean')",
        "if mode == 'clean':",
        "    sys.exit(0)",
        "include = args[args.index('-I') + 1]",
        "if mode == 'violation':",
        "    print('Match #1:')",
        "    print(os.path.join(include, 'cxx14', 'public.hpp') + "
        "':3:1: note: \"root\" binds here')",
        "elif mode == 'owner':",
        "    print('Match #1:')",
        "    print(os.path.join(include, 'cxx14', 'detail', 'platform', 'os',",
        "                        'clock.hpp') + ",
        "          ':3:1: note: \"root\" binds here')",
        "elif mode == 'diagnostic':",
        "    print('error: matcher exploded')",
        "sys.exit(0)",
    ])
    query = _executable(fakebin / "clang-query", script)
    _executable(fakebin / "clang", "#!%s\nimport sys\nsys.exit(1)\n"
                % sys.executable)
    return query, str(fakebin)


def _run(run_cli, repo, rules, extra=(), mode="clean", path=""):
    env = {"FAKE_CQ_MODE": mode}
    if path:
        env["PATH"] = path
    return run_cli(
        [os.path.join(TOOLS_DIR, "api_guard.py"), "--repo", repo,
         "--rules", rules] + list(extra),
        cwd=repo, env=env)


def test_api_guard_cli_clean_repo_passes(run_cli, tmp_path):
    repo, rules = _synthetic_repo(tmp_path)
    query, fakebin = _fake_toolchain(tmp_path)
    out_json = str(tmp_path / "out.json")
    result = _run(run_cli, repo, rules,
                  ["--clang-query", query, "--json", out_json],
                  path=fakebin)
    assert result.returncode == 0, result.stderr + result.stdout
    assert "小结：PASS" in result.stdout
    payload = json.loads(open(out_json, encoding="utf-8").read())
    assert payload["status"] == "PASS"
    assert payload["hits"] == 0
    assert payload["platform"] == "posix"


def test_api_guard_cli_public_violation_fails(run_cli, tmp_path):
    repo, rules = _synthetic_repo(tmp_path)
    query, fakebin = _fake_toolchain(tmp_path)
    out_json = str(tmp_path / "out.json")
    result = _run(run_cli, repo, rules,
                  ["--clang-query", query, "--json", out_json],
                  mode="violation", path=fakebin)
    assert result.returncode == 1
    assert "违规" in result.stdout
    payload = json.loads(open(out_json, encoding="utf-8").read())
    assert payload["status"] == "FAIL"
    assert payload["violations"] == 1
    assert payload["violation_details"][0]["file"] == "cxx14/public.hpp"


def test_api_guard_cli_owner_hit_is_allowed(run_cli, tmp_path):
    repo, rules = _synthetic_repo(tmp_path)
    query, fakebin = _fake_toolchain(tmp_path)
    result = _run(run_cli, repo, rules, ["--clang-query", query],
                  mode="owner", path=fakebin)
    assert result.returncode == 0
    assert "路径所有权内：1" in result.stdout


def test_api_guard_cli_query_error_fails(run_cli, tmp_path):
    repo, rules = _synthetic_repo(tmp_path)
    query, fakebin = _fake_toolchain(tmp_path)
    out_json = str(tmp_path / "out.json")
    result = _run(run_cli, repo, rules,
                  ["--clang-query", query, "--json", out_json],
                  mode="diagnostic", path=fakebin)
    assert result.returncode == 1
    payload = json.loads(open(out_json, encoding="utf-8").read())
    assert payload["status"] == "FAIL"
    assert payload["query_error_count"] == 1


def test_api_guard_cli_missing_clang_query_is_environment_error(run_cli,
                                                               tmp_path):
    repo, rules = _synthetic_repo(tmp_path)
    result = _run(run_cli, repo, rules,
                  ["--clang-query", str(tmp_path / "no-such-query")],
                  path=str(tmp_path / "empty-path"))
    assert result.returncode == 2
    assert "未找到 clang-query" in result.stdout


def test_api_guard_cli_compile_db_requires_windows(run_cli, tmp_path):
    repo, rules = _synthetic_repo(tmp_path)
    query, fakebin = _fake_toolchain(tmp_path)
    result = _run(run_cli, repo, rules,
                  ["--clang-query", query, "--compile-db", "cc.json"],
                  path=fakebin)
    assert result.returncode == 2
    assert "--compile-db" in result.stdout


def test_api_guard_cli_windows_preflight_failure(run_cli, tmp_path):
    repo, rules = _synthetic_repo(tmp_path)
    query, fakebin = _fake_toolchain(tmp_path)
    result = _run(run_cli, repo, rules,
                  ["--clang-query", query, "--platform", "windows"],
                  path=fakebin)
    assert result.returncode == 2
    assert "未验证=FAIL" in result.stdout


def test_api_guard_cli_selftest_with_fake_tools(run_cli, tmp_path):
    repo, rules = _synthetic_repo(tmp_path)
    _query, fakebin = _fake_toolchain(tmp_path)
    result = _run(run_cli, repo, rules, ["--selftest"], path=fakebin)
    # Synthetic toolchain cannot satisfy the positive fixtures: selftest must
    # report FAIL rather than claim success.
    assert result.returncode == 1
    assert "api_guard selftest" in result.stdout
    assert "不存在白名单参数" in result.stdout
