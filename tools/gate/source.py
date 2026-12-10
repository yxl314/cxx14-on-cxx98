# -*- coding: utf-8 -*-
"""源码文本处理：去注释/字符串、include 解析、文件遍历、fixture 写文件。"""
from __future__ import print_function

import os
import re

# 注释/字符串的整体形态（跨行块注释含换行，替换时保留行号口径）。
COMMENT_RE = re.compile(r"/\*.*?\*/|//[^\n]*", re.S)
STRING_RE = re.compile(r'"(\\.|[^"\\])*"')

# 通用 include 行：捕获 (尖/引号, 目标)。
INCLUDE_ANY_RE = re.compile(
    r'^[ \t]*#[ \t]*include[ \t]*([<"])([^>"]+)[>"]', re.M)
# 仅 angle 形式 <...>，单行 match 用。
INCLUDE_ANGLE_RE = re.compile(r"^\s*#\s*include\s*<([^>]+)>")


def include_re(pkg):
    """返回只匹配 ``<pkg/...>`` 形式 include 的正则（捕获组 = 路径）。"""
    return re.compile(r'^[ \t]*#[ \t]*include[ \t]*[<"](%s/[^">]+)[">]' %
                      re.escape(pkg), re.M)


def strip_code(text):
    """抹掉注释与字符串字面量；块注释按行数换行，保持行号一致。"""
    t = COMMENT_RE.sub(lambda m: "\n" * m.group(0).count("\n"), text)
    return STRING_RE.sub('""', t)


def line_of(text, pos):
    """字符下标 → 1 起始行号。"""
    return text.count("\n", 0, pos) + 1


def read_text(path, default=None):
    """读 UTF-8 文本（errors=replace）；default 非 None 时文件不可读返回 default。"""
    try:
        with open(path, "r", encoding="utf-8", errors="replace") as fh:
            return fh.read()
    except OSError:
        if default is None:
            raise
        return default


def write_text(path, text):
    """写文件，自动创建父目录（selftest 合成树 fixture 统一入口）。"""
    parent = os.path.dirname(path)
    if parent and not os.path.isdir(parent):
        os.makedirs(parent)
    with open(path, "w", encoding="utf-8") as fp:
        fp.write(text)


def rel_posix(path, base):
    """相对 base 的 POSIX 风格路径（所有报告/键统一用 / 分隔）。"""
    return os.path.relpath(path, base).replace(os.sep, "/")


def iter_files(root, exts):
    """root 下按路径排序迭代指定扩展名的文件（绝对路径）。"""
    out = []
    for dirpath, _dirnames, filenames in os.walk(root):
        for fn in filenames:
            if fn.endswith(exts):
                out.append(os.path.join(dirpath, fn))
    out.sort()
    return out


def iter_headers(root, pkg, exts=(".hpp",)):
    """迭代 ``root/<pkg>/**`` 下的头文件，返回排序后的 [(rel, path)]；
    rel 相对 root（POSIX 风格）。root 不存在时返回空表。"""
    pkg_root = os.path.join(root, pkg)
    out = []
    for path in iter_files(pkg_root, exts):
        out.append((rel_posix(path, root), path))
    out.sort(key=lambda x: x[0])
    return out
