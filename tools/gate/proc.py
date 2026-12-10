# -*- coding: utf-8 -*-
"""子进程执行与可执行文件查找。"""
from __future__ import print_function

import shutil
import subprocess


def find_tool(names):
    """按顺序查找可执行文件（PATH 中），返回绝对路径或 None。"""
    for name in names:
        path = shutil.which(name)
        if path:
            return path
    return None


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


def compile_ok(cxx, source_text, flags, timeout=120):
    """把 source_text 写入临时文件并用给定旗标真实编译（-fsyntax-only 场景）；
    返回 (ok, 首条 error 诊断)。"""
    import os
    import tempfile
    fd, path = tempfile.mkstemp(suffix=".cpp", prefix="gate_probe_")
    os.close(fd)
    try:
        with open(path, "w", encoding="utf-8") as fp:
            fp.write(source_text)
        rc, out = run([cxx] + flags + [path], timeout=timeout)
        if rc == 0:
            return True, ""
        for line in out.splitlines():
            if "error" in line.lower():
                return False, line.strip()[:200]
        return False, "rc=%d" % rc
    finally:
        try:
            os.unlink(path)
        except OSError:
            pass
