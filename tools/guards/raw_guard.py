#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""零容忍 raw 平台/编译器/ABI/保留名门禁。

规则（只读当前代码目录；不读取盘点/豁免文件；无放行参数）：
  * `include/cxx14/detail/platform/**` 是唯一允许出现 OS/编译器/ABI/
    保留名的地方；
  * 其它任何库头（模块 public 头、模块 detail、无主 detail）去注释/字符串后
    出现下列内容即 FAIL：
      - 编译器原子原语：`__atomic_*`、`__sync_*`、`_Interlocked*`；
      - ABI 符号：`__cxa_*`、`__cxxabiv1`；
      - 平台/编译器预定义宏：`_MSC_VER`、`_WIN32`、`_WIN64`、`__GNUC__`、
        `__GNUG__`、`__clang__`、`__APPLE__`、`__linux__` 等；
      - 裸属性/内联汇编：`__attribute__`、`__declspec`、`__asm__`、`__asm`；
      - OS 系统头（windows.h/pthread.h/sys/*/mach/* 等）；
      - OS/后端 API（clock_gettime/gettimeofday/QPC/pthread_*/Win32 线程 API、
        `__gthread_*`、`current_concurrency_backend` 等）；
      - 系统/编译器保留名：`__weak`、`__strong`、`__block`。

用法：
  python3 tools/guards/raw_guard.py --repo . --gate
  python3 tools/guards/raw_guard.py --selftest

退出码：0 = 无违规 / selftest 通过；1 = 有违规 / selftest 失败；2 = 用法/环境错误。
--gate 之外没有 allow/baseline/skip/waiver 参数，命中无法被放行。
"""

from __future__ import print_function

import argparse
import os
import re
import shutil
import subprocess
import sys
import tempfile

PLATFORM_PREFIX = "detail/platform/"
HEADER_SUFFIXES = (".hpp", ".h")
MODULES = (
    "cxx14", "type_traits", "move", "variadic", "atomic", "smart_ptr",
    "container", "error", "tuple", "utility", "memory", "algorithm",
    "chrono", "iterator", "bitset", "typeindex", "concurrency", "functional",
)
MODULE_SET = frozenset(MODULES[1:])
MODULE_DETAIL_DIRS = ("atomic", "concurrency", "container", "error", "memory")

RULES = (
    "atomic_builtin", "abi_symbol", "platform_macro", "attribute",
    "inline_asm", "os_header", "os_api", "backend_glue", "reserved_name",
)

PATTERNS = (
    ("atomic_builtin", re.compile(
        r"\b__atomic_[A-Za-z0-9_]+|\b__sync_[A-Za-z0-9_]+|"
        r"\b_Interlocked[A-Za-z0-9_]*")),
    ("abi_symbol", re.compile(
        r"\b__cxa_[A-Za-z0-9_]+|\b__cxxabiv1\b")),
    ("platform_macro", re.compile(
        r"\b(?:_MSC_VER|_WIN32|_WIN64|__GNUC__|__GNUG__|__clang__|"
        r"__APPLE__|__linux__|__FreeBSD__|__NetBSD__|__OpenBSD__|"
        r"__MINGW32__|__MINGW64__|__CYGWIN__|__unix__|__ANDROID__)\b")),
    ("attribute", re.compile(r"\b__attribute__\b|\b__declspec\b")),
    ("inline_asm", re.compile(r"\b__asm__\b|\b__asm\b")),
    ("os_api", re.compile(
        r"\b(?:clock_gettime|gettimeofday|QueryPerformanceCounter|"
        r"QueryPerformanceFrequency|GetTickCount|GetTickCount64|"
        r"timeGetTime|GetSystemTimeAsFileTime|Sleep|CreateThread|"
        r"WaitForSingleObject|CreateMutex|CreateEvent|_beginthreadex|"
        r"_beginthread|syscall|fork|getpid|pthread_[A-Za-z0-9_]+|"
        r"nanosleep|usleep)\b")),
    ("backend_glue", re.compile(
        r"\b__gthread_[A-Za-z0-9_]+|\b__gthrw?[A-Za-z0-9_]*|"
        r"\bcurrent_concurrency_backend\b")),
    ("reserved_name", re.compile(
        r"\b__weak\b|\b__strong\b|\b__block\b")),
)

OS_HEADER_NAMES = frozenset((
    "windows.h", "winsock2.h", "ws2tcpip.h", "winbase.h", "winnt.h",
    "pthread.h", "unistd.h", "process.h", "sched.h", "semaphore.h",
    "dlfcn.h", "execinfo.h", "direct.h", "io.h", "conio.h", "intrin.h",
    "emmintrin.h", "xmmintrin.h", "immintrin.h", "cpuid.h",
    "Availability.h", "TargetConditionals.h", "sys/time.h", "sys/types.h",
    "sys/syscall.h", "sys/mman.h", "sys/stat.h", "sys/wait.h",
))
INCLUDE_RE = re.compile(r'^\s*#\s*include\s*[<"]([^>"]+)[>"]')


class GuardError(Exception):
    pass


def strip_comments_and_strings(text):
    """返回两个等行数文本：code（注释+字符串全清空）/ masked（仅注释清空）。

    保留换行以维持行号；用于源码符号扫描与 include 解析。
    """
    code = []
    masked = []
    i = 0
    n = len(text)
    while i < n:
        if text.startswith("//", i):
            j = text.find("\n", i)
            if j == -1:
                j = n
            blank = " " * (j - i)
            code.append(blank)
            masked.append(blank)
            i = j
        elif text.startswith("/*", i):
            j = text.find("*/", i + 2)
            j = n if j == -1 else j + 2
            seg = text[i:j]
            blank = "".join("\n" if c == "\n" else " " for c in seg)
            code.append(blank)
            masked.append(blank)
            i = j
        elif text[i] in "\"'":
            q = text[i]
            j = i + 1
            while j < n:
                if text[j] == "\\":
                    j += 2
                    continue
                if text[j] == q:
                    j += 1
                    break
                j += 1
            seg = text[i:j]
            code.append("".join("\n" if c == "\n" else " " for c in seg))
            masked.append(text[i:j])
            i = j
        else:
            code.append(text[i])
            masked.append(text[i])
            i += 1
    return "".join(code), "".join(masked)


class RawGuard(object):
    def __init__(self, repo):
        self.repo = os.path.abspath(repo)
        # 标准模块化布局：include/cxx14 在仓库根（无 src/ 前缀）；旧布局回退。
        if os.path.isdir(os.path.join(self.repo, "include", "cxx14")):
            self.inc = os.path.join(self.repo, "include", "cxx14")
        else:
            self.inc = os.path.join(self.repo, "src", "include", "cxx14")
        if not os.path.isdir(self.inc):
            raise GuardError("找不到 include 根目录：%s" % self.inc)
        self.violations = []
        self.header_count = 0
        self.scanned_lines = 0

    def rel_headers(self):
        out = []
        for root, dirs, files in os.walk(self.inc):
            dirs.sort()
            for fn in sorted(files):
                if fn.endswith(HEADER_SUFFIXES):
                    rel = os.path.relpath(os.path.join(root, fn), self.inc)
                    out.append(rel.replace(os.sep, "/"))
        out.sort()
        self.header_count = len(out)
        return out

    @staticmethod
    def owner_of(rel):
        parts = rel.split("/")
        if parts[0] == "detail":
            if len(parts) >= 2 and parts[1] == "platform":
                return "platform", "platform"
            if len(parts) >= 3 and parts[1] in MODULE_DETAIL_DIRS:
                return parts[1], "module_detail"
            return "unowned", "unowned_detail"
        if parts[0] in MODULE_SET:
            if len(parts) >= 3 and parts[1] == "detail":
                return parts[0], "module_private_detail"
            return parts[0], "module_public"
        if rel in ("cxx14.hpp", "version.hpp"):
            return "cxx14", "umbrella"
        return "unowned", "unregistered"

    def add(self, rule, owner, rel, line, token):
        if rule not in RULES:
            raise GuardError("未知规则：%s" % rule)
        self.violations.append({
            "rule": rule,
            "owner": owner,
            "file": "include/cxx14/" + rel,
            "line": line,
            "token": token,
        })

    def scan(self):
        headers = self.rel_headers()
        for rel in headers:
            if rel.startswith(PLATFORM_PREFIX):
                continue  # 平台层是唯一允许出现 raw 平台/编译器/ABI 的地方
            owner, _kind = self.owner_of(rel)
            path = os.path.join(self.inc, rel)
            with open(path, "r", encoding="utf-8", errors="replace") as fp:
                text = fp.read()
            code, masked = strip_comments_and_strings(text)
            code_lines = code.splitlines()
            masked_lines = masked.splitlines()
            self.scanned_lines += len(code_lines)
            for lineno, line in enumerate(code_lines, 1):
                if not line.strip():
                    continue
                for rule, rx in PATTERNS:
                    for m in rx.finditer(line):
                        self.add(rule, owner, rel, lineno, m.group(0))
            for lineno, line in enumerate(masked_lines, 1):
                m = INCLUDE_RE.match(line)
                if not m:
                    continue
                hdr = m.group(1)
                if is_os_header(hdr):
                    self.add("os_header", owner, rel, lineno, hdr)
        self.violations.sort(key=lambda v: (v["file"], v["line"], v["rule"],
                                            v["token"]))
        return self.violations

    def summary(self):
        counts = {}
        for rule in RULES:
            counts[rule] = 0
        for v in self.violations:
            counts[v["rule"]] += 1
        counts["headers"] = self.header_count
        counts["lines"] = self.scanned_lines
        return counts


def is_os_header(name):
    base = name.split("/")[-1]
    if name.startswith("sys/") or name.startswith("mach/"):
        return True
    return base in OS_HEADER_NAMES


def print_report(guard):
    counts = guard.summary()
    print("RAW-GUARD repo=%s headers=%d lines=%d" %
          (guard.repo, counts["headers"], counts["lines"]))
    for v in guard.violations:
        print("VIOLATION rule=%s owner=%s file=%s:%d token=%s" %
              (v["rule"], v["owner"], v["file"], v["line"], v["token"]))
    print("SUMMARY violations=%d %s" %
          (len(guard.violations),
           " ".join("%s=%d" % (k, counts[k]) for k in RULES)))
    if guard.violations:
        print("GATE FAIL: %d raw violation(s)" % len(guard.violations))
        return 1
    print("GATE PASS: 0 raw violation(s)")
    return 0


# -- selftest：合成树正例/反例（证明规则生效、无放行分支） -----------------
def _write(path, text):
    parent = os.path.dirname(path)
    if parent and not os.path.isdir(parent):
        os.makedirs(parent)
    with open(path, "w", encoding="utf-8") as fp:
        fp.write(text)


def _base_tree(root):
    inc = os.path.join(root, "src", "include", "cxx14")
    _write(os.path.join(inc, "atomic", "atomic.hpp"),
           "#ifndef _ATOMIC_HPP\n#define _ATOMIC_HPP\n"
           "#include <cstddef>\n#endif\n")
    # 平台层：所有 raw 平台/编译器/ABI/保留名都允许出现。
    _write(os.path.join(inc, "detail", "platform", "compiler",
                        "raw_allowed.hpp"),
           "#ifndef _RAW_ALLOWED_HPP\n#define _RAW_ALLOWED_HPP\n"
           "#include <windows.h>\n"
           "#include <pthread.h>\n"
           "#include <sys/time.h>\n"
           "extern \"C\" void __cxa_throw(void *, void *, void (*)(void *));\n"
           "static const char *text = \"__weak __atomic_load_n __cxa_throw\";\n"
           "#if defined(_MSC_VER) || defined(__GNUC__)"
           " || defined(__clang__)\n"
           "static inline void demo(void) __attribute__((unused));\n"
           "static inline void demo2(void) { __asm__ volatile(\"nop\"); }\n"
           "#endif\n#endif\n")


def _run_guard(repo):
    env = dict(os.environ)
    env.pop("PYTHONPATH", None)
    return subprocess.run(
        [sys.executable, os.path.abspath(__file__), "--repo", repo, "--gate"],
        stdout=subprocess.PIPE, stderr=subprocess.PIPE, env=env)


def _run_case(name, add_public, expect_rule):
    tmp = tempfile.mkdtemp(prefix="raw-guard-selftest-")
    try:
        _base_tree(tmp)
        inc = os.path.join(tmp, "src", "include", "cxx14")
        path = os.path.join(inc, "atomic", "atomic.hpp")
        text = open(path, encoding="utf-8").read()
        _write(path, text.replace("#endif", add_public + "\n#endif", 1))
        res = _run_guard(tmp)
        out = res.stdout.decode("utf-8", "replace")
        err = res.stderr.decode("utf-8", "replace")
        if res.returncode != 1:
            print("SELFTEST FAIL [%s] 期望 exit=1，实际 %d\n%s%s" %
                  (name, res.returncode, out, err))
            return False
        if "rule=%s " % expect_rule not in out:
            print("SELFTEST FAIL [%s] 未报出规则 %s\n%s" %
                  (name, expect_rule, out))
            return False
        return True
    finally:
        shutil.rmtree(tmp, ignore_errors=True)


def selftest():
    checks = []

    # 1) 平台层正例：0 违规、exit 0。
    tmp = tempfile.mkdtemp(prefix="raw-guard-positive-")
    try:
        _base_tree(tmp)
        inc = os.path.join(tmp, "src", "include", "cxx14")
        _write(os.path.join(inc, "move", "move.hpp"),
               "#ifndef _MOVE_HPP\n#define _MOVE_HPP\n#endif\n")
        res = _run_guard(tmp)
        out = res.stdout.decode("utf-8", "replace")
        checks.append(("平台层放行正例", res.returncode == 0 and
                       "GATE PASS" in out, out))
    finally:
        shutil.rmtree(tmp, ignore_errors=True)

    # 每条规则一个公共头反例。
    checks.append(("保留名 __weak", _run_case(
        "reserved_name", "static int __weak x;", "reserved_name"), None))
    checks.append(("原子内建 __atomic_load_n", _run_case(
        "atomic_builtin", "static int y = __atomic_load_n((int *)0, 0);",
        "atomic_builtin"), None))
    checks.append(("MSVC 原子 _Interlocked*", _run_case(
        "atomic_builtin_interlocked",
        "static long z = _InterlockedCompareExchange((long *)0, 1, 0);",
        "atomic_builtin"), None))
    checks.append(("ABI __cxa_throw", _run_case(
        "abi_symbol", "extern \"C\" void __cxa_throw(void);",
        "abi_symbol"), None))
    checks.append(("系统头 windows.h", _run_case(
        "os_header", "#include <windows.h>", "os_header"), None))
    checks.append(("OS API clock_gettime", _run_case(
        "os_api", "static int t = clock_gettime(0, (void *)0);",
        "os_api"), None))
    checks.append(("裸属性 __attribute__", _run_case(
        "attribute", "static void f(void) __attribute__((unused));",
        "attribute"), None))
    checks.append(("__declspec", _run_case(
        "attribute_declspec", "__declspec(dllexport) void g(void);",
        "attribute"), None))
    checks.append(("内联汇编 __asm__", _run_case(
        "inline_asm", "static void h(void) { __asm__ volatile(\"nop\"); }",
        "inline_asm"), None))
    checks.append(("平台宏 _MSC_VER", _run_case(
        "platform_macro", "static int msvc = _MSC_VER;",
        "platform_macro"), None))
    checks.append(("后端胶水 __gthread_*", _run_case(
        "backend_glue", "static void *g = (void *)__gthread_mutex_lock;",
        "backend_glue"), None))

    # 13) 注释/字符串里的 raw 名字不算违规。
    tmp = tempfile.mkdtemp(prefix="raw-guard-comments-")
    try:
        _base_tree(tmp)
        inc = os.path.join(tmp, "src", "include", "cxx14")
        _write(os.path.join(inc, "move", "move.hpp"),
               "#ifndef _MOVE_HPP\n#define _MOVE_HPP\n"
               "// __weak __atomic_load_n __cxa_throw __gthread_mutex_lock\n"
               "/* __attribute__((unused)) __asm__ _MSC_VER */\n"
               "static const char *s = \"__weak __atomic_load_n windows.h\";\n"
               "#endif\n")
        res = _run_guard(tmp)
        out = res.stdout.decode("utf-8", "replace")
        checks.append(("注释/字符串不误报", res.returncode == 0 and
                       "GATE PASS" in out, out))
    finally:
        shutil.rmtree(tmp, ignore_errors=True)

    # 14) 无放行分支：配置文件不能放行违规。
    tmp = tempfile.mkdtemp(prefix="raw-guard-nobypass-")
    try:
        _base_tree(tmp)
        inc = os.path.join(tmp, "src", "include", "cxx14")
        _write(os.path.join(tmp, "config", "guard_override.json"),
               "{\"mode\": \"lenient\"}\n")
        path = os.path.join(inc, "atomic", "atomic.hpp")
        text = open(path, encoding="utf-8").read()
        _write(path, text.replace(
            "#endif", "static int __weak w;\n#endif", 1))
        res = _run_guard(tmp)
        checks.append(("配置文件无法放行违规", res.returncode == 1,
                       res.stdout.decode("utf-8", "replace")))
    finally:
        shutil.rmtree(tmp, ignore_errors=True)

    # 15) 无 allow/baseline/skip 参数：未知参数 exit 2。
    for bad in (["--allow", "x"], ["--baseline", "x"], ["--skip", "x"]):
        res = subprocess.run(
            [sys.executable, os.path.abspath(__file__)] + bad,
            stdout=subprocess.PIPE, stderr=subprocess.PIPE)
        checks.append(("拒绝参数 %s" % bad[0], res.returncode == 2,
                       res.stderr.decode("utf-8", "replace")))

    failed = [c for c in checks if not c[1]]
    for name, ok, detail in checks:
        if not ok:
            print("SELFTEST FAIL: %s\n%s" % (name, detail or ""))
    if failed:
        print("SELFTEST FAIL: %d/%d 失败" % (len(failed), len(checks)))
        return 1
    print("SELFTEST PASS: %d/%d 用例通过（正例 + 反例 + 无放行分支）" %
          (len(checks), len(checks)))
    return 0


def main(argv):
    ap = argparse.ArgumentParser(
        description="零容忍 raw 平台/编译器/ABI/保留名门禁（无豁免参数）")
    ap.add_argument("--repo", default=os.path.normpath(os.path.join(
        os.path.dirname(os.path.abspath(__file__)), "..", "..", "..")),
        help="仓库根目录（默认自动推导）")
    ap.add_argument("--gate", action="store_true",
                    help="门禁模式：有任一违规 exit 1（默认行为相同）")
    ap.add_argument("--selftest", action="store_true",
                    help="运行合成树正例/反例 selftest")
    args = ap.parse_args(argv)
    if args.selftest:
        return selftest()
    try:
        guard = RawGuard(args.repo)
        guard.scan()
    except GuardError as exc:
        print("RAW-GUARD ERROR: %s" % exc, file=sys.stderr)
        return 2
    except OSError as exc:
        print("RAW-GUARD ERROR: %s" % exc, file=sys.stderr)
        return 2
    return print_report(guard)


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
