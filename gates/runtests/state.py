"""构建目录 provenance：`.rt-state.json` 读写与源标识校验。

每个 combo 目录记录构建时的源码标识（src_id）。test 前比对当前源，不一致
默认只警告（允许在旧产物上复跑），`--strict-state` 才阻断。

src_id 取值顺序：git describe --always --dirty → git rev-parse HEAD →
源根 `.rt-src-id` 文件首行 → "unknown"（无法比对时跳过校验）。
"""


import json
import os
import time

from . import rtproc

STATE_FILE = ".rt-state.json"
SRC_ID_FILE = ".rt-src-id"

# 白名单：write_state 只落这些键（新增字段必须同步登记，否则会被静默丢掉）
FIELDS = ("combo", "cxx", "cxx_path", "bits", "opt", "san", "generator",
          "infra", "src_id", "cmake_version", "compiler_version_line",
          "flags_release", "extra_cmake_args", "built_utc", "rc")


def state_path(bld):
    return os.path.join(bld, STATE_FILE)


def write_state(bld, state):
    """写 state（utf-8、键序稳定、原子替换）；返回写入路径。"""
    path = state_path(bld)
    tmp = path + ".tmp"
    ordered = dict((k, state.get(k)) for k in FIELDS if k in state)
    text = json.dumps(ordered, indent=2, sort_keys=True,
                      ensure_ascii=False) + "\n"
    handle = open(tmp, "w", encoding="utf-8", newline="\n")
    try:
        handle.write(text)
    finally:
        handle.close()
    if os.path.exists(path):
        os.remove(path)
    os.rename(tmp, path)
    return path


def read_state(bld):
    """读 state；缺失/损坏返回 None（调用方按「无 state」处理）。"""
    path = state_path(bld)
    if not os.path.isfile(path):
        return None
    try:
        handle = open(path, "r", encoding="utf-8")
        try:
            data = json.load(handle)
        finally:
            handle.close()
    except (ValueError, OSError):
        return None
    if not isinstance(data, dict):
        return None
    return data


def utc_stamp():
    """UTC 时间戳（ISO 风格，ASCII，跨语言环境稳定）。"""
    return time.strftime("%Y-%m-%dT%H:%M:%SZ", time.gmtime())


def _run_quiet(cmd, cwd):
    """跑一条命令取首行输出；任何失败都返回 None（不抛，不影响主流程）。"""
    rc, text = rtproc.capture(cmd, cwd=cwd, timeout=rtproc.PROBE_TIMEOUT)
    if rc != 0:
        return None
    text = (text or "").strip()
    return text.splitlines()[0].strip() if text else None


def source_id(root):
    """源标识：git describe → git rev → .rt-src-id → unknown。"""
    desc = _run_quiet(["git", "describe", "--always", "--dirty"], root)
    if desc:
        return desc
    rev = _run_quiet(["git", "rev-parse", "HEAD"], root)
    if rev:
        return rev[:40]
    marker = os.path.join(root, SRC_ID_FILE)
    if os.path.isfile(marker):
        try:
            handle = open(marker, "r", encoding="utf-8")
            try:
                first = handle.read().strip().splitlines()
            finally:
                handle.close()
            if first:
                return first[0].strip()
        except OSError:
            pass
    return "unknown"


def check_state(bld, want_src_id):
    """比对构建目录 state 与期望源标识。

    返回 (state 或 None, 提示列表)；提示为空表示一致或无从比对。
    """
    state = read_state(bld)
    notes = []
    if state is None:
        notes.append("缺 %s（非 runtests 建的目录或未 build 过）" % STATE_FILE)
        return None, notes
    got = state.get("src_id")
    if want_src_id and want_src_id != "unknown" and got != want_src_id:
        notes.append("源标识不一致：state=%s 当前=%s（产物可能不是当前源编的）"
                     % (got, want_src_id))
    return state, notes
