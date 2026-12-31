"""配置/规则 JSON 的定位、读取与字段校验。"""

import json
import os


def find_config(repo, name, explicit=None):
    """在 repo 根与 repo/gates/common/config 下查找配置文件；均不存在时
    返回首选候选路径，由调用方判定缺失。"""
    if explicit:
        return explicit
    base = os.path.abspath(repo)
    candidates = [os.path.join(base, name)]
    if not name.startswith("gates/"):
        candidates.append(os.path.join(
            base, "gates", "common", "config", os.path.basename(name)))
    for path in candidates:
        if os.path.isfile(path):
            return path
    return candidates[0]


def load_json(path):
    with open(path, "r", encoding="utf-8") as fh:
        return json.load(fh)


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
