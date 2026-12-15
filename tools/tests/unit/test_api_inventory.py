# -*- coding: utf-8 -*-
"""`tools/api_inventory.py` 单元测试。

全部使用合成 libclang 假对象与假 gate.proc 封装，不依赖真实 clang / libclang。
"""

from __future__ import print_function

import importlib.util
import json
import os
import sys
import types

import pytest


def _load_tool(filename, module_name):
    """按 coverage 的 `--cov=tools/<file>.py` 模块名加载工具源码。

    coverage 7.18 会把非目录的 --cov 值当作模块名；用该模块名加载后，
    给定覆盖率命令才能匹配并统计到本文件。
    """

    root = os.path.dirname(os.path.dirname(os.path.dirname(
        os.path.abspath(__file__))))
    path = os.path.join(root, filename)
    spec = importlib.util.spec_from_file_location(module_name, path)
    module = importlib.util.module_from_spec(spec)
    sys.modules[module_name] = module
    spec.loader.exec_module(module)
    return module


def _run_as_main(module, module_name):
    path = module.__file__
    with open(path, "r", encoding="utf-8") as handle:
        source = handle.read()
    namespace = {
        "__name__": "__main__",
        "__file__": path,
        "__spec__": types.SimpleNamespace(name=module_name),
    }
    with pytest.raises(SystemExit) as exc:
        exec(compile(source, path, "exec"), namespace)
    return exc.value


api_inventory = _load_tool("api_inventory.py", "tools/api_inventory.py")


# ---------------------------------------------------------------------------
# 合成 libclang 对象
# ---------------------------------------------------------------------------


class _Kind(object):
    """模拟 clang.cindex.CursorKind 枚举项（需要 name 属性）。"""

    def __init__(self, name):
        self.name = name

    def __repr__(self):
        return "_Kind(%r)" % self.name


class _FakeCursorKind(object):
    NAMESPACE = _Kind("NAMESPACE")
    CLASS_DECL = _Kind("CLASS_DECL")
    CLASS_TEMPLATE = _Kind("CLASS_TEMPLATE")
    STRUCT_DECL = _Kind("STRUCT_DECL")
    UNION_DECL = _Kind("UNION_DECL")
    ENUM_DECL = _Kind("ENUM_DECL")
    TRANSLATION_UNIT = _Kind("TRANSLATION_UNIT")
    CLASS_TEMPLATE_PARTIAL_SPECIALIZATION = _Kind(
        "CLASS_TEMPLATE_PARTIAL_SPECIALIZATION")


class _FakeAccess(object):
    PUBLIC = "PUBLIC"
    INVALID = "INVALID"
    PROTECTED = "PROTECTED"
    PRIVATE = "PRIVATE"


def _loc(path, line=1):
    return types.SimpleNamespace(
        file=types.SimpleNamespace(name=path) if path is not None else None,
        line=line)


class _Cursor(object):
    def __init__(self, kind, spelling="", location=None, access_specifier=None,
                 children=(), args=(), result="", type_spelling=""):
        self.kind = kind
        self.spelling = spelling
        self.location = location if location is not None else _loc(None)
        self.access_specifier = access_specifier
        self.semantic_parent = None
        self._children = []
        self._args = [
            types.SimpleNamespace(type=types.SimpleNamespace(spelling=text))
            for text in args
        ]
        self.result_type = types.SimpleNamespace(spelling=result)
        self.type = types.SimpleNamespace(spelling=type_spelling)
        for child in children:
            self.add(child)

    def add(self, child):
        child.semantic_parent = self
        self._children.append(child)
        return child

    def get_children(self):
        return iter(self._children)

    def get_arguments(self):
        return iter(self._args)

    def walk_preorder(self):
        yield self
        for child in self._children:
            for node in child.walk_preorder():
                yield node


class _FakeTU(object):
    def __init__(self, root, diagnostics=()):
        self.cursor = root
        self.diagnostics = list(diagnostics)


class _FakeIndex(object):
    def __init__(self, tu, log):
        self.tu = tu
        self.log = log

    def parse(self, path, args=None, unsaved_files=None, options=None):
        self.log["path"] = path
        self.log["args"] = list(args or [])
        self.log["unsaved_files"] = unsaved_files
        self.log["options"] = options
        return self.tu


class _FakeCI(object):
    def __init__(self, index=None, cursor_kind=None):
        self.index = index
        self.CursorKind = cursor_kind or _FakeCursorKind
        self.AccessSpecifier = _FakeAccess
        self.TranslationUnit = types.SimpleNamespace(
            PARSE_SKIP_FUNCTION_BODIES=object())
        self.Index = types.SimpleNamespace(create=lambda: self.index)
        self.Config = types.SimpleNamespace(
            set_library_file=lambda path: setattr(self, "library", path))


@pytest.fixture(autouse=True)
def _reset_libclang_state(monkeypatch):
    monkeypatch.setattr(api_inventory, "_LIBCLANG_READY", [False])
    monkeypatch.setattr(api_inventory, "_ci", _FakeCI())


def _install_parse(monkeypatch, diagnostics=()):
    log = {}
    root = _Cursor(_FakeCursorKind.TRANSLATION_UNIT, location=_loc(None))
    tu = _FakeTU(root, diagnostics)
    ci = _FakeCI(index=_FakeIndex(tu, log))
    monkeypatch.setattr(api_inventory, "_ci", ci)
    return log, ci


# ---------------------------------------------------------------------------
# 基础辅助函数
# ---------------------------------------------------------------------------


def test_load_json_reads_utf8(tmp_path):
    path = tmp_path / "payload.json"
    path.write_text('{"键": "值", "items": [1, 2]}', encoding="utf-8")
    assert api_inventory._load_json(str(path)) == {
        "键": "值", "items": [1, 2]}


def test_kind_name_returns_cursor_kind_name():
    assert api_inventory._kind_name(
        _Cursor(_FakeCursorKind.CLASS_DECL)) == "CLASS_DECL"


def test_configure_libclang_short_circuits_when_ready(monkeypatch):
    monkeypatch.setattr(api_inventory, "_LIBCLANG_READY", [True])
    calls = []
    fake = _FakeCI()
    fake.Config = types.SimpleNamespace(
        set_library_file=lambda path: calls.append(path))
    monkeypatch.setattr(api_inventory, "_ci", fake)
    assert api_inventory._configure_libclang() == ""
    assert calls == []


def test_configure_libclang_uses_first_existing_candidate(monkeypatch, tmp_path):
    lib = tmp_path / "libclang.so"
    lib.write_text("fake", encoding="utf-8")
    monkeypatch.setattr(api_inventory, "_LIBCLANG_CANDIDATES", (
        str(tmp_path / "missing.so"), str(lib)))
    calls = []
    fake = _FakeCI()
    fake.Config = types.SimpleNamespace(
        set_library_file=lambda path: calls.append(path))
    monkeypatch.setattr(api_inventory, "_ci", fake)
    assert api_inventory._configure_libclang() == str(lib)
    assert calls == [str(lib)]
    assert api_inventory._LIBCLANG_READY == [True]


def test_configure_libclang_without_candidates_marks_ready(monkeypatch):
    monkeypatch.setattr(api_inventory, "_LIBCLANG_CANDIDATES",
                        ("/definitely/not/present/libclang.so",))
    calls = []
    fake = _FakeCI()
    fake.Config = types.SimpleNamespace(
        set_library_file=lambda path: calls.append(path))
    monkeypatch.setattr(api_inventory, "_ci", fake)
    assert api_inventory._configure_libclang() == ""
    assert calls == []
    assert api_inventory._LIBCLANG_READY == [True]


def test_require_libclang_missing_exits_2(monkeypatch, capsys):
    monkeypatch.setattr(api_inventory, "_ci", None)
    with pytest.raises(SystemExit) as exc:
        api_inventory._require_libclang()
    assert exc.value.code == 2
    assert "未安装 libclang" in capsys.readouterr().err


def test_require_libclang_present_configures(monkeypatch):
    monkeypatch.setattr(api_inventory, "_LIBCLANG_READY", [True])
    monkeypatch.setattr(api_inventory, "_ci", _FakeCI())
    api_inventory._require_libclang()


# ---------------------------------------------------------------------------
# clang 预处理 / TU 解析
# ---------------------------------------------------------------------------


def test_system_includes_parses_clang_search_list(monkeypatch):
    recorded = {}

    def fake_run_capture(cmd, **kwargs):
        recorded["cmd"] = cmd
        recorded["input"] = kwargs.get("input_text")
        return types.SimpleNamespace(
            stdout="",
            stderr=(
                "ignoring irrelevant line\n"
                "#include <...> search starts here:\n"
                " /usr/include\n"
                " /System/Library/Frameworks (framework directory)\n"
                " \n"
                "End of search list.\n"
                " /after/end\n"
            ))

    monkeypatch.setattr(api_inventory.proc_mod, "run_capture", fake_run_capture)
    monkeypatch.delenv("CXX", raising=False)
    assert api_inventory._system_includes() == [
        "/usr/include", "/System/Library/Frameworks"]
    assert recorded["cmd"] == ["clang++", "-E", "-x", "c++", "-", "-v"]
    assert recorded["input"] == ""


def test_system_includes_honours_cxx_and_stdlib(monkeypatch):
    recorded = {}

    def fake_run_capture(cmd, **kwargs):
        recorded["cmd"] = cmd
        return types.SimpleNamespace(
            stdout="",
            stderr="#include <...> search starts here:\n /some/include\n")

    monkeypatch.setattr(api_inventory.proc_mod, "run_capture", fake_run_capture)
    monkeypatch.setenv("CXX", "g++-13")
    assert api_inventory._system_includes("libstdc++") == ["/some/include"]
    assert recorded["cmd"] == [
        "g++-13", "-stdlib=libstdc++", "-E", "-x", "c++", "-", "-v"]


def test_parse_gcc64_builds_isystem_args(monkeypatch, tmp_path):
    log, ci = _install_parse(monkeypatch)
    include_calls = []

    def fake_includes(stdlib=None):
        include_calls.append(stdlib)
        return ["/usr/include/c++/12", "/x/include/c++",
                "/usr/lib/llvm/include", "/usr/include"]

    monkeypatch.setattr(api_inventory, "_system_includes", fake_includes)
    repo = str(tmp_path)
    tu = api_inventory._parse(repo, ["vector", "atomic"], "c++14",
                              "atomic_ref", "gcc64")
    assert tu is ci.index.tu
    assert include_calls == [None]
    assert log["path"] == "api_inventory_atomic_ref.cpp"
    assert log["args"] == [
        "-x", "c++-header", "-std=c++14", "-fsyntax-only",
        "-I" + os.path.join(repo, "include"),
        "-isystem", os.path.join(repo, "third_party", "gcc-6.4",
                                "include", "c++", "6"),
        "-isystem", os.path.join(repo, "third_party", "gcc-6.4", "include",
                                "aarch64-linux-gnu", "c++", "6"),
        "-nostdinc++",
        "-isystem/usr/lib/llvm/include",
        "-isystem/usr/include",
    ]
    assert log["unsaved_files"] == [
        ("api_inventory_atomic_ref.cpp",
         "#include <vector>\n#include <atomic>\n")]
    assert log["options"] is ci.TranslationUnit.PARSE_SKIP_FUNCTION_BODIES


@pytest.mark.parametrize("stdlib,expected_flag", [
    (None, None),
    ("libc++", "-stdlib=libc++"),
])
def test_parse_non_gcc_adds_system_includes(monkeypatch, tmp_path, stdlib,
                                            expected_flag):
    log, ci = _install_parse(monkeypatch)
    include_calls = []

    def fake_includes(value=None):
        include_calls.append(value)
        return ["/first/include", "/second/include"]

    monkeypatch.setattr(api_inventory, "_system_includes", fake_includes)
    repo = str(tmp_path)
    tu = api_inventory._parse(repo, ["cxx14/demo.hpp"], "c++98", "demo_target",
                              stdlib)
    assert tu is ci.index.tu
    assert include_calls == [stdlib]
    expected = [
        "-x", "c++-header", "-std=c++98", "-fsyntax-only",
        "-I" + os.path.join(repo, "include"),
    ]
    if expected_flag:
        expected.append(expected_flag)
    expected += ["-isystem/first/include", "-isystem/second/include"]
    assert log["args"] == expected
    assert log["path"] == "api_inventory_demo_target.cpp"


def test_parse_reports_first_five_errors_and_exits_1(monkeypatch, tmp_path,
                                                     capsys):
    diagnostics = [
        types.SimpleNamespace(
            severity=3, location=types.SimpleNamespace(
                file="api_inventory_demo_ref.cpp", line=index),
            spelling="bad-%d" % index)
        for index in range(1, 7)
    ]
    diagnostics.append(types.SimpleNamespace(
        severity=2, location=types.SimpleNamespace(file="x", line=0),
        spelling="warning"))
    _install_parse(monkeypatch, diagnostics)
    monkeypatch.setattr(api_inventory, "_system_includes",
                        lambda stdlib=None: [])
    with pytest.raises(SystemExit) as exc:
        api_inventory._parse(str(tmp_path), ["demo"], "c++14", "demo_ref")
    assert exc.value.code == 1
    err = capsys.readouterr().err
    assert err.count("ERROR:") == 5
    assert "bad-1" in err
    assert "bad-6" not in err
    assert "warning" not in err


# ---------------------------------------------------------------------------
# 父链 / 名字过滤
# ---------------------------------------------------------------------------


def _chain(kind, spelling="", parent=None):
    cursor = _Cursor(kind, spelling=spelling, location=_loc("include/x.hpp"))
    cursor.semantic_parent = parent
    return cursor


def test_parent_parts_walks_class_like_parents(monkeypatch):
    monkeypatch.setattr(api_inventory, "_ci", _FakeCI())
    tu = _chain(_FakeCursorKind.TRANSLATION_UNIT, "")
    ns = _chain(_FakeCursorKind.NAMESPACE, "cxx14", tu)
    inner = _chain(_FakeCursorKind.NAMESPACE, "inner", ns)
    outer = _chain(_FakeCursorKind.CLASS_DECL, "Outer", inner)
    enum = _chain(_FakeCursorKind.ENUM_DECL, "E", outer)
    partial = _chain(
        _FakeCursorKind.CLASS_TEMPLATE_PARTIAL_SPECIALIZATION,
        "Spec<int>", ns)
    leaf = _chain(_Kind("FUNCTION_DECL"), "f", partial)
    assert api_inventory._parent_parts(leaf) == ["cxx14", "Spec<int>"]
    assert api_inventory._parent_parts(enum) == [
        "cxx14", "inner", "Outer"]
    # 非 class 类父节点只是被跳过，但继续向上走。
    function = _chain(_Kind("FUNCTION_DECL"), "f", ns)
    nested = _chain(_Kind("FUNCTION_DECL"), "g", function)
    assert api_inventory._parent_parts(nested) == ["cxx14"]
    # 父节点 spelling 为空时不计入。
    empty_ns = _chain(_FakeCursorKind.NAMESPACE, "", ns)
    assert api_inventory._parent_parts(
        _chain(_Kind("FUNCTION_DECL"), "h", empty_ns)) == ["cxx14"]
    # 无父节点。
    assert api_inventory._parent_parts(
        _chain(_Kind("FUNCTION_DECL"), "solo")) == []


def test_parent_parts_without_partial_specialization_kind(monkeypatch):
    no_partial = types.SimpleNamespace(
        NAMESPACE=_FakeCursorKind.NAMESPACE,
        CLASS_DECL=_FakeCursorKind.CLASS_DECL,
        CLASS_TEMPLATE=_FakeCursorKind.CLASS_TEMPLATE,
        STRUCT_DECL=_FakeCursorKind.STRUCT_DECL,
        UNION_DECL=_FakeCursorKind.UNION_DECL,
        ENUM_DECL=_FakeCursorKind.ENUM_DECL,
        TRANSLATION_UNIT=_FakeCursorKind.TRANSLATION_UNIT,
    )
    monkeypatch.setattr(api_inventory, "_ci",
                        _FakeCI(cursor_kind=no_partial))
    tu = _chain(no_partial.TRANSLATION_UNIT, "")
    ns = _chain(no_partial.NAMESPACE, "cxx14", tu)
    inner = _chain(no_partial.NAMESPACE, "sub", ns)
    leaf = _chain(_Kind("FUNCTION_DECL"), "f", inner)
    assert api_inventory._parent_parts(leaf) == ["cxx14", "sub"]


@pytest.mark.parametrize("name,expected", [
    ("value", False),
    ("foo_bar", False),
    ("Foo", False),
    ("operator()", False),
    ("", True),
    (None, True),
    ("_hidden", True),
    ("__hidden", True),
    ("(anonymous namespace)", True),
    ("FOO", True),
    ("FOO_2", True),
    ("anonymous", True),
    ("unnamed type", True),
    ("operator new at 0x1", True),
])
def test_skip_symbol_name(name, expected):
    assert api_inventory._skip_symbol_name(name) is expected


def test_skip_parts_default_and_custom_filters():
    assert api_inventory._skip_parts(["cxx14", "foo"], {}) is False
    assert api_inventory._skip_parts(["cxx14", "detail", "x"], {}) is True
    assert api_inventory._skip_parts(["cxx14", "_helper"], {}) is True
    assert api_inventory._skip_parts(["cxx14", "__internal"], {}) is True
    assert api_inventory._skip_parts([""], {}) is True
    assert api_inventory._skip_parts(["cxx14", "ABC"], {}) is True
    assert api_inventory._skip_parts(["cxx14", "anonymous_ns"], {}) is True

    custom = {"skip_segment_prefixes": ["internal"],
              "skip_segments": ["hidden"]}
    assert api_inventory._skip_parts(["cxx14", "hidden"], custom) is True
    assert api_inventory._skip_parts(["cxx14", "internal_x"], custom) is True
    assert api_inventory._skip_parts(["cxx14", "_still_ok"], custom) is False


# ---------------------------------------------------------------------------
# 签名 / 可见性 / 文件过滤 / 基类
# ---------------------------------------------------------------------------


def test_signature_for_functions_and_members():
    cursor = _Cursor(_Kind("FUNCTION_DECL"), args=("int", "const char *"),
                     result="void")
    assert api_inventory._signature(cursor, "function") == \
        "void(int,const char *)"
    empty = _Cursor(_Kind("FUNCTION_DECL"), args=(), result="void")
    assert api_inventory._signature(empty, "function") == "void()"
    assert api_inventory._signature(empty, "member") == "void()"
    assert api_inventory._signature(empty, "class") == ""
    assert api_inventory._signature(empty, "field") == ""


@pytest.mark.parametrize("access,expected", [
    ("PUBLIC", True),
    ("INVALID", True),
    ("PRIVATE", False),
    ("PROTECTED", False),
])
def test_is_public(monkeypatch, access, expected):
    monkeypatch.setattr(api_inventory, "_ci", _FakeCI())
    cursor = _Cursor(_Kind("CXX_METHOD"), access_specifier=access)
    assert api_inventory._is_public(cursor) is expected


def test_file_allowed_matches_patterns():
    assert api_inventory._file_allowed("whatever.hpp", []) is True
    assert api_inventory._file_allowed("include/foo.hpp", ["foo"]) is True
    assert api_inventory._file_allowed(
        "include/foo", ["bar", "foo$"]) is True
    assert api_inventory._file_allowed(
        "include/foo.hpp", ["bar", "baz"]) is False


def test_base_names_collects_base_specifiers():
    first = _Cursor(_Kind("CXX_BASE_SPECIFIER"), type_spelling="std::Base")
    second = _Cursor(_Kind("CXX_BASE_SPECIFIER"), type_spelling="Other")
    other = _Cursor(_Kind("FIELD_DECL"))
    cursor = _Cursor(_FakeCursorKind.CLASS_DECL,
                     children=[other, first, second])
    assert api_inventory._base_names(cursor) == ["std::Base", "Other"]
    assert api_inventory._base_names(
        _Cursor(_FakeCursorKind.CLASS_DECL)) == []


@pytest.mark.parametrize("name,expected", [
    ("std::vector<int>", "vector"),
    ("cxx14::detail::Base", "Base"),
    ("std::pair<std::vector<int>, int>", "pair"),
    ("cxx14::Widget", "Widget"),
    ("Outer::Inner", "Inner"),
    ("std::vector<int>::iterator", "iterator"),
    ("Plain", "Plain"),
])
def test_norm_base(name, expected):
    assert api_inventory._norm_base(name) == expected


def test_resolve_base_prefers_same_prefix_and_falls_back():
    class_map = {
        "cxx14::Base": {},
        "cxx14::sub::Base": {},
        "alpha::Other": {},
        "beta::Other": {},
    }
    assert api_inventory._resolve_base("std::Base", class_map, "cxx14") == \
        "cxx14::Base"
    # prefix 无命中时仍保留全部候选。
    assert api_inventory._resolve_base("std::Other", class_map, "zeta") == \
        "alpha::Other"
    # 无 prefix / 唯一候选时不进入前缀过滤分支。
    assert api_inventory._resolve_base("std::Base", class_map, "") == \
        "cxx14::Base"
    assert api_inventory._resolve_base(
        "std::Base", {"cxx14::Base": {}}, "cxx14") == "cxx14::Base"
    assert api_inventory._resolve_base("Missing", class_map, "cxx14") is None


def test_resolve_base_endswith_fallback(monkeypatch):
    real_norm = api_inventory._norm_base

    def fake_norm(name):
        if name == "std::Base":
            return "Base"
        if name == "cxx14::Base":
            # 模拟规范化结果与短名不一致，触发 endswith 兜底。
            return "NotBase"
        return real_norm(name)

    monkeypatch.setattr(api_inventory, "_norm_base", fake_norm)
    assert api_inventory._resolve_base(
        "std::Base", {"cxx14::Base": {}}, "cxx14") == "cxx14::Base"


# ---------------------------------------------------------------------------
# 继承成员
# ---------------------------------------------------------------------------


def _class_entry(members=(), bases=()):
    return {"bases": list(bases), "members": list(members),
            "file": "include/cxx14/x.hpp", "line": 1}


def test_inherited_members_resolves_bases_and_missing():
    member = lambda name: {"name": name, "kind": "member",
                           "signature": "void()"}
    class_map = {
        "cxx14::Base": _class_entry([member("base")]),
        "cxx14::Derived": _class_entry([member("derived")], ["Base"]),
        "cxx14::Broken": _class_entry([member("broken")], ["Missing"]),
    }
    assert api_inventory._inherited_members(
        "cxx14::Derived", class_map, "") == [
            member("derived"), member("base")]
    assert api_inventory._inherited_members(
        "cxx14::Broken", class_map, "") == [member("broken")]
    assert api_inventory._inherited_members(
        "cxx14::Ghost", class_map, "") == []


def test_inherited_members_stops_on_seen_cycle_and_depth():
    class_map = {
        "cxx14::A": _class_entry([{"name": "a", "kind": "member",
                                   "signature": ""}], ["B"]),
        "cxx14::B": _class_entry([{"name": "b", "kind": "member",
                                   "signature": ""}], ["A"]),
    }
    assert api_inventory._inherited_members("cxx14::A", class_map, "") == [
        {"name": "a", "kind": "member", "signature": ""},
        {"name": "b", "kind": "member", "signature": ""},
    ]
    assert api_inventory._inherited_members(
        "cxx14::A", class_map, "", seen={"cxx14::A"}) == []
    assert api_inventory._inherited_members(
        "cxx14::A", class_map, "", depth=7) == []


def test_strip_inline_parts():
    assert api_inventory._strip_inline_parts(
        ["cxx14", "inline_ns", "A"], ("inline_ns",)) == ["cxx14", "A"]
    assert api_inventory._strip_inline_parts(
        ["cxx14", "inline_ns"], ("inline_ns",)) == ["cxx14"]
    assert api_inventory._strip_inline_parts(
        ["cxx14", "other", "A"], ("inline_ns",)) == [
            "cxx14", "other", "A"]
    assert api_inventory._strip_inline_parts(
        ["cxx14"], ("inline_ns",)) == ["cxx14"]
    assert api_inventory._strip_inline_parts(
        ["cxx14", "A"], ()) == ["cxx14", "A"]
    assert api_inventory._strip_inline_parts([], ("inline_ns",)) == []


# ---------------------------------------------------------------------------
# 类 / 命名空间抽取
# ---------------------------------------------------------------------------


def test_collect_class_decls_filters_and_records_bases():
    root = _Cursor(_FakeCursorKind.TRANSLATION_UNIT, location=_loc(None))
    ns = root.add(_Cursor(_FakeCursorKind.NAMESPACE, "cxx14",
                          location=_loc(None)))
    other = root.add(_Cursor(_FakeCursorKind.NAMESPACE, "other",
                             location=_loc(None)))
    base = _Cursor(_Kind("CXX_BASE_SPECIFIER"), type_spelling="std::Base")
    impl = ns.add(_Cursor(_FakeCursorKind.CLASS_DECL, "Impl",
                          location=_loc("include/cxx14/impl.hpp", 10),
                          children=[base]))
    assert impl.spelling == "Impl"
    ns.add(_Cursor(_FakeCursorKind.CLASS_TEMPLATE, "Tmpl",
                   location=_loc("include/cxx14/tmpl.hpp", 11)))
    ns.add(_Cursor(_FakeCursorKind.STRUCT_DECL, "Str",
                   location=_loc("include/cxx14/str.hpp", 12)))
    ns.add(_Cursor(_FakeCursorKind.UNION_DECL, "Uni",
                   location=_loc("include/cxx14/uni.hpp", 13)))
    ns.add(_Cursor(_Kind("FUNCTION_DECL"), "fn",
                   location=_loc("include/cxx14/fn.hpp", 14)))
    ns.add(_Cursor(_FakeCursorKind.CLASS_DECL, "",
                   location=_loc("include/cxx14/anon.hpp", 15)))
    ns.add(_Cursor(_FakeCursorKind.CLASS_DECL, "NoFile",
                   location=_loc(None)))
    root.add(_Cursor(_FakeCursorKind.CLASS_DECL, "RootClass",
                     location=_loc("include/cxx14/root.hpp", 16)))
    other.add(_Cursor(_FakeCursorKind.CLASS_DECL, "OtherClass",
                      location=_loc("include/cxx14/other.hpp", 17)))

    classes = api_inventory._collect_class_decls(_FakeTU(root), "cxx14")
    assert set(classes) == {
        "cxx14::Impl", "cxx14::Tmpl", "cxx14::Str", "cxx14::Uni"}
    assert classes["cxx14::Impl"] == {
        "bases": ["std::Base"], "members": [],
        "file": "include/cxx14/impl.hpp", "line": 10}
    assert classes["cxx14::Tmpl"]["bases"] == []
    assert classes["cxx14::Str"]["file"] == "include/cxx14/str.hpp"


def test_collect_class_members_filters_private_and_unowned():
    root = _Cursor(_FakeCursorKind.TRANSLATION_UNIT, location=_loc(None))
    ns = root.add(_Cursor(_FakeCursorKind.NAMESPACE, "cxx14",
                          location=_loc(None)))
    other = root.add(_Cursor(_FakeCursorKind.NAMESPACE, "other",
                             location=_loc(None)))
    widget = ns.add(_Cursor(_FakeCursorKind.CLASS_DECL, "Widget",
                            location=_loc("include/cxx14/widget.hpp", 5)))
    widget.add(_Cursor(_Kind("CXX_METHOD"), "size",
                       location=_loc("include/cxx14/widget.hpp", 6),
                       access_specifier="PUBLIC", args=(), result="int"))
    widget.add(_Cursor(_Kind("FIELD_DECL"), "value",
                       location=_loc("include/cxx14/widget.hpp", 7),
                       access_specifier="PUBLIC"))
    widget.add(_Cursor(_Kind("CONSTRUCTOR"), "Widget",
                       location=_loc("include/cxx14/widget.hpp", 8),
                       access_specifier="PUBLIC", args=(), result=""))
    widget.add(_Cursor(_Kind("DESTRUCTOR"), "~Widget",
                       location=_loc("include/cxx14/widget.hpp", 9),
                       access_specifier="PUBLIC", args=(), result="void"))
    widget.add(_Cursor(_Kind("CONVERSION_FUNCTION"), "operator bool",
                       location=_loc("include/cxx14/widget.hpp", 10),
                       access_specifier="PUBLIC", args=(), result="bool"))
    widget.add(_Cursor(_Kind("CXX_METHOD"), "local_like",
                       location=_loc("include/cxx14/widget.hpp", 11),
                       access_specifier="INVALID", args=("int",),
                       result="void"))
    widget.add(_Cursor(_Kind("CXX_METHOD"), "secret",
                       location=_loc("include/cxx14/widget.hpp", 12),
                       access_specifier="PROTECTED", args=(), result="void"))
    widget.add(_Cursor(_Kind("CXX_METHOD"), "very_secret",
                       location=_loc("include/cxx14/widget.hpp", 13),
                       access_specifier="PRIVATE", args=(), result="void"))
    widget.add(_Cursor(_Kind("CXX_METHOD"), "",
                       location=_loc("include/cxx14/widget.hpp", 14),
                       access_specifier="PUBLIC", args=(), result="void"))
    widget.add(_Cursor(_Kind("CXX_METHOD"), "no_loc",
                       location=_loc(None), access_specifier="PUBLIC",
                       args=(), result="void"))
    ns.add(_Cursor(_Kind("CXX_METHOD"), "namespace_member",
                   location=_loc("include/cxx14/ns.hpp", 1),
                   access_specifier="PUBLIC", args=(), result="void"))
    other_class = other.add(_Cursor(_FakeCursorKind.CLASS_DECL, "Other",
                                    location=_loc("include/cxx14/o.hpp", 1)))
    other_class.add(_Cursor(_Kind("CXX_METHOD"), "other_m",
                            location=_loc("include/cxx14/o.hpp", 2),
                            access_specifier="PUBLIC", args=(), result="void"))
    not_in_map = ns.add(_Cursor(_FakeCursorKind.CLASS_DECL, "NotInMap",
                                location=_loc("include/cxx14/n.hpp", 1)))
    not_in_map.add(_Cursor(_Kind("CXX_METHOD"), "orphan_m",
                           location=_loc("include/cxx14/n.hpp", 2),
                           access_specifier="PUBLIC", args=(), result="void"))

    classes = {"cxx14::Widget": _class_entry()}
    result = api_inventory._collect_class_members(
        _FakeTU(root), "cxx14", classes)
    assert result["cxx14::Widget"]["members"] == [
        {"name": "size", "kind": "member", "signature": "int()"},
        {"name": "value", "kind": "field", "signature": ""},
        {"name": "Widget", "kind": "member", "signature": "()"},
        {"name": "~Widget", "kind": "member", "signature": "void()"},
        {"name": "operator bool", "kind": "member", "signature": "bool()"},
        {"name": "local_like", "kind": "member", "signature": "void(int)"},
    ]


def test_collect_classes_combines_declarations_and_members():
    root = _Cursor(_FakeCursorKind.TRANSLATION_UNIT, location=_loc(None))
    ns = root.add(_Cursor(_FakeCursorKind.NAMESPACE, "cxx14",
                          location=_loc(None)))
    widget = ns.add(_Cursor(_FakeCursorKind.CLASS_DECL, "Widget",
                            location=_loc("include/cxx14/widget.hpp", 5)))
    widget.add(_Cursor(_Kind("CXX_METHOD"), "size",
                       location=_loc("include/cxx14/widget.hpp", 6),
                       access_specifier="PUBLIC", args=(), result="int"))
    assert api_inventory._collect_classes(_FakeTU(root), "cxx14") == {
        "cxx14::Widget": {
            "bases": [],
            "members": [
                {"name": "size", "kind": "member", "signature": "int()"}],
            "file": "include/cxx14/widget.hpp",
            "line": 5,
        }
    }


def test_public_class_symbols_filters_members_and_files():
    member = lambda name, kind="member", signature="": {
        "name": name, "kind": kind, "signature": signature}
    classes = {
        "cxx14::Base": _class_entry(
            [member("base_m", signature="int()"),
             member("base_field", kind="field")]),
        "cxx14::Derived": _class_entry(
            [member("derived_m", signature="void()"),
             member("_hidden", kind="field"),
             member("CONST", kind="field")], ["Base"]),
        "cxx14::detail::Secret": _class_entry(),
        "cxx14::SkippedFile": dict(_class_entry(), file="other/x.hpp"),
        "cxx14::inline_ns::Inline": _class_entry(),
    }
    symbols = api_inventory._public_class_symbols(
        classes, {}, ["include/cxx14/"], "cxx14", ("inline_ns",))
    assert set(symbols) == {
        ("cxx14::Base", "class", ""),
        ("cxx14::Base::base_m", "member", "int()"),
        ("cxx14::Base::base_field", "field", ""),
        ("cxx14::Derived", "class", ""),
        ("cxx14::Derived::derived_m", "member", "void()"),
        ("cxx14::Derived::base_m", "member", "int()"),
        ("cxx14::Derived::base_field", "field", ""),
        ("cxx14::Inline", "class", ""),
    }
    assert symbols[("cxx14::Base", "class", "")] == {
        "qualname": "cxx14::Base", "kind": "class", "signature": "",
        "file": "", "line": 0, "inherited": False}
    assert symbols[("cxx14::Derived::base_m", "member", "int()")][
        "inherited"] is True

    # 无文件过滤、无 inline namespace 时不剥 inline 段，也不丢外部文件。
    without_filters = api_inventory._public_class_symbols(
        classes, {}, [], "cxx14")
    assert ("cxx14::SkippedFile", "class", "") in without_filters
    assert ("cxx14::inline_ns::Inline", "class", "") in without_filters
    assert ("cxx14::detail::Secret", "class", "") not in without_filters


def _namespace_tree():
    root = _Cursor(_FakeCursorKind.TRANSLATION_UNIT, location=_loc(None))
    ns = root.add(_Cursor(_FakeCursorKind.NAMESPACE, "cxx14",
                          location=_loc(None)))
    other = root.add(_Cursor(_FakeCursorKind.NAMESPACE, "other",
                             location=_loc(None)))
    detail = ns.add(_Cursor(_FakeCursorKind.NAMESPACE, "detail",
                            location=_loc(None)))
    inline = ns.add(_Cursor(_FakeCursorKind.NAMESPACE, "inline_ns",
                            location=_loc(None)))
    return root, ns, other, detail, inline


def test_public_namespace_symbols_filters_and_keeps_valid_kinds():
    root, ns, other, detail, inline = _namespace_tree()
    ns.add(_Cursor(_Kind("FUNCTION_DECL"), "make_value",
                   location=_loc("include/cxx14/x.hpp", 7), args=("int",),
                   result="cxx14::thing"))
    ns.add(_Cursor(_Kind("FUNCTION_TEMPLATE"), "make_pair",
                   location=_loc("include/cxx14/x.hpp", 8), args=(),
                   result="void"))
    ns.add(_Cursor(_FakeCursorKind.CLASS_DECL, "Widget",
                   location=_loc("include/cxx14/x.hpp", 9)))
    ns.add(_Cursor(_Kind("TYPEDEF_DECL"), "value_type",
                   location=_loc("include/cxx14/x.hpp", 10)))
    ns.add(_Cursor(_Kind("VAR_DECL"), "flag",
                   location=_loc("include/cxx14/x.hpp", 11)))
    enum = ns.add(_Cursor(_FakeCursorKind.ENUM_DECL, "Color",
                          location=_loc("include/cxx14/x.hpp", 12)))
    enum.add(_Cursor(_Kind("ENUM_CONSTANT_DECL"), "color_red",
                     location=_loc("include/cxx14/x.hpp", 13)))
    ns.add(_Cursor(_Kind("UNKNOWN_KIND"), "unknown",
                   location=_loc("include/cxx14/x.hpp", 14)))
    ns.add(_Cursor(_Kind("CXX_METHOD"), "top_member",
                   location=_loc("include/cxx14/x.hpp", 15)))
    ns.add(_Cursor(_Kind("FUNCTION_DECL"), "",
                   location=_loc("include/cxx14/x.hpp", 16)))
    ns.add(_Cursor(_Kind("FUNCTION_DECL"), "no_file",
                   location=_loc(None)))
    ns.add(_Cursor(_Kind("FUNCTION_DECL"), "wrong_file",
                   location=_loc("other/x.hpp", 17)))
    ns.add(_Cursor(_Kind("FUNCTION_DECL"), "_internal",
                   location=_loc("include/cxx14/x.hpp", 18)))
    root.add(_Cursor(_Kind("FUNCTION_DECL"), "orphan",
                     location=_loc("include/cxx14/x.hpp", 19)))
    other.add(_Cursor(_Kind("FUNCTION_DECL"), "other_fn",
                      location=_loc("include/cxx14/x.hpp", 20)))
    detail.add(_Cursor(_Kind("FUNCTION_DECL"), "hidden_fn",
                       location=_loc("include/cxx14/detail/x.hpp", 21)))
    inline.add(_Cursor(_Kind("FUNCTION_DECL"), "inline_fn",
                       location=_loc("include/cxx14/x.hpp", 22),
                       result="void"))

    symbols = api_inventory._public_namespace_symbols(
        _FakeTU(root), "cxx14", {}, ["include/cxx14/"], ("inline_ns",))
    assert set(symbols) == {
        ("cxx14::make_value", "function", "cxx14::thing(int)"),
        ("cxx14::make_pair", "function", "void()"),
        ("cxx14::Widget", "class", ""),
        ("cxx14::value_type", "alias", ""),
        ("cxx14::flag", "variable", ""),
        ("cxx14::Color", "enum", ""),
        ("cxx14::Color::color_red", "enumerator", ""),
        ("cxx14::inline_fn", "function", "void()"),
    }
    assert symbols[("cxx14::make_value", "function", "cxx14::thing(int)")] \
        == {"qualname": "cxx14::make_value", "kind": "function",
            "signature": "cxx14::thing(int)",
            "file": "include/cxx14/x.hpp", "line": 7,
            "inherited": False}


def test_public_namespace_symbols_without_inline_ns():
    root, ns, _other, _detail, inline = _namespace_tree()
    inline.add(_Cursor(_Kind("FUNCTION_DECL"), "inline_fn",
                       location=_loc("include/cxx14/x.hpp", 1),
                       result="void"))
    symbols = api_inventory._public_namespace_symbols(
        _FakeTU(root), "cxx14", {}, ["include/cxx14/"])
    assert ("cxx14::inline_ns::inline_fn", "function", "void()") in symbols


def test_public_symbols_merges_classes_and_namespace_entries():
    root = _Cursor(_FakeCursorKind.TRANSLATION_UNIT, location=_loc(None))
    ns = root.add(_Cursor(_FakeCursorKind.NAMESPACE, "cxx14",
                          location=_loc(None)))
    base = ns.add(_Cursor(_FakeCursorKind.CLASS_DECL, "Base",
                          location=_loc("include/cxx14/base.hpp", 1)))
    base.add(_Cursor(_Kind("CXX_METHOD"), "size",
                     location=_loc("include/cxx14/base.hpp", 2),
                     access_specifier="PUBLIC", args=(), result="int"))
    derived = ns.add(_Cursor(_FakeCursorKind.CLASS_DECL, "Derived",
                             location=_loc("include/cxx14/derived.hpp", 1)))
    derived.add(_Cursor(_Kind("CXX_BASE_SPECIFIER"),
                        type_spelling="Base"))
    derived.add(_Cursor(_Kind("CXX_METHOD"), "run",
                        location=_loc("include/cxx14/derived.hpp", 2),
                        access_specifier="PUBLIC", args=(), result="void"))
    ns.add(_Cursor(_Kind("FUNCTION_DECL"), "run_all",
                   location=_loc("include/cxx14/fn.hpp", 1), args=(),
                   result="void"))

    symbols = api_inventory._public_symbols(
        _FakeTU(root), "cxx14", {}, ["include/cxx14/"])
    assert [item["qualname"] for item in symbols] == [
        "cxx14::Base",
        "cxx14::Base::size",
        "cxx14::Derived",
        "cxx14::Derived::run",
        "cxx14::Derived::size",
        "cxx14::run_all",
    ]
    # 命名空间抽取对同名 class 的条目覆盖 class 抽取条目（携带真实 file/line）。
    assert symbols[0] == {
        "qualname": "cxx14::Base", "kind": "class", "signature": "",
        "file": "include/cxx14/base.hpp", "line": 1, "inherited": False}
    assert symbols[1] == {
        "qualname": "cxx14::Base::size", "kind": "member",
        "signature": "int()", "file": "", "line": 0, "inherited": True}


def test_symbol_from_cursor_and_entry():
    cursor = _Cursor(_Kind("FUNCTION_DECL"),
                     location=_loc("include/cxx14/f.hpp", 9))
    assert api_inventory._symbol(
        "cxx14::f", "function", "void()", cursor) == {
            "qualname": "cxx14::f", "kind": "function",
            "signature": "void()", "file": "include/cxx14/f.hpp",
            "line": 9, "inherited": False}
    entry = {"file": "include/cxx14/f.hpp", "line": 9}
    assert api_inventory._symbol(
        "cxx14::f", "function", "void()", entry, inherited=True) == {
            "qualname": "cxx14::f", "kind": "function",
            "signature": "void()", "file": "", "line": 0,
            "inherited": True}


# ---------------------------------------------------------------------------
# 参考面 vendored GCC 校验 / surface 组装
# ---------------------------------------------------------------------------


def test_assert_gcc64_reference_accepts_vendored_and_system(tmp_path, capsys):
    repo = str(tmp_path)
    root = os.path.join(repo, "third_party", "gcc-6.4")
    symbols = [
        {"qualname": "std::vendored",
         "file": os.path.join(root, "include", "c++", "6", "vector")},
        {"qualname": "std::system", "file": "/usr/include/stdio.h"},
        {"qualname": "std::no_file", "file": ""},
    ]
    api_inventory._assert_gcc64_reference(symbols, repo, "atomic")
    captured = capsys.readouterr()
    assert captured.out == ""
    assert captured.err == ""


def test_assert_gcc64_reference_rejects_external_path(tmp_path, capsys):
    repo = str(tmp_path)
    bad = "/opt/llvm/include/c++/v1/vector"
    with pytest.raises(SystemExit) as exc:
        api_inventory._assert_gcc64_reference(
            [{"qualname": "std::vector", "file": bad}], repo, "container")
    assert exc.value.code == 2
    err = capsys.readouterr().err
    assert "container" in err
    assert "std::vector" in err
    assert bad in err


def _surface_cfg():
    return {
        "reference": {
            "std": "c++14",
            "namespace": "std",
            "stdlib": "gcc64",
            "inline_namespaces": ["inline_ns"],
        },
        "target": {"std": "c++98", "namespace": "cxx14"},
        "filters": {"skip_segments": ["detail"]},
        "reference_exclude": ["excluded", "excluded*"],
        "modules": {
            "atomic": {
                "std": ["atomic"],
                "target": ["cxx14/atomic/atomic.hpp"],
                "files": ["atomic$"],
            },
            "ext": {"std": [], "target": ["cxx14/ext/ext.hpp"]},
            "skipped": {
                "std": ["x"], "target": ["cxx14/x.hpp"], "skip": True},
            "empty": {},
            "extension": None,
            "notarget": {"std": ["x"]},
        },
    }


def test_surface_reference_parses_asserts_and_excludes(monkeypatch):
    cfg = _surface_cfg()
    calls = []
    raw_symbols = [
        {"qualname": "std::vector", "kind": "class", "file": "f"},
        {"qualname": "std::excluded_thing", "kind": "function", "file": "f"},
        {"qualname": "std::ns::excluded2", "kind": "function", "file": "f"},
    ]

    def fake_parse(repo, includes, std, tag, stdlib=None):
        calls.append(("parse", repo, includes, std, tag, stdlib))
        return "TU"

    def fake_symbols(tu, root_ns, filters, patterns, inline_ns=()):
        calls.append(("symbols", tu, root_ns, filters, patterns, inline_ns))
        return list(raw_symbols)

    monkeypatch.setattr(api_inventory, "_parse", fake_parse)
    monkeypatch.setattr(api_inventory, "_public_symbols", fake_symbols)
    monkeypatch.setattr(api_inventory, "_assert_gcc64_reference",
                        lambda syms, repo, module: calls.append(
                            ("assert", syms, repo, module)))
    result = api_inventory._surface(cfg, "atomic", "/repo", "reference")
    assert result == [
        {"qualname": "std::vector", "kind": "class", "file": "f"}]
    assert calls == [
        ("parse", "/repo", ["atomic"], "c++14", "atomic_ref", "gcc64"),
        ("symbols", "TU", "std", cfg["filters"], ["atomic$"],
         ("inline_ns",)),
        ("assert", raw_symbols, "/repo", "atomic"),
    ]


def test_surface_reference_without_excludes_or_inline_ns(monkeypatch):
    cfg = {
        "reference": {"std": "c++14", "namespace": "std"},
        "target": {"std": "c++98", "namespace": "cxx14"},
        "filters": {},
        "modules": {
            "atomic": {
                "std": ["atomic"],
                "target": ["cxx14/atomic/atomic.hpp"],
                "files": ["atomic$"],
            },
        },
    }
    recorded = {}
    raw_symbols = [{"qualname": "std::kept", "kind": "class"}]

    def fake_parse(repo, includes, std, tag, stdlib=None):
        recorded["parse"] = (repo, includes, std, tag, stdlib)
        return "TU"

    def fake_symbols(tu, root_ns, filters, patterns, inline_ns=()):
        recorded["symbols"] = (tu, root_ns, filters, patterns, inline_ns)
        return raw_symbols

    def fake_assert(syms, repo, module):
        recorded["assert"] = syms

    monkeypatch.setattr(api_inventory, "_parse", fake_parse)
    monkeypatch.setattr(api_inventory, "_public_symbols", fake_symbols)
    monkeypatch.setattr(api_inventory, "_assert_gcc64_reference", fake_assert)
    assert api_inventory._surface(cfg, "atomic", "/repo", "reference") == \
        raw_symbols
    assert recorded["parse"] == (
        "/repo", ["atomic"], "c++14", "atomic_ref", None)
    assert recorded["symbols"] == (
        "TU", "std", {}, ["atomic$"], ())
    assert recorded["assert"] == raw_symbols


def test_surface_target_uses_target_patterns(monkeypatch):
    cfg = _surface_cfg()
    calls = []
    raw_symbols = [{"qualname": "cxx14::Widget"}]

    def fake_parse(repo, includes, std, tag, stdlib=None):
        calls.append(("parse", repo, includes, std, tag, stdlib))
        return "TU"

    def fake_symbols(tu, root_ns, filters, patterns, inline_ns=()):
        calls.append(("symbols", tu, root_ns, filters, patterns, inline_ns))
        return raw_symbols

    monkeypatch.setattr(api_inventory, "_parse", fake_parse)
    monkeypatch.setattr(api_inventory, "_public_symbols", fake_symbols)
    monkeypatch.setattr(api_inventory, "_assert_gcc64_reference",
                        lambda *args: calls.append(("assert",)))
    assert api_inventory._surface(cfg, "atomic", "/repo", "target") == \
        raw_symbols
    assert calls == [
        ("parse", "/repo", ["cxx14/atomic/atomic.hpp"], "c++98",
         "atomic_target", None),
        ("symbols", "TU", "cxx14", cfg["filters"],
         ["include/cxx14/atomic/", "include/cxx14/detail/"], ()),
    ]


@pytest.mark.parametrize("module,surface", [
    ("extension", "target"),
    ("extension", "reference"),
    ("skipped", "target"),
    ("empty", "reference"),
    ("ext", "reference"),
    ("notarget", "target"),
])
def test_surface_returns_none_for_skipped_or_missing_faces(monkeypatch,
                                                           module, surface):
    calls = []
    monkeypatch.setattr(api_inventory, "_parse",
                        lambda *args, **kwargs: calls.append("parse") or "TU")
    assert api_inventory._surface(
        _surface_cfg(), module, "/repo", surface) is None
    assert calls == []


def test_target_patterns_for_module_dir_and_top_level_header():
    assert api_inventory._target_patterns(
        "atomic", ["cxx14/atomic/atomic.hpp", "cxx14/atomic/extra.hpp"]) == [
            "include/cxx14/atomic/", "include/cxx14/atomic/",
            "include/cxx14/detail/"]
    assert api_inventory._target_patterns(
        "cstdint", ["cxx14/cstdint.hpp"]) == [
            "include/cxx14/cstdint.hpp$", "include/cxx14/detail/"]
    assert api_inventory._target_patterns(
        "misc", ["other/header.hpp"]) == [
            "include/cxx14/misc/", "include/cxx14/detail/"]


# ---------------------------------------------------------------------------
# 输出 / CLI 参数 / main
# ---------------------------------------------------------------------------


def test_write_json_creates_parent_and_preserves_unicode(tmp_path):
    path = str(tmp_path / "nested" / "deep" / "out.json")
    payload = {"module": "demo", "symbols": [{"qualname": "cxx14::名字"}]}
    api_inventory._write_json(path, payload)
    text = open(path, "r", encoding="utf-8").read()
    assert json.loads(text) == payload
    assert "名字" in text
    assert "\n" in text


def test_parse_args_defaults():
    args = api_inventory._parse_args([])
    assert args.repo == "."
    assert args.config == api_inventory.DEFAULT_CONFIG
    assert args.module == []
    assert args.surface == "all"
    assert args.out_dir == os.path.join("data", "api")
    assert args.list_modules is False
    assert args.umbrella is False


def test_parse_args_all_options():
    args = api_inventory._parse_args([
        "--repo", "/repo", "--config", "cfg.json",
        "--module", "a", "--module", "b", "--surface", "target",
        "--out-dir", "custom/out", "--list-modules", "--umbrella",
    ])
    assert args.repo == "/repo"
    assert args.config == "cfg.json"
    assert args.module == ["a", "b"]
    assert args.surface == "target"
    assert args.out_dir == "custom/out"
    assert args.list_modules is True
    assert args.umbrella is True


def test_run_umbrella_writes_target_payload(tmp_path, monkeypatch, capsys):
    recorded = {}
    cfg = {"target": {"std": "c++98", "namespace": "cxx14"},
           "filters": {"skip_segments": ["detail"]}}

    def fake_parse(repo, includes, std, tag, stdlib=None):
        recorded["parse"] = (repo, includes, std, tag, stdlib)
        return "TU"

    def fake_symbols(tu, root_ns, filters, patterns, inline_ns=()):
        recorded["symbols"] = (tu, root_ns, filters, patterns, inline_ns)
        return [{"qualname": "cxx14::x"}]

    monkeypatch.setattr(api_inventory, "_parse", fake_parse)
    monkeypatch.setattr(api_inventory, "_public_symbols", fake_symbols)
    out_dir = str(tmp_path / "out")
    api_inventory._run_umbrella(cfg, "/repo", out_dir)
    payload = json.loads(
        (tmp_path / "out" / "umbrella-target.json").read_text(
            encoding="utf-8"))
    assert payload == {
        "module": "__umbrella__", "surface": "target", "count": 1,
        "symbols": [{"qualname": "cxx14::x"}]}
    assert recorded["parse"] == (
        "/repo", ["cxx14/cxx14.hpp"], "c++98", "umbrella", None)
    assert recorded["symbols"] == (
        "TU", "cxx14", cfg["filters"], ["include/cxx14/"], ())
    assert "umbrella" in capsys.readouterr().out


def test_run_surfaces_writes_payloads_and_skips_none(tmp_path, monkeypatch,
                                                     capsys):
    calls = []

    def fake_surface(cfg, module, repo, surface):
        calls.append((module, surface))
        if (module, surface) == ("a", "reference"):
            return [{"qualname": "std::x"}]
        if (module, surface) == ("a", "target"):
            return [{"qualname": "cxx14::x"}]
        return None

    monkeypatch.setattr(api_inventory, "_surface", fake_surface)
    out_dir = str(tmp_path / "out")
    rc = api_inventory._run_surfaces(
        {"modules": {}}, ["a", "b"], "/repo", ("reference", "target"),
        out_dir)
    assert rc == 0
    assert calls == [
        ("a", "reference"), ("b", "reference"),
        ("a", "target"), ("b", "target")]
    reference = json.loads(
        (tmp_path / "out" / "a-reference.json").read_text(encoding="utf-8"))
    target = json.loads(
        (tmp_path / "out" / "a-target.json").read_text(encoding="utf-8"))
    assert reference == {
        "module": "a", "surface": "reference", "count": 1,
        "symbols": [{"qualname": "std::x"}]}
    assert target["count"] == 1
    assert not (tmp_path / "out" / "b-reference.json").exists()
    assert not (tmp_path / "out" / "b-target.json").exists()
    out = capsys.readouterr().out
    assert "SKIP" in out
    assert "a" in out


@pytest.mark.parametrize("exit_code,expected", [(2, 2), (None, 1)])
def test_run_surfaces_propagates_system_exit_code(tmp_path, monkeypatch,
                                                  exit_code, expected):
    calls = []

    def fake_surface(cfg, module, repo, surface):
        calls.append((module, surface))
        raise SystemExit(exit_code)

    monkeypatch.setattr(api_inventory, "_surface", fake_surface)
    assert api_inventory._run_surfaces(
        {}, ["a"], "/repo", ("reference", "target"),
        str(tmp_path)) == expected
    assert calls == [("a", "reference")]


def test_resolve_modules_requested_default_and_unknown(capsys):
    cfg = {"modules": {"b": {}, "a": {}}}
    assert api_inventory._resolve_modules(cfg, ["b", "a"]) == ["b", "a"]
    assert api_inventory._resolve_modules(cfg, []) == ["a", "b"]
    assert api_inventory._resolve_modules(cfg, ["a", "zz"]) is None
    err = capsys.readouterr().err
    assert "zz" in err
    assert "未知模块" in err


def test_main_list_modules_prints_kinds(monkeypatch, capsys):
    cfg = {"modules": {"standard": {}, "extension": None}}
    loaded = []
    monkeypatch.setattr(api_inventory, "_load_json",
                        lambda path: loaded.append(path) or cfg)
    monkeypatch.setattr(api_inventory, "_require_libclang",
                        lambda: pytest.fail("list-modules 不应加载 libclang"))
    monkeypatch.setattr(api_inventory, "_run_surfaces",
                        lambda *args: pytest.fail("不应提取面"))
    rc = api_inventory.main(["--list-modules", "--config", "cfg.json"])
    assert rc == 0
    assert loaded == ["cfg.json"]
    assert capsys.readouterr().out.splitlines() == [
        "%-12s %s" % ("extension", "extension"),
        "%-12s %s" % ("standard", "standard"),
    ]


def test_main_uses_sys_argv_when_argv_falsy(monkeypatch):
    monkeypatch.setattr(api_inventory, "_load_json", lambda path: {"modules": {}})
    monkeypatch.setattr(api_inventory, "_require_libclang", lambda: None)
    monkeypatch.setattr(api_inventory, "_run_surfaces",
                        lambda *args: pytest.fail("list-modules 提前返回"))
    monkeypatch.setattr(sys, "argv", ["api_inventory.py", "--list-modules"])
    assert api_inventory.main([]) == 0


def test_main_unknown_module_returns_2(monkeypatch, capsys):
    cfg = {"modules": {"a": {}}}
    monkeypatch.setattr(api_inventory, "_load_json", lambda path: cfg)
    monkeypatch.setattr(api_inventory, "_require_libclang", lambda: None)
    assert api_inventory.main(["--module", "bad"]) == 2
    assert "bad" in capsys.readouterr().err


@pytest.mark.parametrize("extra,expected_surfaces", [
    ([], ("reference", "target")),
    (["--surface", "target"], ("target",)),
    (["--surface", "reference"], ("reference",)),
])
def test_main_runs_selected_surfaces(monkeypatch, tmp_path, extra,
                                     expected_surfaces):
    cfg = {"modules": {"atomic": {}}}
    calls = []
    monkeypatch.setattr(api_inventory, "_load_json", lambda path: cfg)
    monkeypatch.setattr(api_inventory, "_require_libclang",
                        lambda: calls.append(("require",)))

    def fake_run_surfaces(cfg_arg, modules, repo, surfaces, out_dir):
        calls.append((cfg_arg, modules, repo, surfaces, out_dir))
        return 7

    monkeypatch.setattr(api_inventory, "_run_surfaces", fake_run_surfaces)
    monkeypatch.setattr(api_inventory, "_run_umbrella",
                        lambda *args: pytest.fail("不应走 umbrella"))
    repo = str(tmp_path / "repo")
    rc = api_inventory.main([
        "--repo", repo, "--out-dir", "custom/out", "--module", "atomic",
    ] + extra)
    assert rc == 7
    assert calls == [
        ("require",),
        (cfg, ["atomic"], os.path.abspath(repo), expected_surfaces,
         os.path.join(os.path.abspath(repo), "custom/out")),
    ]


def test_main_umbrella_calls_run_umbrella(monkeypatch, tmp_path):
    cfg = {"modules": {}}
    calls = []
    monkeypatch.setattr(api_inventory, "_load_json", lambda path: cfg)
    monkeypatch.setattr(api_inventory, "_require_libclang",
                        lambda: calls.append("require"))

    def fake_umbrella(cfg_arg, repo, out_dir):
        calls.append((cfg_arg, repo, out_dir))
        return 0

    monkeypatch.setattr(api_inventory, "_run_umbrella", fake_umbrella)
    monkeypatch.setattr(api_inventory, "_run_surfaces",
                        lambda *args: pytest.fail("不应提取普通面"))
    repo = str(tmp_path)
    assert api_inventory.main(["--repo", repo, "--umbrella"]) == 0
    assert calls == [
        "require",
        (cfg, repo, os.path.join(repo, "data", "api")),
    ]


def test_module_main_guard_runs_list_modules(monkeypatch, tmp_path, capsys):
    cfg_path = tmp_path / "cfg.json"
    cfg_path.write_text(
        json.dumps({"modules": {"demo": None}}), encoding="utf-8")
    monkeypatch.setattr(sys, "argv", [
        "api_inventory.py", "--list-modules", "--config", str(cfg_path)])
    code = _run_as_main(api_inventory, "tools/api_inventory.py").code
    assert code == 0
    out = capsys.readouterr().out
    assert "demo" in out
    assert "extension" in out
