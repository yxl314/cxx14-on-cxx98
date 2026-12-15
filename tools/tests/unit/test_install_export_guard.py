# -*- coding: utf-8 -*-
"""Unit tests for tools/install_export_guard.py.

目标：行/分支覆盖 100%。真实 cmake/编译器全部用 monkeypatch 假实现；安装树
用合成 prefix（tmp_path）覆盖头文件/库/CMake 包/许可/派生头每个校验分支，
selftest 与 CLI 装配也覆盖，不触发真实构建。
"""
from __future__ import print_function

import os
import runpy
import sys

import pytest

_TESTS = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
_TOOLS = os.path.dirname(_TESTS)
_REPO = os.path.dirname(_TOOLS)
for _p in (_REPO, _TOOLS):
    if _p not in sys.path:
        sys.path.insert(0, _p)

import install_export_guard as ieg  # noqa: E402


# ---------------------------------------------------------------------------
# 合成仓库 / 安装前缀
# ---------------------------------------------------------------------------
def _write(path, text):
    path = os.fspath(path)
    parent = os.path.dirname(path)
    if parent and not os.path.isdir(parent):
        os.makedirs(parent)
    with open(path, "w", encoding="utf-8") as fh:
        fh.write(text)
    return path


def _mk_repo(tmp_path, name="repo", version=("8", "1", "0"),
             drop_macro=None):
    root = str(tmp_path / name)
    lines = []
    for key, val in zip(("MAJOR", "MINOR", "PATCH"), version):
        if drop_macro == key:
            continue
        lines.append("#define CXX14_VERSION_%s %s" % (key, val))
    _write(os.path.join(root, "include", "cxx14", "version.hpp"),
           "\n".join(lines) + "\n")
    _write(os.path.join(root, "cmake", ".keep"), "")
    return root


@pytest.fixture
def make_guard(tmp_path):
    """构造 Guard 并统一 cleanup（Guard.__init__ 会建临时目录）。"""
    created = []

    def _make(build_dir=None, cxx="g++", do_build=False, repo=None,
              version=("8", "1", "0")):
        repo = repo if repo is not None else _mk_repo(tmp_path, version=version)
        guard = ieg.Guard(repo, build_dir, cxx, do_build=do_build)
        created.append(guard)
        return guard

    yield _make
    for guard in created:
        guard.cleanup()


@pytest.fixture
def prefix_factory(tmp_path):
    base = str(tmp_path / "prefixes")
    os.makedirs(base)
    counter = [0]

    def _make(**kwargs):
        counter[0] += 1
        return ieg.make_prefix(base, "p%d" % counter[0], **kwargs)

    return _make


# ---------------------------------------------------------------------------
# 构建缓存解析 / MSVC 旗标
# ---------------------------------------------------------------------------
def test_read_wrapper(tmp_path):
    path = _write(tmp_path / "f.txt", "hello\n")
    assert ieg._read(str(path)) == "hello\n"
    assert ieg._read(str(tmp_path / "missing.txt")) == ""


def test_parse_build_cache_missing_unreadable_and_flags(tmp_path):
    assert ieg._parse_build_cache(str(tmp_path / "none.txt")) is None
    # 目录 -> open 抛 OSError -> None
    assert ieg._parse_build_cache(str(tmp_path)) is None

    cache = _write(tmp_path / "CMakeCache.txt",
                   "# comment\n"
                   "CMAKE_CXX_FLAGS:STRING=-m32 -O2\n"
                   "CMAKE_C_FLAGS:STRING=-m32\n"
                   "CMAKE_CXX_FLAGS_DEBUG:STRING=-g\n"
                   "UNRELATED:STRING=whatever\n")
    flags, coverage = ieg._parse_build_cache(cache)
    assert coverage is False
    assert flags["CMAKE_CXX_FLAGS"] == "-m32 -O2"
    assert flags["CMAKE_C_FLAGS"] == "-m32"

    cache_on = _write(tmp_path / "CMakeCacheOn.txt",
                      "CXX14_ENABLE_COVERAGE:BOOL=ON\n")
    flags, coverage = ieg._parse_build_cache(cache_on)
    assert flags == {} and coverage is True


@pytest.mark.parametrize("cxx,cxx_flags,want", [
    ("", "", ""),
    ("", "-O2", "-O2"),
    ("g++", "-O2", "-O2"),
    ("cl.exe", "", "/EHsc /utf-8"),
    ("cl.exe", "/O1", "/O1 /EHsc /utf-8"),
    ("CL.EXE", "/EHsc /utf-8", "/EHsc /utf-8"),
])
def test_with_msvc_required_flags(cxx, cxx_flags, want):
    assert ieg._with_msvc_required_flags(cxx, cxx_flags) == want


# ---------------------------------------------------------------------------
# Guard 构造 / 版本读取 / 构建缓存继承
# ---------------------------------------------------------------------------
def test_read_version_ok(make_guard):
    assert make_guard().version == "8.1.0"


@pytest.mark.parametrize("drop", ["MAJOR", "MINOR", "PATCH"])
def test_read_version_missing_macro(tmp_path, drop):
    repo = _mk_repo(tmp_path, drop_macro=drop)
    with pytest.raises(SystemExit) as exc:
        ieg.Guard(repo, do_build=False)
    assert "version.hpp 缺" in str(exc.value)


def test_cleanup_removes_tmp_dir(make_guard):
    guard = make_guard()
    tmp = guard._tmp
    assert os.path.isdir(tmp)
    guard.cleanup()
    assert not os.path.isdir(tmp)
    guard.cleanup()          # 幂等


def test_inherited_flags_from_build_cache(tmp_path):
    repo = _mk_repo(tmp_path)
    build = str(tmp_path / "build")
    _write(os.path.join(build, "CMakeCache.txt"),
           "CMAKE_CXX_FLAGS:STRING=-m32\n"
           "CMAKE_C_FLAGS:STRING=-m32\n")
    guard = ieg.Guard(repo, build, do_build=False)
    try:
        assert "-DCMAKE_CXX_FLAGS=-m32" in guard.inherited_flags
        assert "-DCMAKE_C_FLAGS=-m32" in guard.inherited_flags
    finally:
        guard.cleanup()


def test_inherited_flags_coverage_and_msvc(tmp_path):
    repo = _mk_repo(tmp_path)
    build = str(tmp_path / "build")
    _write(os.path.join(build, "CMakeCache.txt"),
           "CXX14_ENABLE_COVERAGE:BOOL=ON\n"
           "CMAKE_CXX_FLAGS:STRING=/O1\n")
    guard = ieg.Guard(repo, build, cxx="cl.exe", do_build=False)
    try:
        assert "-DCMAKE_CXX_FLAGS=/O1 --coverage /EHsc /utf-8" in \
            guard.inherited_flags
    finally:
        guard.cleanup()
    # 已含 --coverage 不重复追加
    _write(os.path.join(build, "CMakeCache.txt"),
           "CXX14_ENABLE_COVERAGE:BOOL=ON\n"
           "CMAKE_CXX_FLAGS:STRING=--coverage -m32\n")
    guard = ieg.Guard(repo, build, do_build=False)
    try:
        assert "-DCMAKE_CXX_FLAGS=--coverage -m32" in guard.inherited_flags
    finally:
        guard.cleanup()


def test_inherited_flags_empty_paths(tmp_path, monkeypatch):
    repo = _mk_repo(tmp_path)
    # build_dir 缺省
    guard = ieg.Guard(repo, do_build=False)
    try:
        assert guard.inherited_flags == []
    finally:
        guard.cleanup()
    # build_dir 无 CMakeCache
    build = str(tmp_path / "b_nocache")
    os.makedirs(build)
    guard = ieg.Guard(repo, build, do_build=False)
    try:
        assert guard.inherited_flags == []
    finally:
        guard.cleanup()
    # 缓存解析失败（防御分支）
    _write(os.path.join(build, "CMakeCache.txt"), "")
    monkeypatch.setattr(ieg, "_parse_build_cache", lambda cache: None)
    guard = ieg.Guard(repo, build, do_build=False)
    try:
        assert guard.inherited_flags == []
    finally:
        guard.cleanup()


def test_inherited_flags_empty_cache_flags(tmp_path):
    repo = _mk_repo(tmp_path)
    build = str(tmp_path / "b")
    _write(os.path.join(build, "CMakeCache.txt"), "OTHER:STRING=x\n")
    guard = ieg.Guard(repo, build, do_build=False)
    try:
        assert guard.inherited_flags == []
    finally:
        guard.cleanup()


# ---------------------------------------------------------------------------
# cmake/子进程 helper 包装
# ---------------------------------------------------------------------------
def test_cmake_wrappers(make_guard, monkeypatch):
    guard = make_guard()
    monkeypatch.setattr(ieg, "find_cmake", lambda: "/fake/cmake")
    monkeypatch.setattr(ieg, "_cmake_version", lambda cmake: (3, 20))
    assert guard.cmake() == "/fake/cmake"
    assert guard.cmake_version() == (3, 20)

    seen = {}

    def _fake_run(cmd, timeout=900, cwd=None):
        seen.update(cmd=cmd, timeout=timeout, cwd=cwd)
        return 0, "out"

    monkeypatch.setattr(ieg, "_run", _fake_run)
    assert guard.run_cmd(["x"], cwd="/cwd", timeout=5) == (0, "out")
    assert seen == {"cmd": ["x"], "timeout": 5, "cwd": "/cwd"}

    monkeypatch.setattr(ieg, "_cmake_configure",
                        lambda cmake, src, build, extra: (["cfg"], "/cwd"))
    assert guard.cmake_configure("cmake", "/src", "/build",
                                 ["-DX"]) == (["cfg"], "/cwd")


# ---------------------------------------------------------------------------
# prepare_build
# ---------------------------------------------------------------------------
def test_prepare_build_existing_build_dir(make_guard, tmp_path):
    guard = make_guard()
    build = str(tmp_path / "existing")
    _write(os.path.join(build, "cmake_install.cmake"), "# install\n")
    guard.build_dir = build
    assert guard.prepare_build() == (True, "")


def test_prepare_build_forbidden_without_dir(make_guard):
    assert make_guard(do_build=False).prepare_build() == (
        False, "未提供构建目录且禁止临时构建")


def test_prepare_build_no_cmake(make_guard, monkeypatch):
    guard = make_guard(do_build=True)
    monkeypatch.setattr(ieg, "find_cmake", lambda: None)
    assert guard.prepare_build() == (False, "环境缺 cmake")


def _fake_prepare_env(guard, monkeypatch, configure_rc=0, build_rc=0,
                      version=(3, 20)):
    calls = []
    monkeypatch.setattr(ieg, "find_cmake", lambda: "/fake/cmake")
    monkeypatch.setattr(guard, "cmake_version", lambda: version)
    monkeypatch.setattr(guard, "cmake_configure",
                        lambda cmake, src, build, extra: (
                            ["cmake", "-S", src, "-B", build] + list(extra),
                            None))

    def _fake_run(cmd, cwd=None, timeout=900):
        calls.append(list(cmd))
        if "--build" in cmd:
            return build_rc, "build output"
        return configure_rc, "configure output"

    monkeypatch.setattr(guard, "run_cmd", _fake_run)
    return calls


def test_prepare_build_configure_failure(make_guard, monkeypatch):
    guard = make_guard(do_build=True)
    _fake_prepare_env(guard, monkeypatch, configure_rc=1)
    ok, err = guard.prepare_build()
    assert ok is False and "临时 configure 失败" in err


def test_prepare_build_build_failure(make_guard, monkeypatch):
    guard = make_guard(do_build=True)
    _fake_prepare_env(guard, monkeypatch, build_rc=1)
    ok, err = guard.prepare_build()
    assert ok is False and "临时构建库目标失败" in err


@pytest.mark.parametrize("version,expect_jobs", [
    ((3, 11), False),
    ((3, 12), True),
])
def test_prepare_build_success_jobs_by_cmake_version(make_guard, monkeypatch,
                                                    version, expect_jobs):
    guard = make_guard(do_build=True)
    calls = _fake_prepare_env(guard, monkeypatch, version=version)
    assert guard.prepare_build() == (True, "")
    assert guard.build_dir == guard._tmp_build
    build_cmd = calls[-1]
    assert build_cmd[:4] == ["/fake/cmake", "--build", guard._tmp_build,
                             "--target"]
    assert ("-j" in build_cmd) is expect_jobs
    if expect_jobs:
        assert build_cmd[-2:] == ["-j", "4"]


# ---------------------------------------------------------------------------
# do_install
# ---------------------------------------------------------------------------
def test_do_install_missing_script(make_guard, tmp_path):
    guard = make_guard()
    guard.build_dir = str(tmp_path / "nobuild")
    os.makedirs(guard.build_dir)
    assert guard.do_install("/prefix") == (
        False, "构建目录缺 cmake_install.cmake（未配置 install 规则）")


def test_do_install_failure_and_success(make_guard, tmp_path, monkeypatch):
    guard = make_guard()
    build = str(tmp_path / "build")
    script = _write(os.path.join(build, "cmake_install.cmake"), "# x\n")
    guard.build_dir = build
    monkeypatch.setattr(ieg, "find_cmake", lambda: "/fake/cmake")
    seen = {}

    def _fake_run(cmd, cwd=None, timeout=900):
        seen.update(cmd=cmd, cwd=cwd)
        return 1, "install exploded"

    monkeypatch.setattr(guard, "run_cmd", _fake_run)
    ok, err = guard.do_install("/prefix")
    assert ok is False and "install 失败" in err
    assert seen["cmd"] == ["/fake/cmake", "-DCMAKE_INSTALL_PREFIX=/prefix",
                           "-P", script]
    assert seen["cwd"] == build

    def _ok_run(cmd, cwd=None, timeout=900):
        return 0, ""

    monkeypatch.setattr(guard, "run_cmd", _ok_run)
    assert guard.do_install("/prefix") == (True, "")


def test_find_one_match_and_miss(make_guard, prefix_factory):
    prefix = prefix_factory()
    guard = make_guard()
    assert guard.find_one(prefix, "**/cxx14Targets.cmake").endswith(
        "cxx14Targets.cmake")
    assert guard.find_one(prefix, "**/no-such-file") == ""


# ---------------------------------------------------------------------------
# 安装树 include/ 仅允许头文件
# ---------------------------------------------------------------------------
def test_include_headers_only_pass(make_guard, tmp_path):
    prefix = str(tmp_path / "p")
    _write(os.path.join(prefix, "include", "a.hpp"), "// h\n")
    _write(os.path.join(prefix, "include", "sub", "b.h"), "// h\n")
    guard = make_guard()
    guard.verify_include_headers_only(prefix)
    assert guard.violations == []


def test_include_headers_only_missing_dir(make_guard, tmp_path):
    guard = make_guard()
    guard.verify_include_headers_only(str(tmp_path / "empty_prefix"))
    assert any("缺 include/ 目录" in v for v in guard.violations)


def test_include_headers_only_no_headers(make_guard, tmp_path):
    prefix = str(tmp_path / "p")
    os.makedirs(os.path.join(prefix, "include"))
    guard = make_guard()
    guard.verify_include_headers_only(prefix)
    assert any("没有任何头文件" in v for v in guard.violations)


def test_include_headers_only_stray_files(make_guard, tmp_path):
    prefix = str(tmp_path / "p")
    _write(os.path.join(prefix, "include", "cxx14", "README.md"), "readme\n")
    _write(os.path.join(prefix, "include", "cxx14", "detail",
                        "CMakeLists.txt"), "cmake\n")
    guard = make_guard()
    guard.verify_include_headers_only(prefix)
    text = "\n".join(guard.violations)
    assert "非头文件" in text
    assert "README.md" in text and "CMakeLists.txt" in text


def test_include_headers_only_many_stray_files_truncates(make_guard, tmp_path):
    prefix = str(tmp_path / "p")
    _write(os.path.join(prefix, "include", "keep.hpp"), "// h\n")
    for i in range(25):
        _write(os.path.join(prefix, "include", "bad%02d.txt" % i), "x\n")
    guard = make_guard()
    guard.verify_include_headers_only(prefix)
    assert any("仅列前 20 个" in v for v in guard.violations)


# ---------------------------------------------------------------------------
# 安装树：CMake 包 / 许可 / 派生头 / 库
# ---------------------------------------------------------------------------
def test_verify_install_tree_good(make_guard, prefix_factory):
    guard = make_guard()
    guard.verify_install_tree(prefix_factory())
    assert guard.violations == []


def test_verify_install_tree_missing_main_header(make_guard, prefix_factory):
    prefix = prefix_factory()
    os.remove(os.path.join(prefix, "include", "cxx14", "cxx14.hpp"))
    guard = make_guard()
    guard.verify_install_tree(prefix)
    assert any("缺 include/cxx14/cxx14.hpp" in v for v in guard.violations)


def test_verify_install_tree_no_targets_no_package_files(make_guard,
                                                         prefix_factory):
    prefix = prefix_factory()
    os.remove(os.path.join(prefix, "lib", "cmake", "cxx14",
                           "cxx14Targets.cmake"))
    guard = make_guard()
    guard.verify_install_tree(prefix)
    text = "\n".join(guard.violations)
    assert "缺 cxx14Targets.cmake" in text
    assert "缺 cxx14-config.cmake" in text
    assert "缺 cxx14-config-version.cmake" in text


def test_verify_install_tree_targets_content_checks(make_guard,
                                                    prefix_factory):
    prefix = prefix_factory()
    targets = os.path.join(prefix, "lib", "cmake", "cxx14",
                           "cxx14Targets.cmake")
    _write(targets, "add_library(other STATIC IMPORTED)\n")
    guard = make_guard()
    guard.verify_install_tree(prefix)
    text = "\n".join(guard.violations)
    assert "导出目标缺 cxx14::cxx14" in text
    assert "导出目标缺模块目标" in text


def test_verify_install_tree_version_and_config_content(make_guard,
                                                        prefix_factory):
    prefix = prefix_factory()
    cfg = os.path.join(prefix, "lib", "cmake", "cxx14")
    _write(os.path.join(cfg, "cxx14-config-version.cmake"),
           'set(PACKAGE_VERSION "9.9.9")\n')
    _write(os.path.join(cfg, "cxx14-config.cmake"), "# wrong\n")
    guard = make_guard()
    guard.verify_install_tree(prefix)
    text = "\n".join(guard.violations)
    assert "版本号" in text
    assert "未 include 导出目标文件" in text


def test_verify_install_tree_license_variants(make_guard, tmp_path):
    # 无许可目录
    prefix = str(tmp_path / "no_lic")
    _write(os.path.join(prefix, "include", "cxx14", "cxx14.hpp"), "// x\n")
    _write(os.path.join(prefix, "include", "cxx14", "smart_ptr",
                        "unique_ptr.hpp"), ieg.DERIVED_TEXT)
    for rel in ieg.DERIVED_PROBE_FILES[1:]:
        _write(os.path.join(prefix, rel), ieg.DERIVED_TEXT)
    _write(os.path.join(prefix, "lib", "libcxx14_smart_ptr.a"), "")
    cfg = os.path.join(prefix, "lib", "cmake", "cxx14")
    _write(os.path.join(cfg, "cxx14Targets.cmake"), ieg.GOOD_TARGETS)
    _write(os.path.join(cfg, "cxx14-config.cmake"), ieg.GOOD_CONFIG)
    _write(os.path.join(cfg, "cxx14-config-version.cmake"), ieg.GOOD_VERSION)
    guard = make_guard()
    guard._verify_licenses(prefix)
    assert any("缺许可文件" in v for v in guard.violations)

    # 有许可目录但 RUNTIME 文本不对
    guard = make_guard()
    lic = os.path.join(prefix, "share", "cxx14")
    _write(os.path.join(lic, "COPYING3"), "GPL\n")
    _write(os.path.join(lic, "COPYING.RUNTIME"), "not the exception\n")
    _write(os.path.join(lic, "LICENSE"), "license\n")
    guard._verify_licenses(prefix)
    assert any("不是 RLE 文本" in v for v in guard.violations)


def test_verify_install_tree_derived_header_variants(make_guard, tmp_path):
    prefix = str(tmp_path / "derived")
    _write(os.path.join(prefix, "include", "cxx14", "cxx14.hpp"), "// x\n")
    _write(os.path.join(prefix, "include", "cxx14", "smart_ptr",
                        "unique_ptr.hpp"), "// stripped\n")
    for rel in ieg.DERIVED_PROBE_FILES[1:]:
        _write(os.path.join(prefix, rel), ieg.DERIVED_TEXT)
    _write(os.path.join(prefix, "lib", "libcxx14_smart_ptr.a"), "")
    cfg = os.path.join(prefix, "lib", "cmake", "cxx14")
    _write(os.path.join(cfg, "cxx14Targets.cmake"), ieg.GOOD_TARGETS)
    _write(os.path.join(cfg, "cxx14-config.cmake"), ieg.GOOD_CONFIG)
    _write(os.path.join(cfg, "cxx14-config-version.cmake"), ieg.GOOD_VERSION)
    lic = os.path.join(prefix, "share", "cxx14")
    _write(os.path.join(lic, "COPYING3"), "GPL\n")
    _write(os.path.join(lic, "COPYING.RUNTIME"),
           "GCC RUNTIME LIBRARY EXCEPTION\n")
    _write(os.path.join(lic, "LICENSE"), "license\n")
    guard = make_guard()
    guard.verify_install_tree(prefix)
    assert any("丢失许可声明" in v for v in guard.violations)

    # 缺派生头文件 -> bool(text) False 分支 + 缺文件违规
    guard = make_guard()
    os.remove(os.path.join(prefix, "include", "cxx14", "smart_ptr",
                           "unique_ptr.hpp"))
    guard.verify_install_tree(prefix)
    assert any("缺派生头文件" in v for v in guard.violations)


@pytest.mark.parametrize("lib_rel", [
    "lib/cxx14_smart_ptr.lib",              # 第二个 find_one
    "lib/whatever_cxx14_smart_ptr_x.lib",   # 第三个 find_one（通配）
])
def test_verify_install_tree_library_fallbacks(make_guard, prefix_factory,
                                               lib_rel):
    prefix = prefix_factory()
    os.remove(os.path.join(prefix, "lib", "libcxx14_smart_ptr.a"))
    _write(os.path.join(prefix, lib_rel), "")
    guard = make_guard()
    guard.verify_install_tree(prefix)
    assert not any("缺 cxx14 静态库" in v for v in guard.violations)


def test_verify_install_tree_missing_library(make_guard, prefix_factory):
    prefix = prefix_factory()
    os.remove(os.path.join(prefix, "lib", "libcxx14_smart_ptr.a"))
    guard = make_guard()
    guard.verify_install_tree(prefix)
    assert any("缺 cxx14 静态库" in v for v in guard.violations)


# ---------------------------------------------------------------------------
# 下游消费者 / 版本兼容负向用例
# ---------------------------------------------------------------------------
def _patch_downstream_configure(guard, monkeypatch):
    monkeypatch.setattr(guard, "cmake", lambda: "cmake")
    monkeypatch.setattr(
        guard, "cmake_configure",
        lambda cmake, src, build, extra: (["cmake", "-S", src, "-B", build]
                                          + list(extra), None))


def _fake_consumer_run(guard, monkeypatch, run_rc=0, run_out=None,
                       create_exe=True, exe_rel="cxx14_consumer"):
    calls = []
    if run_out is None:
        run_out = ("cxx14-content-version=%s\n"
                   "cxx14-module-string=%s\n" % (guard.version, guard.version))

    def _fake_run(cmd, cwd=None, timeout=900):
        calls.append(list(cmd))
        if len(cmd) > 1 and cmd[1] == "--build":
            if create_exe:
                _write(os.path.join(guard._tmp, "consumer", "build", exe_rel),
                       "")
            return 0, ""
        if os.path.basename(str(cmd[0])).startswith("cxx14_consumer"):
            return run_rc, run_out
        return 0, ""

    monkeypatch.setattr(guard, "run_cmd", _fake_run)
    return calls


def test_configure_downstream_builds_and_passes_flags(make_guard, tmp_path,
                                                     monkeypatch):
    guard = make_guard()
    guard.inherited_flags = ["-DCMAKE_CXX_FLAGS=-m32"]
    seen = []
    guard.cmake_configure = lambda cmake, con, build, extra: (
        seen.append(list(extra)) or (["cfg"], "/cwd"))
    monkeypatch.setattr(guard, "run_cmd", lambda cmd, cwd=None, timeout=900: (
        0, ""))
    con_dir = str(tmp_path / "consumer")
    os.makedirs(con_dir)
    build, (rc, out) = guard._configure_downstream(
        "cmake", con_dir, "/prefix", ["-DCMAKE_BUILD_TYPE=Release"])
    assert build == os.path.join(con_dir, "build")
    assert os.path.isdir(build)
    assert seen == [["-DCMAKE_PREFIX_PATH=/prefix",
                     "-DCMAKE_BUILD_TYPE=Release",
                     "-DCMAKE_CXX_FLAGS=-m32"]]
    assert (rc, out) == (0, "")


def test_run_consumer_full_pass(make_guard, monkeypatch):
    guard = make_guard()
    _patch_downstream_configure(guard, monkeypatch)
    calls = _fake_consumer_run(guard, monkeypatch)
    guard.run_consumer("/prefix")
    assert guard.violations == []
    # configure + build + run
    assert len(calls) == 3
    assert calls[0][0] == "cmake"
    assert calls[1][1] == "--build"
    assert calls[2][0].endswith("cxx14_consumer")


def test_run_consumer_configure_failure(make_guard, monkeypatch):
    guard = make_guard()
    _patch_downstream_configure(guard, monkeypatch)
    monkeypatch.setattr(guard, "run_cmd", lambda cmd, cwd=None, timeout=900: (
        1, "configure error"))
    guard.run_consumer("/prefix")
    assert any("find_package(cxx14" in v for v in guard.violations)


def test_run_consumer_build_failure(make_guard, monkeypatch):
    guard = make_guard()
    _patch_downstream_configure(guard, monkeypatch)

    def _fake_run(cmd, cwd=None, timeout=900):
        if len(cmd) > 1 and cmd[1] == "--build":
            return 1, "build error"
        return 0, ""

    monkeypatch.setattr(guard, "run_cmd", _fake_run)
    guard.run_consumer("/prefix")
    assert any("下游链接/编译失败" in v for v in guard.violations)


def test_run_consumer_missing_executable(make_guard, monkeypatch):
    guard = make_guard()
    _patch_downstream_configure(guard, monkeypatch)
    _fake_consumer_run(guard, monkeypatch, create_exe=False)
    guard.run_consumer("/prefix")
    assert any("下游可执行文件未生成" in v for v in guard.violations)


def test_run_consumer_run_failure_and_wrong_output(make_guard, monkeypatch):
    guard = make_guard()
    _patch_downstream_configure(guard, monkeypatch)
    _fake_consumer_run(guard, monkeypatch, run_rc=1, run_out="")
    guard.run_consumer("/prefix")
    text = "\n".join(guard.violations)
    assert "下游运行失败" in text
    assert "编译期版本号与 version.hpp 不一致" in text
    assert "未取到 smart_ptr_module_version" in text


def test_run_consumer_version_mismatch_only(make_guard, monkeypatch):
    guard = make_guard()
    _patch_downstream_configure(guard, monkeypatch)
    _fake_consumer_run(guard, monkeypatch,
                       run_out="cxx14-content-version=9.9.9\n"
                               "cxx14-module-string=9.9.9\n")
    guard.run_consumer("/prefix")
    assert len(guard.violations) == 1
    assert "版本号" in guard.violations[0]


@pytest.mark.parametrize("exe_rel", [
    "cxx14_consumer.exe",
    os.path.join("Release", "cxx14_consumer.exe"),
    os.path.join("Debug", "cxx14_consumer"),
])
def test_run_consumer_executable_candidates(make_guard, monkeypatch, exe_rel):
    guard = make_guard()
    _patch_downstream_configure(guard, monkeypatch)
    _fake_consumer_run(guard, monkeypatch, exe_rel=exe_rel)
    guard.run_consumer("/prefix")
    assert guard.violations == []


def test_run_version_mismatch_pass(make_guard, monkeypatch):
    guard = make_guard()
    _patch_downstream_configure(guard, monkeypatch)
    monkeypatch.setattr(
        guard, "run_cmd",
        lambda cmd, cwd=None, timeout=900: (1, "version check failed"))
    guard.run_version_mismatch("/prefix")
    assert guard.violations == []


def test_run_version_mismatch_lying_version_file(make_guard, monkeypatch):
    guard = make_guard()
    _patch_downstream_configure(guard, monkeypatch)
    monkeypatch.setattr(guard, "run_cmd",
                        lambda cmd, cwd=None, timeout=900: (0, ""))
    guard.run_version_mismatch("/prefix")
    assert any("竟然成功" in v for v in guard.violations)


def test_run_version_mismatch_wrong_reason(make_guard, monkeypatch):
    guard = make_guard()
    _patch_downstream_configure(guard, monkeypatch)
    monkeypatch.setattr(guard, "run_cmd",
                        lambda cmd, cwd=None, timeout=900: (1, "other error"))
    guard.run_version_mismatch("/prefix")
    assert any("不是版本检查" in v for v in guard.violations)


# ---------------------------------------------------------------------------
# run()/finish()
# ---------------------------------------------------------------------------
def test_run_environment_error(make_guard, monkeypatch):
    guard = make_guard(do_build=True)
    monkeypatch.setattr(guard, "prepare_build", lambda: (False, "boom"))
    monkeypatch.setattr(ieg, "_GATE_MODE", True)
    assert guard.run() == 2
    assert any("环境错误：boom" in v for v in guard.violations)


def test_run_install_failure(make_guard, monkeypatch):
    guard = make_guard(do_build=False)
    monkeypatch.setattr(guard, "prepare_build", lambda: (True, ""))
    monkeypatch.setattr(guard, "do_install", lambda prefix: (False, "install bad"))
    monkeypatch.setattr(ieg, "_GATE_MODE", True)
    assert guard.run() == 1
    assert "install bad" in guard.violations


def test_run_verify_only(make_guard, monkeypatch):
    guard = make_guard(do_build=False)
    seen = []
    monkeypatch.setattr(guard, "prepare_build", lambda: (True, ""))
    monkeypatch.setattr(guard, "do_install", lambda prefix: (True, ""))
    monkeypatch.setattr(guard, "verify_install_tree",
                        lambda prefix: seen.append(prefix))
    assert guard.run() == 0
    assert seen == [os.path.join(guard._tmp, "prefix")]


def test_run_full_build_steps(make_guard, monkeypatch):
    guard = make_guard(do_build=True)
    seen = []
    monkeypatch.setattr(guard, "prepare_build", lambda: (True, ""))
    monkeypatch.setattr(guard, "do_install", lambda prefix: (True, ""))
    monkeypatch.setattr(guard, "verify_install_tree", lambda prefix: None)
    monkeypatch.setattr(guard, "run_consumer", lambda prefix: seen.append(
        "consumer"))
    monkeypatch.setattr(guard, "run_version_mismatch", lambda prefix:
                        seen.append("mismatch"))
    assert guard.run() == 0
    assert seen == ["consumer", "mismatch"]


def test_finish_combinations(make_guard, monkeypatch):
    guard = make_guard()
    monkeypatch.setattr(ieg, "_GATE_MODE", True)
    assert guard.finish() == 0
    guard.add("违规")
    assert guard.finish() == 1
    monkeypatch.setattr(ieg, "_GATE_MODE", False)
    assert guard.finish() == 0
    assert guard.finish(env_error=True) == 2


# ---------------------------------------------------------------------------
# make_prefix / selftest
# ---------------------------------------------------------------------------
def test_make_prefix_variants(tmp_path):
    base = str(tmp_path / "prefixes")
    os.makedirs(base)
    full = ieg.make_prefix(base, "full")
    assert "cxx14::algorithm" in ieg._read(
        os.path.join(full, "lib", "cmake", "cxx14", "cxx14Targets.cmake"))
    assert os.path.isfile(os.path.join(full, "share", "cxx14", "COPYING3"))
    assert os.path.isfile(os.path.join(full, "lib", "cmake", "cxx14",
                                       "cxx14-config-version.cmake"))
    assert not os.path.exists(os.path.join(full, "include", "cxx14",
                                           "README.md"))

    no_module = ieg.make_prefix(base, "no_module", drop_module_target=True)
    assert "cxx14::algorithm" not in ieg._read(
        os.path.join(no_module, "lib", "cmake", "cxx14", "cxx14Targets.cmake"))

    no_license = ieg.make_prefix(base, "no_license", drop_license=True)
    assert not os.path.exists(os.path.join(no_license, "share"))

    stripped = ieg.make_prefix(base, "stripped", strip_derived=True)
    assert ieg._read(os.path.join(stripped, "include", "cxx14", "smart_ptr",
                                  "unique_ptr.hpp")) == "// stripped\n"

    no_version = ieg.make_prefix(base, "no_version", drop_version_file=True)
    assert not os.path.isfile(os.path.join(no_version, "lib", "cmake", "cxx14",
                                           "cxx14-config-version.cmake"))

    stray = ieg.make_prefix(base, "stray", stray_non_header=True)
    assert os.path.isfile(os.path.join(stray, "include", "cxx14", "README.md"))


def _redirect_tempdirs(monkeypatch, tmp_path):
    """把 Guard/selftest 的 tempfile.mkdtemp 重定向到 tmp_path（避免 /tmp 泄漏）。"""
    import itertools
    counter = itertools.count()

    def _fake_mkdtemp(prefix="", dir=None):
        path = tmp_path / ("%s%d" % (prefix, next(counter)))
        path.mkdir()
        return str(path)

    monkeypatch.setattr(ieg.tempfile, "mkdtemp", _fake_mkdtemp)


def test_run_selftest_happy_path(monkeypatch, tmp_path, capsys):
    _redirect_tempdirs(monkeypatch, tmp_path)
    assert ieg.run_selftest() == 0
    assert "SELFTEST PASS" in capsys.readouterr().out


def test_run_selftest_detects_false_green_and_false_red(monkeypatch, capsys,
                                                        tmp_path):
    _redirect_tempdirs(monkeypatch, tmp_path)
    real = ieg.make_prefix

    def _fake_prefix(base, name, **kwargs):
        if name == "good":
            # 「合规树」被换成缺派生声明的树 -> 误报必须被 selftest 捕获
            return real(base, name, strip_derived=True)
        # 反例树被换成完整树 -> 「未被判 FAIL」必须被捕获
        return real(base, name)

    monkeypatch.setattr(ieg, "make_prefix", _fake_prefix)
    assert ieg.run_selftest() == 1
    out = capsys.readouterr().out
    assert "SELFTEST FAIL" in out
    assert "假绿" in out
    assert "误判 FAIL" in out


# ---------------------------------------------------------------------------
# main()/CLI 装配
# ---------------------------------------------------------------------------
def test_main_selftest_path(monkeypatch):
    calls = []
    monkeypatch.setattr(sys, "argv", ["install_export_guard.py", "--selftest"])
    monkeypatch.setattr(ieg, "run_selftest",
                        lambda: calls.append(True) or 0)
    assert ieg.main() == 0
    assert calls == [True]


def test_main_guard_path_with_stub(tmp_path, monkeypatch):
    repo = _mk_repo(tmp_path)
    record = {}

    class _StubGuard(object):
        def __init__(self, repo_arg, build_dir, cxx, do_build=True):
            record.update(repo=repo_arg, build_dir=build_dir, cxx=cxx,
                          do_build=do_build)

        def run(self):
            record["ran"] = True
            return 7

        def cleanup(self):
            record["cleaned"] = True

    monkeypatch.setattr(ieg, "Guard", _StubGuard)
    monkeypatch.setattr(sys, "argv", [
        "install_export_guard.py", "--repo", repo, "--build-dir", "/tmp/build",
        "--cxx", "cl.exe", "--gate", "--no-build"])
    assert ieg.main() == 7
    assert record == {"repo": repo, "build_dir": "/tmp/build", "cxx": "cl.exe",
                      "do_build": False, "ran": True, "cleaned": True}


def test_main_guard_path_default_repo(monkeypatch, tmp_path):
    repo = _mk_repo(tmp_path)
    record = {}

    class _StubGuard(object):
        def __init__(self, repo_arg, build_dir, cxx, do_build=True):
            record.update(repo=repo_arg, do_build=do_build)

        def run(self):
            return 0

        def cleanup(self):
            pass

    import gate.cli as gate_cli
    monkeypatch.setattr(ieg, "Guard", _StubGuard)
    monkeypatch.setattr(gate_cli, "default_repo", lambda: repo)
    monkeypatch.setattr(sys, "argv", ["install_export_guard.py"])
    assert ieg.main() == 0
    assert record == {"repo": repo, "do_build": True}


def test_module_entrypoint_runs_under_dunder_main(monkeypatch, capsys):
    monkeypatch.setattr(sys, "argv", ["install_export_guard.py", "--help"])
    with pytest.raises(SystemExit) as exc:
        runpy.run_module("install_export_guard", run_name="__main__")
    assert exc.value.code == 0
    assert "--no-build" in capsys.readouterr().out


def test_module_level_sys_path_bootstrap():
    """模块级 ``if _HERE not in sys.path: insert`` 的 True 分支。"""
    here = ieg._HERE
    path = os.path.join(here, "install_export_guard.py")
    saved = sys.path[:]
    sys.path[:] = [p for p in sys.path
                   if os.path.abspath(p or ".") != here]
    try:
        with open(path, encoding="utf-8") as fh:
            src = fh.read()
        namespace = {"__name__": "install_export_guard_bootstrap",
                     "__file__": path}
        exec(compile(src, path, "exec"), namespace)
        assert here in sys.path
    finally:
        sys.path[:] = saved
