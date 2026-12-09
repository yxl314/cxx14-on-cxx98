#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""platform_guard.py —— 平台差异边界静态扫描门禁（零白名单）。

detail/platform/ 是唯一允许出现平台差异的地方；业务头只消费归一化宏 /
platform_id / platform_traits / platform_backend。本工具用静态扫描把纪律变成门禁。

规则（按路径分层，R1–R6）：
  R1 原始 OS/编译器/架构/ABI 宏；R2 平台/编译器系统头；R3 裸属性；
  R4 内联汇编；R5 预处理能力分支（CXX14_PLATFORM_*/CXX14_HAS_*）；
  R6 语言标准版本分支（CXX14_LANG_VERSION/__cplusplus/_MSVC_LANG）——**任何
     库头**（含 detail/platform/）都禁止：本库只支持 C++98 单一标准，不存在
     按语言标准切换的分支，也不允许 `#define/#undef` 重定义/别名这些宏
     （宏别名同样可被 #if 消费，故零容忍）；平台差异只允许经
     CXX14_PLATFORM_*/CXX14_HAS_* 表达（能力分支，不是语言版本分支）。
分层（detect/compiler/os/arch/abi 后端轴按路径 owner 允许对应规则；business 全部禁止；
select/platform.hpp 平台核心全部禁止）。**按路径 owner 判定**，无 per-file 白名单。

零容忍：没有豁免表 / 白名单 / 列举豁免参数 / gate 放行；任何违规即
退出 1。禁止新增豁免文件或登记条目；违规必须改到 detail/platform/。

用法：
  python3 tools/platform_guard.py --repo . [--json out.json]
  python3 tools/platform_guard.py --selftest
退出码：0 = 无违规；1 = 有违规；2 = 用法/输入错误。
"""
from __future__ import print_function

import argparse
import json
import os
import re
import sys

# 复用 tools 现有 guard 框架：Result 的统一 PASS/FAIL 输出与 summary、
# strip_code 的去注释/字符串（与 probe_std_deps.py 同一实现，避免两套口径）。
_HERE = os.path.dirname(os.path.abspath(__file__))
if _HERE not in sys.path:
    sys.path.insert(0, _HERE)
from probe_std_deps import Result, strip_code  # noqa: E402

# ---------------------------------------------------------------------------
# 1. 规则 token（R1–R5）
# ---------------------------------------------------------------------------
RULES = ("raw_macro", "system_header", "attribute", "inline_asm",
         "capability_if", "dialect_if")

RULE_LABEL = {
    "raw_macro": "R1 原始平台宏",
    "system_header": "R2 平台系统头",
    "attribute": "R3 裸属性",
    "inline_asm": "R4 内联汇编",
    "capability_if": "R5 CXX14_PLATFORM_*/CXX14_HAS_* 能力分支",
    "dialect_if": "R6 语言标准版本分支（__cplusplus/_MSVC_LANG/CXX14_LANG_VERSION）",
}

# 原始 OS/编译器/架构/ABI 事实宏：只允许出现在 detail/platform/detect.hpp
# （探针）与各后端轴；业务头必须改用 detect.hpp 归一化出来的 CXX14_* 宏/ID。
RAW_PLATFORM_MACROS = (
    # OS
    "_WIN32", "_WIN64", "__APPLE__", "__MACH__", "__linux__", "__unix__",
    "__FreeBSD__", "__CYGWIN__", "__MINGW32__", "__MINGW64__", "__MSYS__",
    "__ANDROID__", "_POSIX_TIMERS",
    # 编译器
    "__GNUC__", "__GNUC_MINOR__", "__GNUC_PATCHLEVEL__",
    "__clang__", "__clang_major__", "__clang_minor__",
    "_MSC_VER", "__INTEL_COMPILER",
    # 架构
    "__i386__", "__x86_64__", "_M_IX86", "_M_X64",
    "__aarch64__", "_M_ARM64", "__arm__", "_M_ARM",
    "__LP64__", "_LP64", "__ILP32__",
    # 数据模型/ABI
    "__BYTE_ORDER__", "__ORDER_LITTLE_ENDIAN__", "__ORDER_BIG_ENDIAN__",
    "__SIZEOF_POINTER__", "__SIZEOF_LONG__",
    "__GXX_ABI_VERSION", "__EXCEPTIONS", "_CPPUNWIND", "_CPPRTTI",
    # 编译器特性查询（P4a 收进 platform/compiler/）
    "__has_builtin", "__has_include", "__has_feature", "__has_attribute",
    "__has_cpp_attribute", "__has_declspec_attribute",
)
RAW_PLATFORM_MACRO_RE = re.compile(
    r"\b(?:" + "|".join(re.escape(n) for n in RAW_PLATFORM_MACROS) + r")\b")

# 平台/编译器系统头：detail/platform/ 之外禁止；后端轴允许。
SYSTEM_HEADER_NAMES = frozenset("""
windows.h pthread.h sched.h unistd.h semaphore.h dlfcn.h fcntl.h dirent.h
process.h intrin.h immintrin.h x86intrin.h emmintrin.h arm_neon.h
winsock2.h ws2tcpip.h winbase.h synchapi.h
""".split())
SYSTEM_HEADER_PREFIXES = ("sys/", "linux/", "mach/", "IOKit/", "Carbon/",
                          "windows/")

ATTRIBUTE_RE = re.compile(r"\b(?:__attribute__|__declspec)\b")
INLINE_ASM_RE = re.compile(r"\b(?:__asm__|__asm|asm)\b")

# 业务头的预处理能力分支：CXX14_PLATFORM_*（含 HAS_*）与 CXX14_HAS_* 家族。
CAPABILITY_MACRO_RE = re.compile(
    r"\bCXX14_(?:PLATFORM_[A-Za-z0-9_]+|HAS_[A-Za-z0-9_]+)\b")
CONDITIONAL_LINE_RE = re.compile(
    r"^[ \t]*#[ \t]*(?:if|ifdef|ifndef|elif)\b(.*)$")
# R6：语言标准版本宏——纯 C++98 单标准库里任何库头都不允许据此分支。
# 预处理指令除条件行外还必须覆盖 `#define/#undef`：直接重定义宏、或定义
# “别名宏”（宏体含 __cplusplus 等）同样能绕开条件行扫描被 #if 消费，故一并
# 零容忍；`#else` 无宏体，纳入匹配只为统一逻辑行口径（不会产生误报）。
PREPROC_DIRECTIVE_RE = re.compile(
    r"^[ \t]*#[ \t]*(?P<dir>if|ifdef|ifndef|elif|else|define|undef)\b"
    r"(?P<body>.*)$")
DIALECT_MACRO_RE = re.compile(
    r"\b(?:CXX14_LANG_VERSION|__cplusplus|_MSVC_LANG)\b")
INCLUDE_LINE_RE = re.compile(r"^[ \t]*#[ \t]*include[ \t]*<([^>]+)>")


def is_system_header(name):
    name = name.strip()
    return name in SYSTEM_HEADER_NAMES or name.startswith(SYSTEM_HEADER_PREFIXES)


# ---------------------------------------------------------------------------
# 2. 目录分层规则
# ---------------------------------------------------------------------------
PLATFORM_ROOT = "cxx14/detail/platform/"
DETECT_HPP = PLATFORM_ROOT + "detect.hpp"
BACKEND_PREFIXES = tuple(
    PLATFORM_ROOT + axis + "/" for axis in ("compiler", "os", "arch", "abi"))
SELECT_PREFIX = PLATFORM_ROOT + "select/"

# 规则 owner 表：每条规则列出声明的 owner zone（路径所有权，不是白名单）。
# 命中只有在“该规则声明的 owner zone”内才合法；其它 zone 一律违规。
# 不存在“不在集合里就豁免”的隐含放行，也没有空 allow 集合（空集合=无 owner=全违规）。
RULE_OWNER_ZONES = {
    "raw_macro": ("detect", "backend"),
    "system_header": ("backend",),
    "attribute": ("backend",),
    "inline_asm": ("backend",),
    "capability_if": ("detect", "backend"),
    # R6 无 owner：所有路径（含 detect/后端轴/select/平台核心）一律禁止。
    "dialect_if": (),
}


def classify_zone(rel):
    if rel == DETECT_HPP:
        return "detect"
    if rel.startswith(PLATFORM_ROOT):
        if any(rel.startswith(p) for p in BACKEND_PREFIXES):
            return "backend"
        if rel.startswith(SELECT_PREFIX):
            return "select"
        return "platform_core"
    return "business"


# ---------------------------------------------------------------------------
# 4. 扫描器
# ---------------------------------------------------------------------------
def scan_header(rel, raw_text):
    """扫描单个头文件，返回违规列表（不应用白名单）。"""
    code = strip_code(raw_text)
    lines = code.splitlines()
    zone = classify_zone(rel)
    violations = []

    def owned(rule):
        """规则是否由该路径 zone 拥有；未知 zone/规则一律不拥有（违规）。"""
        return zone in RULE_OWNER_ZONES.get(rule, ())

    def add(rule, lineno, token, snippet):
        violations.append({
            "file": rel,
            "rule": rule,
            "line": lineno,
            "token": token,
            "snippet": (snippet or "").strip()[:160],
        })

    def line_of(pos):
        return code.count("\n", 0, pos) + 1

    if not owned("raw_macro"):
        for m in RAW_PLATFORM_MACRO_RE.finditer(code):
            ln = line_of(m.start())
            add("raw_macro", ln, m.group(0),
                lines[ln - 1] if ln <= len(lines) else "")

    if not owned("system_header"):
        for ln, line in enumerate(lines, 1):
            m = INCLUDE_LINE_RE.match(line)
            if m and is_system_header(m.group(1)):
                add("system_header", ln, m.group(1).strip(), line)

    if not owned("attribute"):
        for m in ATTRIBUTE_RE.finditer(code):
            ln = line_of(m.start())
            add("attribute", ln, m.group(0),
                lines[ln - 1] if ln <= len(lines) else "")

    if not owned("inline_asm"):
        for m in INLINE_ASM_RE.finditer(code):
            ln = line_of(m.start())
            add("inline_asm", ln, m.group(0),
                lines[ln - 1] if ln <= len(lines) else "")

    # 预处理条件可以以反斜杠续行；按「逻辑行」匹配，行号取起始行。
    logical = []
    buf, start = [], None
    for ln, line in enumerate(lines, 1):
        if start is None:
            start = ln
        stripped = line.rstrip()
        if stripped.endswith("\\"):
            buf.append(stripped[:-1])
            continue
        buf.append(line)
        logical.append((start, " ".join(buf)))
        buf, start = [], None
    if buf:
        logical.append((start, " ".join(buf)))

    if not owned("capability_if"):
        for ln, text in logical:
            m = CONDITIONAL_LINE_RE.match(text)
            if not m:
                continue
            for cm in CAPABILITY_MACRO_RE.finditer(m.group(1)):
                add("capability_if", ln, cm.group(0), text)

    if not owned("dialect_if"):
        for ln, text in logical:
            m = PREPROC_DIRECTIVE_RE.match(text)
            if not m:
                continue
            # 同一逻辑行可能同时命中多个方言宏（如
            # `#define CXX14_LANG_VERSION __cplusplus`）；按 token 去重，
            # 保证每条宏名各记一次（便于报告定位），不重复计数。
            seen = set()
            for dm in DIALECT_MACRO_RE.finditer(m.group("body")):
                token = dm.group(0)
                if token in seen:
                    continue
                seen.add(token)
                add("dialect_if", ln, token, text)

    return violations


def iter_headers(include_root):
    """按相对路径排序迭代 include_root/cxx14/**/*.hpp。"""
    inc_root = os.path.join(include_root, "cxx14")
    out = []
    for dirpath, _dirnames, filenames in os.walk(inc_root):
        for fn in filenames:
            if not fn.endswith(".hpp"):
                continue
            path = os.path.join(dirpath, fn)
            rel = os.path.relpath(path, include_root).replace(os.sep, "/")
            out.append((rel, path))
    out.sort(key=lambda x: x[0])
    return out


def read_text(path):
    with open(path, "r", encoding="utf-8", errors="replace") as fh:
        return fh.read()


class Scan(object):
    def __init__(self, headers, violations):
        self.headers = headers
        self.violations = violations
        self.unallowed = violations

    def by_rule(self):
        stats = {}
        for rule in RULES:
            bad = [v for v in self.violations if v["rule"] == rule]
            stats[rule] = {"total": len(bad), "unallowed": len(bad),
                           "examples": bad[:5]}
        return stats


def resolve_scan_root(repo):
    """接受「仓库根」或「src 目录」，返回 (src_root, include_root)。"""
    repo = os.path.abspath(repo)
    if os.path.isdir(os.path.join(repo, "include", "cxx14")):
        return repo, os.path.join(repo, "include")
    src = os.path.join(repo, "src")
    if os.path.isdir(os.path.join(src, "include", "cxx14")):
        return src, os.path.join(src, "include")
    raise SystemExit("[platform_guard] ERROR: 找不到 include/cxx14：%s" % repo)


def scan_repo(src_root):
    include_root = os.path.join(src_root, "include")
    headers, violations = [], []
    for rel, path in iter_headers(include_root):
        headers.append(rel)
        violations.extend(scan_header(rel, read_text(path)))
    return Scan(headers, violations)


# ---------------------------------------------------------------------------
# 5. 自检：合成违规必须被检出（--selftest）
# ---------------------------------------------------------------------------
SELFTEST_BUSINESS_BAD = """\
#ifndef _DEMO_BAD_HPP
#define _DEMO_BAD_HPP 1
#include <windows.h>
#include <pthread.h>
#if defined(_WIN32) || defined(__GNUC__)
# define DEMO_PLATFORM 1
#endif
#if CXX14_PLATFORM_POSIX
# define DEMO_POSIX 1
#elif CXX14_HAS_PTHREAD
# define DEMO_PTHREAD 1
#endif
#if defined(CXX14_HAS_RTTI)
# define DEMO_RTTI 1
#endif
#if __cplusplus >= 201103L
# define DEMO_DIALECT 1
#endif
static inline void demo(void) __attribute__((unused));
static __declspec(noreturn) void demo2(void);
static inline void demo3(void) { __asm__ volatile("nop"); }
#endif
"""

SELFTEST_BUSINESS_CLEAN = """\
#ifndef _DEMO_CLEAN_HPP
#define _DEMO_CLEAN_HPP 1
// 注释里出现 _WIN32 / __GNUC__ / __attribute__ / __asm__ 不算违规
/* #include <windows.h> 也不算（注释） */
#include <cstddef>
#if defined(CXX14_GTHREAD_PTHREAD)
# include <cxx14/detail/platform/os/posix/gthread.hpp>
#endif
static const char *demo_text = "pthread.h __asm__ __attribute__";
#endif
"""

SELFTEST_DETECT_OK = """\
#ifndef _DEMO_DETECT_HPP
#define _DEMO_DETECT_HPP 1
#if defined(_WIN32) && !defined(__CYGWIN__)
# define DEMO_WINDOWS 1
#else
# define DEMO_WINDOWS 0
#endif
#if defined(__GNUC__) || defined(__clang__) || defined(_MSC_VER)
# define DEMO_COMPILER 1
#endif
#if defined(__i386__) || defined(__x86_64__)
# define DEMO_X86 1
#endif
#endif
"""

SELFTEST_DETECT_BAD = """\
#ifndef _DEMO_DETECT_BAD_HPP
#define _DEMO_DETECT_BAD_HPP 1
#include <windows.h>
static inline void demo(void) __attribute__((unused));
#endif
"""

SELFTEST_BACKEND_OK = """\
#ifndef _DEMO_BACKEND_HPP
#define _DEMO_BACKEND_HPP 1
#include <pthread.h>
#include <sys/time.h>
#if defined(_WIN32) || defined(__APPLE__) || defined(__linux__)
# define DEMO_OS 1
#endif
#if CXX14_PLATFORM_HAS_PTHREAD
# define DEMO_PTHREAD 1
#endif
static inline void demo(void) __attribute__((unused));
static inline void demo2(void) { __asm__ volatile("nop"); }
#endif
"""

SELFTEST_SELECT_BAD = """\
#ifndef _DEMO_SELECT_BAD_HPP
#define _DEMO_SELECT_BAD_HPP 1
#include <windows.h>
#if defined(_MSC_VER)
# define DEMO_MSVC 1
#endif
static __declspec(noreturn) void demo(void);
static inline void demo2(void) { __asm__ volatile("nop"); }
#endif
"""

def selftest():
    """合成违规自检：违规必须检出并判 FAIL；无白名单/放行分支。"""
    results = Result()

    def case(name, rel, text, expect_rules):
        got = sorted({v["rule"] for v in scan_header(rel, text)})
        exp = sorted(set(expect_rules))
        results.add("自检：" + name,
                    "检出 %s" % (",".join(got) if got else "无"),
                    got == exp, "期望 %s，实际 %s" % (exp, got))
        return got

    case("业务头六类违规全检出", "cxx14/demo/bad.hpp",
         SELFTEST_BUSINESS_BAD, RULES)
    case("业务头干净代码零误报", "cxx14/demo/clean.hpp",
         SELFTEST_BUSINESS_CLEAN, ())
    case("detect.hpp 原始宏合法", "cxx14/detail/platform/detect.hpp",
         SELFTEST_DETECT_OK, ())
    case("detect.hpp 系统头/裸属性不允许", "cxx14/detail/platform/detect.hpp",
         SELFTEST_DETECT_BAD, ("system_header", "attribute"))
    case("os 后端系统头/原始宏/属性/asm 合法",
         "cxx14/detail/platform/os/posix/demo.hpp",
         SELFTEST_BACKEND_OK, ())
    case("select/ 不允许原始宏/系统头/属性/asm",
         "cxx14/detail/platform/select/demo.hpp",
         SELFTEST_SELECT_BAD,
         ("raw_macro", "system_header", "attribute", "inline_asm"))
    case("detect.hpp 也不允许语言标准分支",
         "cxx14/detail/platform/detect.hpp",
         "#if __cplusplus >= 201103L\n#endif\n", ("dialect_if",))
    case("平台核心 platform.hpp 不允许语言标准分支",
         "cxx14/detail/platform/platform.hpp",
         "#if defined(_MSVC_LANG)\n#endif\n",
         ("dialect_if",))
    got = sorted({v["token"] for v in scan_header(
        "cxx14/demo/dialect.hpp",
        "#if CXX14_LANG_VERSION < 201103L\n#endif\n"
        "#if defined(__cplusplus)\n#endif\n"
        "#ifdef _MSVC_LANG\n#endif\n")})
    results.add("自检：R6 三种语言版本宏 #if/#ifdef 全识别",
                "命中 %d 个宏" % len(got),
                got == sorted(["CXX14_LANG_VERSION", "__cplusplus", "_MSVC_LANG"]),
                "实际 %s" % got)
    # R6 扩展：`#define/#undef` 重定义、宏别名也必须命中（可绕开条件行扫描）。
    got = sorted({v["token"] for v in scan_header(
        "cxx14/demo/dialect_define.hpp",
        "#define CXX14_LANG_VERSION __cplusplus\n"
        "#undef _MSVC_LANG\n"
        "#define LANG (__cplusplus >= 201103L)\n")})
    results.add("自检：R6 #define/#undef/宏别名 全识别",
                "命中 %d 个宏" % len(got),
                got == sorted(["CXX14_LANG_VERSION", "__cplusplus",
                               "_MSVC_LANG"]),
                "实际 %s" % got)
    case("宏重定义方言宏必须命中",
         "cxx14/demo/dialect_define_bad.hpp",
         "#define CXX14_LANG_VERSION __cplusplus\n", ("dialect_if",))
    case("undef 方言宏必须命中",
         "cxx14/demo/dialect_undef_bad.hpp",
         "#undef _MSVC_LANG\n", ("dialect_if",))
    case("方言宏别名必须命中（宏体含 __cplusplus）",
         "cxx14/demo/dialect_alias_bad.hpp",
         "#define LANG (__cplusplus >= 201103L)\n", ("dialect_if",))
    case("#else 空宏体零误报",
         "cxx14/demo/dialect_else_clean.hpp",
         "#if 1\n#endif\n#else\n", ())
    case("平台核心 platform.hpp 不允许原始宏",
         "cxx14/detail/platform/platform.hpp",
         "#if defined(_MSC_VER)\n#endif\n", ("raw_macro",))

    got = sorted({v["token"] for v in scan_header(
        "cxx14/demo/caps.hpp",
        "#if CXX14_PLATFORM_POSIX\n#endif\n"
        "#ifdef CXX14_HAS_RTTI\n#endif\n"
        "#ifndef CXX14_PLATFORM_SINGLE\n#endif\n"
        "#elif defined(CXX14_HAS_ITANIUM_EH)\n#endif\n")})
    results.add("自检：能力分支 #if/#ifdef/#ifndef/#elif 全识别",
                "命中 %d 个宏" % len(got),
                got == sorted(["CXX14_PLATFORM_POSIX", "CXX14_HAS_RTTI",
                               "CXX14_PLATFORM_SINGLE",
                               "CXX14_HAS_ITANIUM_EH"]),
                "实际 %s" % got)

    # 违规必须 FAIL：存在任何违规时门禁结果不得通过
    bad_scan = Scan(["cxx14/bad.hpp"],
                    scan_header("cxx14/bad.hpp", SELFTEST_BUSINESS_BAD))
    results.add("自检：存在违规必须 FAIL", "违规 %d 处" % len(bad_scan.violations),
                bool(bad_scan.violations), "实际 %d" % len(bad_scan.violations))
    results.add("自检：无白名单/放行机制",
                "代码不含放行表",
                ("BASELINE_" + "EXCEPTIONS") not in open(__file__, encoding="utf-8").read())
    print("\n[platform_guard] 自检完成：%d 项" % len(results.rows))
    return results.summary()


# ---------------------------------------------------------------------------
# 6. 报告 / CLI
# ---------------------------------------------------------------------------
def report(scan, include_root):
    stats = scan.by_rule()
    results = Result()
    print("== platform_guard：%s（零白名单）" % include_root)
    print("   扫描 %d 个头文件（cxx14/**/*.hpp）" % len(scan.headers))
    print("   违规合计 %d 处" % len(scan.violations))
    for rule in RULES:
        st = stats[rule]
        results.add(RULE_LABEL[rule], "违规 %d 处" % st["unallowed"],
                    st["unallowed"] == 0,
                    "；".join("%s:%d %s" % (v["file"], v["line"], v["token"])
                             for v in st["examples"]))
    platform_bad = [v for v in scan.violations
                    if classify_zone(v["file"]) != "business"]
    results.add("平台层分层约束（detect/select/platform.hpp 不得越界）",
                "违规 %d 处" % len(platform_bad), not platform_bad,
                "；".join("%s:%d %s" % (v["file"], v["line"], v["token"])
                         for v in platform_bad[:5]))
    if scan.violations:
        print("\n违规（必须改到 detail/platform/，禁止登记豁免）：")
        for v in scan.violations[:40]:
            print("  %s:%d [%s] %s  | %s"
                  % (v["file"], v["line"], v["rule"], v["token"],
                     v["snippet"]))
        if len(scan.violations) > 40:
            print("  ... 共 %d 处" % len(scan.violations))
    rc = results.summary()
    return 1 if rc != 0 else 0


def main():
    import argparse
    ap = argparse.ArgumentParser(
        description=__doc__.split("\n")[0],
        formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--repo", default=None,
                    help="仓库根或 src 目录（默认本工具上一级）")
    ap.add_argument("--gate", action="store_true",
                    help="兼容参数；有违规时始终退出 1")
    ap.add_argument("--selftest", action="store_true",
                    help="合成违规自检（不扫描真实仓库）")
    ap.add_argument("--json", default=None, help="写出 JSON 结果")
    args = ap.parse_args()

    if args.selftest:
        return selftest()

    if args.repo is None:
        args.repo = os.path.dirname(os.path.abspath(__file__))
    src_root, include_root = resolve_scan_root(args.repo)
    scan = scan_repo(src_root)
    rc = report(scan, include_root)
    if args.json:
        payload = {
            "tool": "platform_guard",
            "include_root": include_root,
            "headers": len(scan.headers),
            "violations": len(scan.violations),
            "rows": [
                {"rule": rule, "total": st["total"],
                 "unallowed": st["unallowed"]}
                for rule, st in scan.by_rule().items()
            ],
            "violation_examples": scan.violations[:50],
            "status": "FAIL" if scan.violations else "PASS",
        }
        with open(args.json, "w", encoding="utf-8") as fh:
            fh.write(json.dumps(payload, ensure_ascii=False, indent=2))
    return rc


if __name__ == "__main__":
    sys.exit(main())
