# -*- coding: utf-8 -*-
"""子进程执行与可执行文件查找（外部进程访问的唯一底层封装）。"""
from __future__ import print_function

import re
import shutil
import subprocess

# 子进程超时异常（业务工具从本模块引用，禁止直接 import subprocess）。
TimeoutExpired = subprocess.TimeoutExpired


def find_tool(names):
    """按顺序查找可执行文件（PATH 中），返回绝对路径或 None。"""
    for name in names:
        path = shutil.which(name)
        if path:
            return path
    return None


def find_cmake():
    return find_tool(("cmake", "cmake3"))


def cmake_version(cmake=None):
    """cmake 主/次版本 (major, minor)；找不到 cmake 或解析失败按 (0, 0)。"""
    cmake = cmake or find_cmake()
    if not cmake:
        return (0, 0)
    rc, text = run([cmake, "--version"], timeout=120)
    m = re.search(r"version\s+(\d+)\.(\d+)", text)
    return (int(m.group(1)), int(m.group(2))) if m else (0, 0)


def cmake_configure(cmake, src_dir, build_dir, extra_args):
    """兼容新老 cmake 的 configure 命令（≥3.13 用 -S/-B，否则 in-dir 构建）；
    返回 (cmd, cwd)。"""
    if cmake_version(cmake) >= (3, 13):
        return ([cmake, "-S", src_dir, "-B", build_dir]
                + list(extra_args)), None
    return [cmake, src_dir] + list(extra_args), build_dir


def run(cmd, timeout=300, cwd=None, env=None):
    """执行命令，合并 stdout/stderr，返回 (rc, 文本)；超时/缺失按 (124/127, 说明)。"""
    try:
        proc = subprocess.run(cmd, cwd=cwd, env=env, timeout=timeout,
                              stdout=subprocess.PIPE,
                              stderr=subprocess.STDOUT)
    except OSError as exc:
        return 127, "无法执行 %s：%s" % (cmd[0], exc)
    except subprocess.TimeoutExpired:
        return 124, "超时（%ss）：%s" % (timeout, " ".join(cmd))
    return proc.returncode, proc.stdout.decode("utf-8", "replace")


class Proc(object):
    """Popen 风格句柄：communicate 支持超时；kill 后可再 communicate 取回输出。"""

    def __init__(self, popen):
        self._popen = popen
        self.returncode = None

    def communicate(self, timeout=None):
        out, err = self._popen.communicate(timeout=timeout)
        self.returncode = self._popen.returncode
        return out, err

    def kill(self):
        self._popen.kill()


def start(cmd, cwd=None, env=None, stdin=None, merge_stderr=True):
    """Popen 风格启动外部进程，返回 :class:`Proc` 句柄（stdout 始终捕获）。

    merge_stderr=True 时 stderr 并入输出；False 时分离。OSError 原样抛出，
    超时由 ``communicate(timeout=...)`` 抛 :class:`TimeoutExpired`。
    """
    stderr = subprocess.STDOUT if merge_stderr else subprocess.PIPE
    popen = subprocess.Popen(cmd, stdin=stdin, stdout=subprocess.PIPE,
                             stderr=stderr, cwd=cwd, env=env)
    return Proc(popen)


def run_capture(cmd, timeout=300, cwd=None, env=None, input_text=None,
                merge_stderr=False):
    """执行命令并捕获输出，返回文本 CompletedProcess（默认 stderr 分离）。

    OSError / :class:`TimeoutExpired` 原样抛出，由调用方按门禁语义映射
    （:func:`run` 即其合并输出 + 退出码降级封装）。input_text 非 None 时
    作为 stdin 的 UTF-8 文本输入。
    """
    stderr = subprocess.STDOUT if merge_stderr else subprocess.PIPE
    return subprocess.run(cmd, cwd=cwd, env=env, timeout=timeout,
                          input=input_text, stdout=subprocess.PIPE,
                          stderr=stderr, universal_newlines=True,
                          encoding="utf-8", errors="replace")


def run_input(cmd, text, timeout=300, cwd=None, env=None):
    """把 text 写入 stdin 后执行命令（stderr 分离），返回文本 CompletedProcess。"""
    return run_capture(cmd, timeout=timeout, cwd=cwd, env=env,
                       input_text=text)
