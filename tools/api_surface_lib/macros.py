# -*- coding: utf-8 -*-
"""预处理器宏抽取：最终有效宏 + 定义来源 + 公开性过滤。"""

from __future__ import print_function

import os
import re
import shlex

from gate import proc as proc_mod

import api_inventory
from . import common, decl


def _clang():
    raw = os.environ.get("CXX", "clang++")
    try:
        parts = shlex.split(raw)
    except ValueError:
        parts = [raw]
    return parts[0] if parts else "clang++"


def _base_args(repo, surface, stdlib=None, std=None):
    args = ["-x", "c++-header", "-I" + os.path.join(repo, "include")]
    if surface == "reference":
        args += ["-std=" + (std or "c++14")]
        for key in ("gcc64_include", "gcc64_arch_include"):
            args += ["-isystem", os.path.join(repo, api_inventory._GCC64[key])]
        args.append("-nostdinc++")
        for path in api_inventory._system_includes():
            if "/c++/" in path or path.endswith("/include/c++"):
                continue
            args.append("-isystem" + path)
    else:
        args += ["-std=c++98"]
        for path in api_inventory._system_includes():
            args.append("-isystem" + path)
    return args


def _run(clang, args, source, mode):
    cmd = [clang] + args + ["-E", mode, "-"]
    try:
        result = proc_mod.run_input(cmd, source, timeout=600)
    except (OSError, proc_mod.TimeoutExpired) as exc:
        raise SystemExit("api_surface: 预处理失败（%s）" % exc)
    if result.returncode != 0:
        raise SystemExit("api_surface: 预处理失败（rc=%d）：%s"
                         % (result.returncode, result.stderr[-800:]))
    return result.stdout


# C++98 参考面必须显式补入的 GCC 6.4 头：
#   * new / stdexcept / typeinfo —— C++98 的 std 异常族（bad_alloc、
#     logic_error 全族、type_info、nothrow_t/new_handler）。C++14 参考面靠
#     <future>/<system_error> 等 C++11 头传递包含它们，C++98 模式没有这些头，
#     必须直接包含，否则 error 模块的 C++98 继承面会被假性判成 delta；
#   * stdint.h / stddef.h —— C/C++98 可用的 C 头；cstdint 在 libstdc++ 中要求
#     C++11（<cstdint> 直接 #error），但 stdint.h 的整型宏/全局 typedef 是 C++98
#     可用的 C99 设施，宏抽取按 C++98 同步时保留它们。
CXX98_EXTRA_HEADERS = ("new", "stdexcept", "typeinfo", "stdint.h", "stddef.h")


def _cxx98_candidate_headers(inventory):
    headers = set(CXX98_EXTRA_HEADERS)
    for spec in (inventory.get("modules") or {}).values():
        if spec and not spec.get("skip"):
            headers.update(spec.get("std") or [])
    return sorted(headers)


def _header_compiles(clang, args, header):
    """单个标准头能否在给定标准/头路径下独立通过语法检查。"""
    command = [clang] + list(args) + ["-fsyntax-only", "-"]
    try:
        result = proc_mod.run_input(command, "#include <%s>\n" % header,
                                    timeout=300)
    except (OSError, proc_mod.TimeoutExpired):
        return False
    return result.returncode == 0


def cxx98_header_set(repo, inventory, clang=None, probe=None):
    """GCC 6.4 头在 ``-std=c++98`` 下可纳入参考面的稳定子集（字典序）。

    动态探测而非硬编码 C++11 黑名单：结果由 vendored 头与编译器共同决定，
    可重复、可复现；``probe`` 可注入以便单测/自检不依赖真实 clang。
    """
    clang = clang or _clang()
    probe = probe or _header_compiles
    args = _base_args(repo, "reference", std="c++98")
    return [header for header in _cxx98_candidate_headers(inventory)
            if probe(clang, args, header)]


def _active_macros(text):
    active = {}
    for line in text.splitlines():
        if not line.startswith("#define "):
            continue
        body = line[8:]
        if not body:
            continue
        match = re.match(r"^([A-Za-z_]\w*)(\([^)]*\))?(.*)$", body)
        if not match:
            continue
        name = match.group(1)
        params = (match.group(2) or "").strip("()")
        value = (match.group(3) or "").strip()
        active[name] = {"params": params, "value": value}
    return active


def _unescape_path(value):
    r"""Decode clang line-marker filename escapes (\ooo UTF-8 bytes)."""
    out = bytearray()
    idx = 0
    while idx < len(value):
        char = value[idx]
        if char == "\\" and idx + 3 < len(value) and \
                value[idx + 1:idx + 4].isdigit():
            try:
                out.append(int(value[idx + 1:idx + 4], 8))
                idx += 4
                continue
            except ValueError:
                pass
        out.extend(char.encode("utf-8"))
        idx += 1
    return out.decode("utf-8", "replace")


def _definitions(text):
    definitions = {}
    current_file = ""
    current_line = 0
    lines = text.splitlines()
    idx = 0
    while idx < len(lines):
        line = lines[idx]
        marker = re.match(r'#\s+(\d+)\s+"([^"]+)"', line)
        if marker:
            current_line = int(marker.group(1))
            current_file = _unescape_path(marker.group(2))
            idx += 1
            continue
        if line.startswith("#define "):
            start_line = current_line
            raw = line
            while raw.endswith("\\") and idx + 1 < len(lines):
                idx += 1
                raw += "\n" + lines[idx]
            body = line[8:]
            parts = body.split("(", 1)[0].split()
            if parts:
                definitions[parts[0]] = {
                    "file": current_file,
                    "line": start_line,
                    "raw": raw,
                }
            current_line += raw.count("\n") + 1
            idx += 1
            continue
        current_line += 1
        idx += 1
    return definitions


def _module_headers(inventory, module, surface):
    spec = (inventory.get("modules") or {}).get(module) or {}
    return spec.get("std") if surface == "reference" else (spec.get("target") or [])


def _module_map(repo, surface, inventory, clang, args=None,
                allowed_headers=None):
    mapping = {}
    if surface == "target":
        return mapping
    allowed = set(allowed_headers) if allowed_headers is not None else None
    for module, spec in (inventory.get("modules") or {}).items():
        if not spec or not spec.get("std"):
            continue
        if allowed is not None and not set(spec["std"]) <= allowed:
            continue
        source = "".join("#include <%s>\n" % h for h in spec["std"])
        run_args = args if args is not None else _base_args(repo, surface)
        active = _active_macros(_run(clang, run_args, source, "-dM"))
        for name in active:
            mapping.setdefault(name, set()).add(module)
    return mapping


def _target_module(repo, inventory, file_name):
    rel = file_name.replace(os.sep, "/")
    prefix = os.path.join(repo, "include") .replace(os.sep, "/") + "/"
    if rel.startswith(prefix):
        rel = rel[len(prefix):]
    match = re.match(r"cxx14/([^/]+)/", rel)
    if match and match.group(1) in (inventory.get("modules") or {}):
        return match.group(1)
    base = os.path.basename(rel)
    if base == "version.hpp":
        return "version"
    if base == "cxx14.hpp":
        return "umbrella"
    for module, spec in (inventory.get("modules") or {}).items():
        if spec and base in [os.path.basename(h) for h in spec.get("target") or []]:
            return module
    return "unmapped"


def _public_macro(name, surface, config):
    if common.matches_any(name, config.get("macro_exclude", [])):
        return False
    if name.startswith("_") and not common.matches_any(
            name, config.get("macro_allow", [])):
        return False
    return True


def _macro_row(name, active_value, definition, module, modules, inventory,
               repo, surface):
    row = common.base_row(surface, module)
    value = (active_value or {}).get("value", "").strip()
    params = (active_value or {}).get("params", "").strip()
    raw = definition.get("raw", "")
    row.update({
        "kind": "macro",
        "name": name,
        "qualname": name,
        "macro_params": params,
        "macro_value": value,
        "signature": name + ("(" + params + ")" if params else ""),
        "modules": modules,
        "include_headers": [],
        "source_file": common.display_path(repo, definition.get("file", "")),
        "line": definition.get("line", 0),
        "usr": "macro:" + name,
        "declaration": raw,
        "overload_group": "macro|" + name,
        "visibility": "public",
    })
    return row


def _reference_modules(repo, inventory, file_name, module_map, name, extra=None):
    patterns = decl._module_patterns(inventory, "reference", extra)
    modules = decl._modules_for_file(repo, inventory, "reference", file_name,
                                     patterns)
    if modules:
        return modules
    base = os.path.basename(file_name.replace(os.sep, "/"))
    if base == "stdint.h":
        return ["cstdint"]
    if base in ("stddef.h", "__stddef_null.h", "__stddef_offsetof.h"):
        return ["cstddef"]
    if len(module_map.get(name, [])) == 1:
        return sorted(module_map[name])
    return ["unmapped"]


def _reference_origin_ok(repo, file_name, name, config):
    norm = file_name.replace(os.sep, "/")
    vendored = os.path.join(repo, "third_party", "gcc-6.4") \
        .replace(os.sep, "/")
    system = "/usr/include/" in norm or "/lib/clang/" in norm
    if not (norm.startswith(vendored) or system):
        return False
    if not system:
        return _public_macro(name, "reference", config)
    if os.path.basename(norm) not in config.get(
            "macro_system_files", ["stdint.h", "stddef.h"]):
        return False
    return (common.matches_any(name, config.get("macro_system_allow", []))
            and _public_macro(name, "reference", config))


def _macro_module(name, config):
    mapping = config.get("macro_module_prefixes", {})
    for prefix in sorted(mapping, key=len, reverse=True):
        if name.startswith(prefix):
            return mapping[prefix]
    return ""


def _module_for_target(repo, inventory, file_name):
    norm = file_name.replace(os.sep, "/")
    prefix = os.path.join(repo, "include", "cxx14").replace(os.sep, "/")
    if not norm.startswith(prefix):
        return None
    if "/detail/" in norm:
        return "detail"
    return _target_module(repo, inventory, file_name)


def _macro_row_from(name, active, definition, module, modules, inventory,
                    repo, surface):
    row = _macro_row(name, active[name], definition, module, modules,
                     inventory, repo=repo, surface=surface)
    row["include_headers"] = _module_headers(inventory, module, surface)
    if not row["include_headers"]:
        row["include_headers"] = ["cxx14/cxx14.hpp"]
    return row


def _macro_modules(name, file_name, surface, repo, inventory, module_map,
                   config):
    if surface == "reference":
        if not _reference_origin_ok(repo, file_name, name, config):
            return None
        return _reference_modules(repo, inventory, file_name, module_map, name,
                                   config.get("module_files_extra"))
    if not _public_macro(name, surface, config):
        return None
    module = _module_for_target(repo, inventory, file_name)
    if module is None:
        return None
    if module == "detail":
        module = _macro_module(name, config) or module
    return [module]


def extract(repo, surface, inventory, config, include_headers=None):
    """抽取一个 surface 的宏行；``include_headers`` 非空时按该头集合解析。

    C++98 参考面由调用方传入动态探测出的可编译头集合，宏抽取与声明抽取
    因此保持同一套 ``-std=c++98`` 口径（模块映射只对有全部头可编译的模块生效）。
    """
    clang = _clang()
    if surface == "reference":
        if include_headers is not None:
            includes = list(include_headers)
            args = _base_args(repo, surface, std="c++98")
        else:
            includes = sorted({h for spec in
                               (inventory.get("modules") or {}).values()
                               if spec and spec.get("std") for h in spec["std"]})
            args = _base_args(repo, surface)
        source = "".join("#include <%s>\n" % h for h in includes)
    else:
        source = "#include <cxx14/cxx14.hpp>\n"
        args = _base_args(repo, surface)
    active = _active_macros(_run(clang, args, source, "-dM"))
    definitions = _definitions(_run(clang, args, source, "-dD"))
    module_map = _module_map(repo, surface, inventory, clang, args=args,
                             allowed_headers=include_headers) \
        if surface == "reference" else {}

    rows = []
    for name in sorted(active):
        definition = definitions.get(name)
        if not definition:
            continue
        file_name = definition.get("file", "")
        if not file_name or file_name.startswith("<"):
            continue
        modules = _macro_modules(name, file_name, surface, repo, inventory,
                                 module_map, config)
        if not modules:
            continue
        module = modules[0]
        rows.append(_macro_row_from(name, active, definition, module, modules,
                                    inventory, repo, surface))
    return rows
