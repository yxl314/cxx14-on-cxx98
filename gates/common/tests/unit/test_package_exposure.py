"""内部包「最小暴露」边界门禁。

对外契约只有 ``gates/*.py`` 入口脚本的 CLI；``gates/common/gate`` 是内部
实现包，通过 ``PUBLIC_EXPORTS`` 固定其公开导出面。本模块验证：

    1. ``__all__`` 必须是字面量，且与 ``PUBLIC_EXPORTS`` 精确一致；
    2. ``__all__`` 不得包含私有名或实现模块名；
    3. 包初始化不得 import，顶层只允许 docstring 与元数据赋值。

这里用 AST 静态检查包初始化而非运行时命名空间检查：其它测试会导入
``gate.layout`` 等子模块，Python 会将其绑定为父包属性，运行时检查会被
测试执行顺序污染。

新增或删除公开导出时，同步修改 ``__all__`` 与本文件登记表。
"""

import ast
import importlib
import os

import pytest

PUBLIC_EXPORTS = {
    "gate": ("__version__",),
}

PACKAGE_NAMES = tuple(sorted(PUBLIC_EXPORTS))
PACKAGE_DIRS = {
    "gate": os.path.join("common", "gate"),
}

ALLOWED_METADATA = frozenset(("__all__", "__version__"))


def _init_tree(tools_dir, package):
    """解析 ``<gates>/<package>/__init__.py`` 的 AST（不导入模块）。"""
    path = os.path.join(tools_dir, PACKAGE_DIRS.get(package, package),
                        "__init__.py")
    with open(path, "r", encoding="utf-8") as handle:
        return ast.parse(handle.read(), filename=path)


def _all_node(tree):
    """返回 ``__all__`` 赋值右侧的 AST 节点；未声明时返回 None。"""
    for node in tree.body:
        if not isinstance(node, ast.Assign):
            continue
        for target in node.targets:
            if isinstance(target, ast.Name) and target.id == "__all__":
                return node.value
    return None


def _declared_exports(tree):
    """取出 ``__all__`` 字面量内容；未声明/非字面量时断言失败。"""
    node = _all_node(tree)
    assert node is not None, "__init__.py 必须声明 __all__"
    return ast.literal_eval(node)


def _implementation_modules(tools_dir, package):
    """包目录下的实现模块名（子模块 + 子包，不含包初始化自身）。"""
    package_dir = os.path.join(tools_dir, PACKAGE_DIRS.get(package, package))
    names = set()
    for entry in os.listdir(package_dir):
        full = os.path.join(package_dir, entry)
        if entry.endswith(".py") and entry != "__init__.py":
            names.add(entry[:-3])
        elif entry != "__pycache__" and os.path.isfile(
                os.path.join(full, "__init__.py")):
            names.add(entry)
    return names


def _is_private(name):
    """单下划线私有名；``__version__`` 这类 dunder 元数据不算私有。"""
    return name.startswith("_") and not (
        name.startswith("__") and name.endswith("__"))


def _is_docstring(stmt):
    return (isinstance(stmt, ast.Expr)
            and isinstance(stmt.value, ast.Constant)
            and isinstance(stmt.value.value, str))


@pytest.mark.parametrize("package", PACKAGE_NAMES)
def test_all_is_declared_as_literal_sequence(tools_dir, package):
    """``__all__`` 必须是可静态解析的字符串序列。"""
    node = _all_node(_init_tree(tools_dir, package))
    assert node is not None, "%s/__init__.py 必须声明 __all__" % package
    declared = ast.literal_eval(node)
    assert isinstance(declared, (list, tuple)), (
        "%s 的 __all__ 必须是 list/tuple 字面量" % package)
    assert all(isinstance(name, str) for name in declared), (
        "%s 的 __all__ 只能包含字符串" % package)


@pytest.mark.parametrize("package", PACKAGE_NAMES)
def test_all_content_is_exactly_controlled(tools_dir, package):
    """公开导出面必须与本文件登记值逐项一致（多一个/少一个都失败）。"""
    declared = tuple(_declared_exports(_init_tree(tools_dir, package)))
    assert declared == PUBLIC_EXPORTS[package], (
        "%s 的公开导出面与登记不一致：%r != %r"
        % (package, declared, PUBLIC_EXPORTS[package]))
    assert len(declared) == len(set(declared)), (
        "%s 的 __all__ 存在重复项" % package)


@pytest.mark.parametrize("package", PACKAGE_NAMES)
def test_package_init_has_no_imports(tools_dir, package):
    """包初始化不得 import：不 re-export 子模块/内部函数，也无导入副作用。"""
    tree = _init_tree(tools_dir, package)
    offenders = [node for node in ast.walk(tree)
                 if isinstance(node, (ast.Import, ast.ImportFrom))]
    assert not offenders, (
        "%s/__init__.py 不得 import（会暴露实现模块）；违规行：%r"
        % (package, [node.lineno for node in offenders]))


@pytest.mark.parametrize("package", PACKAGE_NAMES)
def test_all_contains_no_private_or_module_names(tools_dir, package):
    """``__all__`` 中不得泄露私有名或实现模块名。"""
    declared = tuple(_declared_exports(_init_tree(tools_dir, package)))
    modules = _implementation_modules(tools_dir, package)
    assert not [name for name in declared if _is_private(name)], (
        "%s 的 __all__ 含私有名" % package)
    assert not [name for name in declared if name in modules], (
        "%s 的 __all__ 含实现模块名（应直接按模块名导入）" % package)


@pytest.mark.parametrize("package", PACKAGE_NAMES)
def test_runtime_all_matches_declaration(tools_dir, package):
    """运行时 ``__all__`` 与静态声明一致，且导出的名字真实存在。"""
    module = importlib.import_module(package)
    assert tuple(module.__all__) == PUBLIC_EXPORTS[package]
    assert all(hasattr(module, name) for name in module.__all__)


@pytest.mark.parametrize("package", PACKAGE_NAMES)
def test_init_contains_only_metadata_statements(tools_dir, package):
    """包初始化只允许 docstring 与元数据赋值，不承载任何实现逻辑。"""
    tree = _init_tree(tools_dir, package)
    for stmt in tree.body:
        if _is_docstring(stmt):
            continue
        assert isinstance(stmt, ast.Assign), (
            "%s/__init__.py 顶层出现非元数据语句：%s" % (package, type(stmt)))
        for target in stmt.targets:
            assert (isinstance(target, ast.Name)
                    and target.id in ALLOWED_METADATA), (
                "%s/__init__.py 声明了未登记的元数据：%r"
                % (package, getattr(target, "id", target)))
