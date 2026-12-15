# -*- coding: utf-8 -*-
"""tools/api_surface_lib/decl.py 单元测试。

用 fake cursor 模拟 libclang 节点，覆盖声明抽取的公开性过滤、
模块映射、签名/限定符/基类/枚举/别名填充、重声明合并与重载编号。
"""

from __future__ import print_function

import os
import types

import pytest

import api_inventory
from api_surface_lib import common, decl


# ---------------------------------------------------------------------------
# fake libclang 对象
# ---------------------------------------------------------------------------
class _Obj(types.SimpleNamespace):
    pass


class _Kind(object):
    def __init__(self, name):
        self.name = name


class _File(object):
    def __init__(self, name):
        self.name = name


class _Loc(object):
    def __init__(self, file_name, line=0, column=0):
        self.file = _File(file_name) if file_name is not None else None
        self.line = line
        self.column = column


class _Type(object):
    def __init__(self, spelling):
        self.spelling = spelling


class _Raiser(object):
    def __getattr__(self, name):
        raise RuntimeError("boom")


def _tok(text):
    return _Obj(spelling=text)


class FakeCursor(object):
    """按需可配置的 cursor；未覆盖的访问器返回 False/空。"""

    def __init__(self, spelling="", kind="FUNCTION_DECL",
                 file_name="include/cxx14/target.hpp", line=1, column=1,
                 usr="", children=(), result_type="void",
                 type_spelling="void (int)", tokens=(),
                 semantic_parent="cxx14", is_definition=True,
                 access="AccessSpecifier.PUBLIC", abstract=False,
                 enum_value=None, enum_type="int", underlying="int"):
        self.spelling = spelling
        self.kind = _Kind(kind)
        self.location = _Loc(file_name, line, column)
        self._usr = usr
        self._children = list(children)
        self._tokens = list(tokens)
        self.result_type = _Type(result_type)
        self.type = _Type(type_spelling)
        self.semantic_parent = _Obj(spelling=semantic_parent)
        self._definition = is_definition
        self.access_specifier = access
        self.is_abstract_record = lambda: abstract
        self.enum_value = enum_value
        self.enum_type = _Type(enum_type)
        self.underlying_typedef_type = _Type(underlying)
        for name in ("is_static_method", "is_const_method", "is_virtual_method",
                     "is_pure_virtual_method", "is_explicit_method",
                     "is_deleted_method", "is_default_method"):
            setattr(self, name, lambda: False)

    def get_children(self):
        return iter(self._children)

    def get_usr(self):
        return self._usr

    def get_tokens(self):
        return iter(self._tokens)

    def is_definition(self):
        return self._definition


def _patch_parts(monkeypatch, parts):
    monkeypatch.setattr(decl, "_public_parts", lambda cursor, config: list(parts))


# ---------------------------------------------------------------------------
# 基础访问器
# ---------------------------------------------------------------------------
def test_kind():
    assert decl._kind(FakeCursor(kind="CLASS_DECL")) == "CLASS_DECL"


def test_public_parts_filters_inline(monkeypatch):
    monkeypatch.setattr(api_inventory, "_parent_parts",
                        lambda cursor: ["cxx14", "_V2", "vector"])
    config = {"inline_namespaces": ["_V2"]}
    assert decl._public_parts(FakeCursor(), config) == ["cxx14", "vector"]
    assert decl._public_parts(FakeCursor(), {}) == ["cxx14", "_V2", "vector"]


@pytest.mark.parametrize("value, expected", [
    (None, "public"),
    ("AccessSpecifier.PUBLIC", "public"),
    ("AccessSpecifier.PRIVATE", "private"),
    ("PROTECTED", "protected"),
    ("AccessSpecifier.INVALID", "public"),
])
def test_access(value, expected):
    cursor = FakeCursor()
    cursor.access_specifier = value
    assert decl._access(cursor) == expected


def test_is_member():
    assert decl._is_member("CXX_METHOD")
    assert decl._is_member("FIELD_DECL")
    assert not decl._is_member("FUNCTION_DECL")


# ---------------------------------------------------------------------------
# 模块映射
# ---------------------------------------------------------------------------
def test_reference_patterns():
    inventory = {"modules": {
        "algorithm": {"files": ["bits/stl_algo.h", "algorithm$"]},
        "detail": {"skip": True, "files": ["bits/detail.h"]},
        "empty": None,
        "nofiles": {},
    }}
    patterns = decl._reference_patterns(inventory)
    assert [module for _, module in patterns] == ["algorithm", "algorithm"]
    assert patterns[0][0].search("bits/stl_algo.h")


def test_target_patterns():
    inventory = {"modules": {
        "container": {"target": ["cxx14/container/container.hpp"]},
        "version": {"target": ["cxx14/version.hpp"]},
        "detail": {"skip": True, "target": ["cxx14/detail/x.hpp"]},
        "empty": None,
    }}
    patterns = decl._target_patterns(inventory)
    modules = sorted(module for _, module in patterns)
    assert modules == ["container", "version"]
    container_pat = [p for p, m in patterns if m == "container"][0]
    assert container_pat.pattern == "include/cxx14/container/"
    version_pat = [p for p, m in patterns if m == "version"][0]
    assert version_pat.pattern == "include/cxx14/version\\.hpp$"


def test_module_patterns_extra(monkeypatch):
    inventory = {"modules": {"algorithm": {"files": ["bits/stl_algo.h"]}}}
    reference = decl._module_patterns(inventory, "reference")
    assert [m for _, m in reference] == ["algorithm"]
    target = decl._module_patterns(inventory, "target")
    assert [m for _, m in target] == []
    extra = {"error": ["stdexcept$"]}
    with_extra = decl._module_patterns(inventory, "reference", extra)
    assert [m for _, m in with_extra] == ["algorithm", "error"]


def test_relative(tmp_path):
    repo = str(tmp_path)
    file_name = os.path.join(repo, "include", "cxx14", "x.hpp")
    assert decl._relative(repo, file_name) == "include/cxx14/x.hpp"
    assert decl._relative(repo, "/other/x.hpp") == "/other/x.hpp"


def test_target_modules():
    inventory = {"modules": {"algorithm": {"target": ["cxx14/algorithm/x.hpp"]},
                             "version": {"target": ["cxx14/version.hpp"]}}}
    assert decl._target_modules(
        inventory, "include/cxx14/algorithm/x.hpp") == ["algorithm"]
    assert decl._target_modules(
        inventory, "include/cxx14/version") == ["version"]
    assert decl._target_modules(
        inventory, "include/cxx14/version.hpp") == []
    assert decl._target_modules(inventory, "include/cxx14/unknown/x.hpp") == []
    assert decl._target_modules(inventory, "other/x.hpp") == []


def test_modules_for_file(tmp_path):
    repo = str(tmp_path)
    inventory = {"modules": {"algorithm": {"files": ["bits/stl_algo.h"],
                                           "target": ["cxx14/algorithm/a.hpp"]},
                             "atomic": {"files": ["atomic$"]}}}
    patterns = decl._module_patterns(inventory, "reference")
    ref_file = os.path.join(repo, "include", "cxx14", "bits", "stl_algo.h")
    assert decl._modules_for_file(repo, inventory, "reference", ref_file,
                                  patterns) == ["algorithm"]
    # target surface 合并 _target_modules
    target_patterns = decl._module_patterns(inventory, "target")
    target_file = os.path.join(repo, "include", "cxx14", "algorithm",
                               "algorithm.hpp")
    assert decl._modules_for_file(repo, inventory, "target", target_file,
                                  target_patterns) == ["algorithm"]
    # target surface：patterns 未命中，由 _target_modules 兜底
    top_file = os.path.join(repo, "include", "cxx14", "algorithm")
    assert decl._modules_for_file(repo, inventory, "target", top_file,
                                  []) == ["algorithm"]
    # 无匹配
    patterns = [(decl.re.compile("nomatch$"), "atomic")]
    assert decl._modules_for_file(repo, inventory, "reference",
                                  os.path.join(repo, "include/x.hpp"),
                                  patterns) == []


def test_include_headers():
    inventory = {"modules": {
        "algorithm": {"std": ["algorithm", "numeric"],
                      "target": ["cxx14/algorithm/algorithm.hpp"]},
        "atomic": {"std": ["atomic"]},
        "empty": None,
    }}
    assert decl._include_headers(inventory, ["algorithm", "atomic"],
                                 "reference") == ["algorithm", "numeric",
                                                  "atomic"]
    assert decl._include_headers(inventory, ["algorithm"], "target") == [
        "cxx14/algorithm/algorithm.hpp"]
    assert decl._include_headers(inventory, ["empty"], "reference") == []
    # 重复头去重
    dup_inventory = {"modules": {"a": {"std": ["x"]},
                                 "b": {"std": ["x", "y"]}}}
    assert decl._include_headers(dup_inventory, ["a", "b"],
                                 "reference") == ["x", "y"]


# ---------------------------------------------------------------------------
# 源码 / 参数 / 签名
# ---------------------------------------------------------------------------
def test_source_falls_back_to_tokens():
    assert decl._source(FakeCursor(tokens=[_tok("int"), _tok("f()")]),
                        {}) == "int f()"
    assert decl._source(FakeCursor(), {}) == ""


def test_params_variants():
    plain = FakeCursor(kind="PARM_DECL", spelling="x", type_spelling="int",
                       tokens=[_tok("int"), _tok("x")])
    default = FakeCursor(kind="PARM_DECL", spelling="v", type_spelling="int",
                         tokens=[_tok("int"), _tok("v"), _tok("="),
                                 _tok("1")])
    nameless = FakeCursor(kind="PARM_DECL", spelling="", type_spelling="int",
                          tokens=[_tok("int"), _tok("="), _tok("2")])
    fallback = FakeCursor(kind="PARM_DECL", spelling="y", type_spelling="long")
    not_param = FakeCursor(kind="TYPE_REF")
    owner = FakeCursor(children=[plain, default, nameless, fallback, not_param])
    params, defaults = decl._params(owner, {})
    assert params == ["int x", "int v", "int", "long y"]
    assert defaults == {"v": "1", "int": "2"}


@pytest.mark.parametrize("text, expected", [
    ("", None),
    (None, None),
    ("int x = 1", ("int x", "1")),
    ("int x =", ("int x", "")),
    ("int x == 1", None),
    ("int x = = 1", ("int x", "= 1")),
    ("a >= b", None),
    ("a<=b", None),
    ("a != b", None),
    ("a=b", ("a", "b")),
    ("f(int x = 1)", None),
    ("f(int x = 1) = 0", ("f(int x = 1)", "0")),
    ("a)=b", ("a)", "b")),
])
def test_split_assignment(text, expected):
    assert decl._split_assignment(text) == expected


def test_function_signature_constructor_destructor():
    owner = _Obj(spelling="Widget")
    ctor = FakeCursor(kind="CONSTRUCTOR", semantic_parent=owner)
    ctor.semantic_parent = owner
    assert decl._function_signature(ctor, "CONSTRUCTOR", ["int"]) == \
        "Widget(int)"
    dtor = FakeCursor(kind="DESTRUCTOR")
    dtor.semantic_parent = _Obj(spelling="Widget")
    assert decl._function_signature(dtor, "DESTRUCTOR", []) == "~Widget()"


def test_function_signature_canonical_and_fallback():
    canonical = FakeCursor(type_spelling="int (int)")
    assert decl._function_signature(canonical, "FUNCTION_DECL", ["int"]) == \
        "int (int)"
    fallback = FakeCursor(type_spelling="")
    fallback.result_type = _Raiser()
    assert decl._function_signature(fallback, "FUNCTION_DECL", ["int"]) == \
        "(int)"
    # cursor.type.spelling 抛异常 -> canonical 为空
    broken_type = FakeCursor()
    broken_type.type = _Raiser()
    assert decl._function_signature(broken_type, "FUNCTION_DECL", ["int"]) == \
        "void(int)"


def test_record_kind():
    assert decl._record_kind("CLASS_DECL") == "class"
    assert decl._record_kind("TYPE_ALIAS_DECL") == "type_alias"
    assert decl._record_kind("UNKNOWN_KIND") == "unknown_kind"


def test_qualifiers_all_true():
    cursor = FakeCursor()
    for name in ("is_static_method", "is_const_method", "is_virtual_method",
                 "is_pure_virtual_method", "is_explicit_method",
                 "is_deleted_method", "is_default_method"):
        setattr(cursor, name, lambda: True)
    declaration = ("constexpr noexcept inline override final volatile "
                   "void f()")
    flags = decl._qualifiers(cursor, "CXX_METHOD", declaration)
    assert flags == sorted(["static", "const", "virtual", "pure", "explicit",
                            "deleted", "default", "constexpr", "noexcept",
                            "inline", "override", "final", "volatile"])


def test_qualifiers_all_false():
    cursor = FakeCursor()
    assert decl._qualifiers(cursor, "CXX_METHOD", "void f()") == []


def test_qualifiers_raising_accessors():
    cursor = FakeCursor()
    for name in ("is_static_method", "is_const_method", "is_virtual_method",
                 "is_pure_virtual_method", "is_explicit_method",
                 "is_deleted_method", "is_default_method"):
        setattr(cursor, name, lambda: (_ for _ in ()).throw(RuntimeError()))
    assert decl._qualifiers(cursor, "CXX_METHOD", "") == []


def test_qualifiers_constructor_explicit():
    # 无 is_explicit_method 属性（抛异常）时按声明文本补 explicit
    cursor = FakeCursor(kind="CONSTRUCTOR")
    assert "explicit" in decl._qualifiers(cursor, "CONSTRUCTOR",
                                          "explicit Widget()")
    cursor2 = FakeCursor(kind="CONSTRUCTOR")
    cursor2.is_explicit_method = lambda: True
    assert decl._qualifiers(cursor2, "CONSTRUCTOR", "") == ["explicit"]
    # 非构造函数不补
    assert decl._qualifiers(FakeCursor(), "FUNCTION_DECL", "explicit f()") == []


# ---------------------------------------------------------------------------
# 基类 / 枚举 / 默认参数
# ---------------------------------------------------------------------------
def test_bases():
    virt = FakeCursor(kind="CXX_BASE_SPECIFIER", type_spelling="Base",
                      tokens=[_tok("virtual"), _tok("Base")],
                      access="AccessSpecifier.PROTECTED")
    plain = FakeCursor(kind="CXX_BASE_SPECIFIER", type_spelling="Plain")
    broken = FakeCursor(kind="CXX_BASE_SPECIFIER")
    broken.type = _Raiser()
    other = FakeCursor(kind="FIELD_DECL")
    cursor = FakeCursor(children=[virt, plain, broken, other])
    bases = decl._bases(cursor, {})
    assert bases[0] == {"name": "Base", "access": "protected",
                        "virtual": True}
    assert bases[1] == {"name": "Plain", "access": "public",
                        "virtual": False}
    assert bases[2]["name"] == ""


def test_enum_values():
    first = FakeCursor(kind="ENUM_CONSTANT_DECL", spelling="A", enum_value=1)
    second = FakeCursor(kind="ENUM_CONSTANT_DECL", spelling="B",
                        enum_value=None)
    other = FakeCursor(kind="FIELD_DECL")
    cursor = FakeCursor(kind="ENUM_DECL", children=[first, second, other])
    assert decl._enum_values(cursor) == ["A=1", "B="]


def test_defaults_text():
    assert decl._defaults_text({"b": "2", "a": "1"}) == "a=1; b=2"
    assert decl._defaults_text({}) == ""


# ---------------------------------------------------------------------------
# 行构造 / 填充
# ---------------------------------------------------------------------------
def _config(repo, **extra):
    config = {"_repo": repo, "filters": {"skip_segment_prefixes": ["_"],
                                         "skip_segments": ["detail"]},
               "inline_namespaces": []}
    config.update(extra)
    return config


def test_row_base_qualname_empty(monkeypatch):
    _patch_parts(monkeypatch, [])
    cursor = FakeCursor(spelling="")
    assert decl._row_base(cursor, "FUNCTION_DECL", "target", {}, [], {}) is None


def test_row_base_unmapped(monkeypatch, tmp_path):
    _patch_parts(monkeypatch, ["cxx14"])
    repo = str(tmp_path)
    cursor = FakeCursor(spelling="f", usr="usr:f",
                        file_name=os.path.join(repo, "include", "other.hpp"))
    inventory = {"modules": {}}
    row = decl._row_base(cursor, "FUNCTION_DECL", "target", inventory, [],
                         _config(repo))
    assert row["module"] == "unmapped"
    assert row["modules"] == ["unmapped"]
    assert row["usr"] == "usr:f"
    assert row["source_file"] == "include/other.hpp"
    assert row["overload_group"] == "cxx14::f|function"


def test_row_base_member_access(monkeypatch, tmp_path):
    _patch_parts(monkeypatch, ["cxx14", "Widget"])
    repo = str(tmp_path)
    cursor = FakeCursor(spelling="m", kind="CXX_METHOD",
                        file_name=os.path.join(repo, "include", "cxx14",
                                               "algorithm", "algorithm.hpp"),
                        access="AccessSpecifier.PRIVATE")
    inventory = {"modules": {"algorithm": {
        "target": ["cxx14/algorithm/algorithm.hpp"]}}}
    patterns = decl._module_patterns(inventory, "target")
    row = decl._row_base(cursor, "CXX_METHOD", "target", inventory, patterns,
                         _config(repo))
    assert row["access"] == "private"
    assert row["module"] == "algorithm"
    assert row["include_headers"] == ["cxx14/algorithm/algorithm.hpp"]
    assert row["kind"] == "member_function"


def test_row_base_usr_fallback(monkeypatch, tmp_path):
    _patch_parts(monkeypatch, [])
    repo = str(tmp_path)

    class NoUsr(FakeCursor):
        @property
        def get_usr(self):
            raise AttributeError("no usr")

    cursor = NoUsr(spelling="f",
                   file_name=os.path.join(repo, "include/cxx14/a.hpp"))
    row = decl._row_base(cursor, "FUNCTION_DECL", "target", {"modules": {}},
                         [], _config(repo))
    assert row["usr"] == ""


def test_fill_function(monkeypatch):
    cursor = FakeCursor(
        spelling="f", kind="FUNCTION_TEMPLATE",
        result_type="int",
        tokens=[_tok("template"), _tok("<"), _tok("typename"), _tok("T"),
                _tok(">"), _tok("enable_if"), _tok("<"), _tok("cond"),
                _tok(">"), _tok("void"), _tok("f"), _tok("("), _tok("T"),
                _tok(")")],
        children=[FakeCursor(kind="PARM_DECL", spelling="v",
                             type_spelling="T", tokens=[_tok("T"),
                                                        _tok("v")])])
    row = {"declaration": ""}
    decl._fill_function(row, cursor, "FUNCTION_TEMPLATE", {})
    assert row["params"] == ["T v"]
    assert row["return_type"] == "int"
    assert row["signature"] == "void (int)"
    # 声明来自 row 的 declaration，而不是 token
    row2 = {"declaration": "template <typename T> void f(T)"}
    decl._fill_function(row2, FakeCursor(spelling="f"), "FUNCTION_DECL", {})
    assert row2["template_params"] == "typename T"
    assert row2["virtual"] is False


def test_fill_function_flags(monkeypatch):
    cursor = FakeCursor(spelling="f")
    cursor.is_virtual_method = lambda: True
    cursor.is_pure_virtual_method = lambda: True
    cursor.is_const_method = lambda: True
    row = {"declaration": "virtual void f() const"}
    decl._fill_function(row, cursor, "CXX_METHOD", {})
    assert row["virtual"] is True
    assert row["pure"] is True
    assert row["override"] is False
    assert "const" in row["qualifiers"]


def test_fill_class():
    primary = {"declaration": "template <typename T> struct S"}
    decl._fill_class(primary, FakeCursor(abstract=True), "CLASS_TEMPLATE", {})
    assert primary["abstract"] is True
    assert primary["template_kind"] == "primary"
    assert primary["template_params"] == "typename T"

    partial = {"declaration": ""}
    decl._fill_class(partial, FakeCursor(), "CLASS_TEMPLATE_PARTIAL_SPECIALIZATION",
                     {})
    assert partial["template_kind"] == "partial"

    plain = common.base_row("target", "m")
    plain["declaration"] = ""
    decl._fill_class(plain, FakeCursor(), "STRUCT_DECL", {})
    assert plain["template_kind"] == ""
    assert plain["bases"] == []


def test_fill_enum():
    row = {"declaration": ""}
    cursor = FakeCursor(kind="ENUM_DECL", enum_type="unsigned",
                        children=[FakeCursor(kind="ENUM_CONSTANT_DECL",
                                             spelling="A", enum_value=0)])
    decl._fill_enum(row, cursor)
    assert row["enum_values"] == ["A=0"]
    assert row["underlying_type"] == "unsigned"
    # enum_type 抛异常
    broken = FakeCursor(kind="ENUM_DECL")
    broken.enum_type = _Raiser()
    row2 = {}
    decl._fill_enum(row2, broken)
    assert "underlying_type" not in row2


def test_fill_alias():
    row = {"declaration": "template <typename T> using X = T"}
    decl._fill_alias(row, FakeCursor(underlying="int"))
    assert row["underlying_type"] == "int"
    assert row["template_params"] == "typename T"
    broken = FakeCursor()
    broken.underlying_typedef_type = _Raiser()
    row2 = {}
    decl._fill_alias(row2, broken)
    assert "underlying_type" not in row2


# ---------------------------------------------------------------------------
# 公开性 / 根命名空间
# ---------------------------------------------------------------------------
def test_record_identity_detail_target(monkeypatch):
    _patch_parts(monkeypatch, ["cxx14"])
    cursor = FakeCursor(spelling="f",
                        file_name="/repo/include/cxx14/detail/impl.hpp")
    assert decl._record_identity(cursor, "target", {}) is None


def test_record_identity_allow_name(monkeypatch):
    _patch_parts(monkeypatch, ["std", "placeholders"])
    config = {"allow_qualified_names": ["std::placeholders::_*"]}
    cursor = FakeCursor(spelling="_1", file_name="/repo/std/placeholders.hpp")
    assert decl._record_identity(cursor, "reference", config) == [
        "std", "placeholders"]


def test_record_identity_skip_symbol(monkeypatch):
    _patch_parts(monkeypatch, ["cxx14"])
    cursor = FakeCursor(spelling="_hidden", file_name="/repo/include/x.hpp")
    assert decl._record_identity(cursor, "target", {}) is None


def test_record_identity_skip_parts(monkeypatch):
    _patch_parts(monkeypatch, ["cxx14", "detail"])
    cursor = FakeCursor(spelling="f", file_name="/repo/include/x.hpp")
    assert decl._record_identity(cursor, "target", {}) is None


def test_record_identity_ok(monkeypatch):
    _patch_parts(monkeypatch, ["cxx14"])
    cursor = FakeCursor(spelling="f", file_name="/repo/include/x.hpp")
    assert decl._record_identity(cursor, "target", {}) == ["cxx14"]


def test_record_identity_ok_allow_name_short_circuit(monkeypatch):
    _patch_parts(monkeypatch, [])
    config = {"allow_qualified_names": ["*"]}
    assert decl._record_identity(FakeCursor(spelling=""), "reference",
                                 config) == []


def test_record_row_none(monkeypatch):
    _patch_parts(monkeypatch, ["cxx14"])
    monkeypatch.setattr(decl, "_record_identity", lambda *a: ["cxx14"])
    monkeypatch.setattr(decl, "_row_base", lambda *a: None)
    assert decl._record(FakeCursor(), "FUNCTION_DECL", "target", {}, [], {},
                        {}) is None


def test_record_identity_none(monkeypatch):
    monkeypatch.setattr(decl, "_record_identity", lambda *a: None)
    assert decl._record(FakeCursor(), "FUNCTION_DECL", "target", {}, [], {},
                        {}) is None


def _record_for(kind, tmp_path, **kwargs):
    repo = str(tmp_path)
    config = _config(repo)
    parts = kwargs.pop("parts", ["cxx14"])
    cursor = FakeCursor(kind=kind, file_name=os.path.join(
        repo, "include", "cxx14", "algorithm", "algorithm.hpp"), **kwargs)
    inventory = {"modules": {"algorithm": {
        "target": ["cxx14/algorithm/algorithm.hpp"]}}}
    patterns = decl._module_patterns(inventory, "target")
    original = decl._public_parts
    decl._public_parts = lambda c, cfg: list(parts)
    try:
        row = decl._record(cursor, kind, "target", inventory, patterns, {},
                           config)
    finally:
        decl._public_parts = original
    return row


@pytest.mark.parametrize("kind", [
    "FUNCTION_DECL", "FUNCTION_TEMPLATE", "CXX_METHOD", "CONSTRUCTOR",
    "DESTRUCTOR", "CONVERSION_FUNCTION", "CLASS_DECL", "CLASS_TEMPLATE",
    "CLASS_TEMPLATE_PARTIAL_SPECIALIZATION", "STRUCT_DECL", "UNION_DECL",
    "ENUM_DECL", "TYPEDEF_DECL", "TYPE_ALIAS_DECL",
    "TYPE_ALIAS_TEMPLATE_DECL", "VAR_DECL", "FIELD_DECL", "NAMESPACE",
])
def test_record_kinds(kind, tmp_path):
    row = _record_for(kind, tmp_path, spelling="f")
    assert row is not None
    assert row["kind"] == decl._record_kind(kind)


def test_record_var_decl_return_type(tmp_path):
    row = _record_for("VAR_DECL", tmp_path, spelling="v",
                      type_spelling="int")
    assert row["return_type"] == "int"


def test_should_consider_branches(monkeypatch):
    _patch_parts(monkeypatch, ["cxx14"])
    cursor = FakeCursor(spelling="f", file_name="/repo/include/x.hpp")
    assert not decl._should_consider(cursor, "UNKNOWN", "target", {})
    assert not decl._should_consider(FakeCursor(spelling=""), "FUNCTION_DECL",
                                      "target", {})
    no_file = FakeCursor(spelling="f")
    no_file.location = _Loc(None)
    assert not decl._should_consider(no_file, "FUNCTION_DECL", "target", {})
    # allow_name 命中
    config = {"allow_qualified_names": ["cxx14::*"]}
    assert decl._should_consider(cursor, "FUNCTION_DECL", "target", config)
    # skip_symbol
    assert not decl._should_consider(FakeCursor(spelling="_x",
                                                file_name="/repo/x.hpp"),
                                      "FUNCTION_DECL", "target", {})
    # parts 为空 -> 通过
    _patch_parts(monkeypatch, [])
    assert decl._should_consider(cursor, "FUNCTION_DECL", "target", {})
    # parts 含 detail -> 拒绝
    _patch_parts(monkeypatch, ["cxx14", "detail"])
    assert not decl._should_consider(cursor, "FUNCTION_DECL", "target", {})
    # parts 正常
    _patch_parts(monkeypatch, ["cxx14", "algorithm"])
    assert decl._should_consider(cursor, "FUNCTION_DECL", "target", {})


def test_root_file_ok(monkeypatch):
    _patch_parts(monkeypatch, ["cxx14"])
    cursor = FakeCursor(spelling="f", file_name="/repo/include/x.hpp")
    assert decl._root_file_ok(cursor, "target", {})
    _patch_parts(monkeypatch, ["std"])
    assert not decl._root_file_ok(cursor, "target", {})
    # target 且无 parts -> False
    _patch_parts(monkeypatch, [])
    assert not decl._root_file_ok(cursor, "target", {})
    # reference 且无 parts，global 模式命中/不命中
    assert decl._root_file_ok(FakeCursor(file_name="/usr/include/stdint.h"),
                              "reference",
                              {"global_file_patterns": ["/stdint.h$"]})
    assert not decl._root_file_ok(FakeCursor(file_name="/usr/include/other.h"),
                                  "reference",
                                  {"global_file_patterns": ["/stdint.h$"]})
    # 自定义 root
    _patch_parts(monkeypatch, ["special"])
    assert decl._root_file_ok(cursor, "target", {"root": "special"})


def test_cursor_row_branches(monkeypatch):
    _patch_parts(monkeypatch, ["cxx14"])
    assert decl._cursor_row(FakeCursor(kind="UNKNOWN"), "target", {}, [],
                            {}, {}) is None
    assert decl._cursor_row(FakeCursor(spelling=""), "target", {}, [], {},
                            {}) is None
    no_file = FakeCursor(spelling="f")
    no_file.location = _Loc(None)
    assert decl._cursor_row(no_file, "target", {}, [], {}, {}) is None
    # root 不对
    monkeypatch.setattr(decl, "_root_file_ok", lambda *a: False)
    assert decl._cursor_row(FakeCursor(spelling="f"), "target", {}, [], {},
                            {}) is None
    # should_consider 为 False
    monkeypatch.setattr(decl, "_root_file_ok", lambda *a: True)
    monkeypatch.setattr(decl, "_should_consider", lambda *a: False)
    assert decl._cursor_row(FakeCursor(spelling="f"), "target", {}, [], {},
                            {}) is None
    # 成员非 public
    monkeypatch.setattr(decl, "_should_consider", lambda *a: True)
    monkeypatch.setattr(api_inventory, "_is_public", lambda c: False)
    assert decl._cursor_row(FakeCursor(spelling="m", kind="CXX_METHOD"),
                            "target", {}, [], {}, {}) is None
    # 非成员 -> _record
    monkeypatch.setattr(decl, "_record", lambda *a: {"ok": True})
    assert decl._cursor_row(FakeCursor(spelling="f"), "target", {}, [], {},
                            {}) == {"ok": True}
    # 成员 public -> _record
    monkeypatch.setattr(api_inventory, "_is_public", lambda c: True)
    assert decl._cursor_row(FakeCursor(spelling="m", kind="CXX_METHOD"),
                            "target", {}, [], {}, {}) == {"ok": True}
    # 异常分支
    monkeypatch.setattr(decl, "_root_file_ok",
                        lambda *a: (_ for _ in ()).throw(RuntimeError()))
    assert decl._cursor_row(FakeCursor(spelling="f"), "target", {}, [], {},
                            {}) is None


def test_cursor_row_record_returns_none(monkeypatch):
    _patch_parts(monkeypatch, ["cxx14"])
    monkeypatch.setattr(decl, "_root_file_ok", lambda *a: True)
    monkeypatch.setattr(decl, "_should_consider", lambda *a: True)
    monkeypatch.setattr(decl, "_record", lambda *a: None)
    assert decl._cursor_row(FakeCursor(spelling="f"), "target", {}, [], {},
                            {}) is None


# ---------------------------------------------------------------------------
# 重声明合并 / 重载编号
# ---------------------------------------------------------------------------
def _row(**kwargs):
    row = common.base_row("target", "algorithm")
    row.update(kwargs)
    return row


def test_merge_row_insert_and_merge():
    rows = {}
    cursor = FakeCursor(is_definition=False)
    first = _row(name="f", usr="usr:f", source_file="a.hpp", line=1,
                 modules=["algorithm"], include_headers=["a.hpp"],
                 redeclarations=0)
    decl._merge_row(rows, first, cursor)
    assert list(rows) == ["usr:f"]
    # 重复：合并 modules/include_headers 并增加 redeclarations
    second = _row(name="f", usr="usr:f", source_file="b.hpp", line=2,
                  modules=["atomic", "algorithm"],
                  include_headers=["a.hpp", "b.hpp"], redeclarations=3)
    decl._merge_row(rows, second, cursor)
    merged = rows["usr:f"]
    assert merged["redeclarations"] == 1
    assert merged["modules"] == ["algorithm", "atomic"]
    assert merged["include_headers"] == ["a.hpp", "b.hpp"]
    # 定义覆盖
    definition = _row(name="f", usr="usr:f", source_file="c.hpp", line=3,
                      modules=["container"], include_headers=["c.hpp"],
                      redeclarations=0, signature="void f()")
    decl._merge_row(rows, definition, FakeCursor(is_definition=True))
    assert rows["usr:f"]["source_file"] == "c.hpp"
    assert rows["usr:f"]["signature"] == "void f()"
    assert rows["usr:f"]["redeclarations"] == 2


def test_merge_row_usr_fallback():
    rows = {}
    row = _row(name="f", usr="", source_file="a.hpp", line=7)
    decl._merge_row(rows, row, FakeCursor())
    assert "a.hpp:7:f" in rows


def test_merge_row_missing_keys():
    rows = {"usr:f": {"modules": [], "include_headers": []}}
    row = _row(name="f", usr="usr:f")
    row.pop("modules")
    row.pop("include_headers")
    decl._merge_row(rows, row, FakeCursor(is_definition=False))
    assert rows["usr:f"]["redeclarations"] == 1


def test_assign_overloads():
    rows = [_row(name="f", overload_group="g"), _row(name="f",
                                                     overload_group="g"),
            _row(name="h", overload_group="h")]
    decl._assign_overloads(rows)
    assert [row["overload_ordinal"] for row in rows] == [1, 2, 1]
    assert rows[0]["group_size"] == 2
    assert rows[2]["group_size"] == 1


# ---------------------------------------------------------------------------
# extract / build_hub
# ---------------------------------------------------------------------------
class _FakeTU(object):
    def __init__(self, cursors):
        self.cursor = _Obj(walk_preorder=lambda: iter(cursors))


def test_extract(monkeypatch, tmp_path):
    repo = str(tmp_path)
    inventory = {"modules": {"algorithm": {"files": ["algorithm$"]}},
                 "filters": {"skip_segments": ["detail"]}}
    hub = {"surface": "reference", "inventory": inventory,
           "surface_config": {"root": "std"}, "includes": ["algorithm"],
           "std": "c++14", "stdlib": "gcc64"}
    fake_rows = iter([_row(name="f", usr="usr:f", source_file="a.hpp",
                           line=1), None])
    calls = []

    def fake_cursor_row(cursor, surface, inv, patterns, cache, config):
        calls.append((surface, inv, patterns, config))
        return next(fake_rows)

    monkeypatch.setattr(decl, "_cursor_row", fake_cursor_row)
    monkeypatch.setattr(api_inventory, "_parse",
                        lambda *args: _FakeTU([object(), object()]))
    rows = decl.extract(repo, hub)
    assert len(rows) == 1
    assert rows[0]["usr"] == "usr:f"
    assert calls[0][0] == "reference"
    assert calls[0][3]["_repo"] == repo
    assert calls[0][3]["filters"] == {"skip_segments": ["detail"]}


def test_extract_empty_hub(monkeypatch, tmp_path):
    repo = str(tmp_path)
    hub = {"surface": "target", "inventory": {"modules": {}},
           "surface_config": None, "includes": ["cxx14/cxx14.hpp"],
           "std": "c++98", "stdlib": None}
    monkeypatch.setattr(decl, "_cursor_row", lambda *a: None)
    monkeypatch.setattr(api_inventory, "_parse",
                        lambda *args: _FakeTU([]))
    assert decl.extract(repo, hub) == []


def test_build_hub_reference():
    inventory = {"modules": {
        "algorithm": {"std": ["algorithm", "numeric"]},
        "empty": None,
        "nostd": {"std": []},
    }}
    hub = decl.build_hub("/repo", "reference", inventory=inventory,
                         config={})
    assert hub["surface"] == "reference"
    assert hub["includes"] == ["algorithm", "numeric"]
    assert hub["std"] == "c++14"
    assert hub["stdlib"] == "gcc64"
    assert hub["config"] == {}
    assert hub["surface_config"] == {}


def test_build_hub_target_with_loaders(monkeypatch, tmp_path):
    repo = str(tmp_path)
    monkeypatch.setattr(common, "load_inventory",
                        lambda r: {"modules": {"container": {
                            "target": ["cxx14/container/container.hpp"]}}})
    monkeypatch.setattr(common, "load_surface_config",
                        lambda r: {"target": {"root": "cxx14"},
                                   "filters": {"skip_segments": ["detail"]}})
    hub = decl.build_hub(repo, "target")
    assert hub["includes"] == ["cxx14/cxx14.hpp"]
    assert hub["std"] == "c++98"
    assert hub["stdlib"] is None
    assert hub["surface_config"] == {"root": "cxx14"}
    assert hub["config"] == {"skip_segments": ["detail"]}
