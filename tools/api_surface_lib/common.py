# -*- coding: utf-8 -*-
"""API 公开面抽取的共享工具：配置、文本规范化、CSV schema。"""

from __future__ import print_function

import csv
import fnmatch
import json
import os
import re

HERE = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
DEFAULT_INVENTORY = os.path.join(HERE, "config", "api_inventory.json")
DEFAULT_SURFACE = os.path.join(HERE, "config", "api_surface.json")

COLUMNS = [
    "surface", "module", "modules", "kind", "name", "qualname",
    "signature", "return_type", "params", "template_params", "template_kind",
    "constraints", "default_args", "qualifiers", "access",
    "virtual", "pure", "override", "final", "abstract", "bases",
    "enum_values", "underlying_type", "macro_params", "macro_value",
    "include_headers", "source_file", "line", "column", "usr",
    "visibility", "overload_group", "overload_ordinal", "redeclarations",
    "declaration",
]

_CLASS_KINDS = {
    "CLASS_DECL", "CLASS_TEMPLATE", "CLASS_TEMPLATE_PARTIAL_SPECIALIZATION",
    "STRUCT_DECL", "UNION_DECL",
}


def load_json(path):
    with open(path, "r", encoding="utf-8") as handle:
        return json.load(handle)


def load_inventory(repo):
    return load_json(os.path.join(repo, "tools", "config", "api_inventory.json"))


def load_surface_config(repo):
    path = os.path.join(repo, "tools", "config", "api_surface.json")
    if os.path.isfile(path):
        return load_json(path)
    return {}


def surface_cfg(config, surface):
    return config.get(surface) or config.get("default") or {}


def kind_name(cursor):
    try:
        return cursor.kind.name
    except Exception:  # noqa: BLE001 - libclang 新 kind 与绑定不匹配
        return ""


def safe_attr(cursor, name, default=None):
    try:
        return getattr(cursor, name)
    except Exception:  # noqa: BLE001 - 个别 cursor 不支持该属性
        return default


def is_class_kind(kind):
    return kind in _CLASS_KINDS


def display_path(repo, path):
    if repo and path:
        prefix = os.path.abspath(repo).replace(os.sep, "/") + "/"
        norm = path.replace(os.sep, "/")
        if norm.startswith(prefix):
            return norm[len(prefix):]
    return path


def normalize_space(text):
    return re.sub(r"\s+", " ", text or "").strip()


def read_bytes(path):
    try:
        with open(path, "rb") as handle:
            return handle.read()
    except OSError:
        return b""


def source_text(cursor, _cache=None):
    """读取 cursor extent 对应源码，并去掉预处理指令行。"""
    try:
        path = cursor.location.file.name
        start = cursor.extent.start.offset
        end = cursor.extent.end.offset
    except Exception:  # noqa: BLE001
        return ""
    cache = _cache if _cache is not None else {}
    if path not in cache:
        cache[path] = read_bytes(path)
    raw = cache[path][start:end]
    text = raw.decode("utf-8", "replace")
    lines = [line for line in text.splitlines()
             if not line.lstrip().startswith("#")]
    return normalize_space(" ".join(lines))


def token_text(cursor):
    try:
        return normalize_space(" ".join(tok.spelling for tok in cursor.get_tokens()))
    except Exception:  # noqa: BLE001
        return ""


def _find_balanced(text, start, opener="<", closer=">"):
    depth = 0
    for idx in range(start, len(text)):
        char = text[idx]
        if char == opener:
            depth += 1
        elif char == closer:
            depth -= 1
            if depth == 0:
                return text[start + 1:idx], idx + 1
    return "", -1


def template_params(declaration):
    match = re.search(r"\btemplate\s*<", declaration or "")
    if not match:
        return ""
    inner, _ = _find_balanced(declaration, match.end() - 1)
    return normalize_space(inner)


def enable_if_constraints(declaration):
    """提取声明中所有 enable_if<...> 条件（保留原文，去掉多余空白）。"""
    found = []
    text = declaration or ""
    for match in re.finditer(r"\benable_if\b", text):
        pos = match.end()
        while pos < len(text) and text[pos].isspace():
            pos += 1
        if pos >= len(text) or text[pos] != "<":
            continue
        inner, _ = _find_balanced(text, pos)
        if inner:
            found.append(normalize_space(inner))
    return found


def constraint_key(declaration):
    constraints = enable_if_constraints(declaration)
    return "|".join(constraints)


def split_top_level(text, sep=","):
    parts = []
    depth = 0
    current = []
    for char in text or "":
        if char in "(<[{":
            depth += 1
        elif char in ")>]}":
            depth = max(0, depth - 1)
        if char == sep and depth == 0:
            parts.append("".join(current).strip())
            current = []
        else:
            current.append(char)
    tail = "".join(current).strip()
    if tail:
        parts.append(tail)
    return parts


def qualified_name(parts, name):
    return "::".join([p for p in parts if p] + [name])


def allow_name(config, surface, qualname):
    for pattern in config.get("allow_qualified_names", []):
        if fnmatch.fnmatchcase(qualname, pattern):
            return True
    return False


def skip_symbol_name(name):
    if not name:
        return True
    if name.startswith("_") or name.startswith("("):
        return True
    if "anonymous" in name or "unnamed" in name:
        return True
    return " at " in name


def skip_parts(parts, filters):
    prefixes = tuple(filters.get("skip_segment_prefixes", ["_", "__"]))
    exact = set(filters.get("skip_segments", ["detail"]))
    for segment in parts:
        if not segment or segment.startswith(prefixes) or segment in exact:
            return True
        if "anonymous" in segment or "unnamed" in segment:
            return True
    return False


def matches_any(name, patterns):
    for pattern in patterns:
        try:
            if re.search(pattern, name):
                return True
        except re.error:
            if fnmatch.fnmatchcase(name, pattern):
                return True
    return False


def macro_excluded(name, config):
    return matches_any(name, config.get("macro_exclude", []))


def csv_cell(value):
    if value is None:
        return ""
    if isinstance(value, bool):
        return "1" if value else "0"
    if isinstance(value, (list, tuple)):
        return "; ".join(str(item) for item in value)
    if isinstance(value, dict):
        return json.dumps(value, ensure_ascii=False, sort_keys=True)
    return str(value)


def write_csv(path, rows, columns=None):
    columns = columns or COLUMNS
    parent = os.path.dirname(path)
    if parent:
        os.makedirs(parent, exist_ok=True)
    with open(path, "w", encoding="utf-8", newline="") as handle:
        writer = csv.DictWriter(handle, fieldnames=columns,
                                extrasaction="ignore", lineterminator="\n")
        writer.writeheader()
        for row in rows:
            writer.writerow({key: csv_cell(row.get(key)) for key in columns})


def read_csv(path):
    """读取 CSV 为 dict 行列表（空文件视为无数据行）。"""
    with open(path, "r", encoding="utf-8", newline="") as handle:
        return list(csv.DictReader(handle))


def write_jsonl(path, rows):
    parent = os.path.dirname(path)
    if parent:
        os.makedirs(parent, exist_ok=True)
    with open(path, "w", encoding="utf-8", newline="") as handle:
        for row in rows:
            handle.write(json.dumps(row, ensure_ascii=False) + "\n")


def base_row(surface, module):
    row = {
        "surface": surface,
        "module": module,
        "modules": [module] if module else [],
        "kind": "",
        "name": "",
        "qualname": "",
        "signature": "",
        "return_type": "",
        "params": [],
        "template_params": "",
        "template_kind": "",
        "constraints": [],
        "default_args": {},
        "qualifiers": [],
        "access": "public",
        "virtual": False,
        "pure": False,
        "override": False,
        "final": False,
        "abstract": False,
        "bases": [],
        "enum_values": [],
        "underlying_type": "",
        "macro_params": "",
        "macro_value": "",
        "include_headers": [],
        "source_file": "",
        "line": 0,
        "column": 0,
        "usr": "",
        "visibility": "public",
        "overload_group": "",
        "overload_ordinal": 0,
        "redeclarations": 0,
        "declaration": "",
    }
    return row


def sort_key(row):
    return (
        row.get("surface", ""),
        row.get("module", ""),
        row.get("kind", ""),
        row.get("qualname", ""),
        row.get("signature", ""),
        row.get("source_file", ""),
        row.get("line", 0),
    )
