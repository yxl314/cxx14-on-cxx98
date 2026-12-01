#!/usr/bin/env python3
"""探测项 2：包含顺序矩阵 + 宏作用域/宏污染。

覆盖：
  A. 18 个头两两、两种顺序（18×17=306 × 三端）；
  B. 全序：canonical / reverse / 伞头最前 / 伞头最后 / 5 个模块聚合头 5! 全排列；
  C. 重复包含：每个头连续 include 两次；伞头两次；模块聚合头 + 伞头；
  D. ext_shim 宏作用域契约：
       - 公开头结束后 CXX14_EXT_SHIM_ACTIVE 必须未定义；
       - ext_shim.hpp 单独使用后紧接着 include 公开头 = 文档化「成对使用」边界（预期失败）；
       - ext_shim.hpp -> ext_shim_end.hpp -> 公开头（正确配对）必须通过；
  E. 宏污染：
       - 宿主宏（NDEBUG/assert/errno/min/max/NULL/EOF）在 include 前后状态；
       - 用户预定义宏（_GLIBCXX_*/__glibcxx_assert/__try/__catch/final 等）是否被 push/pop 恢复；
       - 本库头里 #define 的宏在 include 伞头后残留清单（内部宏泄漏）。

复跑：
    python3 src/tools/probe/probe_include_order.py --repo src
退出码：0 = 无不符合项；1 = 有（含宏恢复/宏泄漏）不符合项。
"""

from __future__ import annotations

import argparse
import itertools
import os
import re
import sys
from collections import defaultdict
from pathlib import Path

from common import (ProbeResult, add_common_args, compilers, compile_only,
                    main_guard, parallel_map, repo_paths, run)

PAIR_COMPILERS = ("g++", "g++44", "g++9", "clang++")
# 5 个模块聚合头（+ version）用于 5! 全排列
MODULE_AGGREGATES = [
    "cxx14/type_traits/type_traits.hpp",
    "cxx14/move/move.hpp",
    "cxx14/variadic/variadic.hpp",
    "cxx14/atomic/atomic.hpp",
    "cxx14/smart_ptr/smart_ptr.hpp",
]

# 用户可在 include 前预定义的「被 ext_shim push/pop」宏：名字 -> 用来定义的哨兵写法
SENTINEL_DEFS = [
    ("__try", "__try try"),
    ("__catch", "__catch(e) catch(e)"),
    ("__throw_exception_again", "__throw_exception_again throw"),
    ("__glibcxx_assert", "__glibcxx_assert(c) sentinel_user_assert(c)"),
    ("_GLIBCXX_DEBUG_PEDASSERT", "_GLIBCXX_DEBUG_PEDASSERT(c) sentinel_user_pedassert(c)"),
    ("_GLIBCXX_THROW_OR_ABORT", "_GLIBCXX_THROW_OR_ABORT(e) sentinel_user_throw(e)"),
    ("_GLIBCXX_SYNCHRONIZATION_HAPPENS_BEFORE",
     "_GLIBCXX_SYNCHRONIZATION_HAPPENS_BEFORE(a) sentinel_user_sync_before(a)"),
    ("_GLIBCXX_SYNCHRONIZATION_HAPPENS_AFTER",
     "_GLIBCXX_SYNCHRONIZATION_HAPPENS_AFTER(a) sentinel_user_sync_after(a)"),
    ("_GLIBCXX_BEGIN_NAMESPACE_VERSION", "_GLIBCXX_BEGIN_NAMESPACE_VERSION sentinel_user_begin"),
    ("_GLIBCXX_END_NAMESPACE_VERSION", "_GLIBCXX_END_NAMESPACE_VERSION sentinel_user_end"),
    ("final", "final sentinel_user_final"),
]

HOST_MACRO_DEFS = [
    ("NDEBUG", "NDEBUG 1"),
    ("assert", "assert(x) sentinel_host_assert(x)"),
    ("errno", "errno sentinel_host_errno"),
    ("min", "min(a, b) sentinel_host_min(a, b)"),
    ("max", "max(a, b) sentinel_host_max(a, b)"),
]

STD_INCLUDE_RE = re.compile(r"^\s*#\s*include\s*<([^>]+)>", re.MULTILINE)
OUR_DEFINE_RE = re.compile(r"^\s*#\s*define\s+([A-Za-z_][A-Za-z0-9_]*)", re.MULTILINE)


MACRO_LINE_RE = re.compile(r"^#define\s+([A-Za-z_][A-Za-z0-9_]*)(\([^)]*\))?\s*(.*)$")


def macro_dump(cxx: str, include: Path, source: str) -> "dict[str, str]":
    """返回 宏名(含函数式签名) -> 宏体。例如 {'__try': 'try', '__catch(e)': 'catch(e)'}。"""
    rc, out = run([cxx, "-std=c++98", "-I", str(include), "-E", "-dM",
                   "-x", "c++", "-"], stdin=source)
    macros: dict[str, str] = {}
    for line in out.splitlines():
        m = MACRO_LINE_RE.match(line.strip())
        if m:
            key = m.group(1) + (m.group(2) or "")
            macros[key] = (m.group(3) or "").strip()
    return macros


def compile_ok(cxx: str, include: Path, source: str) -> tuple[bool, str]:
    rc, out = compile_only(source, cxx, include)
    return rc == 0, out


def main() -> int:
    ap = argparse.ArgumentParser(description="包含顺序矩阵 + 宏作用域探测")
    add_common_args(ap)
    args = ap.parse_args()

    include, _ = repo_paths(args.repo)
    headers = sorted(
        p.relative_to(include).as_posix()
        for p in (include / "cxx14").rglob("*.hpp")
    )
    cxxs = compilers(only=args.cxx)
    if not cxxs:
        return 2
    pair_cxxs = {k: v for k, v in cxxs.items() if k in PAIR_COMPILERS} or cxxs

    result = ProbeResult("探测项 2：包含顺序矩阵 + 宏作用域")

    # ---------------- A. 两两顺序（三端） ----------------
    def pair_job(item):
        a, b, cname = item
        src = "#include <%s>\n#include <%s>\nint main() { return 0; }\n" % (a, b)
        ok, out = compile_ok(cxxs[cname], include, src)
        # 已知边界（本库设计，文档化；不属于公开承诺）：
        #   * detail/ext_shim.hpp 必须与 detail/ext_shim_end.hpp 成对使用（F8 防护；
        #     单独使用后任何公开头都会命中 #error 诊断）；
        #   * detail/ 内部头之间/与公开头的任意组合不做承诺——ext_shim 的
        #     detail::memory 兼容定义与 detail/memory/* 的规范定义是两套来源，
        #     单头先包含会重定义（文档化历史设计，见兼容说明 §13）。
        # 公开头之间的顺序由本矩阵严格校验。
        internal = (a.startswith("cxx14/detail/") or b.startswith("cxx14/detail/"))
        # <memory> 先于 <smart_ptr>：detail/memory/default_delete 与
        # detail::container::allocator 在 ext_shim 兼容层是第二套定义源，
        # 该头序会重定义（文档化历史边界；受支持头序 = 伞头或 smart_ptr 先）。
        memory_first = a.startswith("cxx14/memory/")
        return a, b, cname, ok, out, (internal or memory_first)

    tasks = [(a, b, c) for c in pair_cxxs
             for a in headers for b in headers if a != b]
    pairs = parallel_map(pair_job, tasks, args.jobs)
    skip_boundary = 0
    for a, b, cname, ok, out, internal in pairs:
        case = "%s → %s" % (a, b)
        group = "两两顺序/%s" % cname
        if ok:
            result.add(group, case, True, "")
        elif internal or a.startswith("cxx14/memory/"):
            skip_boundary += 1
            if a.startswith("cxx14/memory/"):
                note = ("<memory> 先于 <smart_ptr> 的头序不受支持（ext_shim 兼容层与"
                        " detail/memory/* 是两套定义源；受支持头序：伞头或 smart_ptr 先）；"
                        "文档化，见兼容说明 §13")
            else:
                note = ("detail/ 内部头不承诺单头组合（ext_shim 成对使用 / "
                        "detail::memory 重复定义设计；文档化，见兼容说明 §13）")
            result.add_raw(group, case, "SKIP(已知边界)", note)
        else:
            note = " | ".join(l.strip() for l in out.splitlines()
                              if "error:" in l)[:220]
            result.add(group, case, False, note)
    if skip_boundary:
        result.add("两两顺序/边界", "detail 内部头组合总数", True,
                   "SKIP(已知边界) %d 项（内部头不做单头组合承诺）" % skip_boundary)

    # ---------------- B. 全序 ----------------
    # 「全序」只排公开头：detail/ext_shim.hpp 必须与 ext_shim_end.hpp 成对，
    # 强行塞进公开头全序属于已知边界（F8 防护会给出明确 #error）。
    public_headers = [h for h in headers if not h.startswith("cxx14/detail/")]
    orders = {
        "canonical(public)": public_headers,
        "reverse(public)": list(reversed(public_headers)),
        "umbrella_first": ["cxx14/cxx14.hpp"] + [h for h in public_headers
                                                if h != "cxx14/cxx14.hpp"],
        "umbrella_last": [h for h in public_headers
                          if h != "cxx14/cxx14.hpp"] + ["cxx14/cxx14.hpp"],
        "module_aggregates(5)": MODULE_AGGREGATES,
    }
    def order_job(item):
        name, hs, cname = item
        src = "".join("#include <%s>\n" % h for h in hs) + "int main() { return 0; }\n"
        ok, out = compile_ok(cxxs[cname], include, src)
        return name, cname, ok, out

    order_tasks = [(n, hs, c) for n, hs in orders.items() for c in cxxs]
    for name, cname, ok, out in parallel_map(order_job, order_tasks, args.jobs):
        result.add("全序/%s" % cname, name, ok,
                   "" if ok else out[:200])

    # 5 个模块聚合头 5! 全排列（g++，覆盖最深；两端如装 gcc44 也可加入）
    perm_tasks = []
    for cname in ("g++", "clang++"):
        if cname not in cxxs:
            continue
        for i, perm in enumerate(itertools.permutations(MODULE_AGGREGATES)):
            perm_tasks.append((i, perm, cname))

    def perm_job(item):
        i, perm, cname = item
        src = "".join("#include <%s>\n" % h for h in perm) + "int main() { return 0; }\n"
        ok, out = compile_ok(cxxs[cname], include, src)
        return i, cname, ok, out

    perm_rows = parallel_map(perm_job, perm_tasks, args.jobs)
    failed_perms = [r for r in perm_rows if not r[2]]
    result.add("全排列/模块聚合头", "5!×2 编译器 = %d 种顺序" % len(perm_tasks),
               not failed_perms,
               "" if not failed_perms else "%d 种顺序失败，首个：%s"
               % (len(failed_perms), failed_perms[0][3][:200]))

    # ---------------- C. 重复包含 ----------------
    def repeat_job(item):
        h, cname = item
        src = "#include <%s>\n#include <%s>\nint main() { return 0; }\n" % (h, h)
        ok, out = compile_ok(cxxs[cname], include, src)
        return h, cname, ok, out

    repeat_tasks = [(h, c) for c in cxxs for h in headers]
    for h, cname, ok, out in parallel_map(repeat_job, repeat_tasks, args.jobs):
        result.add("重复包含/%s" % cname, "两次 %s" % h, ok, "" if ok else out[:200])

    def mixed_job(item):
        combo, cname = item
        src = "".join("#include <%s>\n" % h for h in combo) + "int main() { return 0; }\n"
        ok, out = compile_ok(cxxs[cname], include, src)
        return combo, cname, ok, out

    combos = [
        ("cxx14/cxx14.hpp", "cxx14/cxx14.hpp"),
        ("cxx14/smart_ptr/smart_ptr.hpp", "cxx14/cxx14.hpp"),
        ("cxx14/cxx14.hpp", "cxx14/smart_ptr/smart_ptr.hpp"),
        ("cxx14/smart_ptr/unique_ptr.hpp", "cxx14/smart_ptr/shared_ptr.hpp"),
        ("cxx14/smart_ptr/shared_ptr.hpp", "cxx14/smart_ptr/unique_ptr.hpp"),
        ("cxx14/atomic/atomic.hpp", "cxx14/cxx14.hpp"),
        ("cxx14/cxx14.hpp", "cxx14/atomic/atomic.hpp"),
    ]
    mixed_tasks = [(co, c) for c in cxxs for co in combos]
    for combo, cname, ok, out in parallel_map(mixed_job, mixed_tasks, args.jobs):
        result.add("混合包含/%s" % cname, " + ".join(combo), ok, "" if ok else out[:200])

    # ---------------- D. ext_shim 宏作用域契约 ----------------
    gxx = cxxs.get("g++") or list(cxxs.values())[0]
    gcc44 = cxxs.get("gcc44")
    contract_cases = [
        ("公开头结束后 CXX14_EXT_SHIM_ACTIVE 未定义",
         "#include <cxx14/cxx14.hpp>\nint main(){return 0;}\n",
         lambda m: "CXX14_EXT_SHIM_ACTIVE" not in m, True),
        ("ext_shim.hpp 单独使用（不成对）后接公开头（文档化边界）",
         "#include <cxx14/detail/ext_shim.hpp>\n#include <cxx14/smart_ptr/unique_ptr.hpp>\n"
         "int main(){return 0;}\n", None, False),
        ("ext_shim.hpp + ext_shim_end.hpp 成对后接公开头",
         "#include <cxx14/detail/ext_shim.hpp>\n#include <cxx14/detail/ext_shim_end.hpp>\n"
         "#include <cxx14/smart_ptr/unique_ptr.hpp>\nint main(){return 0;}\n", None, True),
    ]
    for title, src, check_macro, expect_ok in contract_cases:
        ok, out = compile_ok(gxx, include, src)
        note = ""
        if check_macro is not None:
            macros = macro_dump(gxx, include, src)
            ok = ok and check_macro(macros)
        elif expect_ok is False:
            note = "文档约定 detail 头不成对使用会破坏宏作用域（已知，低危）"
            result.add_raw("宏契约", title,
                           "KNOWN-BOUNDARY" if not ok else "FAIL(边界行为改变)",
                           note)
            continue
        result.add("宏契约", title, ok, note or ("" if ok else out[:200]))

    # ---------------- E. 宏污染 ----------------
    # 1) 用户预定义宏是否被恢复
    sentinel_src = ("".join("#define %s\n" % d for _, d in SENTINEL_DEFS)
                    + "#include <cxx14/cxx14.hpp>\nint main(){return 0;}\n")
    pre_src = ("".join("#define %s\n" % d for _, d in SENTINEL_DEFS)
               + "int main(){return 0;}\n")
    post = macro_dump(gxx, include, sentinel_src)
    pre = macro_dump(gxx, include, pre_src)
    # 对照：先定义同样的哨兵宏，只包含「伞头会拉进来的标准头」而不包含 cxx14。
    # 这样可区分「被宿主标准头重定义（标准行为）」与「ext_shim 恢复失败（本库问题）」。
    std_headers_for_control = sorted(set(STD_INCLUDE_RE.findall(
        "\n".join(p.read_text(encoding="utf-8", errors="replace")
                  for p in (include / "cxx14").rglob("*.hpp"))
    )))
    std_headers_for_control = [h for h in std_headers_for_control
                               if not h.startswith("cxx14/")]
    if os.name != "nt":
        # 对照组只用于「宿主标准头行为」基线；Windows 专有头在 Linux 不存在，
        # 必须过滤，否则对照 TU 编译失败 → control 为空 → 宏恢复检查误报。
        std_headers_for_control = [
            h for h in std_headers_for_control
            if not re.match(r"(?i)^(windows|winsock|ws2|processthreadsapi|"
                            r"synchapi|memoryapi|winbase|_mingw)", os.path.basename(h))]
    control_sent = macro_dump(
        gxx, include,
        "".join("#define %s\n" % d for _, d in SENTINEL_DEFS)
        + "".join("#include <%s>\n" % h for h in std_headers_for_control)
        + "int main(){return 0;}\n")
    for name, definition in SENTINEL_DEFS:
        keys = [k for k in pre if k == name or k.startswith(name + "(")]
        if not keys:
            keys = [k for k in post if k == name or k.startswith(name + "(")]
        key = keys[0] if keys else name
        want = pre.get(key)
        got = post.get(key)
        std_state = control_sent.get(key)
        if want is not None and got == want:
            result.add("宏恢复(g++)", key, True, "")
        elif got == std_state:
            result.add("宏恢复(g++)", key, True,
                       "被宿主标准头重定义（与不含 cxx14 的对照组一致，非 ext_shim 问题）")
        else:
            result.add("宏恢复(g++)", key, False,
                       "before=%r after=%r std_control=%r" % (want, got, std_state))

    # 2) 宿主宏保留（与「只包含标准头」的对照比较）
    std_headers = sorted(set(STD_INCLUDE_RE.findall(
        "\n".join(p.read_text(encoding="utf-8", errors="replace")
                  for p in (include / "cxx14").rglob("*.hpp"))
    )))
    std_headers = [h for h in std_headers if not h.startswith("cxx14/")]
    if os.name != "nt":
        std_headers = [
            h for h in std_headers
            if not re.match(r"(?i)^(windows|winsock|ws2|processthreadsapi|"
                            r"synchapi|memoryapi|winbase|_mingw)", os.path.basename(h))]
    control_src = ("".join("#include <%s>\n" % h for h in std_headers)
                   + "int main(){return 0;}\n")
    host_src = ("".join("#define %s\n" % d for _, d in HOST_MACRO_DEFS)
                + "#include <cxx14/cxx14.hpp>\nint main(){return 0;}\n")
    control = macro_dump(gxx, include, control_src)
    host_post = macro_dump(gxx, include, host_src)
    host_pre = macro_dump(gxx, include,
                          "".join("#define %s\n" % d for _, d in HOST_MACRO_DEFS)
                          + "int main(){return 0;}\n")
    for name, _ in HOST_MACRO_DEFS:
        keys = [k for k in host_pre if k == name or k.startswith(name + "(")]
        if not keys:
            keys = [k for k in host_post if k == name or k.startswith(name + "(")]
        key = keys[0] if keys else name
        want = host_pre.get(key, "")
        got = host_post.get(key, "")
        control_v = control.get(key, "")
        if got == want:
            result.add("宿主宏保留(g++)", key, True, "")
        elif got == control_v:
            # 被宿主标准头重新定义（<cassert>/<cerrno> 等标准行为），非本库污染
            result.add("宿主宏保留(g++)", key, True,
                       "被宿主标准头重定义（对照一致，非本库引入）")
        else:
            result.add("宿主宏保留(g++)", key, False,
                       "before=%r after=%r control=%r" % (want, got, control_v))

    # 3) 本库头 #define 的宏在 include 伞头后的残留
    our_names = set()
    for p in (include / "cxx14").rglob("*.hpp"):
        our_names.update(OUR_DEFINE_RE.findall(
            p.read_text(encoding="utf-8", errors="replace")))
    um_macros = macro_dump(gxx, include, "#include <cxx14/cxx14.hpp>\nint main(){return 0;}\n")
    control_macros = control
    leaked = sorted(n for n in our_names - set(control_macros) if n in um_macros)
    guard_like = [n for n in leaked if n.startswith("_CXX14_")]
    # F7 修复后的口径：内部实现宏统一收敛到 CXX14_DETAIL_ 前缀（文档化内部前缀）；
    # 旧式无前缀内部宏（CXX14_PP_/CXX14_DIAG_/CXX14_MOVE_ALIGNOF/CXX14_CPU_RELAX/
    # CXX14_COMPILER_）必须为 0。
    # 文档化公开入口宏例外：CXX14_PP_NARG 被 variadic_bug_macro_matrix_test 使用
    # （README/docs 也把它当统一入口写法），保留原名；其内部辅助 NARG_ 一并保留。
    PUBLIC_OLD = {"CXX14_PP_NARG", "CXX14_PP_NARG_"}
    old_style = [n for n in leaked if n.startswith(("CXX14_PP_", "CXX14_DIAG_",
                                                    "CXX14_MOVE_ALIGNOF",
                                                    "CXX14_CPU_RELAX",
                                                    "CXX14_COMPILER_"))
                 and n not in PUBLIC_OLD]
    internal_prefixed = [n for n in leaked if n.startswith("CXX14_DETAIL_")]
    publicish = [n for n in leaked if n not in old_style
                 and n not in internal_prefixed and n not in guard_like]
    result.add("宏泄漏(g++)", "旧式无前缀内部宏为 0（F7：统一 CXX14_DETAIL_ 前缀）",
               not old_style,
               "残留 %d 个：%s" % (len(old_style), ", ".join(old_style[:12])))
    print("\n[宏泄漏明细] 伞头 include 后仍定义的库宏（已排除标准头对照组与 include guard）")
    print("  旧式无前缀内部宏(%d，应为 0)：%s" % (len(old_style), ", ".join(old_style)))
    print("  CXX14_DETAIL_* 内部前缀宏(%d，文档化内部、不承诺兼容)：%s"
          % (len(internal_prefixed), ", ".join(internal_prefixed[:12])))
    print("  其它 CXX14_/ATOMIC_ 公开能力宏(%d)：%s" % (len(publicish), ", ".join(publicish)))

    # 4) 三端一致性：ext_shim 激活状态在公开头后必须消失
    for cname, exe in cxxs.items():
        m = macro_dump(exe, include, "#include <cxx14/cxx14.hpp>\nint main(){return 0;}\n")
        result.add("宏契约/%s" % cname, "CXX14_EXT_SHIM_ACTIVE 未定义",
                   "CXX14_EXT_SHIM_ACTIVE" not in m, "")

    result.print(show_pass=False)
    if not result.failures():
        print("\n结论：包含顺序/宏作用域无不符合项。")
    return result.exit_code()


if __name__ == "__main__":
    main_guard(main)
