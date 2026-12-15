# -*- coding: utf-8 -*-
"""tools/tests shared fixtures."""

from __future__ import print_function

import os
import shutil
import subprocess
import sys

import pytest

TESTS_DIR = os.path.dirname(os.path.abspath(__file__))
REPO_ROOT = os.path.abspath(os.path.join(TESTS_DIR, "..", ".."))
TOOLS_DIR = os.path.join(REPO_ROOT, "tools")


@pytest.fixture(scope="session")
def repo_root():
    return REPO_ROOT


@pytest.fixture(scope="session")
def tools_dir():
    return TOOLS_DIR


@pytest.fixture
def tmp_repo(tmp_path):
    """Empty repo-shaped temp directory with tools/ config copied."""

    root = tmp_path / "repo"
    (root / "tools" / "config").mkdir(parents=True)
    shutil.copytree(os.path.join(TOOLS_DIR, "config"),
                    root / "tools" / "config", dirs_exist_ok=True)
    (root / "include" / "cxx14").mkdir(parents=True)
    (root / "tests").mkdir()
    return str(root)


@pytest.fixture
def run_cli(repo_root):
    def _run(args, cwd=None, env=None):
        merged = dict(os.environ)
        if env:
            merged.update(env)
        return subprocess.run(
            [sys.executable] + list(args),
            cwd=cwd or repo_root,
            env=merged,
            stdout=subprocess.PIPE,
            stderr=subprocess.PIPE,
            text=True,
            timeout=300,
        )
    return _run


def pytest_configure(config):
    # TESTS_DIR 让 unit/、integration/ 都能 `import support` / `import clang_fixture`。
    for path in (REPO_ROOT, TOOLS_DIR, TESTS_DIR):
        if path not in sys.path:
            sys.path.insert(0, path)
