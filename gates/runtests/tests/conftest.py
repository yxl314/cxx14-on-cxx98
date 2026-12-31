"""gates/runtests 单测的共享桩：不碰真编译器、不碰真 ctest、不碰网。

从仓库根运行 pytest 时 `gates/` 未必在 sys.path，这里显式补上，保证
整盘与单目录两种跑法都可安全导入。

"""


import os
import sys

TESTS_DIR = os.path.dirname(os.path.abspath(__file__))
PKG_DIR = os.path.dirname(TESTS_DIR)
GATES_DIR = os.path.dirname(PKG_DIR)
REPO_ROOT = os.path.dirname(GATES_DIR)

for _path in (GATES_DIR, REPO_ROOT):
    if _path not in sys.path:
        sys.path.insert(0, _path)

from runtests import builder, report, runner          # noqa: E402
from runtests.combos import Combo                     # noqa: E402
from runtests.toolchain import GNU, Toolchain         # noqa: E402


def make_combo(cxx="g++", bits=64, opt=2, san=()):
    return Combo(cxx, bits, opt, san)


def make_tc(alias="g++", exe="/usr/bin/g++", family=GNU, bits=64):
    return Toolchain(alias, exe, family, bits)


def cli_args(argv):
    """走真实 argparse 装配（含各子命令默认值）。

    测试助手集中放在此处，避免跨文件重复定义。
    """
    from runtests import cli
    return cli.build_parser().parse_args(list(argv))


class RecordingExecutor:
    """runner 的 executor 桩：记录每次 (cmd, cwd, log, env)，按用例名给 rc。

    fail_cases 里的名字命中命令串 → rc=8（ctest 用例如期失败的口径），
    其余 rc=0。用它断言「谁被跑了 / 从哪个目录跑的 / 红了几条 / 注入了
    什么 sanitizer 环境」。
    """

    def __init__(self, fail_cases=()):
        self.calls = []
        self.fail_cases = set(fail_cases)

    def __call__(self, cmd, cwd, log, lock, env=None):
        self.calls.append({"cmd": list(cmd), "cwd": cwd, "log": log,
                           "env": env})
        joined = " ".join(cmd)
        rc = 8 if any(name in joined for name in self.fail_cases) else 0
        return rc, "fake output: %s" % joined


class FakeListCases:
    """builder.list_cases 桩：按目录名（combo 名前缀）返回预置用例清单。

    匹配用 `basename.startswith(key + "-")` 而不是裸子串——`clang++-64-O2`
    里也含子串 `g++`，裸子串会把两个 combo 混成同一个。
    """

    def __init__(self, mapping, rc=0):
        self.mapping = mapping
        self.rc = rc
        self.calls = []

    def __call__(self, bld, filters=None):
        self.calls.append((bld, list(filters or [])))
        base = os.path.basename(bld.rstrip("/\\"))
        for key in sorted(self.mapping, key=len, reverse=True):
            if base.startswith(key + "-"):
                return list(self.mapping[key]), self.rc, ""
        for key, names in sorted(self.mapping.items()):
            if key in base:
                return list(names), self.rc, ""
        return [], self.rc or 1, ""


__all__ = ["builder", "report", "runner", "Combo", "GNU", "Toolchain",
           "make_combo", "make_tc", "cli_args",
           "RecordingExecutor", "FakeListCases",
           "TESTS_DIR", "PKG_DIR", "GATES_DIR", "REPO_ROOT"]
