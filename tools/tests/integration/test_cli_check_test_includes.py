# -*- coding: utf-8 -*-
"""tools/check_test_includes.py CLI 集成测试：真实子进程 + 合成仓库。

只通过命令行入口验证退出码、违规明细定位（文件:行号）与 ``--selftest``。
"""

from __future__ import print_function

import json
import os


def _profile(repo_root):
    path = os.path.join(repo_root, "tools", "gate", "profiles", "cxx14.json")
    with open(path, encoding="utf-8") as fp:
        return json.load(fp)


def _write(path, text=""):
    path = str(path)
    parent = os.path.dirname(path)
    if parent:
        os.makedirs(parent, exist_ok=True)
    with open(path, "w", encoding="utf-8") as fh:
        fh.write(text)
    return path


def _repo(tmp_path, prof):
    root = str(tmp_path / "repo")
    pkg = prof["package"]
    inc = os.path.join(root, "include", pkg)
    _write(os.path.join(inc, "demo", "demo.hpp"))
    _write(os.path.join(inc, "demo", "extra.hpp"))
    return root


def test_cli_allowed_includes_pass(run_cli, tmp_path, repo_root):
    prof = _profile(repo_root)
    root = _repo(tmp_path, prof)
    pkg = prof["package"]
    _write(os.path.join(root, "tests", "ok_test.cpp"),
           "#include <%s/%s/%s.hpp>\n" % (pkg, "demo", "demo"))
    result = run_cli(["tools/check_test_includes.py", "--repo", root])
    assert result.returncode == 0
    assert result.stderr == ""
    assert "== 测试包含粒度守卫：检查 1 条 %s include" % pkg in result.stdout
    assert "小结：PASS" in result.stdout


def test_cli_fine_header_include_fails(run_cli, tmp_path, repo_root):
    prof = _profile(repo_root)
    root = _repo(tmp_path, prof)
    pkg = prof["package"]
    _write(os.path.join(root, "tests", "bad_test.cpp"),
           "// 前置注释\n#include <%s/demo/extra.hpp>\n" % pkg)
    result = run_cli(["tools/check_test_includes.py", "--repo", root])
    assert result.returncode == 1
    assert "FAIL tests/bad_test.cpp:2: %s/demo/extra.hpp" % pkg \
        in result.stdout
    assert "小结：FAIL 1 条" in result.stdout


def test_cli_detail_test_dir_fails(run_cli, tmp_path, repo_root):
    prof = _profile(repo_root)
    root = _repo(tmp_path, prof)
    _write(os.path.join(root, "tests", "detail", "bad_test.cpp"), "// detail\n")
    result = run_cli(["tools/check_test_includes.py", "--repo", root])
    assert result.returncode == 1
    assert "FAIL tests/detail/bad_test.cpp（<测试位于 detail/ 目录>）" \
        in result.stdout


def test_cli_selftest_passes(run_cli):
    result = run_cli(["tools/check_test_includes.py", "--selftest"])
    assert result.returncode == 0
    assert result.stderr == ""
    assert "SELFTEST PASS" in result.stdout
