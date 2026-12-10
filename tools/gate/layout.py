# -*- coding: utf-8 -*-
"""仓库布局定位与进程退出码常量。

两种受支持布局（与全部 ctest 门禁一致）：
  * 新布局：``<repo>/include/<pkg>/``（仓库根即源码根）；
  * 旧布局：``<repo>/src/include/<pkg>/``（源码根是 ``src/`` 子目录）。
"""
from __future__ import print_function

import os

# 退出码约定：0=通过；1=违规；2=用法/环境错误；77=显式 SKIP（CTest 约定）。
EXIT_OK, EXIT_FAIL, EXIT_USAGE, EXIT_SKIP = 0, 1, 2, 77


def default_repo():
    """默认仓库根：本包所在 tools/ 目录的上一级。"""
    here = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
    return os.path.normpath(os.path.join(here, ".."))


class Repo(object):
    """定位后的仓库：root（仓库根）/ src（源码根）/ include（include 根）。"""

    def __init__(self, root, src, include):
        self.root = root
        self.src = src
        self.include = include

    def path(self, base, *parts):
        """从某个已定位根出发拼路径（base ∈ {root, src, include}）。"""
        return os.path.join(getattr(self, base), *parts)


def resolve_repo(path=None, pkg="cxx14", marker="cmake", tool="gate"):
    """把 ``--repo`` 入参解析为 :class:`Repo`；定位失败即 SystemExit。

    marker：新布局下用于区分「仓库根」与「旧布局的 src 目录」的标记目录。
    """
    path = os.path.abspath(path or default_repo())
    if os.path.isdir(os.path.join(path, "src", "include", pkg)):
        return Repo(path, os.path.join(path, "src"),
                    os.path.join(path, "src", "include"))
    if os.path.isdir(os.path.join(path, "include", pkg)):
        root = (path if os.path.isdir(os.path.join(path, marker))
                else os.path.dirname(path.rstrip(os.sep)))
        return Repo(root, path, os.path.join(path, "include"))
    raise SystemExit("[%s] ERROR: 无法定位仓库：%s（需要 include/%s/ 或 "
                     "src/include/%s/）" % (tool, path, pkg, pkg))
