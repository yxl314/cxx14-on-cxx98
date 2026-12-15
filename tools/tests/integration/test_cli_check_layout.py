# -*- coding: utf-8 -*-
"""tools/check_layout.py CLI 集成测试：真实子进程 + 合成仓库 ``--repo``。

只通过命令行入口验证退出码与 PASS/FAIL 输出；合成树按
``tools/gate/profiles/cxx14.json`` 的档案事实构建（不 import 工具模块）。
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


def _valid_repo(tmp_path, prof):
    """按档案构建合法两级公开面仓库（伞头 → 模块聚合头）。"""
    root = str(tmp_path / "repo")
    pkg = prof["package"]
    inc = os.path.join(root, "include", pkg)
    umbrella = os.path.basename(prof["umbrella"])
    lines = []
    for name in sorted(prof["top_allowed_files"]):
        if name == umbrella:
            continue
        _write(os.path.join(inc, name), "// %s\n" % name)
        lines.append("#include <%s/%s>" % (pkg, name))
    for module in prof["modules"]:
        _write(os.path.join(inc, module, module + ".hpp"), "// %s\n" % module)
        lines.append("#include <%s/%s/%s.hpp>" % (pkg, module, module))
    _write(os.path.join(inc, umbrella), "\n".join(lines) + "\n")
    return root


def test_cli_valid_repo_passes(run_cli, tmp_path, repo_root):
    prof = _profile(repo_root)
    root = _valid_repo(tmp_path, prof)
    result = run_cli(["tools/check_layout.py", "--repo", root])
    assert result.returncode == 0
    assert result.stderr == ""
    assert "布局守卫：" in result.stdout
    assert "布局合规：伞头 → 模块聚合头 → 细头/detail 的两级公开面保持完整。" \
        in result.stdout


def test_cli_flat_header_fails(run_cli, tmp_path, repo_root):
    prof = _profile(repo_root)
    root = _valid_repo(tmp_path, prof)
    _write(os.path.join(root, "include", prof["package"], "legacy.hpp"), "")
    result = run_cli(["tools/check_layout.py", "--repo", root])
    assert result.returncode == 1
    assert "违规 1 项：" in result.stdout
    assert "L1 include/%s/ 根下不允许平铺文件：legacy.hpp" % prof["package"] \
        in result.stdout
    assert "布局合规" not in result.stdout


def test_cli_missing_include_root_reports_violation(run_cli, tmp_path):
    empty = str(tmp_path / "empty")
    os.makedirs(empty)
    result = run_cli(["tools/check_layout.py", "--repo", empty])
    assert result.returncode == 1
    assert "找不到头文件根目录：" in result.stdout


def test_cli_selftest_passes(run_cli):
    result = run_cli(["tools/check_layout.py", "--selftest"])
    assert result.returncode == 0
    assert result.stderr == ""
    assert "SELFTEST PASS" in result.stdout
