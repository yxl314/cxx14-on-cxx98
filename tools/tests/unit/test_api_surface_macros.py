# -*- coding: utf-8 -*-
"""tools/api_surface_lib/macros.py 单元测试。

用 fake 预处理器输出（monkeypatch gate.proc 封装）覆盖宏激活/来源解析、
路径反转义、模块归属、公开性过滤与 extract 主循环。
"""

from __future__ import print_function

import os

import pytest

import api_inventory
from api_surface_lib import macros


# ---------------------------------------------------------------------------
# clang 定位 / 参数
# ---------------------------------------------------------------------------
def test_clang_default(monkeypatch):
    monkeypatch.delenv("CXX", raising=False)
    assert macros._clang() == "clang++"


def test_clang_splits_command(monkeypatch):
    monkeypatch.setenv("CXX", "ccache clang++")
    assert macros._clang() == "ccache"


def test_clang_invalid_shell_syntax(monkeypatch):
    monkeypatch.setenv("CXX", '"unclosed')
    assert macros._clang() == '"unclosed'


def test_clang_empty(monkeypatch):
    monkeypatch.setenv("CXX", "   ")
    assert macros._clang() == "clang++"


def test_base_args_reference(monkeypatch, tmp_path):
    monkeypatch.setattr(api_inventory, "_system_includes",
                        lambda stdlib=None: ["/usr/include/c++/12",
                                             "/usr/include/c++",
                                             "/usr/include",
                                             "/usr/lib/clang/15/include"])
    args = macros._base_args(str(tmp_path), "reference")
    assert "-std=c++14" in args
    assert "-nostdinc++" in args
    gcc = os.path.join(str(tmp_path),
                       api_inventory._GCC64["gcc64_include"])
    assert gcc in args
    assert "-isystem/usr/include" in args
    assert "-isystem/usr/lib/clang/15/include" in args
    # C++ 头目录被过滤
    assert not any(arg.endswith("/c++/12") for arg in args)
    assert "-isystem/usr/include/c++" not in args


def test_base_args_target(monkeypatch, tmp_path):
    monkeypatch.setattr(api_inventory, "_system_includes",
                        lambda stdlib=None: ["/usr/include",
                                             "/usr/lib/clang/15/include"])
    args = macros._base_args(str(tmp_path), "target")
    assert "-std=c++98" in args
    assert "-isystem/usr/include" in args
    assert "-nostdinc++" not in args


# ---------------------------------------------------------------------------
# 预处理执行
# ---------------------------------------------------------------------------
class _Proc(object):
    def __init__(self, returncode=0, stdout="", stderr=""):
        self.returncode = returncode
        self.stdout = stdout
        self.stderr = stderr


def test_run_success(monkeypatch):
    captured = {}

    def fake_run_input(cmd, text, **kwargs):
        captured["cmd"] = cmd
        captured["text"] = text
        captured["kwargs"] = kwargs
        return _Proc(stdout="output")

    monkeypatch.setattr(macros.proc_mod, "run_input", fake_run_input)
    assert macros._run("clang++", ["-x", "c++-header"], "src", "-dM") == \
        "output"
    assert captured["cmd"] == ["clang++", "-x", "c++-header", "-E", "-dM",
                               "-"]
    assert captured["text"] == "src"
    assert captured["kwargs"] == {"timeout": 600}


def test_run_nonzero_raises(monkeypatch):
    monkeypatch.setattr(macros.proc_mod, "run_input",
                        lambda *a, **k: _Proc(returncode=1, stderr="bad"))
    with pytest.raises(SystemExit) as excinfo:
        macros._run("clang++", [], "src", "-dM")
    assert "rc=1" in str(excinfo.value)


def test_run_oserror_raises(monkeypatch):
    def boom(*args, **kwargs):
        raise OSError("missing")

    monkeypatch.setattr(macros.proc_mod, "run_input", boom)
    with pytest.raises(SystemExit) as excinfo:
        macros._run("clang++", [], "src", "-dM")
    assert "预处理失败" in str(excinfo.value)


def test_run_timeout_raises(monkeypatch):
    def boom(*args, **kwargs):
        raise macros.proc_mod.TimeoutExpired("clang++", 600)

    monkeypatch.setattr(macros.proc_mod, "run_input", boom)
    with pytest.raises(SystemExit):
        macros._run("clang++", [], "src", "-dM")


# ---------------------------------------------------------------------------
# -dM / -dD 解析
# ---------------------------------------------------------------------------
def test_active_macros():
    text = "\n".join([
        "noise",
        "#define FOO 1",
        "#define BAR(x) ((x) + 1)",
        "#define ",
        "#define 123 BAD",
        "#define EMPTY",
        "#define SPACED   value with spaces  ",
    ])
    active = macros._active_macros(text)
    assert active["FOO"] == {"params": "", "value": "1"}
    assert active["BAR"] == {"params": "x", "value": "((x) + 1)"}
    assert active["EMPTY"] == {"params": "", "value": ""}
    assert active["SPACED"] == {"params": "",
                                 "value": "value with spaces"}
    assert "123" not in active


def test_unescape_path_utf8():
    assert macros._unescape_path("\\303\\251") == "é"
    assert macros._unescape_path("\\303\\251.hpp") == "é.hpp"


def test_unescape_path_short_escape():
    # 转义序列不完整 -> 原样保留
    assert macros._unescape_path("a\\30") == "a\\30"
    assert macros._unescape_path("a\\b") == "a\\b"


def test_unescape_path_invalid_octal():
    assert macros._unescape_path("abc\\999") == "abc\\999"


def test_unescape_path_plain():
    assert macros._unescape_path("plain.hpp") == "plain.hpp"


def test_definitions_markers_and_continuation():
    text = "\n".join([
        '# 1 "a.hpp"',
        "#define FOO 1",
        "int x;",
        '# 2 "b.hpp"',
        "#define BAR(x) \\",
        "  ((x) + 1)",
        '# 3 "c.hpp"',
        "#define EMPTY",
    ])
    definitions = macros._definitions(text)
    assert definitions["FOO"] == {"file": "a.hpp", "line": 1,
                                  "raw": "#define FOO 1"}
    assert definitions["BAR"]["file"] == "b.hpp"
    assert definitions["BAR"]["line"] == 2
    assert definitions["BAR"]["raw"] == "#define BAR(x) \\\n  ((x) + 1)"
    assert definitions["EMPTY"]["line"] == 3


def test_definitions_unescapes_filename():
    definitions = macros._definitions(
        '# 1 "\\303\\251.hpp"\n#define FOO 1\n')
    assert definitions["FOO"]["file"] == "é.hpp"


def test_definitions_empty_define_body_ignored():
    # 畸形输入（clang 不会产出空 #define）忽略，不引入空名称
    assert macros._definitions("#define \n") == {}


# ---------------------------------------------------------------------------
# 模块归属
# ---------------------------------------------------------------------------
def test_module_headers():
    inventory = {"modules": {"algorithm": {"std": ["algorithm"],
                                            "target": ["cxx14/a.hpp"]}}}
    assert macros._module_headers(inventory, "algorithm", "reference") == [
        "algorithm"]
    assert macros._module_headers(inventory, "algorithm", "target") == [
        "cxx14/a.hpp"]
    assert macros._module_headers(inventory, "missing", "reference") is None


def test_module_map_target():
    assert macros._module_map("/repo", "target", {"modules": {}}, "clang++") \
        == {}


def test_module_map_reference(monkeypatch, tmp_path):
    repo = str(tmp_path)
    inventory = {"modules": {
        "algorithm": {"std": ["algorithm"]},
        "atomic": {"std": ["atomic"]},
        "empty": None,
        "skip": {"skip": True, "std": ["skip"]},
        "nostd": {"std": []},
    }}
    monkeypatch.setattr(macros, "_run",
                        lambda clang, args, source, mode: "#define FOO 1\n"
                        "#define BAR 2\n")
    mapping = macros._module_map(repo, "reference", inventory, "clang++")
    assert mapping["FOO"] == {"algorithm", "atomic", "skip"}
    assert mapping["BAR"] == {"algorithm", "atomic", "skip"}


def test_target_module_variants(tmp_path):
    repo = str(tmp_path)
    inventory = {"modules": {
        "algorithm": {"target": ["cxx14/algorithm/algorithm.hpp"]},
        "version": {"target": ["cxx14/version.hpp"]},
    }}
    include = os.path.join(repo, "include")

    def path(*parts):
        return os.path.join(include, *parts)

    assert macros._target_module(
        repo, inventory, path("cxx14", "algorithm", "x.hpp")) == "algorithm"
    assert macros._target_module(
        repo, inventory, path("cxx14", "version.hpp")) == "version"
    assert macros._target_module(
        repo, inventory, path("cxx14", "cxx14.hpp")) == "umbrella"
    # 通过 target 头 basename 反查
    assert macros._target_module(
        repo, inventory, path("cxx14", "other", "algorithm.hpp")) == \
        "algorithm"
    assert macros._target_module(
        repo, inventory, path("cxx14", "other", "unknown.hpp")) == "unmapped"
    # 不在 include 下
    assert macros._target_module(
        repo, inventory, os.path.join(repo, "elsewhere", "version.hpp")) == \
        "version"


def test_public_macro():
    config = {"macro_exclude": ["^_GLIBCXX_"], "macro_allow": ["^_OK$"]}
    assert not macros._public_macro("_GLIBCXX_VECTOR", "reference", config)
    assert not macros._public_macro("_hidden", "reference", config)
    assert macros._public_macro("_OK", "reference", config)
    assert macros._public_macro("PUBLIC", "reference", config)


def test_macro_row():
    definition = {"file": "/repo/include/cxx14/x.hpp", "line": 12,
                  "raw": "#define FOO 1"}
    row = macros._macro_row("FOO", {"params": "x", "value": "1"},
                            definition, "algorithm", ["algorithm"],
                            {"modules": {}}, "/repo", "target")
    assert row["kind"] == "macro"
    assert row["qualname"] == "FOO"
    assert row["macro_params"] == "x"
    assert row["macro_value"] == "1"
    assert row["signature"] == "FOO(x)"
    assert row["source_file"] == "include/cxx14/x.hpp"
    assert row["usr"] == "macro:FOO"
    assert row["declaration"] == "#define FOO 1"
    assert row["overload_group"] == "macro|FOO"
    # active_value 为 None
    row2 = macros._macro_row("BAR", None, {}, "algorithm", ["algorithm"],
                             {"modules": {}}, "/repo", "target")
    assert row2["macro_params"] == ""
    assert row2["macro_value"] == ""
    assert row2["signature"] == "BAR"


def test_reference_modules(monkeypatch, tmp_path):
    repo = str(tmp_path)
    inventory = {"modules": {}}
    # 命中 patterns
    patterns_inventory = {"modules": {"algorithm": {"files": ["bits/stl" ]}}}
    assert macros._reference_modules(
        repo, patterns_inventory, os.path.join(repo, "bits", "stl_algo.h"),
        {}, "FOO") == ["algorithm"]
    # 系统头特判
    assert macros._reference_modules(
        repo, inventory, "/usr/include/stdint.h", {}, "FOO") == ["cstdint"]
    assert macros._reference_modules(
        repo, inventory, "/usr/include/stddef.h", {}, "FOO") == ["cstddef"]
    assert macros._reference_modules(
        repo, inventory, "/usr/include/__stddef_null.h", {}, "FOO") == \
        ["cstddef"]
    assert macros._reference_modules(
        repo, inventory, "/usr/include/__stddef_offsetof.h", {}, "FOO") == \
        ["cstddef"]
    # 唯一模块
    assert macros._reference_modules(
        repo, inventory, "/usr/include/other.h", {"FOO": ["algorithm"]},
        "FOO") == ["algorithm"]
    # 多模块 -> unmapped
    assert macros._reference_modules(
        repo, inventory, "/usr/include/other.h",
        {"FOO": ["a", "b"]}, "FOO") == ["unmapped"]
    # extra 参数
    assert macros._reference_modules(
        repo, {"modules": {}}, os.path.join(repo, "custom", "extra.h"),
        {"FOO": ["error"]}, "FOO",
        extra={"error": ["custom/extra.h"]}) == ["error"]


def test_reference_origin_ok_vendored(tmp_path):
    repo = str(tmp_path)
    file_name = os.path.join(repo, "third_party", "gcc-6.4", "include",
                             "c++", "6", "bits", "foo.h")
    assert macros._reference_origin_ok(repo, file_name, "FOO", {})
    assert not macros._reference_origin_ok(
        repo, file_name, "_private", {})
    # 既非 vendored 也非系统
    assert not macros._reference_origin_ok(repo, "/tmp/other.h", "FOO", {})


def test_reference_origin_ok_system(tmp_path):
    repo = str(tmp_path)
    config = {"macro_system_files": ["stdint.h"],
              "macro_system_allow": ["^INT.*_MAX$"]}
    # 系统文件 + 白名单 + 公开
    assert macros._reference_origin_ok(repo, "/usr/include/stdint.h",
                                       "INT8_MAX", config)
    # 白名单不匹配
    assert not macros._reference_origin_ok(repo, "/usr/include/stdint.h",
                                           "OTHER", config)
    # 系统文件不在 macro_system_files
    assert not macros._reference_origin_ok(repo, "/usr/include/other.h",
                                           "INT8_MAX", config)
    # 白名单匹配但宏被排除
    excluded = dict(config, macro_exclude=["^INT8_MAX$"])
    assert not macros._reference_origin_ok(repo, "/usr/include/stdint.h",
                                           "INT8_MAX", excluded)
    # lib/clang 也算系统
    assert macros._reference_origin_ok(repo, "/lib/clang/15/include/stdint.h",
                                       "INT8_MAX", config)


def test_macro_module():
    config = {"macro_module_prefixes": {"CXX14_": "umbrella",
                                        "CXX14_ATOMIC_": "atomic"}}
    assert macros._macro_module("CXX14_ATOMIC_FLAG", config) == "atomic"
    assert macros._macro_module("CXX14_FOO", config) == "umbrella"
    assert macros._macro_module("OTHER", config) == ""
    assert macros._macro_module("CXX14_FOO", {}) == ""


def test_module_for_target(tmp_path):
    repo = str(tmp_path)
    inventory = {"modules": {"algorithm": {"target": ["cxx14/algorithm/x.hpp"]},
                             "version": {"target": ["cxx14/version.hpp"]}}}
    include = os.path.join(repo, "include")
    assert macros._module_for_target(
        repo, inventory, os.path.join(include, "cxx14", "detail", "x.hpp")) \
        == "detail"
    assert macros._module_for_target(
        repo, inventory, os.path.join(include, "cxx14", "version.hpp")) == \
        "version"
    assert macros._module_for_target(
        repo, inventory, os.path.join(repo, "elsewhere", "x.hpp")) is None


def test_macro_row_from_fallback_headers(tmp_path, monkeypatch):
    definition = {"file": str(tmp_path / "x.hpp"), "line": 1, "raw": ""}
    active = {"FOO": {"params": "", "value": "1"}}
    # 模块有头
    monkeypatch.setattr(macros, "_module_headers",
                        lambda inventory, module, surface: ["cxx14/x.hpp"])
    row = macros._macro_row_from("FOO", active, definition, "algorithm",
                                 ["algorithm"], {"modules": {}},
                                 str(tmp_path), "target")
    assert row["include_headers"] == ["cxx14/x.hpp"]
    # 模块无头 -> 伞头兜底
    monkeypatch.setattr(macros, "_module_headers",
                        lambda inventory, module, surface: [])
    row2 = macros._macro_row_from("FOO", active, definition, "algorithm",
                                  ["algorithm"], {"modules": {}},
                                  str(tmp_path), "target")
    assert row2["include_headers"] == ["cxx14/cxx14.hpp"]


def test_macro_modules_reference(monkeypatch):
    monkeypatch.setattr(macros, "_reference_origin_ok",
                        lambda *args: False)
    assert macros._macro_modules("FOO", "f.hpp", "reference", "/repo", {},
                                 {}, {}) is None
    monkeypatch.setattr(macros, "_reference_origin_ok",
                        lambda *args: True)
    monkeypatch.setattr(macros, "_reference_modules",
                        lambda *args: ["algorithm"])
    assert macros._macro_modules("FOO", "f.hpp", "reference", "/repo", {},
                                 {}, {}) == ["algorithm"]


def test_macro_modules_target(monkeypatch):
    monkeypatch.setattr(macros, "_public_macro", lambda *args: False)
    assert macros._macro_modules("_PRIVATE", "f.hpp", "target", "/repo", {},
                                 {}, {}) is None
    monkeypatch.setattr(macros, "_public_macro", lambda *args: True)
    monkeypatch.setattr(macros, "_module_for_target", lambda *args: None)
    assert macros._macro_modules("FOO", "f.hpp", "target", "/repo", {},
                                 {}, {}) is None
    # detail 模块通过前缀映射
    monkeypatch.setattr(macros, "_module_for_target",
                        lambda *args: "detail")
    monkeypatch.setattr(macros, "_macro_module",
                        lambda name, config: "umbrella")
    assert macros._macro_modules("CXX14_FOO", "f.hpp", "target", "/repo", {},
                                 {}, {}) == ["umbrella"]
    # detail 无前缀映射 -> 保持 detail
    monkeypatch.setattr(macros, "_macro_module", lambda name, config: "")
    assert macros._macro_modules("FOO", "f.hpp", "target", "/repo", {},
                                 {}, {}) == ["detail"]
    # 普通模块
    monkeypatch.setattr(macros, "_module_for_target",
                        lambda *args: "algorithm")
    assert macros._macro_modules("FOO", "f.hpp", "target", "/repo", {},
                                 {}, {}) == ["algorithm"]


# ---------------------------------------------------------------------------
# extract 主循环
# ---------------------------------------------------------------------------
def test_extract_target(monkeypatch, tmp_path):
    repo = str(tmp_path)
    inventory = {"modules": {"algorithm": {
        "target": ["cxx14/algorithm/algorithm.hpp"]}}}
    config = {"macro_module_prefixes": {}}
    active_text = "\n".join([
        "#define GOOD 1",
        "#define NODEF 2",
        "#define BUILTIN 3",
        "#define OUTSIDE 4",
    ]) + "\n"
    definitions_text = "\n".join([
        '# 1 "%s"' % os.path.join(repo, "include", "cxx14", "algorithm",
                                  "algorithm.hpp"),
        "#define GOOD 1",
        '# 2 "<built-in>"',
        "#define BUILTIN 3",
        '# 3 "/elsewhere/x.hpp"',
        "#define OUTSIDE 4",
    ]) + "\n"
    modes = []

    def fake_run(clang, args, source, mode):
        modes.append(mode)
        return active_text if mode == "-dM" else definitions_text

    monkeypatch.setattr(macros, "_run", fake_run)
    monkeypatch.setattr(macros, "_clang", lambda: "clang++")
    rows = macros.extract(repo, "target", inventory, config)
    assert [row["name"] for row in rows] == ["GOOD"]
    assert modes == ["-dM", "-dD"]
    assert rows[0]["module"] == "algorithm"
    assert rows[0]["include_headers"] == ["cxx14/algorithm/algorithm.hpp"]


def test_extract_reference(monkeypatch, tmp_path):
    repo = str(tmp_path)
    inventory = {"modules": {
        "algorithm": {"std": ["algorithm"], "files": ["bits/stl_algo.h"]},
        "empty": None,
        "nostd": {"std": []},
    }}
    config = {"macro_module_prefixes": {}}
    active_text = "#define GOOD 1\n#define NODEF 2\n"
    definitions_text = "\n".join([
        '# 1 "%s"' % os.path.join(repo, "third_party", "gcc-6.4", "include",
                                  "c++", "6", "bits", "stl_algo.h"),
        "#define GOOD 1",
    ]) + "\n"
    monkeypatch.setattr(
        macros, "_run",
        lambda clang, args, source, mode: active_text if mode == "-dM"
        else definitions_text)
    monkeypatch.setattr(macros, "_module_map", lambda *a, **k: {})
    rows = macros.extract(repo, "reference", inventory, config)
    assert [row["name"] for row in rows] == ["GOOD"]
    assert rows[0]["module"] == "algorithm"
    assert rows[0]["include_headers"] == ["algorithm"]


def test_extract_skips_unmapped(monkeypatch, tmp_path):
    repo = str(tmp_path)
    inventory = {"modules": {"algorithm": {"target": ["cxx14/a.hpp"]}}}
    active_text = "#define OUTSIDE 1\n"
    definitions_text = '# 1 "/elsewhere/x.hpp"\n#define OUTSIDE 1\n'
    monkeypatch.setattr(
        macros, "_run",
        lambda clang, args, source, mode: active_text if mode == "-dM"
        else definitions_text)
    assert macros.extract(repo, "target", inventory, {}) == []


# ---------------------------------------------------------------------------
# C++98 参考面头集合探测
# ---------------------------------------------------------------------------
def test_base_args_reference_cxx98(monkeypatch, tmp_path):
    monkeypatch.setattr(api_inventory, "_system_includes",
                        lambda stdlib=None: ["/usr/include"])
    args = macros._base_args(str(tmp_path), "reference", std="c++98")
    assert "-std=c++98" in args
    assert "-std=c++14" not in args


def test_cxx98_candidate_headers():
    inventory = {"modules": {
        "algorithm": {"std": ["algorithm", "numeric"]},
        "detail": {"skip": True, "std": ["hidden"]},
        "empty": None,
        "nostd": {"std": []},
    }}
    headers = macros._cxx98_candidate_headers(inventory)
    assert headers == sorted(set(macros.CXX98_EXTRA_HEADERS)
                             | {"algorithm", "numeric"})


class _ProcResult(object):
    def __init__(self, returncode):
        self.returncode = returncode


@pytest.mark.parametrize("returncode,expected", [(0, True), (1, False)])
def test_header_compiles(monkeypatch, returncode, expected):
    calls = []

    def fake_run_input(cmd, text, timeout=None):
        calls.append((cmd, text, timeout))
        return _ProcResult(returncode)

    monkeypatch.setattr(macros.proc_mod, "run_input", fake_run_input)
    assert macros._header_compiles("clang++", ["-std=c++98"], "new") is expected
    assert calls[0][1] == "#include <new>\n"
    assert calls[0][2] == 300


@pytest.mark.parametrize("error", [OSError("missing"), "timeout"])
def test_header_compiles_errors(monkeypatch, error):
    def fake_run_input(cmd, text, timeout=None):
        if error == "timeout":
            raise macros.proc_mod.TimeoutExpired("clang++", timeout)
        raise error

    monkeypatch.setattr(macros.proc_mod, "run_input", fake_run_input)
    assert macros._header_compiles("clang++", [], "new") is False


def test_cxx98_header_set_injected(monkeypatch, tmp_path):
    inventory = {"modules": {"algorithm": {"std": ["algorithm"]}}}
    captured = {}

    def fake_base_args(repo, surface, stdlib=None, std=None):
        captured["std"] = std
        return ["-std=" + std]

    monkeypatch.setattr(macros, "_base_args", fake_base_args)
    monkeypatch.setattr(macros, "_clang", lambda: "clang++")
    headers = macros.cxx98_header_set(
        str(tmp_path), inventory,
        probe=lambda clang, args, header: header != "algorithm")
    assert captured["std"] == "c++98"
    assert "algorithm" not in headers
    assert "new" in headers


def test_module_map_allowed_headers_and_args(monkeypatch, tmp_path):
    inventory = {"modules": {"algorithm": {"std": ["algorithm"]},
                             "atomic": {"std": ["atomic"]},
                             "empty": None}}
    calls = []

    def fake_run(clang, args, source, mode):
        calls.append((args, source))
        return "#define FOO 1\n#define BAR 2\n"

    monkeypatch.setattr(macros, "_run", fake_run)
    mapping = macros._module_map(str(tmp_path), "reference", inventory,
                                 "clang++", args=["-std=c++98"],
                                 allowed_headers={"algorithm"})
    assert mapping == {"FOO": {"algorithm"}, "BAR": {"algorithm"}}
    assert calls == [(["-std=c++98"], "#include <algorithm>\n")]


def test_extract_reference_cxx98_headers(monkeypatch, tmp_path):
    repo = str(tmp_path)
    inventory = {"modules": {"error": {"std": ["exception"],
                                       "files": ["exception$"]}}}
    header = os.path.join(repo, "third_party", "gcc-6.4", "include", "c++",
                          "6", "exception")
    active_text = "#define GOOD 1\n"
    definitions_text = '# 1 "%s"\n#define GOOD 1\n' % header
    seen = []

    def fake_run(clang, args, source, mode):
        seen.append((tuple(args), source))
        return active_text if mode == "-dM" else definitions_text

    def fake_base_args(repo_path, surface, stdlib=None, std=None):
        return ["-std=" + (std or "c++14")]

    def fake_module_map(repo_path, surface, inv, clang, args=None,
                        allowed_headers=None):
        assert allowed_headers == ["exception"]
        assert args == ["-std=c++98"]
        return {}

    monkeypatch.setattr(macros, "_run", fake_run)
    monkeypatch.setattr(macros, "_base_args", fake_base_args)
    monkeypatch.setattr(macros, "_module_map", fake_module_map)
    rows = macros.extract(repo, "reference", inventory, {},
                          include_headers=["exception"])
    assert [row["name"] for row in rows] == ["GOOD"]
    assert seen[0][1] == "#include <exception>\n"
    assert "-std=c++98" in seen[0][0]
