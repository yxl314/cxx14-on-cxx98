"""gates/test_cross_platform/test_purity.py CLI 集成测试：真实子进程 + 合成仓库 ``--repo``。

覆盖退出码约定（0 合规 / 1 违规 / 2 用法或环境错误）、人工报告、``--json <文件>``
机器可读输出与 ``--selftest``；全部使用 ``tmp_path`` 合成仓库，无网络。
"""


import json
import os
import shutil
from support import load_profile as _profile
from support import write_text as _write

import test_purity


def _clean_repo(tmp_path, prof, with_tests=True):
    """CLI 可定位的铁面合规合成仓库（含文档/CMake/profile/各测试类）。"""
    root = str(tmp_path / "repo")
    os.makedirs(os.path.join(root, "cmake"))
    _write(os.path.join(root, "include", prof["package"], "cxx14.hpp"), "")
    test_purity._build_clean_tree(root)
    if not with_tests:
        shutil.rmtree(os.path.join(root, "tests"), ignore_errors=True)
    return root


def test_cli_clean_repo_passes(run_cli, tmp_path, repo_root):
    prof = _profile(repo_root)
    root = _clean_repo(tmp_path, prof)
    result = run_cli(["gates/test_cross_platform/test_purity.py", "--repo", root])
    assert result.returncode == 0
    assert result.stderr == ""
    assert "测试纯净度门禁（铁面规则；profile=" in result.stdout
    assert "白名单：公开聚合头/标准头/gtest/本地 helper" in result.stdout
    assert "判定口径：违规退出 1" in result.stdout


def test_cli_violation_fails(run_cli, tmp_path, repo_root):
    prof = _profile(repo_root)
    root = _clean_repo(tmp_path, prof)
    pkg = prof["package"]
    _write(os.path.join(root, prof["test"]["unit_dir"], "move",
                        "detail_include_test.cpp"),
           "#include <%s/move/detail/impl.hpp>\n"
           "TEST(MoveDetailInclude, Bad) { EXPECT_EQ(2, 1 + 1); }\n" % pkg)
    result = run_cli(["gates/test_cross_platform/test_purity.py", "--repo", root])
    assert result.returncode == 1
    assert "违规明细" in result.stdout
    assert "[R1]" in result.stdout
    assert "小结：" in result.stdout


def test_cli_json_output(run_cli, tmp_path, repo_root):
    prof = _profile(repo_root)
    root = _clean_repo(tmp_path, prof)
    out_json = tmp_path / "purity.json"
    result = run_cli(["gates/test_cross_platform/test_purity.py", "--repo", root,
                      "--json", str(out_json), "--module", prof["modules"][0]])
    assert result.returncode == 0
    payload = json.loads(out_json.read_text(encoding="utf-8"))
    assert payload["tool"] == "test_purity"
    assert payload["ok"] is True
    assert payload["exit"] == 0
    assert payload["scope"]["modules"] == [prof["modules"][0]]


def test_cli_unknown_module_usage_error(run_cli, tmp_path, repo_root):
    prof = _profile(repo_root)
    root = _clean_repo(tmp_path, prof)
    result = run_cli(["gates/test_cross_platform/test_purity.py", "--repo", root,
                      "--module", "no_such_module"])
    assert result.returncode == 2
    assert "未知模块 no_such_module" in result.stdout


def test_cli_missing_test_dirs_usage_error(run_cli, tmp_path, repo_root):
    prof = _profile(repo_root)
    root = _clean_repo(tmp_path, prof, with_tests=False)
    result = run_cli(["gates/test_cross_platform/test_purity.py", "--repo", root])
    assert result.returncode == 2
    assert "测试目录缺失" in result.stdout


def test_cli_selftest_passes(run_cli):
    result = run_cli(["gates/test_cross_platform/test_purity.py", "--selftest"])
    assert result.returncode == 0
    assert result.stderr == ""
    assert "SELFTEST PASS" in result.stdout
