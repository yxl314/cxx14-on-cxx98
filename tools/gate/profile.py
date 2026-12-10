# -*- coding: utf-8 -*-
"""项目档案（project profile）：工具与项目事实之间的唯一数据通道。

包层（layout/source/results/...）保持零项目专有名词；工具需要的
「包名/模块清单/目录名/测试命名前缀」等项目数据都从这里取。

解析顺序（``load``）：
  1. 显式入参：档案名或 JSON 文件路径；
  2. 环境变量 ``CXXGATE_PROFILE``；
  3. ``<repo>/tools/gate/profiles/<name>.json``；
  4. 内置档案目录 ``gate/profiles/<name>.json``（默认 cxx14）。

新项目接入：写一份自己的 ``profiles/<name>.json`` 并以 ``--profile``
或环境变量指向它即可，不需要改工具代码。
"""
from __future__ import print_function

import os

from .configio import load_json

DEFAULT_PROFILE = "cxx14"
ENV_VAR = "CXXGATE_PROFILE"
_PROFILES_DIR = os.path.join(os.path.dirname(os.path.abspath(__file__)),
                             "profiles")

# 各键的默认值（未声明键的档案可安全加载；必填键见 REQUIRED）。
_DEFAULTS = {
    "package": "pkg",
    "modules": [],
    "umbrella": "",
    "top_allowed_files": [],
    "version_header": "version.hpp",
    "detail_dir": "detail",
    "consumer_dirs": ["tests", "src"],
    "contract_dir": "docs/test-contract",
    "version_macro_prefix": "",
    "test": {},
}


class Profile(object):
    """只读项目档案；``get(key, default=None)`` 访问原始键。"""

    def __init__(self, name, data, path=""):
        self.name = name
        self.path = path
        merged = dict(_DEFAULTS)
        merged.update(data)
        self._d = merged

    def get(self, key, default=None):
        return self._d.get(key, default)

    # -- 高频字段 ---------------------------------------------------------
    @property
    def package(self):
        return self._d["package"]

    @property
    def modules(self):
        return list(self._d["modules"])

    @property
    def umbrella(self):
        return self._d["umbrella"]

    @property
    def detail_dir(self):
        return self._d["detail_dir"]

    @property
    def top_allowed_files(self):
        return set(self._d["top_allowed_files"])

    @property
    def contract_dir(self):
        return self._d["contract_dir"]

    def contract(self, *parts):
        """拼接仓库相对路径 <repo>/<contract_dir>/<parts>。"""
        return os.path.join(self._d["contract_dir"], *parts)

    @property
    def consumer_dirs(self):
        return list(self._d["consumer_dirs"])

    @property
    def version_macro_prefix(self):
        return self._d["version_macro_prefix"]

    def test(self, key, default=None):
        """test.* 子表（CTest 命名/登记等项目约定）。"""
        return self._d["test"].get(key, default)


def _candidate_paths(name, repo):
    out = []
    if os.path.sep in name or name.endswith(".json"):
        out.append(os.path.abspath(name))
    if repo:
        out.append(os.path.join(repo, "tools", "gate", "profiles",
                                name + ".json"))
    out.append(os.path.join(_PROFILES_DIR, name + ".json"))
    return out


def load(name=None, repo=None):
    """加载项目档案并返回 :class:`Profile`；找不到即 SystemExit（不静默回退）。"""
    name = name or os.environ.get(ENV_VAR) or DEFAULT_PROFILE
    tried = []
    for path in _candidate_paths(name, repo):
        tried.append(path)
        if os.path.isfile(path):
            data = load_json(path)
            missing = [k for k in ("package",) if k not in data]
            if missing:
                raise SystemExit("[gate.profile] ERROR: 档案缺少必填键 %s：%s"
                                 % (", ".join(missing), path))
            return Profile(name, data, path)
    raise SystemExit("[gate.profile] ERROR: 找不到项目档案 %r，已尝试：\n  %s"
                     % (name, "\n  ".join(tried)))
