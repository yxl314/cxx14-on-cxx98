# -*- coding: utf-8 -*-
"""gate.layout：仓库布局定位、Repo 路径拼接与退出码常量。"""

import os

import pytest

from gate import layout
from gate.layout import (EXIT_FAIL, EXIT_OK, EXIT_SKIP, EXIT_USAGE, Repo,
                         default_repo, resolve_repo)


def _mkdirs(base, *parts):
    path = base.joinpath(*parts)
    path.mkdir(parents=True)
    return path


def test_exit_code_constants():
    assert (EXIT_OK, EXIT_FAIL, EXIT_USAGE, EXIT_SKIP) == (0, 1, 2, 77)


def test_default_repo_is_parent_of_tools_dir():
    # layout.py -> gate -> tools -> <repo>
    expected = os.path.dirname(os.path.dirname(os.path.dirname(
        os.path.abspath(layout.__file__))))
    assert default_repo() == expected


def test_repo_path_joins_from_named_roots(tmp_path):
    root = str(tmp_path / "repo")
    src = os.path.join(root, "src")
    include = os.path.join(src, "include")
    repo = Repo(root, src, include)
    assert (repo.root, repo.src, repo.include) == (root, src, include)
    assert repo.path("root", "a", "b") == os.path.join(root, "a", "b")
    assert repo.path("src", "x.hpp") == os.path.join(src, "x.hpp")
    assert repo.path("include", "pkg", "y.hpp") == os.path.join(
        include, "pkg", "y.hpp")


def test_resolve_repo_old_layout(tmp_path):
    root = tmp_path / "repo"
    _mkdirs(root, "src", "include", "pkg")
    repo = resolve_repo(str(root), "pkg")
    assert repo.root == str(root)
    assert repo.src == str(root / "src")
    assert repo.include == str(root / "src" / "include")


def test_resolve_repo_old_layout_accepts_src_dir(tmp_path):
    # 传入 src/ 时走新布局分支，marker 缺失则 root 回退为上一级
    root = tmp_path / "repo"
    _mkdirs(root, "src", "include", "pkg")
    repo = resolve_repo(str(root / "src"), "pkg")
    assert (repo.root, repo.src, repo.include) == (
        str(root), str(root / "src"), str(root / "src" / "include"))


def test_resolve_repo_new_layout_with_marker(tmp_path):
    root = tmp_path / "repo"
    _mkdirs(root, "include", "pkg")
    (root / "cmake").mkdir()
    repo = resolve_repo(str(root), "pkg")
    assert (repo.root, repo.src, repo.include) == (
        str(root), str(root), str(root / "include"))


def test_resolve_repo_new_layout_custom_marker_and_trailing_sep(tmp_path):
    root = tmp_path / "repo"
    _mkdirs(root, "include", "pkg")
    (root / "marker-dir").mkdir()
    repo = resolve_repo(str(root) + os.sep, "pkg", marker="marker-dir")
    assert (repo.root, repo.src, repo.include) == (
        str(root), str(root), str(root / "include"))


def test_resolve_repo_new_layout_without_marker_uses_parent(tmp_path):
    root = tmp_path / "repo"
    _mkdirs(root, "include", "pkg")
    repo = resolve_repo(str(root), "pkg")
    assert (repo.root, repo.src, repo.include) == (
        str(tmp_path), str(root), str(root / "include"))


def test_resolve_repo_uses_default_repo_when_path_missing(tmp_path, monkeypatch):
    root = tmp_path / "repo"
    _mkdirs(root, "include", "pkg")
    (root / "cmake").mkdir()
    monkeypatch.setattr(layout, "default_repo", lambda: str(root))
    for path in (None, ""):
        repo = resolve_repo(path, "pkg")
        assert (repo.root, repo.src, repo.include) == (
            str(root), str(root), str(root / "include"))


def test_resolve_repo_missing_layout_exits_with_tool_name(tmp_path):
    target = tmp_path / "no-layout"
    target.mkdir()
    with pytest.raises(SystemExit) as exc:
        resolve_repo(str(target), "pkg", tool="my_tool")
    msg = str(exc.value)
    assert "[my_tool] ERROR" in msg
    assert "无法定位仓库" in msg
    assert str(target) in msg
    assert "include/pkg" in msg
