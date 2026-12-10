# -*- coding: utf-8 -*-
"""配置/规则 JSON 的定位、读取与字段校验。"""
from __future__ import print_function

import json
import os


def find_config(repo, name, explicit=None):
    """在 repo、repo 的上一级目录（repo 为 src/ 的旧布局）与 repo/tools 下
    找配置文件；都不存在时返回首选候选路径（由调用方判缺失）。"""
    if explicit:
        return explicit
    base = os.path.abspath(repo)
    candidates = [os.path.join(base, name),
                  os.path.join(os.path.dirname(base), name)]
    if not name.startswith("tools/"):
        candidates.insert(1, os.path.join(base, "tools", os.path.basename(name)))
    for path in candidates:
        if os.path.isfile(path):
            return path
    return candidates[0]


def load_json(path):
    with open(path, "r", encoding="utf-8") as fh:
        return json.load(fh)


def dump_json(path, obj, indent=1):
    """写 JSON（UTF-8、保留非 ASCII）；自动创建父目录。"""
    parent = os.path.dirname(path)
    if parent and not os.path.isdir(parent):
        os.makedirs(parent)
    with open(path, "w", encoding="utf-8") as fh:
        json.dump(obj, fh, ensure_ascii=False, indent=indent)
        fh.write("\n")


def load_rules(tool, repo, default_rel, explicit=None, keys=()):
    """定位 + 读取 + 必填字段校验的规则文件装载；失败即 SystemExit。"""
    path = find_config(repo, default_rel, explicit)
    if not os.path.isfile(path):
        raise SystemExit("[%s] ERROR: 找不到规则文件: %s" % (tool, path))
    data = load_json(path)
    for key in keys:
        if key not in data:
            raise SystemExit("[%s] ERROR: 规则文件缺少字段 %r: %s"
                             % (tool, key, path))
    return data, path
