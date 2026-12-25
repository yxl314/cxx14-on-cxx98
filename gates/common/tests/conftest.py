"""gates/common/tests shared fixtures."""

from __future__ import print_function

import os
import shutil
import subprocess
import sys

import pytest

TESTS_DIR = os.path.dirname(os.path.abspath(__file__))
COMMON_DIR = os.path.dirname(TESTS_DIR)
GATES_DIR = os.path.dirname(COMMON_DIR)
REPO_ROOT = os.path.dirname(GATES_DIR)
TOOLS_DIR = GATES_DIR
MODULE_DIRS = (
    REPO_ROOT, GATES_DIR, COMMON_DIR, TESTS_DIR,
    os.path.join(GATES_DIR, "source_cross_platform"),
    os.path.join(GATES_DIR, "test_cross_platform"),
    os.path.join(GATES_DIR, "header_invocation"),
    os.path.join(GATES_DIR, "anti_fake_green"),
    os.path.join(GATES_DIR, "license_and_legal"),
    os.path.join(GATES_DIR, "coverage"),
)


@pytest.fixture(scope="session")
def repo_root():
    return REPO_ROOT


@pytest.fixture(scope="session")
def tools_dir():
    return TOOLS_DIR


@pytest.fixture
def tmp_repo(tmp_path):
    """Empty repo-shaped temp directory with gates/ config copied."""

    root = tmp_path / "repo"
    for module in ("common", "header_invocation", "source_cross_platform"):
        src = os.path.join(TOOLS_DIR, module, "config")
        if not os.path.isdir(src):
            continue
        dst = root / "gates" / module / "config"
        dst.mkdir(parents=True, exist_ok=True)
        shutil.copytree(src, dst, dirs_exist_ok=True)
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
    for path in MODULE_DIRS:
        if path not in sys.path:
            sys.path.insert(0, path)
