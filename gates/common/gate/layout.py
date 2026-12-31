"""仓库布局定位与进程退出码常量。

布局为 ``<repo>/include/<pkg>/``，仓库根即源码根。
"""

import os
import sys

EXIT_OK, EXIT_FAIL, EXIT_USAGE, EXIT_SKIP = 0, 1, 2, 77


def default_repo():
    """默认仓库根：本包所在 gates/ 目录的上一级。"""
    here = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
    return os.path.normpath(os.path.join(here, "..", ".."))


class Repo:
    """定位后的仓库路径：root（仓库根）、src（源码根，当前布局等于 root）、
    include（include 根）。"""

    def __init__(self, root, src, include):
        self.root = root
        self.src = src
        self.include = include

    def path(self, base, *parts):
        """从某个已定位根出发拼路径（base ∈ {root, src, include}）。"""
        return os.path.join(getattr(self, base), *parts)


def resolve_repo(path, pkg, tool="gate"):
    """把 ``--repo`` 入参解析为 :class:`Repo`；定位失败即 SystemExit。"""
    path = os.path.abspath(path or default_repo())
    if os.path.isdir(os.path.join(path, "include", pkg)):
        return Repo(path, path, os.path.join(path, "include"))
    print("[%s] ERROR: 无法定位仓库：%s（需要 include/%s/）"
          % (tool, path, pkg), file=sys.stderr)
    raise SystemExit(EXIT_USAGE)
