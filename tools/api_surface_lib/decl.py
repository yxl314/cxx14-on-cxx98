# -*- coding: utf-8 -*-
"""libclang 声明抽取：公开面 reference / target 的声明级模型。"""

from __future__ import print_function

import os
import re

import api_inventory
from . import common

MEMBER_KINDS = {
    "CXX_METHOD", "CONSTRUCTOR", "DESTRUCTOR", "CONVERSION_FUNCTION",
    "FIELD_DECL",
}
FUNCTION_KINDS = {
    "FUNCTION_DECL", "FUNCTION_TEMPLATE", "CXX_METHOD", "CONSTRUCTOR",
    "DESTRUCTOR", "CONVERSION_FUNCTION",
}
DECL_KINDS = {
    "NAMESPACE", "CLASS_DECL", "CLASS_TEMPLATE",
    "CLASS_TEMPLATE_PARTIAL_SPECIALIZATION", "STRUCT_DECL", "UNION_DECL",
    "ENUM_DECL", "ENUM_CONSTANT_DECL", "TYPEDEF_DECL", "TYPE_ALIAS_DECL",
    "TYPE_ALIAS_TEMPLATE_DECL", "USING_DECLARATION", "FUNCTION_DECL",
    "FUNCTION_TEMPLATE", "CXX_METHOD", "CONSTRUCTOR", "DESTRUCTOR",
    "CONVERSION_FUNCTION", "VAR_DECL", "FIELD_DECL",
}


def _kind(cursor):
    return common.kind_name(cursor)


def _public_parts(cursor, config):
    parts = api_inventory._parent_parts(cursor)
    inline = set(config.get("inline_namespaces", []))
    return [part for part in parts if part not in inline]


def _access(cursor):
    value = common.safe_attr(cursor, "access_specifier")
    if value is None:
        return "public"
    text = str(value).split(".")[-1].lower()
    return "public" if text not in ("private", "protected") else text


def _is_member(kind):
    return kind in MEMBER_KINDS


def _reference_patterns(inventory):
    patterns = []
    for module, spec in (inventory.get("modules") or {}).items():
        if spec and not spec.get("skip"):
            for pat in spec.get("files") or []:
                patterns.append((re.compile(pat), module))
    return patterns


def _target_patterns(inventory):
    patterns = []
    for module, spec in (inventory.get("modules") or {}).items():
        if not spec or spec.get("skip"):
            continue
        for header in spec.get("target") or []:
            rel = header.replace("cxx14/", "", 1)
            if "/" in rel:
                patterns.append((re.compile(r"include/cxx14/%s/" % module),
                                 module))
            else:
                patterns.append((re.compile(r"include/cxx14/%s$" % re.escape(
                    os.path.basename(header))), module))
    return patterns


def _module_patterns(inventory, surface, extra=None):
    patterns = (_reference_patterns(inventory) if surface == "reference"
                else _target_patterns(inventory))
    for module, pats in (extra or {}).items():
        for pat in pats:
            patterns.append((re.compile(pat), module))
    return patterns

def _relative(repo, file_name):
    rel = file_name.replace(os.sep, "/")
    prefix = repo.replace(os.sep, "/") + "/"
    return rel[len(prefix):] if rel.startswith(prefix) else rel


def _target_modules(inventory, rel):
    modules = []
    match = re.match(r"include/cxx14/([^/]+)/", rel)
    if match and match.group(1) in (inventory.get("modules") or {}):
        modules.append(match.group(1))
    top = re.match(r"include/cxx14/([^/]+)$", rel)
    if top and top.group(1) in (inventory.get("modules") or {}):
        modules.append(top.group(1))
    return modules


def _modules_for_file(repo, inventory, surface, file_name, patterns):
    rel = _relative(repo, file_name)
    full = file_name.replace(os.sep, "/")
    modules = []
    for pattern, module in patterns:
        if (pattern.search(rel) or pattern.search(full)) and module not in modules:
            modules.append(module)
    if surface == "target":
        for module in _target_modules(inventory, rel):
            if module not in modules:
                modules.append(module)
    return sorted(modules)


def _include_headers(inventory, modules, surface):
    headers = []
    for module in modules:
        spec = (inventory.get("modules") or {}).get(module) or {}
        values = spec.get("std") if surface == "reference" else spec.get("target")
        for value in values or []:
            if value not in headers:
                headers.append(value)
    return headers


def _source(cursor, cache):
    text = common.source_text(cursor, cache)
    return text or common.token_text(cursor)


def _params(cursor, cache):
    params = []
    defaults = {}
    for child in cursor.get_children():
        if _kind(child) != "PARM_DECL":
            continue
        text = _source(child, cache) or (child.type.spelling + " " +
                                          child.spelling).strip()
        assignment = _split_assignment(text)
        if assignment is None:
            params.append(text)
            continue
        decl, value = assignment
        params.append(decl)
        name = child.spelling or decl
        defaults[name] = value
    return params, defaults


def _split_assignment(text):
    depth = 0
    for idx, char in enumerate(text or ""):
        if char in "(<[{":
            depth += 1
        elif char in ")>]}":
            depth = max(0, depth - 1)
        elif char == "=" and depth == 0:
            # 排除 ==、>=、<=、!=
            if idx > 0 and text[idx - 1] in "=!<>":
                continue
            if idx + 1 < len(text) and text[idx + 1] == "=":
                continue
            return text[:idx].strip(), text[idx + 1:].strip()
    return None


def _function_signature(cursor, kind, params):
    result = ""
    try:
        result = cursor.result_type.spelling
    except Exception:  # noqa: BLE001
        pass
    if kind == "CONSTRUCTOR":
        owner = common.safe_attr(cursor.semantic_parent, "spelling", "")
        return "%s(%s)" % (owner, ", ".join(params))
    if kind == "DESTRUCTOR":
        owner = common.safe_attr(cursor.semantic_parent, "spelling", "")
        return "~%s()" % owner
    try:
        canonical = cursor.type.spelling
    except Exception:  # noqa: BLE001
        canonical = ""
    if canonical:
        return canonical
    return "%s(%s)" % (result, ", ".join(params))


def _record_kind(kind):
    mapping = {
        "CLASS_DECL": "class",
        "CLASS_TEMPLATE": "class_template",
        "CLASS_TEMPLATE_PARTIAL_SPECIALIZATION": "class_partial_specialization",
        "STRUCT_DECL": "struct",
        "UNION_DECL": "union",
        "ENUM_DECL": "enum",
        "ENUM_CONSTANT_DECL": "enumerator",
        "TYPEDEF_DECL": "type_alias",
        "TYPE_ALIAS_DECL": "type_alias",
        "TYPE_ALIAS_TEMPLATE_DECL": "alias_template",
        "USING_DECLARATION": "using_declaration",
        "FUNCTION_DECL": "function",
        "FUNCTION_TEMPLATE": "function_template",
        "CXX_METHOD": "member_function",
        "CONSTRUCTOR": "constructor",
        "DESTRUCTOR": "destructor",
        "CONVERSION_FUNCTION": "conversion_function",
        "VAR_DECL": "variable",
        "FIELD_DECL": "field",
        "NAMESPACE": "namespace",
    }
    return mapping.get(kind, kind.lower())


def _qualifiers(cursor, kind, declaration):
    flags = []
    for name, attr in (("static", "is_static_method"),
                       ("const", "is_const_method"),
                       ("virtual", "is_virtual_method"),
                       ("pure", "is_pure_virtual_method"),
                       ("explicit", "is_explicit_method"),
                       ("deleted", "is_deleted_method"),
                       ("default", "is_default_method")):
        try:
            if getattr(cursor, attr)():
                flags.append(name)
        except Exception:  # noqa: BLE001
            pass
    for token in ("constexpr", "noexcept", "inline", "override", "final",
                  "volatile"):
        if re.search(r"\b%s\b" % token, declaration or ""):
            flags.append(token)
    if kind == "CONSTRUCTOR" and "explicit" not in flags and \
            re.search(r"\bexplicit\b", declaration or ""):
        flags.append("explicit")
    return sorted(set(flags))


def _bases(cursor, cache):
    bases = []
    for child in cursor.get_children():
        if _kind(child) != "CXX_BASE_SPECIFIER":
            continue
        try:
            name = child.type.spelling
        except Exception:  # noqa: BLE001
            name = ""
        text = common.normalize_space(_source(child, cache))
        access = _access(child)
        virtual = "virtual" in text
        bases.append({"name": name, "access": access, "virtual": virtual})
    return bases


def _enum_values(cursor):
    values = []
    for child in cursor.get_children():
        if _kind(child) != "ENUM_CONSTANT_DECL":
            continue
        value = common.safe_attr(child, "enum_value")
        values.append("%s=%s" % (child.spelling, value if value is not None
                                 else ""))
    return values


def _defaults_text(defaults):
    return "; ".join("%s=%s" % (name, value)
                     for name, value in sorted(defaults.items()))


def _row_base(cursor, kind, surface, inventory, patterns, config):
    parts = _public_parts(cursor, config)
    name = cursor.spelling
    qualname = common.qualified_name(parts, name)
    if not qualname:
        return None
    file_name = cursor.location.file.name
    modules = _modules_for_file(os.path.abspath(config.get("_repo", ".")),
                                inventory, surface, file_name, patterns)
    module = modules[0] if modules else "unmapped"
    row = common.base_row(surface, module)
    row.update({
        "kind": _record_kind(kind),
        "name": name,
        "qualname": qualname,
        "modules": modules or ["unmapped"],
        "source_file": common.display_path(config.get("_repo", ""), file_name),
        "line": cursor.location.line,
        "column": cursor.location.column,
        "usr": common.safe_attr(cursor, "get_usr", lambda: "")(),
        "access": _access(cursor) if _is_member(kind) else "public",
        "visibility": "public",
        "include_headers": _include_headers(inventory, modules, surface),
        "overload_group": "%s|%s" % (qualname, _record_kind(kind)),
    })
    return row


def _fill_function(row, cursor, kind, cache):
    declaration = row.get("declaration", "")
    params, defaults = _params(cursor, cache)
    row["params"] = params
    row["default_args"] = defaults
    row["return_type"] = common.safe_attr(cursor.result_type, "spelling", "")
    row["signature"] = _function_signature(cursor, kind, params)
    row["template_params"] = common.template_params(declaration)
    row["constraints"] = common.enable_if_constraints(declaration)
    row["qualifiers"] = _qualifiers(cursor, kind, declaration)
    for flag in ("virtual", "pure", "override", "final"):
        row[flag] = flag in row["qualifiers"]


def _fill_class(row, cursor, kind, cache):
    declaration = row.get("declaration", "")
    row["abstract"] = bool(common.safe_attr(cursor, "is_abstract_record",
                                            lambda: False)())
    row["bases"] = _bases(cursor, cache)
    row["template_params"] = common.template_params(declaration)
    if kind == "CLASS_TEMPLATE":
        row["template_kind"] = "primary"
    elif kind == "CLASS_TEMPLATE_PARTIAL_SPECIALIZATION":
        row["template_kind"] = "partial"


def _fill_enum(row, cursor):
    row["enum_values"] = _enum_values(cursor)
    try:
        row["underlying_type"] = cursor.enum_type.spelling
    except Exception:  # noqa: BLE001
        pass


def _fill_alias(row, cursor):
    try:
        row["underlying_type"] = cursor.underlying_typedef_type.spelling
    except Exception:  # noqa: BLE001
        pass
    row["template_params"] = common.template_params(row.get("declaration", ""))


def _record_identity(cursor, surface, config):
    if surface == "target" and "/detail/" in (
            cursor.location.file.name.replace(os.sep, "/")):
        return None
    parts = _public_parts(cursor, config)
    qualname = common.qualified_name(parts, cursor.spelling)
    if common.allow_name(config, surface, qualname):
        return parts
    if common.skip_symbol_name(cursor.spelling):
        return None
    if parts and common.skip_parts(parts, config.get("filters", {})):
        return None
    return parts


def _record(cursor, kind, surface, inventory, patterns, cache, config):
    if _record_identity(cursor, surface, config) is None:
        return None
    row = _row_base(cursor, kind, surface, inventory, patterns, config)
    if not row:
        return None
    row["declaration"] = _source(cursor, cache)
    if kind in FUNCTION_KINDS:
        _fill_function(row, cursor, kind, cache)
    elif kind in ("CLASS_DECL", "CLASS_TEMPLATE",
                  "CLASS_TEMPLATE_PARTIAL_SPECIALIZATION", "STRUCT_DECL",
                  "UNION_DECL"):
        _fill_class(row, cursor, kind, cache)
    elif kind == "ENUM_DECL":
        _fill_enum(row, cursor)
    elif kind in ("TYPEDEF_DECL", "TYPE_ALIAS_DECL",
                  "TYPE_ALIAS_TEMPLATE_DECL"):
        _fill_alias(row, cursor)
    elif kind in ("VAR_DECL", "FIELD_DECL"):
        row["return_type"] = common.safe_attr(cursor.type, "spelling", "")
    return row

def _should_consider(cursor, kind, surface, config):
    if kind not in DECL_KINDS:
        return False
    if not cursor.spelling or not cursor.location.file:
        return False
    parts = _public_parts(cursor, config)
    qualname = common.qualified_name(parts, cursor.spelling)
    if common.allow_name(config, surface, qualname):
        return True
    if common.skip_symbol_name(cursor.spelling):
        return False
    if parts and common.skip_parts(parts, config.get("filters", {})):
        return False
    return True


def _root_file_ok(cursor, surface, config):
    parts = _public_parts(cursor, config)
    root = config.get("root", "std" if surface == "reference" else "cxx14")
    if parts:
        return parts[0] == root
    if surface != "reference":
        return False
    file_name = cursor.location.file.name.replace(os.sep, "/")
    return any(re.search(pat, file_name)
               for pat in config.get("global_file_patterns", []))


def _cursor_row(cursor, surface, inventory, patterns, cache, config):
    kind = _kind(cursor)
    if kind not in DECL_KINDS:
        return None
    if not cursor.spelling or not cursor.location.file:
        return None
    try:
        if not _root_file_ok(cursor, surface, config):
            return None
        if not _should_consider(cursor, kind, surface, config):
            return None
        if _is_member(kind) and not api_inventory._is_public(cursor):
            return None
        return _record(cursor, kind, surface, inventory, patterns, cache,
                       config)
    except Exception:  # noqa: BLE001 - 单个异常 cursor 不拖垮全量抽取
        return None


def _merge_row(rows, row, cursor):
    usr = row.get("usr") or "%s:%s:%s" % (row["source_file"], row["line"],
                                          row["name"])
    if usr not in rows:
        rows[usr] = row
        return
    old = rows[usr]
    old["redeclarations"] = old.get("redeclarations", 0) + 1
    for module in row.get("modules", []):
        if module not in old["modules"]:
            old["modules"].append(module)
    for header in row.get("include_headers", []):
        if header not in old["include_headers"]:
            old["include_headers"].append(header)
    if cursor.is_definition():
        definition = dict(row)
        definition["modules"] = old["modules"]
        definition["include_headers"] = old["include_headers"]
        definition["redeclarations"] = old["redeclarations"]
        rows[usr] = definition


def _assign_overloads(rows):
    counts = {}
    for row in rows:
        counts[row["overload_group"]] = counts.get(row["overload_group"], 0) + 1
    seen = {}
    for row in rows:
        group = row["overload_group"]
        seen[group] = seen.get(group, 0) + 1
        row["overload_ordinal"] = seen[group]
        row["group_size"] = counts[group]


def extract(repo, hub):
    """抽取一个 surface；返回 rows。hub 为共享配置字典。"""
    surface = hub["surface"]
    inventory = hub["inventory"]
    config = dict(hub.get("surface_config") or {})
    config["filters"] = inventory.get("filters") or {}
    config["_repo"] = repo
    tu = api_inventory._parse(repo, hub["includes"], hub["std"], surface,
                              hub["stdlib"])
    patterns = _module_patterns(inventory, surface,
                                config.get("module_files_extra"))
    cache = {}
    rows = {}
    for cursor in tu.cursor.walk_preorder():
        row = _cursor_row(cursor, surface, inventory, patterns, cache, config)
        if row:
            _merge_row(rows, row, cursor)
    result = sorted(rows.values(), key=common.sort_key)
    _assign_overloads(result)
    return result

def build_hub(repo, surface, inventory=None, config=None, std=None,
              includes=None):
    """构建一次抽取的共享配置；``std``/``includes`` 只作用于 reference 面。

    C++98 参考面通过 ``std="c++98"`` 与动态可编译头集合 ``includes`` 复用
    同一条抽取路径（模块映射/公开性/宏完全一致），target 面行为不变。
    """
    inventory = inventory or common.load_inventory(repo)
    config = config or common.load_surface_config(repo)
    defs = common.surface_cfg(config, surface)
    if surface == "reference":
        if includes is None:
            includes = sorted({h for spec in
                               (inventory.get("modules") or {}).values()
                               if spec and spec.get("std") for h in spec["std"]})
        std = std or "c++14"
        stdlib = "gcc64"
    else:
        includes = ["cxx14/cxx14.hpp"]
        std = "c++98"
        stdlib = None
    return {
        "surface": surface,
        "inventory": inventory,
        "config": dict(config.get("filters", {})),
        "surface_config": defs,
        "includes": includes,
        "std": std,
        "stdlib": stdlib,
    }
