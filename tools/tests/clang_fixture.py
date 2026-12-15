# -*- coding: utf-8 -*-
"""共享的 synthetic libclang 对象。

两处复用同一份源码，避免单测与 CLI 集成测试各抄一套 fake cursor：

* 单元测试直接 ``import clang_fixture`` 取 ``Kind``/``Cursor``/``loc`` 等；
* ``integration/test_api_inventory_cli.py`` 把本文件内容写进临时仓库的
  ``clang/cindex.py``，让子进程里的 ``api_inventory`` 使用同一实现。

因此本文件必须自包含（只依赖标准库），且对 ``clang.cindex`` 暴露
``CursorKind``/``AccessSpecifier``/``TranslationUnit``/``Config``/``Index``。
"""

import types


class Kind(object):
    """模拟 clang.cindex CursorKind 枚举项（需要 name 属性）。"""

    def __init__(self, name):
        self.name = name

    def __repr__(self):
        return "_Kind(%r)" % self.name


class SourceFile(object):
    """模拟 clang source file（仅 name）。"""

    def __init__(self, name):
        self.name = name


class Location(object):
    """模拟 clang source location（file/line/column）。"""

    def __init__(self, file_name, line=0, column=0):
        self.file = SourceFile(file_name) if file_name is not None else None
        self.line = line
        self.column = column


class TypeRef(object):
    """模拟 clang type（仅 spelling）。"""

    def __init__(self, spelling):
        self.spelling = spelling


def loc(path, line=1):
    """构造 SimpleNamespace 形状的 location（file 为 None 表示无文件）。"""
    return types.SimpleNamespace(
        file=types.SimpleNamespace(name=path) if path is not None else None,
        line=line)


class CursorBase(object):
    """fake cursor 共用 children 访问器。"""

    def get_children(self):
        return iter(self._children)


class Cursor(CursorBase):
    """synthetic libclang cursor，仅实现清单/公开面抽取所需接口。"""

    def __init__(self, kind, spelling="", location=None, children=(), args=(),
                 result="", access_specifier=None, type_spelling=""):
        self.kind = kind
        self.spelling = spelling
        self.location = location if location is not None else loc(None)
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

    def get_arguments(self):
        return iter(self._args)

    def walk_preorder(self):
        yield self
        for child in self._children:
            for node in child.walk_preorder():
                yield node


class WalkPreorderTU(object):
    """只有 cursor.walk_preorder() 的 translation unit 假对象。"""

    def __init__(self, cursors):
        self.cursor = types.SimpleNamespace(
            walk_preorder=lambda: iter(cursors))


class CursorKind(object):
    NAMESPACE = Kind("NAMESPACE")
    CLASS_DECL = Kind("CLASS_DECL")
    CLASS_TEMPLATE = Kind("CLASS_TEMPLATE")
    STRUCT_DECL = Kind("STRUCT_DECL")
    UNION_DECL = Kind("UNION_DECL")
    ENUM_DECL = Kind("ENUM_DECL")
    FUNCTION_DECL = Kind("FUNCTION_DECL")
    TRANSLATION_UNIT = Kind("TRANSLATION_UNIT")
    CLASS_TEMPLATE_PARTIAL_SPECIALIZATION = Kind(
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
    root = Cursor(CursorKind.TRANSLATION_UNIT, location=loc(None))
    std = root.add(Cursor(CursorKind.NAMESPACE, "std", location=loc(None)))
    std.add(Cursor(CursorKind.FUNCTION_DECL, "foo",
                   location=loc("/usr/include/c++/6/vector", 3),
                   args=(), result="int"))
    cxx14 = root.add(Cursor(CursorKind.NAMESPACE, "cxx14",
                            location=loc(None)))
    cxx14.add(Cursor(CursorKind.FUNCTION_DECL, "foo",
                     location=loc("include/cxx14/demo.hpp", 5),
                     args=(), result="int"))
    cxx14.add(Cursor(CursorKind.FUNCTION_DECL, "bar",
                     location=loc("include/cxx14/demo.hpp", 6),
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
