# -*- coding: utf-8 -*-
"""Integration CLI tests: tools/install_export_guard.py（合成仓库 + 假 cmake）。

用可执行的 fake cmake（Python 脚本）隔离真实 cmake/编译：fake `cmake` 负责
`--version`、`-S/-B` configure、`--build` 与 `-P` install（从合成 install_tree
拷贝到 prefix），下游消费者可执行文件由 fake build 生成。这样在真子进程里端到端
验证 install 树校验 / find_package 下游 / 版本兼容负向用例 / 环境错误 / selftest。
"""
from __future__ import print_function

import os
import shutil

import pytest

VERSION = "8.1.0"

DERIVED_TEXT = (
    "// Copyright (C) 2007-2016 Free Software Foundation, Inc.\n"
    "// GNU General Public License\n"
    "// GCC Runtime Library Exception\n"
    "// COPYING3 / COPYING.RUNTIME\n"
)

FAKE_CMAKE = r'''#!/usr/bin/env python3
"""Fake cmake for install_export_guard integration tests."""
import os
import shutil
import sys

args = sys.argv[1:]


def _value(flag):
    return args[args.index(flag) + 1] if flag in args else None


def _fail(msg):
    sys.stderr.write(msg)
    sys.exit(1)


if "--version" in args:
    sys.stdout.write("cmake version 3.20.0\n")
    sys.exit(0)

prefix = None
for arg in args:
    if arg.startswith("-DCMAKE_INSTALL_PREFIX="):
        prefix = arg.split("=", 1)[1]

# install: cmake -DCMAKE_INSTALL_PREFIX=... -P cmake_install.cmake
if "-P" in args:
    if os.environ.get("FAKE_CMAKE_INSTALL_FAIL"):
        _fail("simulated install failure\n")
    script = _value("-P")
    stage = os.path.join(os.path.dirname(script), "install_tree")
    if not os.path.isdir(stage):
        _fail("install_tree missing\n")
    os.makedirs(prefix, exist_ok=True)
    for name in os.listdir(stage):
        src = os.path.join(stage, name)
        dst = os.path.join(prefix, name)
        if os.path.isdir(src):
            shutil.copytree(src, dst, dirs_exist_ok=True)
        else:
            shutil.copy2(src, dst)
    sys.exit(0)

# configure: cmake -S <src> -B <build>
src = _value("-S")
build = _value("-B")
if src and build:
    os.makedirs(build, exist_ok=True)
    cmakelists = os.path.join(src, "CMakeLists.txt")
    text = ""
    if os.path.isfile(cmakelists):
        with open(cmakelists, encoding="utf-8", errors="replace") as fh:
            text = fh.read()
    if "999.0" in text:
        _fail("CMake Error: version 999.0 not compatible with package\n")
    with open(os.path.join(build, "cmake_install.cmake"), "w",
              encoding="utf-8") as fh:
        fh.write("# fake install script\n")
    stage = os.path.join(src, "install_tree")
    if os.path.isdir(stage):
        shutil.copytree(stage, os.path.join(build, "install_tree"),
                        dirs_exist_ok=True)
    sys.exit(0)

# build: cmake --build <build> [--target ...] [-j 4]
if "--build" in args:
    build = _value("--build")
    parent = os.path.dirname(build)
    consumer_cmake = os.path.join(parent, "CMakeLists.txt")
    if os.path.basename(build) == "build" and os.path.isfile(consumer_cmake):
        exe = os.path.join(build, "cxx14_consumer")
        with open(exe, "w", encoding="utf-8") as fh:
            fh.write("#!/usr/bin/env python3\n")
            fh.write("import sys\n")
            fh.write("x = 'VERSION'\n")
            fh.write("sys.stdout.write('cxx14-content-version=%s\\n' % x)\n")
            fh.write("sys.stdout.write('cxx14-module-string=%s\\n' % x)\n")
            fh.write("sys.exit(0)\n")
        os.chmod(exe, 0o755)
    sys.exit(0)

_fail("fake cmake: unsupported args %r\n" % (args,))
'''.replace("'VERSION'", "'%s'" % VERSION)


def _write(path, text):
    parent = os.path.dirname(path)
    if parent and not os.path.isdir(parent):
        os.makedirs(parent)
    with open(path, "w", encoding="utf-8") as fh:
        fh.write(text)
    return path


def _write_install_tree(root):
    """写一棵完整合规的安装树（可被 install_export_guard 校验通过）。"""
    _write(os.path.join(root, "include", "cxx14", "cxx14.hpp"), "// x\n")
    _write(os.path.join(root, "include", "cxx14", "smart_ptr",
                        "unique_ptr.hpp"), DERIVED_TEXT)
    for rel in ("include/cxx14/container/vector.hpp",
                "include/cxx14/detail/container/tree.hpp"):
        _write(os.path.join(root, rel), DERIVED_TEXT)
    _write(os.path.join(root, "lib", "libcxx14_smart_ptr.a"), "")
    cfg = os.path.join(root, "lib", "cmake", "cxx14")
    _write(os.path.join(cfg, "cxx14Targets.cmake"),
           "add_library(cxx14::cxx14 STATIC IMPORTED)\n"
           "add_library(cxx14::algorithm INTERFACE IMPORTED)\n")
    _write(os.path.join(cfg, "cxx14-config.cmake"),
           'include("${CMAKE_CURRENT_LIST_DIR}/cxx14Targets.cmake")\n')
    _write(os.path.join(cfg, "cxx14-config-version.cmake"),
           'set(PACKAGE_VERSION "%s")\n' % VERSION)
    lic = os.path.join(root, "share", "cxx14")
    _write(os.path.join(lic, "COPYING3"), "GNU GENERAL PUBLIC LICENSE\n")
    _write(os.path.join(lic, "COPYING.RUNTIME"),
           "GCC RUNTIME LIBRARY EXCEPTION\n")
    _write(os.path.join(lic, "LICENSE"), "# license\n")
    return root


def _mk_repo(tmp_path, with_staging=True):
    root = str(tmp_path / "repo")
    _write(os.path.join(root, "include", "cxx14", "version.hpp"),
           "#define CXX14_VERSION_MAJOR 8\n"
           "#define CXX14_VERSION_MINOR 1\n"
           "#define CXX14_VERSION_PATCH 0\n")
    _write(os.path.join(root, "cmake", ".keep"), "")
    if with_staging:
        _write_install_tree(os.path.join(root, "install_tree"))
    return root


def _mk_build(tmp_path):
    build = str(tmp_path / "build")
    _write(os.path.join(build, "cmake_install.cmake"), "# fake install\n")
    _write_install_tree(os.path.join(build, "install_tree"))
    return build


@pytest.fixture
def fake_cmake(tmp_path):
    bin_dir = str(tmp_path / "fakebin")
    path = os.path.join(bin_dir, "cmake")
    _write(path, FAKE_CMAKE)
    os.chmod(path, 0o755)
    return bin_dir


def _env(fake_cmake, extra=None):
    env = {"PATH": fake_cmake + os.pathsep + os.environ.get("PATH", "")}
    if extra:
        env.update(extra)
    return env


def _cli(run_cli, tools_dir, *args, **kwargs):
    return run_cli([os.path.join(tools_dir, "install_export_guard.py")]
                   + list(args), **kwargs)


def test_cli_install_tree_pass(run_cli, tools_dir, fake_cmake, tmp_path):
    repo = _mk_repo(tmp_path)
    build = _mk_build(tmp_path)
    proc = _cli(run_cli, tools_dir, "--repo", repo, "--build-dir", build,
                "--gate", "--no-build", env=_env(fake_cmake))
    assert proc.returncode == 0, proc.stdout + proc.stderr
    assert "SUMMARY violations=0" in proc.stdout
    assert "install_export_guard" in proc.stdout


def test_cli_full_consumer_and_version_mismatch(run_cli, tools_dir, fake_cmake,
                                               tmp_path):
    repo = _mk_repo(tmp_path)
    build = _mk_build(tmp_path)
    proc = _cli(run_cli, tools_dir, "--repo", repo, "--build-dir", build,
                "--gate", env=_env(fake_cmake))
    assert proc.returncode == 0, proc.stdout + proc.stderr
    assert "SUMMARY violations=0" in proc.stdout


def test_cli_auto_temp_configure_path(run_cli, tools_dir, fake_cmake,
                                      tmp_path):
    """无 --build-dir：临时 configure + 构建库目标（fake cmake）。"""
    repo = _mk_repo(tmp_path, with_staging=True)
    proc = _cli(run_cli, tools_dir, "--repo", repo, "--gate",
                env=_env(fake_cmake))
    assert proc.returncode == 0, proc.stdout + proc.stderr
    assert "SUMMARY violations=0" in proc.stdout


def test_cli_env_error_without_cmake(run_cli, tools_dir, tmp_path):
    repo = _mk_repo(tmp_path)
    empty_bin = str(tmp_path / "emptybin")
    os.makedirs(empty_bin)
    proc = _cli(run_cli, tools_dir, "--repo", repo, "--gate",
                env={"PATH": empty_bin})
    assert proc.returncode == 2
    assert "环境错误" in proc.stdout
    assert "环境缺 cmake" in proc.stdout


def test_cli_env_error_no_build_allowed(run_cli, tools_dir, fake_cmake,
                                        tmp_path):
    repo = _mk_repo(tmp_path)
    build = str(tmp_path / "build_without_install_script")
    os.makedirs(build)
    proc = _cli(run_cli, tools_dir, "--repo", repo, "--build-dir", build,
                "--gate", "--no-build", env=_env(fake_cmake))
    assert proc.returncode == 2
    assert "禁止临时构建" in proc.stdout


def test_cli_install_failure_is_gate_violation(run_cli, tools_dir, fake_cmake,
                                               tmp_path):
    repo = _mk_repo(tmp_path)
    build = _mk_build(tmp_path)
    proc = _cli(run_cli, tools_dir, "--repo", repo, "--build-dir", build,
                "--gate", env=_env(fake_cmake,
                                   {"FAKE_CMAKE_INSTALL_FAIL": "1"}))
    assert proc.returncode == 1
    assert "install 失败" in proc.stdout


def test_cli_broken_install_tree_fails(run_cli, tools_dir, fake_cmake,
                                       tmp_path):
    repo = _mk_repo(tmp_path)
    build = _mk_build(tmp_path)
    shutil.rmtree(os.path.join(build, "install_tree", "share"))
    proc = _cli(run_cli, tools_dir, "--repo", repo, "--build-dir", build,
                "--gate", "--no-build", env=_env(fake_cmake))
    assert proc.returncode == 1
    assert "缺许可文件" in proc.stdout


def test_cli_selftest(run_cli, tools_dir, fake_cmake):
    proc = _cli(run_cli, tools_dir, "--selftest")
    assert proc.returncode == 0, proc.stdout + proc.stderr
    assert "SELFTEST PASS" in proc.stdout
