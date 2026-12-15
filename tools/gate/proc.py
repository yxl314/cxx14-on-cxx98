# -*- coding: utf-8 -*-
"""子进程执行与可执行文件查找。"""
from __future__ import print_function

import re
import shutil
import subprocess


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

