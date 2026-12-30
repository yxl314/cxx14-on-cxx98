"""rtproc —— runtests 的外层进程访问层（本包唯一允许碰子进程的模块）。

为什么必须有这一层
    仓库既有守卫 `gates/common/tests/unit/test_lowlevel_shield.py` 规定：
    gates/ 下生产 .py **一律不得** `import subprocess` / `os.system`，外部
    进程只能经 `gates/common/gate/proc.py`。本包所有 cmake / ctest / git /
    编译器探测都从这里进出，别处只 import 本模块。

超时口径
    gate.proc.run 默认 300s 是「脚本门禁」的量级，矩阵构建/跑测远长于此：
      * configure/build → BUILD_TIMEOUT（默认 4 小时；交叉机全量构建实测
        可超 30 分钟，误杀会把「机器慢」写成「构建红」）
      * 单用例 ctest   → CASE_TIMEOUT（默认 1 小时；用例自身还有 CMake
        侧 TIMEOUT 300s 属性先兜底）
      * 探测类（版本/git）→ PROBE_TIMEOUT（60s，探测失败不阻断主流程）
    均可用环境变量覆盖（RT_BUILD_TIMEOUT / RT_CASE_TIMEOUT），CI 上想收紧
    就收紧，不必改代码。
"""

from __future__ import absolute_import

import os
import sys

_HERE = os.path.dirname(os.path.abspath(__file__))
_COMMON = os.path.join(os.path.dirname(_HERE), "common")
if _COMMON not in sys.path:
    sys.path.insert(0, _COMMON)

from gate import proc as _proc                       # noqa: E402

BUILD_TIMEOUT = 4 * 3600
CASE_TIMEOUT = 3600
PROBE_TIMEOUT = 60

# rc 口径由 gate.proc.run 统一定义：0 正常、非 0 子进程码、
# 127=无法执行（cmake/ctest 不在 PATH 等）、124=超时。本包不再另立常量。


def _env_timeout(key, default):
    try:
        return int(os.environ.get(key, "") or default)
    except ValueError:
        return default


def build_timeout():
    """configure/build 超时（秒，可由 RT_BUILD_TIMEOUT 覆盖）。"""
    return _env_timeout("RT_BUILD_TIMEOUT", BUILD_TIMEOUT)


def case_timeout():
    """单用例 ctest 超时（秒，可由 RT_CASE_TIMEOUT 覆盖）。"""
    return _env_timeout("RT_CASE_TIMEOUT", CASE_TIMEOUT)


def capture(cmd, cwd=None, timeout=None, env=None):
    """执行并合并捕获输出 → (rc, 文本)。rc 127=无法执行，124=超时。"""
    return _proc.run(list(cmd), timeout=timeout or PROBE_TIMEOUT, cwd=cwd,
                     env=env)


def write_log(log, text, mode="wb"):
    """把整段输出写日志（"wb" 覆盖 / "ab" 追加）；失败静默不炸主流程。"""
    if not log:
        return False
    try:
        handle = open(log, mode)
    except (OSError, IOError):
        return False
    try:
        data = text if isinstance(text, bytes) else (text or "").encode(
            "utf-8", "replace")
        handle.write(data)
    finally:
        handle.close()
    return True


def run_logged(cmd, cwd, log, timeout=None, append=False):
    """执行命令并把合并输出落盘 → (rc, 文本)。

    append=True 供并发单用例任务追加同一份 combo 日志（调用方负责加锁）。
    """
    import time
    started = time.time()
    rc, text = capture(cmd, cwd=cwd, timeout=timeout or build_timeout())
    block = text
    if append:
        block = "$ %s\n%s\nrc=%d\n\n" % (" ".join(cmd), text, rc)
    write_log(log, block, "ab" if append else "wb")
    # 秒数保持浮点：短用例 <1s，int 截断会把整格记成 0 秒
    return rc, time.time() - started


def find_cmake():
    """cmake 可执行文件（gate.proc 统一查找；支持环境变量 CMAKE 覆盖）。"""
    env = os.environ.get("CMAKE")
    if env:
        return env
    return _proc.find_cmake()


def cmake_version(cmake=None):
    """(major, minor)；找不到或解析失败按 (0, 0)（调用方按「太老」处理）。"""
    return _proc.cmake_version(cmake or find_cmake())


def have_tool(name):
    """PATH/绝对路径下是否存在可执行文件（生成器自动选择用）。"""
    if os.path.isabs(name) or os.sep in name:
        return os.path.exists(name)
    return _proc.find_tool((name, name + ".exe")) is not None
