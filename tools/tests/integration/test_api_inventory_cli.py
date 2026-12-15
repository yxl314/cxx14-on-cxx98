# -*- coding: utf-8 -*-
"""端到端 CLI 测试：`tools/api_inventory.py`。

通过临时目录中的假 `clang.cindex` 包 + 假 `CXX` 驱动隔离真实 libclang 与预处理。
"""

from __future__ import print_function

import json
import os
import stat

import pytest


_FAKE_CINDEX = '''
import types


class _Kind(object):
    def __init__(self, name):
        self.name = name


def _loc(path, line=1):
    return types.SimpleNamespace(
        file=types.SimpleNamespace(name=path) if path else None,
        line=line)


class _Cursor(object):
    def __init__(self, kind, spelling="", location=None, children=(), args=(),
                 result="", access_specifier=None, type_spelling=""):
        self.kind = kind
        self.spelling = spelling
        self.location = location if location is not None else _loc(None)
        self.access_specifier = access_specifier
        self.semantic_parent = None
        self._children = []
        self._args = [
            types.SimpleNamespace(type=types.SimpleNamespace(spelling=value))
            for value in args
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


class CursorKind(object):
    NAMESPACE = _Kind("NAMESPACE")
    CLASS_DECL = _Kind("CLASS_DECL")
    CLASS_TEMPLATE = _Kind("CLASS_TEMPLATE")
    STRUCT_DECL = _Kind("STRUCT_DECL")
    UNION_DECL = _Kind("UNION_DECL")
    ENUM_DECL = _Kind("ENUM_DECL")
    FUNCTION_DECL = _Kind("FUNCTION_DECL")
    TRANSLATION_UNIT = _Kind("TRANSLATION_UNIT")
    CLASS_TEMPLATE_PARTIAL_SPECIALIZATION = _Kind(
        "CLASS_TEMPLATE_PARTIAL_SPECIALIZATION")


class AccessSpecifier(object):
    PUBLIC = "PUBLIC"
    INVALID = "INVALID"
    PROTECTED = "PROTECTED"
    PRIVATE = "PRIVATE"


class TranslationUnit(object):
    PARSE_SKIP_FUNCTION_BODIES = object()


class Config(object):
    @staticmethod
    def set_library_file(path):
        pass


def _build_root():
    root = _Cursor(CursorKind.TRANSLATION_UNIT, location=_loc(None))
    std = root.add(_Cursor(CursorKind.NAMESPACE, "std",
                           location=_loc(None)))
    std.add(_Cursor(CursorKind.FUNCTION_DECL, "foo",
                    location=_loc("/usr/include/c++/6/vector", 3),
                    args=(), result="int"))
    cxx14 = root.add(_Cursor(CursorKind.NAMESPACE, "cxx14",
                             location=_loc(None)))
    cxx14.add(_Cursor(CursorKind.FUNCTION_DECL, "foo",
                      location=_loc("include/cxx14/demo.hpp", 5),
                      args=(), result="int"))
    cxx14.add(_Cursor(CursorKind.FUNCTION_DECL, "bar",
                      location=_loc("include/cxx14/demo.hpp", 6),
                      args=(), result="void"))
    return root


class _FakeTU(object):
    def __init__(self, cursor):
        self.cursor = cursor
        self.diagnostics = []


class _Index(object):
    def __init__(self):
        self.tu = _FakeTU(_build_root())

    @classmethod
    def create(cls):
        return cls()

    def parse(self, path, args=None, unsaved_files=None, options=None):
        return self.tu


class Index(object):
    @staticmethod
    def create():
        return _Index()
'''


def _write_json(path, payload):
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text(json.dumps(payload, ensure_ascii=False), encoding="utf-8")


def _write_fake_clang(tmp_path):
    fake_site = tmp_path / "fake-site"
    package = fake_site / "clang"
    package.mkdir(parents=True)
    (package / "__init__.py").write_text(
        "# fake clang package for integration tests\n", encoding="utf-8")
    (package / "cindex.py").write_text(_FAKE_CINDEX, encoding="utf-8")
    return str(fake_site)


def _write_fake_driver(tmp_path):
    driver = tmp_path / "fake-clang++"
    driver.write_text(
        "#!/bin/sh\n"
        "echo '#include <...> search starts here:' >&2\n"
        "echo ' /usr/include' >&2\n"
        "echo 'End of search list.' >&2\n"
        "exit 0\n",
        encoding="utf-8")
    driver.chmod(driver.stat().st_mode | stat.S_IXUSR | stat.S_IXGRP
                 | stat.S_IXOTH)
    return str(driver)


def _script(tools_dir):
    return os.path.join(tools_dir, "api_inventory.py")


def test_api_inventory_cli_list_modules(tmp_path, run_cli, tools_dir):
    config_path = tmp_path / "config.json"
    _write_json(config_path, {"modules": {
        "standard": {"std": ["vector"]},
        "extension": None,
    }})
    result = run_cli([
        _script(tools_dir), "--config", str(config_path), "--list-modules",
    ], cwd=str(tmp_path))
    assert result.returncode == 0, result.stderr
    assert "extension" in result.stdout
    assert "standard" in result.stdout
    assert "extension    extension" in result.stdout
    assert "standard     standard" in result.stdout


def test_api_inventory_cli_extracts_with_fake_libclang(tmp_path, run_cli,
                                                       tools_dir):
    repo = tmp_path / "repo"
    (repo / "include").mkdir(parents=True)
    fake_site = _write_fake_clang(tmp_path)
    driver = _write_fake_driver(tmp_path)
    config_path = tmp_path / "config.json"
    _write_json(config_path, {
        "reference": {
            "std": "c++14",
            "namespace": "std",
            "stdlib": "gcc64",
            "inline_namespaces": [],
        },
        "target": {"std": "c++98", "namespace": "cxx14"},
        "filters": {
            "skip_segment_prefixes": ["_", "__"],
            "skip_segments": ["detail"],
        },
        "reference_exclude": [],
        "modules": {
            "demo": {
                "std": ["vector"],
                "target": ["cxx14/demo.hpp"],
                "files": ["vector$"],
            },
        },
    })
    env = {"PYTHONPATH": fake_site, "CXX": driver}
    result = run_cli([
        _script(tools_dir), "--repo", str(repo), "--config",
        str(config_path), "--out-dir", "data/api", "--module", "demo",
    ], cwd=str(repo), env=env)
    assert result.returncode == 0, result.stderr
    assert "demo" in result.stdout
    assert "reference" in result.stdout
    assert "target" in result.stdout

    reference = json.loads(
        (repo / "data" / "api" / "demo-reference.json").read_text(
            encoding="utf-8"))
    assert reference == {
        "module": "demo",
        "surface": "reference",
        "count": 1,
        "symbols": [{
            "qualname": "std::foo",
            "kind": "function",
            "signature": "int()",
            "file": "/usr/include/c++/6/vector",
            "line": 3,
            "inherited": False,
        }],
    }

    target = json.loads(
        (repo / "data" / "api" / "demo-target.json").read_text(
            encoding="utf-8"))
    assert target["module"] == "demo"
    assert target["surface"] == "target"
    assert target["count"] == 2
    assert target["symbols"] == [
        {
            "qualname": "cxx14::bar",
            "kind": "function",
            "signature": "void()",
            "file": "include/cxx14/demo.hpp",
            "line": 6,
            "inherited": False,
        },
        {
            "qualname": "cxx14::foo",
            "kind": "function",
            "signature": "int()",
            "file": "include/cxx14/demo.hpp",
            "line": 5,
            "inherited": False,
        },
    ]

    umbrella = run_cli([
        _script(tools_dir), "--repo", str(repo), "--config",
        str(config_path), "--out-dir", "data/api", "--umbrella",
    ], cwd=str(repo), env=env)
    assert umbrella.returncode == 0, umbrella.stderr
    payload = json.loads(
        (repo / "data" / "api" / "umbrella-target.json").read_text(
            encoding="utf-8"))
    assert payload["module"] == "__umbrella__"
    assert payload["surface"] == "target"
    assert [symbol["qualname"] for symbol in payload["symbols"]] == [
        "cxx14::bar", "cxx14::foo"]
