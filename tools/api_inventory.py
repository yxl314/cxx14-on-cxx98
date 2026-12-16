#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""API 清单提取（libclang AST → JSON）：本库 cxx14 公开面 vs C++14 标准库参考面。

背景
    覆盖率只证明「已实现代码被执行」，无法发现**漏声明的 API**；契约/分析文档
    是人工清单。本工具用 libclang 对同一组头做 AST 提取，产出可机读的符号清单，
    交给 `tools/api_diff.py` 做对账。

    提取粒度：
      * 命名空间级函数/函数模板/类/别名/变量/枚举/枚举项；
      * 类公开成员（构造/析构/成员函数/成员变量/嵌套 typedef/转换函数）；
      * 类的公开继承成员（沿 base class 递归合并，避免「实现放在基类里」
        被误报为漏 API；`tag: inherited` 标记来源）。

    参考面用宿主 libstdc++（`-std=c++14`）解析模块对应的标准头，只保留落在该
    模块头文件（`files` 正则）里的 `std` 声明；目标面用 `-std=c++98 -Iinclude`
    解析 `<cxx14/...>` 聚合头，取 `cxx14` 命名空间。内部名（`_`/`__` 前缀、
    全大写实现名、`detail` 段、匿名成员）与私有成员一律丢弃。

用法
    python3 tools/api_inventory.py --repo .                       # 全部模块
    python3 tools/api_inventory.py --repo . --module atomic       # 单模块
    python3 tools/api_inventory.py --repo . --surface target      # 只提目标面
    python3 tools/api_inventory.py --repo . --list-modules
退出码：0 = 成功；1 = 提取失败/有解析错误；2 = 用法或环境错误（缺 libclang）。
依赖：`pip install --user libclang`（Python 绑定，需本机 clang）。
"""
from __future__ import print_function

import argparse
import json
import os
import re
import sys

from gate import proc as proc_mod

try:
    import clang.cindex as _ci
except ImportError:  # pragma: no cover - 环境缺失
    _ci = None

_HERE = os.path.dirname(os.path.abspath(__file__))
_GCC64 = {"gcc64_include": "third_party/gcc-6.4/include/c++/6",
          "gcc64_arch_include":
              "third_party/gcc-6.4/include/aarch64-linux-gnu/c++/6"}
DEFAULT_CONFIG = os.path.join(_HERE, "config", "api_inventory.json")

_KIND_MAP = {
    "CLASS_DECL": "class",
    "CLASS_TEMPLATE": "class",
    "STRUCT_DECL": "class",
    "UNION_DECL": "class",
    "FUNCTION_DECL": "function",
    "FUNCTION_TEMPLATE": "function",
    "TYPEDEF_DECL": "alias",
    "TYPE_ALIAS_DECL": "alias",
    "TYPE_ALIAS_TEMPLATE_DECL": "alias",
    "USING_DECLARATION": "alias",
    "VAR_DECL": "variable",
    "ENUM_DECL": "enum",
    "ENUM_CONSTANT_DECL": "enumerator",
    "CXX_METHOD": "member",
    "CONSTRUCTOR": "member",
    "DESTRUCTOR": "member",
    "CONVERSION_FUNCTION": "member",
    "FIELD_DECL": "field",
}
_MEMBER_KINDS = ("member", "field")
_CLASS_KIND_NAMES = ("CLASS_DECL", "CLASS_TEMPLATE", "STRUCT_DECL", "UNION_DECL")
_UPPER_RE = re.compile(r"^[A-Z][A-Z0-9_]*$")
_TEMPLATE_RE = re.compile(r"<.*>$")


def _kind_name(cursor):
    try:
        return cursor.kind.name
    except Exception:  # pragma: no cover - 新 libclang 新增 kind 与 Python 绑定不匹配
        return None


def _load_json(path):
    with open(path, "r", encoding="utf-8") as handle:
        return json.load(handle)


_LIBCLANG_ENV = "CXX14_LIBCLANG"
# 报告基线固定为 libclang 18.1.1（见 tools/README.md）；优先 18，避免新版
# clang_getTypeSpelling 的模板参数拼写差异造成 report check 假陈旧。
_LIBCLANG_CANDIDATES = (
    "/usr/lib/x86_64-linux-gnu/libclang-18.so.18",
    "/usr/lib/x86_64-linux-gnu/libclang-21.so.21",
    "/usr/lib/llvm-21/lib/libclang-21.so.21",
    "/usr/lib/x86_64-linux-gnu/libclang-22.so.22",
)


_LIBCLANG_READY = [False]


def _configure_libclang():
    if _LIBCLANG_READY[0]:
        return ""
    candidates = []
    override = os.environ.get(_LIBCLANG_ENV, "").strip()
    if override:
        candidates.append(override)
    candidates.extend(_LIBCLANG_CANDIDATES)
    for path in candidates:
        if os.path.exists(path):
            _ci.Config.set_library_file(path)
            _LIBCLANG_READY[0] = True
            return path
    _LIBCLANG_READY[0] = True
    return ""


def _require_libclang():
    if _ci is None:
        print("ERROR: 未安装 libclang Python 绑定；请 `pip install --user libclang`",
              file=sys.stderr)
        raise SystemExit(2)
    _configure_libclang()


def _system_includes(stdlib=None):
    """取得 clang++ 的系统 include 路径（libclang 不会自动带上头文件搜索路径）。"""
    cmd = [os.environ.get("CXX", "clang++")]
    if stdlib:
        cmd.append("-stdlib=" + stdlib)
    cmd += ["-E", "-x", "c++", "-", "-v"]
    result = proc_mod.run_capture(cmd, timeout=None, input_text="")
    paths, started = [], False
    for line in result.stderr.splitlines():
        if "search starts here:" in line:
            started = True
            continue
        if "End of search list." in line:
            break
        if started:
            path = line.strip().replace(" (framework directory)", "")
            if path:
                paths.append(path)
    return paths


# 非 Linux 宿主（如 macOS 门禁机）解析 vendored GCC 6.4 参考面时，libstdc++ 头
# 依赖 Linux glibc/内核头；通过环境变量注入额外的 -isystem 目录（os.pathsep
# 分隔，首项可为 features.h shim）。仅作用于 gcc64 参考面；目标面仍用宿主头。
_REF_INCLUDES_ENV = "CXX14_API_REF_INCLUDES"


def _ref_extra_includes():
    raw = os.environ.get(_REF_INCLUDES_ENV, "")
    return [path for path in raw.split(os.pathsep) if path]


def _parse(repo, includes, std, tag, stdlib=None):
    prefix = "api_inventory_%s" % tag
    src = "".join("#include <%s>\n" % h for h in includes)
    args = ["-x", "c++-header", "-std=" + std, "-fsyntax-only",
            "-I" + os.path.join(repo, "include")]
    if stdlib == "gcc64":
        for key in ("gcc64_include", "gcc64_arch_include"):
            args += ["-isystem", os.path.join(repo, _GCC64[key])]
        # 额外参考头（glibc/内核头）必须排在 vendored C++ 头之后：libstdc++ 的
        # <cstdlib>/<cstring>/<cstdint> 等用 #include_next 取 C 头，只有排在其后
        # 才能被 include_next 命中；同时仍排在宿主系统头之前。
        for path in _ref_extra_includes():
            args.append("-isystem" + path)
        args.append("-nostdinc++")
        for path in _system_includes():
            if "/c++/" in path or path.endswith("/include/c++"):
                continue
            args.append("-isystem" + path)
    else:
        if stdlib:
            args.append("-stdlib=" + stdlib)
        for path in _system_includes(stdlib):
            args.append("-isystem" + path)
    index = _ci.Index.create()
    tu = index.parse(prefix + ".cpp", args=args,
                     unsaved_files=[(prefix + ".cpp", src)],
                     options=_ci.TranslationUnit.PARSE_SKIP_FUNCTION_BODIES)
    errors = [d for d in tu.diagnostics if d.severity >= 3]
    if errors:
        for diag in errors[:5]:
            print("ERROR: %s:%s: %s" % (diag.location.file, diag.location.line,
                                        diag.spelling), file=sys.stderr)
        raise SystemExit(1)
    return tu


def _parent_parts(cursor):
    parts = []
    parent = cursor.semantic_parent
    class_kinds = [_ci.CursorKind.NAMESPACE, _ci.CursorKind.CLASS_DECL,
                   _ci.CursorKind.CLASS_TEMPLATE, _ci.CursorKind.STRUCT_DECL,
                   _ci.CursorKind.UNION_DECL, _ci.CursorKind.ENUM_DECL]
    # 类模板偏特化里的构造函数/Lambda 等 cursor 的 semantic_parent 是
    # CLASS_TEMPLATE_PARTIAL_SPECIALIZATION；不把它算进父链会把构造/成员
    # 误报成命名空间级函数（例如 std::promise<_Res&>、std::tuple<...>）。
    partial = getattr(_ci.CursorKind,
                      "CLASS_TEMPLATE_PARTIAL_SPECIALIZATION", None)
    if partial is not None:
        class_kinds.append(partial)
    class_kinds = tuple(class_kinds)
    while parent is not None:
        try:
            parent_kind = parent.kind
        except Exception:  # pragma: no cover
            break
        if parent_kind == _ci.CursorKind.TRANSLATION_UNIT:
            break
        if parent_kind in class_kinds and parent.spelling:
            parts.append(parent.spelling)
        parent = parent.semantic_parent
    parts.reverse()
    return parts


def _skip_symbol_name(name):
    if not name or name.startswith("_") or name.startswith("("):
        return True
    if _UPPER_RE.match(name) or "anonymous" in name or "unnamed" in name:
        return True
    return " at " in name


def _skip_parts(parts, filters):
    prefixes = tuple(filters.get("skip_segment_prefixes", ["_", "__"]))
    exact = set(filters.get("skip_segments", ["detail"]))
    for seg in parts:
        if not seg or seg.startswith(prefixes) or seg in exact:
            return True
        if _UPPER_RE.match(seg) or "anonymous" in seg:
            return True
    return False


def _signature(cursor, kind):
    if kind not in ("function", "member"):
        return ""
    try:
        params = ",".join(arg.type.spelling for arg in cursor.get_arguments())
        result = cursor.result_type.spelling
    except Exception:  # pragma: no cover - 个别 cursor 无参数信息
        return ""
    return "%s(%s)" % (result, params)


def _is_public(cursor):
    try:
        access = cursor.access_specifier
    except Exception:  # pragma: no cover
        return True
    return access in (_ci.AccessSpecifier.PUBLIC, _ci.AccessSpecifier.INVALID)


def _file_allowed(path, patterns):
    return (not patterns) or any(re.search(pat, path) for pat in patterns)


def _base_names(cursor):
    bases = []
    for child in cursor.get_children():
        if _kind_name(child) == "CXX_BASE_SPECIFIER":
            try:
                bases.append(child.type.spelling)
            except Exception:  # pragma: no cover
                pass
    return bases


def _norm_base(name):
    name = name.replace("std::", "").replace("cxx14::", "")
    name = _TEMPLATE_RE.sub("", name)
    return name.split("::")[-1]


def _collect_class_decls(tu, root_ns):
    classes = {}
    for cursor in tu.cursor.walk_preorder():
        if _kind_name(cursor) not in _CLASS_KIND_NAMES or not cursor.spelling:
            continue
        if not cursor.location.file:
            continue
        parts = _parent_parts(cursor)
        if not parts or parts[0] != root_ns:
            continue
        qualname = "::".join(parts + [cursor.spelling])
        entry = classes.setdefault(qualname, {"bases": [], "members": [],
                                              "file": cursor.location.file.name,
                                              "line": cursor.location.line})
        entry["bases"] = _base_names(cursor)
    return classes


def _collect_class_members(tu, root_ns, classes):
    for cursor in tu.cursor.walk_preorder():
        kind = _KIND_MAP.get(_kind_name(cursor))
        if kind not in _MEMBER_KINDS or not cursor.spelling:
            continue
        if not cursor.location.file or not _is_public(cursor):
            continue
        parts = _parent_parts(cursor)
        if len(parts) < 2 or parts[0] != root_ns:
            continue
        qualname = "::".join(parts)
        if qualname in classes:
            classes[qualname]["members"].append({
                "name": cursor.spelling, "kind": kind,
                "signature": _signature(cursor, kind)})
    return classes


def _collect_classes(tu, root_ns):
    classes = _collect_class_decls(tu, root_ns)
    return _collect_class_members(tu, root_ns, classes)


def _resolve_base(base_name, class_map, prefix):
    short = _norm_base(base_name)
    candidates = [q for q in class_map if _norm_base(q) == short]
    if not candidates:
        candidates = [q for q in class_map if q.endswith("::" + short)]
    if not candidates:
        return None
    if prefix and len(candidates) > 1:
        same = [q for q in candidates if q.startswith(prefix + "::")]
        candidates = same or candidates
    return sorted(candidates)[0]


def _inherited_members(qualname, class_map, prefix, depth=0, seen=None):
    if depth > 6:
        return []
    seen = set(seen or ())
    if qualname in seen:
        return []
    seen.add(qualname)
    entry = class_map.get(qualname)
    if not entry:
        return []
    members = list(entry["members"])
    for base in entry["bases"]:
        resolved = _resolve_base(base, class_map, prefix)
        if resolved:
            members.extend(_inherited_members(resolved, class_map, prefix,
                                              depth + 1, seen))
    return members


def _strip_inline_parts(parts, inline_ns):
    if len(parts) > 1 and parts[1] in inline_ns:
        return [parts[0]] + parts[2:]
    return parts


def _public_class_symbols(classes, filters, file_patterns, prefix, inline_ns=()):
    symbols = {}
    for qualname, entry in classes.items():
        parts = _strip_inline_parts(qualname.split("::"), inline_ns)
        if _skip_parts(parts, filters):
            continue
        if not _file_allowed(entry["file"], file_patterns):
            continue
        shown = "::".join(parts)
        symbols[(shown, "class", "")] = _symbol(shown, "class", "", entry)
        for member in _inherited_members(qualname, classes, prefix):
            name = member["name"]
            if _skip_symbol_name(name):
                continue
            full = shown + "::" + name
            key = (full, member["kind"], member["signature"])
            symbols[key] = _symbol(full, member["kind"], member["signature"],
                                   entry, inherited=True)
    return symbols


def _public_namespace_symbols(tu, root_ns, filters, file_patterns, inline_ns=()):
    symbols = {}
    for cursor in tu.cursor.walk_preorder():
        kind = _KIND_MAP.get(_kind_name(cursor))
        if kind is None or kind in _MEMBER_KINDS or not cursor.spelling:
            continue
        if not cursor.location.file or not _file_allowed(
                cursor.location.file.name, file_patterns):
            continue
        parts = _strip_inline_parts(_parent_parts(cursor), inline_ns)
        if not parts or parts[0] != root_ns:
            continue
        if _skip_symbol_name(cursor.spelling):
            continue
        full_parts = parts + [cursor.spelling]
        if _skip_parts(full_parts, filters):
            continue
        qualname = "::".join(full_parts)
        signature = _signature(cursor, kind)
        symbols[(qualname, kind, signature)] = _symbol(qualname, kind, signature,
                                                       cursor)
    return symbols


def _public_symbols(tu, root_ns, filters, file_patterns, inline_ns=()):
    classes = _collect_classes(tu, root_ns)
    symbols = _public_class_symbols(classes, filters, file_patterns, root_ns,
                                    inline_ns)
    symbols.update(_public_namespace_symbols(tu, root_ns, filters, file_patterns,
                                            inline_ns))
    return [symbols[key] for key in sorted(symbols)]


def _symbol(qualname, kind, signature, cursor_or_entry, inherited=False):
    if hasattr(cursor_or_entry, "location"):
        file_name = cursor_or_entry.location.file.name
        line = cursor_or_entry.location.line
    else:
        file_name = ""
        line = 0
    return {"qualname": qualname, "kind": kind, "signature": signature,
            "file": file_name, "line": line, "inherited": inherited}


def _assert_gcc64_reference(symbols, repo, module):
    """门禁参考面必须来自仓库内 vendored GCC 6.4（C 库头除外）。"""
    root = os.path.join(repo, "third_party", "gcc-6.4")
    for sym in symbols:
        path = sym.get("file", "")
        if not path or path.startswith(root) or "/usr/include" in path:
            continue
        print("ERROR: %s 参考符号 %s 不来自 vendored GCC 6.4：%s" % (
            module, sym["qualname"], path), file=sys.stderr)
        raise SystemExit(2)


def _surface(cfg, module, repo, surface):
    spec = cfg["modules"][module]
    stdlib = None
    if not spec or spec.get("skip"):
        return None
    if surface == "reference":
        if not spec.get("std"):
            return None
        std = cfg["reference"]["std"]
        stdlib = cfg["reference"].get("stdlib")
        includes = spec["std"]
        patterns = spec.get("files", [])
        tag = module + "_ref"
        root_ns = cfg["reference"]["namespace"]
    else:
        if not spec.get("target"):
            return None
        std = cfg["target"]["std"]
        includes = spec["target"]
        patterns = _target_patterns(module, includes)
        tag = module + "_target"
        root_ns = cfg["target"]["namespace"]
    tu = _parse(repo, includes, std, tag, stdlib)
    inline = tuple(cfg["reference"].get("inline_namespaces", ())) \
        if surface == "reference" else ()
    symbols = _public_symbols(tu, root_ns, cfg["filters"], patterns, inline)
    if surface == "reference":
        _assert_gcc64_reference(symbols, repo, module)
        import fnmatch as _fn
        excl = cfg.get("reference_exclude", [])
        symbols = [sym for sym in symbols
                   if not any(_fn.fnmatchcase(sym["qualname"].split("::")[-1], pat)
                              for pat in excl)]
    return symbols


def _target_patterns(module, includes):
    patterns = []
    for header in includes:
        rel = header.replace("cxx14/", "", 1)
        if "/" in rel:
            patterns.append("include/cxx14/" + module + "/")
        else:
            patterns.append("include/cxx14/" + os.path.basename(header) + "$")
    # 公开实体可能声明在 detail 头内（namespace cxx14 直接可见，如算法实现）；
    # 允许 detail 文件参与目标面收集，避免把「实现放在 detail」误报为漏 API。
    patterns.append("include/cxx14/detail/")
    return patterns


def _write_json(path, payload):
    os.makedirs(os.path.dirname(os.path.abspath(path)), exist_ok=True)
    with open(path, "w", encoding="utf-8", newline="") as handle:
        json.dump(payload, handle, ensure_ascii=False, indent=1)


def _parse_args(argv):
    parser = argparse.ArgumentParser(description="API 清单提取（libclang AST）")
    parser.add_argument("--repo", default=".", help="仓库根目录")
    parser.add_argument("--config", default=DEFAULT_CONFIG, help="模块/过滤配置")
    parser.add_argument("--module", action="append", default=[],
                        help="只处理指定模块（可重复；默认全部）")
    parser.add_argument("--surface", choices=("reference", "target", "all"),
                        default="all", help="提取哪一面（默认 both）")
    parser.add_argument("--out-dir", default=os.path.join("data", "api"),
                        help="输出目录（相对 --repo，默认 data/api）")
    parser.add_argument("--list-modules", action="store_true",
                        help="列出配置中的模块后退出")
    parser.add_argument("--umbrella", action="store_true",
                        help="只提取伞头 <cxx14/cxx14.hpp> 的全局目标面")
    return parser.parse_args(argv)


def _run_umbrella(cfg, repo, out_dir):
    tu = _parse(repo, ["cxx14/cxx14.hpp"], "c++98", "umbrella")
    symbols = _public_symbols(tu, cfg["target"]["namespace"], cfg["filters"],
                              ["include/cxx14/"])
    path = os.path.join(out_dir, "umbrella-target.json")
    _write_json(path, {"module": "__umbrella__", "surface": "target",
                       "count": len(symbols), "symbols": symbols})
    print("%-12s %-9s %4d -> %s" % ("umbrella", "target", len(symbols), path))


def _run_surfaces(cfg, modules, repo, surfaces, out_dir):
    for surface in surfaces:
        for module in modules:
            try:
                symbols = _surface(cfg, module, repo, surface)
            except SystemExit as exc:
                return int(exc.code or 1)
            if symbols is None:
                if surface == "reference":
                    print("%-12s reference: SKIP（本库扩展，无标准参考面）" % module)
                continue
            path = os.path.join(out_dir, "%s-%s.json" % (module, surface))
            payload = {"module": module, "surface": surface,
                       "count": len(symbols), "symbols": symbols}
            _write_json(path, payload)
            print("%-12s %-9s %4d -> %s" % (module, surface, len(symbols), path))
    return 0


def _resolve_modules(cfg, requested):
    selected = requested or sorted(cfg["modules"])
    unknown = [name for name in selected if name not in cfg["modules"]]
    if unknown:
        print("ERROR: 未知模块 %s" % ",".join(unknown), file=sys.stderr)
        return None
    return selected


def main(argv=None):
    args = _parse_args(argv or sys.argv[1:])
    repo = os.path.abspath(args.repo)
    cfg = _load_json(args.config)
    if args.list_modules:
        for name in sorted(cfg["modules"]):
            kind = "extension" if cfg["modules"][name] is None else "standard"
            print("%-12s %s" % (name, kind))
        return 0
    _require_libclang()
    modules = _resolve_modules(cfg, args.module)
    if modules is None:
        return 2
    out_dir = os.path.join(repo, args.out_dir)
    if args.umbrella:
        _run_umbrella(cfg, repo, out_dir)
        return 0
    surfaces = ("reference", "target") if args.surface == "all" else (args.surface,)
    return _run_surfaces(cfg, modules, repo, surfaces, out_dir)


if __name__ == "__main__":
    sys.exit(main())
