"""gates/common/tests 共享 helper：源码加载、脚本执行、合成文件构造。

单元/集成测试都从这里取同一份实现，避免每个测试文件复制 `_write`、
`_load_tool`、`--selftest` 断言等样板代码；测试代码本身也因此落在与
生产工具相同的 PMD/CPD 阈值内。

coverage 口径：本文件位于 `gates/common/tests/`，被 `gates/common/tests/coverage.ini`
的 omit 规则排除，不计入 `gates/` 生产代码覆盖率。
"""

from __future__ import print_function

import importlib.util
import json
import os
import pathlib
import runpy
import sys

import pytest

TESTS_DIR = os.path.dirname(os.path.abspath(__file__))
COMMON_DIR = os.path.dirname(TESTS_DIR)
TOOLS_DIR = os.path.dirname(COMMON_DIR)
REPO_ROOT = os.path.dirname(TOOLS_DIR)
SCRIPT_MODULES = {
    "api_diff.py": "header_invocation",
    "api_guard.py": "header_invocation",
    "api_inventory.py": "header_invocation",
    "api_inventory_gate.py": "header_invocation",
    "api_surface.py": "header_invocation",
    "api_surface_diff.py": "header_invocation",
    "check_layout.py": "header_invocation",
    "check_test_includes.py": "header_invocation",
    "layer_guard.py": "header_invocation",
    "platform_guard.py": "source_cross_platform",
    "probe_std_deps.py": "source_cross_platform",
    "run_negative_tests.py": "test_cross_platform",
    "test_purity.py": "test_cross_platform",
    "fake_green_guard.py": "anti_fake_green",
    "check_license_headers.py": "license_and_legal",
    "license_audit.py": "license_and_legal",
    "install_export_guard.py": "license_and_legal",
    "coverage_report.py": "coverage",
    "gate_skip.py": "common",
    "tools_audit.py": "common",
    "strip_comments.py": "common",
}


def script_path(filename):
    return os.path.join(TOOLS_DIR, SCRIPT_MODULES.get(filename, ""), filename)


def load_tool(filename, module_name):
    """按 coverage 的 `--cov=gates/<file>.py` 模块名加载工具源码。

    coverage 7.18 会把非目录的 --cov 值当作模块名；用该模块名加载后，
    给定覆盖率命令才能匹配并统计到本文件。
    """

    path = script_path(filename)
    spec = importlib.util.spec_from_file_location(module_name, path)
    module = importlib.util.module_from_spec(spec)
    sys.modules[module_name] = module
    spec.loader.exec_module(module)
    return module


def run_as_main(module):
    """以 ``__main__`` 重新执行模块源码（覆盖入口块），返回 SystemExit。"""
    with pytest.raises(SystemExit) as excinfo:
        runpy.run_path(os.fspath(module.__file__), run_name="__main__")
    return excinfo.value


def run_script_as_main(script_path, argv=()):
    """以 ``__main__`` 执行脚本（覆盖 __main__ 与 sys.path 引导分支）。

    执行期间临时把脚本所在目录移出 ``sys.path``：脚本模块级
    ``if _HERE not in sys.path`` 的 True 分支（把工具目录补进 sys.path）
    也由此覆盖。gate 包已在导入本测试模块时缓存，删除 sys.path 项不影响。
    """
    tools_dir = os.path.dirname(os.path.abspath(script_path))
    saved_path = list(sys.path)
    saved_argv = list(sys.argv)
    sys.path[:] = [p for p in sys.path if not _same_dir(p, tools_dir)]
    sys.argv = [os.fspath(script_path)] + list(argv)
    try:
        with pytest.raises(SystemExit) as excinfo:
            runpy.run_path(os.fspath(script_path), run_name="__main__")
        return excinfo.value.code
    finally:
        sys.path[:] = saved_path
        sys.argv = saved_argv


def _same_dir(entry, target):
    if not entry:
        return False
    return (os.path.normcase(os.path.realpath(entry))
            == os.path.normcase(os.path.realpath(target)))


def load_source_module(name, path):
    """按给定模块名 importlib 加载源码（不写入 sys.modules）。"""
    spec = importlib.util.spec_from_file_location(name, os.fspath(path))
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return module


def reload_for_path_bootstrap(module):
    """把模块目录移出 sys.path 后重载，覆盖模块级 sys.path 引导分支。"""
    tools_dir = os.path.dirname(os.path.abspath(module.__file__))
    saved = list(sys.path)
    sys.path[:] = [p for p in sys.path if not _same_dir(p, tools_dir)]
    try:
        load_source_module(module.__name__ + "_bootstrap", module.__file__)
        assert tools_dir in sys.path
    finally:
        sys.path[:] = saved


def write_text(path, text=""):
    """写 UTF-8 文本文件并创建父目录；返回字符串路径。"""
    target = os.fspath(path)
    parent = os.path.dirname(target)
    if parent:
        os.makedirs(parent, exist_ok=True)
    with open(target, "w", encoding="utf-8") as handle:
        handle.write(text)
    return target


def write_json(path, payload):
    """写 UTF-8 JSON 文件并创建父目录；返回 pathlib.Path。"""
    target = pathlib.Path(path)
    target.parent.mkdir(parents=True, exist_ok=True)
    target.write_text(json.dumps(payload, ensure_ascii=False),
                      encoding="utf-8")
    return target


def executable(path, text):
    """写可执行脚本并置 0755；返回字符串路径。"""
    write_text(path, text)
    target = os.fspath(path)
    os.chmod(target, 0o755)
    return target


def load_profile(repo_root):
    """读取仓库里的 cxx14 门禁档案 JSON。"""
    path = os.path.join(repo_root, "gates", "common", "gate", "profiles", "cxx14.json")
    with open(path, encoding="utf-8") as handle:
        return json.load(handle)


def symbol(qualname, kind="function", signature=""):
    """合成清单里的一个符号条目。"""
    return {"qualname": qualname, "kind": kind, "signature": signature}


def surface_payload(module, surface, symbols):
    """合成一份带 module/surface/count 的清单 payload。"""
    return {"module": module, "surface": surface, "count": len(symbols),
            "symbols": symbols}


def symbol_payload(*symbols):
    """api_diff 单元测试使用的 m/target 清单 payload。"""
    return surface_payload("m", "target", list(symbols))


def assert_selftest_passes(proc):
    """断言 `--selftest` 子进程以 0 退出且打印 SELFTEST PASS。"""
    assert proc.returncode == 0, proc.stdout + proc.stderr
    assert "SELFTEST PASS" in proc.stdout
