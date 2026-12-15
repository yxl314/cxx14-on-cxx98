# -*- coding: utf-8 -*-
"""tools/test_purity.py CLI 集成测试：真实子进程 + 合成仓库 ``--repo``。

覆盖退出码约定（0 合规 / 1 违规 / 2 用法或环境错误）、人工报告、``--json``
机器可读输出与 ``--selftest``；全部使用 ``tmp_path`` 合成仓库，无网络。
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


def _clean_repo(tmp_path, prof, with_tests=True):
    """CLI 可定位的合成仓库：include/<pkg>/ + cmake 标记 + 必需测试目录。"""
    root = str(tmp_path / "repo")
    os.makedirs(os.path.join(root, "cmake"))
    _write(os.path.join(root, "include", prof["package"], "cxx14.hpp"), "")
    if with_tests:
        test = prof["test"]
        for key in ("unit_dir", "negative_dir", "regression_dir"):
            os.makedirs(os.path.join(root, test[key]), exist_ok=True)
    return root


def test_cli_clean_repo_passes(run_cli, tmp_path, repo_root):
    prof = _profile(repo_root)
    root = _clean_repo(tmp_path, prof)
    result = run_cli(["tools/test_purity.py", "--repo", root, "--gate"])
    assert result.returncode == 0
    assert result.stderr == ""
    assert "测试纯净度门禁（新测试架构；profile=" in result.stdout
    assert "白名单：无（零 allowlist；违规只能改测试）" in result.stdout
    assert "门禁模式：--gate" in result.stdout


def test_cli_violation_fails(run_cli, tmp_path, repo_root):
    prof = _profile(repo_root)
    root = _clean_repo(tmp_path, prof)
    pkg = prof["package"]
    _write(os.path.join(root, prof["test"]["unit_dir"], "move",
                        "detail_include_test.cpp"),
           "#include <%s/move/detail/impl.hpp>\n"
           "TEST(MoveDetailInclude, Bad) { EXPECT_EQ(2, 1 + 1); }\n" % pkg)
    result = run_cli(["tools/test_purity.py", "--repo", root])
    assert result.returncode == 1
    assert "违规明细" in result.stdout
    assert "[R1]" in result.stdout
    assert "小结：" in result.stdout


def test_cli_json_output(run_cli, tmp_path, repo_root):
    prof = _profile(repo_root)
    root = _clean_repo(tmp_path, prof)
    result = run_cli(["tools/test_purity.py", "--repo", root, "--json",
                      "--module", prof["modules"][0]])
    assert result.returncode == 0
    payload = json.loads(result.stdout)
    assert payload["tool"] == "test_purity"
    assert payload["ok"] is True
    assert payload["exit"] == 0
    assert payload["scope"]["modules"] == [prof["modules"][0]]


def test_cli_unknown_module_usage_error(run_cli, tmp_path, repo_root):
    prof = _profile(repo_root)
    root = _clean_repo(tmp_path, prof)
    result = run_cli(["tools/test_purity.py", "--repo", root,
                      "--module", "no_such_module"])
    assert result.returncode == 2
    assert "未知模块 no_such_module" in result.stdout


def test_cli_missing_test_dirs_usage_error(run_cli, tmp_path, repo_root):
    prof = _profile(repo_root)
    root = _clean_repo(tmp_path, prof, with_tests=False)
    result = run_cli(["tools/test_purity.py", "--repo", root])
    assert result.returncode == 2
    assert "测试目录缺失" in result.stdout


def test_cli_selftest_passes(run_cli):
    result = run_cli(["tools/test_purity.py", "--selftest"])
    assert result.returncode == 0
    assert result.stderr == ""
    assert "SELFTEST PASS" in result.stdout
