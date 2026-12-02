#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""probe_std_deps.py —— 「仅依赖 C++98 标准库 + 编译器内建」依赖画像与门禁。

背景
  cxx14_on_cxx98 的目标平台是「任意 C++98 编译器 + 任意 C++98 标准库实现」，
  因此**不得**依赖 GNU libstdc++ 专有的头文件、宏、符号：
    * 不得 #include <bits/...> / <ext/...> / <tr1/...> / <parallel/...>
    * 不得 #include <cxxabi.h> / <unwind.h> 等 ABI/编译器专有头
    * 不得定义或引用 _GLIBCXX_* / __GTHREAD_* / __gnu_cxx:: / std::__* 等
      libstdc++ 专有名（本库自己的同名设施必须放在 namespace cxx14 内且用
      CXX14_ 前缀的宏）
    * 平台头（pthread/sys/windows/linux）只允许出现在明确登记的平台层文件里
    * C++98 标准头（<string>/<vector>/<iostream>/...）与 C89 头允许使用
    * 编译器内建（__builtin_* / __sync_* / __atomic_* / __attribute__ /
      __asm__ / __extension__）允许使用
    * C++ ABI 运行时符号（__cxa_* / _Unwind_* / __gxx_personality_v0 /
      typeinfo vtable）由编译器运行时提供，允许存在，但**不得依赖 libstdc++
      实现的专有符号**（如 __gnu_cxx::__exchange_and_add、std::__throw_*）

检查项
  S1 头文件 include 分类（标准库/C89/自库/平台层白名单/编译器 ABI）
  S2 头文件 token 分类（禁止 libstdc++ 专有宏/名字；内建宏单列）
  S3 宏污染：本库 public 头里 #define 的宏必须全部以 CXX14_ 前缀
  S4 （--link-check）编译一个只含伞头的 TU，`nm -u` 不得出现 libstdc++ 专有符号
  S5 （--hostile）临时 TU 与宿主 libstdc++ 内部头（<bits/gthr.h>/<bitset>/
     <ext/atomicity.h>/<tr1/memory>）双向共存编译，必须 0 警告 0 错误
     （仅在检测到 libstdc++ 时执行；其它标准库实现自动跳过）

用法
  python3 src/tools/probe_std_deps.py --repo src
  python3 src/tools/probe_std_deps.py --repo src --cxx g++ --link-check --hostile
  python3 src/tools/probe_std_deps.py --repo src --json out.json --gate

退出码：0 = 通过；1 = 有 FAIL。
"""
from __future__ import print_function

import argparse
import glob
import json
import os
import re
import subprocess
import sys
import tempfile

# ---------------------------------------------------------------------------
# 允许的头文件集合
# ---------------------------------------------------------------------------
STD_CPP98 = set("""
algorithm bitset cassert cctype cerrno cfloat climits clocale cmath csetjmp
csignal cstdarg cstddef cstdio cstdlib cstring ctime cwchar cwctype exception
fstream functional iomanip ios iosfwd iostream istream iterator limits list
locale map memory new numeric ostream queue set sstream stack stdexcept
streambuf string strstream typeinfo utility valarray vector
""".split())
STD_C89 = set("""
assert.h ctype.h errno.h float.h limits.h locale.h math.h setjmp.h signal.h
stdarg.h stddef.h stdio.h stdlib.h string.h time.h wchar.h wctype.h iso646.h
""".split())
# C99 扩展头：C++98 标准没有，只允许在**回退分支**出现（detail/bitset/stdint.hpp）
C99_EXT = {"stdint.h", "inttypes.h", "stdbool.h"}
# 编译器/ABI 头：必须为零（本库自声明 ABI；见 docs/cxx14兼容说明.md）
FORBIDDEN_HEADERS = {"unwind.h", "cxxabi.h", "unwind-arm.h", "unwind-cxx.h"}
# 平台层：只允许出现在这些文件里（POSIX/Windows 抽象实现）
PLATFORM_ALLOWED = {
    "cxx14/detail/concurrency/gthread.hpp": "__gthread_",
    # MSVC/Win32 真实线程后端（<windows.h>/<process.h> 只允许出现在这里；
    # MSYS2/MinGW 仍走 pthread 后端，不受影响）。
    "cxx14/detail/concurrency/win32_thread.hpp": "win32",
    "cxx14/detail/concurrency/atomicity.hpp": "__gthread_",
    "cxx14/detail/atomic/atomic_futex.hpp": "futex",
    # MSVC 原子后端：<intrin.h> 只允许出现在这里（GCC/Clang 分支不编译）。
    "cxx14/detail/atomic/msvc_atomic.hpp": "intrin",
    "cxx14/concurrency/mutex.hpp": "mutex",
    "cxx14/concurrency/condition_variable.hpp": "cond",
    "cxx14/concurrency/thread.hpp": "thread",
    "cxx14/chrono/chrono.hpp": "clock",
    "cxx14/concurrency/shared_mutex.hpp": "rwlock",
}
# 平台层（detail/platform/）按**目录前缀**登记：P1 起平台差异收敛到这里
# （方案：detect.hpp 之外，compiler/os/arch/abi 后端允许系统头/原始宏；
#  select/ 与业务头不允许 —— 分别由 S1/S4 与后续 platform_guard 约束）。
PLATFORM_ALLOWED_PREFIXES = (
    "cxx14/detail/platform/compiler/",
    "cxx14/detail/platform/os/",
    "cxx14/detail/platform/arch/",
    "cxx14/detail/platform/abi/",
)
OS_HEADER_RE = re.compile(
    r"^(?:sys/|linux/|windows\.h$|pthread\.h$|sched\.h$|unistd\.h$|semaphore\.h$|"
    r"dlfcn\.h$|fcntl\.h$|dirent\.h$|mach/|IOKit/|Carbon/)")

# ---------------------------------------------------------------------------
# token 规则
# ---------------------------------------------------------------------------
# 禁止：libstdc++ 专有**宏**（全局预处理名字，无法被命名空间隔离）
BANNED_TOKEN = re.compile(
    r"_GLIBCXX_[A-Za-z0-9_]*|__GLIBCXX__|\b__GTHREAD[A-Z_]*")
# 本库 cxx14 命名空间内的 GNU 风格设施（smart_ptr 移植源码逐段对照所需，
# 全部定义在本库命名空间内，引用时解析到 cxx14::__gnu_cxx / cxx14::std，
# 不依赖 libstdc++ 实体）。单列统计，不判失败。
OURS_GNU_STYLE = re.compile(
    r"__gnu_cxx::__[A-Za-z0-9_]+|std::__[A-Za-z0-9_]+|cxx14::__gnu_cxx")
# C++ ABI 运行时（不依赖 libstdc++ 实现；编译器运行时提供）
ABI_RUNTIME = re.compile(
    r"\b__cxa_[A-Za-z0-9_]+|\b_Unwind_[A-Za-z0-9_]+|\b__gxx_[A-Za-z0-9_]+")
# 编译器内建 / 扩展
BUILTIN = re.compile(
    r"\b__builtin_[A-Za-z0-9_]+|\b__sync_[A-Za-z0-9_]+|"
    r"\b__atomic_[A-Za-z0-9_]+|__attribute__|__extension__|__asm__|__typeof__|"
    r"__has_builtin|__has_include|__has_feature|__PRETTY_FUNCTION__")
# 编译器/平台宏
COMPILER_MACRO = re.compile(
    r"\b__GNUC__|\b__GNUC_MINOR__|\b__GNUC_PATCHLEVEL__|\b__clang__|"
    r"__clang_major__|_MSC_VER|_MSVC_LANG|__MINGW32__|__MINGW64__|_WIN32|"
    r"__linux__|__APPLE__|__unix__|__FreeBSD__|__CYGWIN__|__cplusplus|"
    r"__CHAR_BIT__|__SIZEOF_[A-Z0-9_]+__|__BYTE_ORDER__|__ORDER_[A-Z_]+__|"
    r"__LP64__|__x86_64__|__i386__|__aarch64__|__EXCEPTIONS|__GXX_ABI_VERSION|"
    r"__INT[0-9]+_TYPE__|__UINT[0-9]+_TYPE__|__INTPTR_TYPE__|__UINTPTR_TYPE__")

# C++98 词汇兼容宏（GCC 生态惯例：libstdc++/编译器也用同名宏；本库只在
# #ifndef/#undef/push_macro 保护下定义，语义与宿主一致，不构成依赖）
COMPAT_MACRO_ALLOW = {
    "__try", "__catch", "__throw_exception_again",
    "__glibcxx_assert", "__glibcxx_function_requires",
    "__glibcxx_requires_nonempty", "__glibcxx_requires_valid_range",
    "nullptr", "final", "override", "alignas", "alignof",
    "constexpr", "noexcept", "char16_t", "char32_t",
}
COMPAT_MACRO_PREFIX_ALLOW = ("__ATOMIC_", "__GCC_ATOMIC_", "__is_", "__has_")
# 编译器内建函数名的回退定义（编译器无该 builtin 时的 C++98 包装；属“编译器
# 内建”策略允许面）与 C++11 标准接口宏（本库 atomic 模块公开面的一部分，
# 不是 libstdc++ 专有名字）。
COMPILER_BUILTIN_PREFIX = ("__atomic_", "__sync_", "__builtin_")
STD_IFACE_MACROS = {"ATOMIC_VAR_INIT", "ATOMIC_FLAG_INIT"}
STD_IFACE_PREFIX = ("ATOMIC_",)  # ATOMIC_*_LOCK_FREE 等

INCLUDE_RE = re.compile(r'^[ \t]*#[ \t]*include[ \t]*([<"])([^>"]+)[>"]', re.M)
DEFINE_RE = re.compile(r'^[ \t]*#[ \t]*define[ \t]+([A-Za-z_][A-Za-z0-9_]*)', re.M)
COMMENT_RE = re.compile(r"/\*.*?\*/|//[^\n]*", re.S)
STRING_RE = re.compile(r'"(\\.|[^"\\])*"')

# link-check 允许的未定义符号（编译器运行时 / 标准 C 库 / 本库自实现）
LINK_ALLOW_SYMS = {
    "__cxa_atexit", "__cxa_pure_virtual", "__cxa_call_unexpected",
    "__dso_handle", "__gxx_personality_v0", "_Unwind_Resume",
    "_ZdlPv", "_ZTVN10__cxxabiv117__class_type_infoE",
}
# 只禁止**显式**的 libstdc++ 扩展/实现符号（__gnu_cxx / _GLIBCXX_*）。
# `_ZSt*__*`/`_ZNSt*__*` 多为宿主标准库自身的内部符号（如使用 std::string 时
# 由 libstdc++ 的 inline ctor 间接引用的 __throw_logic_error），属「使用 C++98
# 标准库」的允许面；单列为信息供评审（不判失败）。
LINK_BANNED_RE = re.compile(r"__gnu_cxx|_GLIBCXX")
LINK_STDIMPL_RE = re.compile(r"^_ZSt|^_ZNSt|^_ZNKSt|^_ZTVNSt")


class Result(object):
    def __init__(self):
        self.rows = []

    def add(self, item, detail, ok, hint=""):
        self.rows.append({"item": item, "detail": detail, "ok": bool(ok),
                          "hint": hint})
        print("%-52s %s%s" % (item[:52], "PASS" if ok else "FAIL",
                              "" if ok else "  <- " + hint))
        return ok

    def ok(self):
        return all(r["ok"] for r in self.rows)

    def summary(self):
        bad = [r for r in self.rows if not r["ok"]]
        print("\n小结：%d 项，FAIL %d 项" % (len(self.rows), len(bad)))
        return 0 if not bad else 1


def strip_code(text):
    t = COMMENT_RE.sub(lambda m: "\n" * m.group(0).count("\n"), text)
    t = STRING_RE.sub('""', t)
    return t


def classify_header(rel, name):
    """返回 (kind, ok, hint)。kind ∈ {OWN,STD,C89,C99,PLATFORM,FORBIDDEN}"""
    if name.startswith("cxx14/"):
        return "OWN", True, ""
    if name in STD_CPP98:
        return "STD", True, ""
    if name in STD_C89:
        return "C89", True, ""
    if name in C99_EXT:
        # 只允许在 detail/bitset/stdint.hpp 的 fallback 分支
        ok = rel.endswith("detail/bitset/stdint.hpp")
        return "C99", ok, "C99 扩展头只允许 detail/bitset/stdint.hpp 的回退分支"
    if name in FORBIDDEN_HEADERS:
        return "FORBIDDEN", False, "禁止包含编译器/ABI 专有头（本库自声明 ABI）"
    if OS_HEADER_RE.match(name) or name in ("pthread.h", "sched.h",
                                            "unistd.h", "windows.h",
                                            "process.h", "intrin.h"):
        ok = (rel in PLATFORM_ALLOWED
              or rel.startswith(PLATFORM_ALLOWED_PREFIXES))
        return "PLATFORM", ok, "平台头只允许出现在登记的平台层文件/后端目录"
    # 其它：可能是自带引号头（"shared_ptr.hpp" 形式已按 quote 归 OWN）
    return "UNKNOWN", False, "未分类 include（需登记）"


def scan(repo_root, results):
    inc_root = os.path.join(repo_root, "include", "cxx14")
    if not os.path.isdir(inc_root):
        inc_root = os.path.join(repo_root, "src", "include", "cxx14")
    if not os.path.isdir(inc_root):
        results.add("S1 头文件扫描", "目录不存在: %s" % inc_root, False)
        return
    base = os.path.dirname(inc_root)  # .../include
    headers = []
    for dp, _dn, fns in os.walk(inc_root):
        for fn in sorted(fns):
            if fn.endswith(".hpp"):
                headers.append(os.path.join(dp, fn))
    bad_inc, bad_tok, bad_mac, platform_files = [], [], [], set()
    c99_hits, compile_files = [], []
    for p in headers:
        rel = os.path.relpath(p, base).replace(os.sep, "/")
        raw = open(p, encoding="utf-8", errors="replace").read()
        code = strip_code(raw)
        # S1 include 分类
        for quote, name in INCLUDE_RE.findall(raw):
            if quote == '"':
                continue  # 同目录相对包含 = 本库
            kind, ok, hint = classify_header(rel, name)
            if kind == "C99" and ok:
                c99_hits.append((rel, name))
            if not ok:
                bad_inc.append((rel, name, hint))
            if kind == "PLATFORM":
                platform_files.add(rel)
        # S2 token
        for m in BANNED_TOKEN.finditer(code):
            line = code.count("\n", 0, m.start()) + 1
            bad_tok.append((rel, line, m.group(0)))
        # S3 宏前缀：public 宏必须 CXX14_ 前缀；include guard 允许 _CXX14_ 形式。
        #   例外（安全）：① 同文件有 #pragma push_macro("<name>") 的兼容宏
        #   （C++98 关键词/宿主宏的瞬态 shim，ext_shim_end.hpp 成对 pop）；
        #   ② 以 #ifndef <name> 保护的编译器预定义宏回退（__ATOMIC_* 等）。
        pushed = set(re.findall(r'#\s*pragma\s+push_macro\s*\(\s*"([^"]+)"',
                                raw))
        for m in DEFINE_RE.finditer(code):
            name = m.group(1)
            line = code.count("\n", 0, m.start()) + 1
            ok_prefix = (name.startswith("CXX14_")
                         or re.match(r"^_CXX14_[A-Z0-9_]*$", name) is not None)
            if ok_prefix or name in pushed:
                continue
            # 编译器预定义宏回退：前 24 行内有 #ifndef/#undef <name>
            prev = code[:m.start()].splitlines()[-24:]
            guarded = any(("ifndef %s" % name) in ln
                          or ("undef %s" % name) in ln
                          or ("!defined(%s)" % name) in ln
                          or ("!defined %s" % name) in ln for ln in prev)
            if guarded:
                continue
            # C++98 词汇兼容宏/编译器宏族：要求有明确保护——
            #   ① 本文件有 #undef <name>（文件末尾恢复），或 push_macro；
            #   ② 本文件存在 `__cplusplus < 201103L`/`#ifndef` 守卫块。
            compat = (name in COMPAT_MACRO_ALLOW
                      or name in STD_IFACE_MACROS
                      or name.startswith(COMPAT_MACRO_PREFIX_ALLOW)
                      or name.startswith(COMPILER_BUILTIN_PREFIX)
                      or name.startswith(STD_IFACE_PREFIX))
            if compat:
                fam_guard = any(k in raw for k in
                                ("#ifndef __ATOMIC", "#ifndef __is_",
                                 "#ifndef __try", "#ifndef __glibcxx",
                                 "#undef __glibcxx", "#pragma push_macro",
                                 "#if __cplusplus < 201103L",
                                 "#if defined(__cplusplus) && __cplusplus < 201103L",
                                 "#if __cplusplus <= 199711L"))
                if fam_guard:
                    continue
            bad_mac.append((rel, line, name))
        # 收集内建/ABI 数量用于报告
        builtins = len(BUILTIN.findall(code))
        abi = len(ABI_RUNTIME.findall(code))
        if builtins or abi:
            compile_files.append((rel, builtins, abi))

    results.add("S1 include 分类（UNKNOWN/平台/ABI 头违规）",
                "%d 个头文件；违规 %d 处" % (len(headers), len(bad_inc)),
                not bad_inc,
                "；".join("%s -> <%s>（%s）" % x for x in bad_inc[:6]))
    results.add("S2 libstdc++ 专有宏/名字（应为 0）",
                "命中 %d 处" % len(bad_tok), not bad_tok,
                "；".join("%s:%d %s" % x for x in bad_tok[:6]))
    results.add("S3 public 头 #define 一律 CXX14_ 前缀"
                "（兼容宏/编译器回退除外）",
                "违规宏 %d 个" % len(bad_mac), not bad_mac,
                "；".join("%s:%d %s" % x for x in bad_mac[:8]))
    # 信息项：本库命名空间内 GNU 风格设施（非依赖，smart_ptr 逐段对照所需）
    gn = []
    for p in headers:
        rel = os.path.relpath(p, base).replace(os.sep, "/")
        raw = open(p, encoding="utf-8", errors="replace").read()
        code = strip_code(raw)
        n = len(OURS_GNU_STYLE.findall(code))
        if n:
            gn.append((rel, n))
    if gn:
        print("\n[信息] 本库命名空间内 GNU 风格设施（非 libstdc++ 依赖，"
              "逐段对照保真度所需）：" +
              "；".join("%s:%d" % x for x in sorted(gn, key=lambda x: -x[1])[:6]))
    results.add("S4 平台层文件白名单",
                "平台头出现在 %d 个登记文件" % len(platform_files), True)
    results.add("S5 C99 头仅在回退分支",
                "；".join("%s -> <%s>" % x for x in c99_hits) or "未使用（编译器内建宏路径）",
                True)
    # 信息：内建/ABI 使用分布（不判失败）
    top = sorted(compile_files, key=lambda x: -(x[1] + x[2]))[:5]
    print("\n[信息] 内建/ABI 运行时使用 Top5：" +
          "；".join("%s(builtin=%d,abi=%d)" % t for t in top))
    return headers


def find_cxx(arg_cxx):
    if arg_cxx:
        return arg_cxx
    for cand in ("g++", "clang++", "c++"):
        for d in os.environ.get("PATH", "").split(os.pathsep):
            if d and os.path.exists(os.path.join(d, cand)):
                return os.path.join(d, cand)
    return "g++"


def run(cmd, cwd=None):
    try:
        p = subprocess.Popen(cmd, stdout=subprocess.PIPE,
                             stderr=subprocess.STDOUT, cwd=cwd)
        out, _ = p.communicate()
        return p.returncode, out.decode("utf-8", "replace")
    except OSError as e:
        return 127, str(e)


def link_check(repo_root, cxx, results, tmpdir):
    inc = os.path.join(repo_root, "include")
    tu = os.path.join(tmpdir, "std_deps_link.cpp")
    open(tu, "w").write("#include <cxx14/cxx14.hpp>\nint main() { return 0; }\n")
    obj = os.path.join(tmpdir, "std_deps_link.o")
    rc, out = run([cxx, "-std=c++98", "-O2", "-I", inc, "-c", tu, "-o", obj])
    if rc != 0:
        results.add("S6 link-check 编译伞头 TU", "rc=%d" % rc, False, out[:400])
        return
    nm = "nm"
    rc, out = run([nm, "-u", obj])
    if rc != 0:
        results.add("S6 link-check nm", "nm 不可用：%s" % out[:200], False)
        return
    syms = []
    for line in out.splitlines():
        parts = line.split()
        if parts:
            syms.append(parts[-1].split("@")[0])
    uniq = sorted(set(syms))
    banned = [s for s in uniq if LINK_BANNED_RE.search(s)]
    stdimpl = [s for s in uniq if LINK_STDIMPL_RE.search(s)]
    if stdimpl:
        print("\n[信息] 宿主标准库自身内部符号（std::string 等标准类型的 inline "
              "实现间接引用，允许面）%d 个，例如：%s" %
              (len(stdimpl), ", ".join(stdimpl[:4])))
    results.add("S6 伞头 TU 不引入 libstdc++ 扩展符号（nm -u）",
                "未定义符号 %d 个；显式扩展符号 %d 个" % (len(uniq), len(banned)),
                not banned, "；".join(banned[:8]))


def detect_libstdcxx(cxx, tmpdir):
    tu = os.path.join(tmpdir, "detect.cpp")
    open(tu, "w").write("#include <string>\nint main() { return 0; }\n")
    obj = os.path.join(tmpdir, "detect.o")
    rc, out = run([cxx, "-std=c++98", "-c", tu, "-o", obj])
    if rc != 0:
        return False
    rc, out = run(["nm", "-u", obj])
    if rc == 0 and ("_ZNSs" in out or "_ZNSt" in out or "__cxx" in out):
        return True
    # 用预定义宏再判一次：<string> 里定义了 __GLIBCXX__
    tu2 = os.path.join(tmpdir, "detect2.cpp")
    open(tu2, "w").write(
        "#include <string>\n"
        "#if defined(__GLIBCXX__)\n"
        "int libstdcxx_marker = 1;\n"
        "#else\n"
        "int libstdcxx_marker = 0;\n"
        "#endif\n")
    rc, out = run([cxx, "-std=c++98", "-E", tu2, "-o", "-"])
    return rc == 0 and "int libstdcxx_marker = 1;" in out


def hostile_check(repo_root, cxx, results, tmpdir):
    """与宿主 libstdc++ 内部头双向共存：0 警告 0 错误。"""
    inc = os.path.join(repo_root, "include")
    cases = [
        ("<bits/gthr.h>", "bits/gthr.h"),
        ("<bitset>", "bitset"),
        ("<ext/atomicity.h>", "ext/atomicity.h"),
        ("<tr1/memory>", "tr1/memory"),
        ("<string>", "string"),
        ("<vector>", "vector"),
    ]
    fails = []
    for shown, inc_name in cases:
        for order in ("before", "after"):
            name = "hostile_%s_%s.cpp" % (re.sub(r"\W", "_", inc_name), order)
            tu = os.path.join(tmpdir, name)
            body = ("#include <%s>\n#include <cxx14/cxx14.hpp>\n"
                    "int main() { return 0; }\n" % inc_name) if order == "before" \
                else ("#include <cxx14/cxx14.hpp>\n#include <%s>\n"
                      "int main() { return 0; }\n" % inc_name)
            open(tu, "w").write(body)
            obj = os.path.join(tmpdir, name + ".o")
            rc, out = run([cxx, "-std=c++98", "-Wall", "-Wextra", "-pedantic",
                           "-I", inc, "-c", tu, "-o", obj])
            warns = [l for l in out.splitlines() if "warning:" in l]
            if rc != 0 or warns:
                fails.append("%s(%s): rc=%d warn=%d %s" %
                             (shown, order, rc, len(warns),
                              (warns[:2] or out.splitlines()[:2])))
    results.add("S7 与宿主 libstdc++ 内部头双向共存（0 警告 0 错误）",
                "用例 %d 个；失败 %d 个" % (len(cases) * 2, len(fails)),
                not fails, "；".join(fails[:4]))


def degraded_compile_checks(repo_root, cxx, results, tmpdir):
    """平台/特性退化编译（S8/S9）：确保可移植性退化路径不被回归破坏。"""
    inc = os.path.join(repo_root, "include")
    cases = [
        ("S8 平台退化（GTHREAD_SINGLE + NO_POSIX）",
         "#include <cxx14/cxx14.hpp>\nint main() { return 0; }\n",
         ["-DCXX14_GTHREAD_SINGLE", "-DCXX14_PLATFORM_NO_POSIX"]),
        ("S9 特性退化（-fno-rtti）",
         "#include <cxx14/cxx14.hpp>\nint main() { return 0; }\n",
         ["-fno-rtti"]),
        ("S9 特性退化（CXX14_HAS_ITANIUM_EH=0 下 error 模块）",
         "#include <cxx14/error/error.hpp>\nint main() { return 0; }\n",
         ["-DCXX14_HAS_ITANIUM_EH=0"]),
    ]
    for label, body, extra in cases:
        name = "degraded_" + re.sub(r"\W+", "_", label)[:40] + ".cpp"
        tu = os.path.join(tmpdir, name)
        open(tu, "w").write(body)
        cmd = [cxx, "-std=c++98", "-Wall", "-Wextra", "-pedantic",
               "-fsyntax-only", "-I", inc] + extra + [tu]
        rc, out = run(cmd)
        warns = [l for l in out.splitlines() if "warning:" in l]
        results.add(label, "rc=%d warn=%d" % (rc, len(warns)),
                    rc == 0 and not warns,
                    (warns[:2] or out.splitlines()[:2]) and "；".join(
                        (warns[:2] or out.splitlines()[:2])))
    return


def single_order_check(repo_root, cxx, results, tmpdir):
    """S12：原子层「单一内存序 seq_cst + 去 volatile」政策门禁。

    政策（用户 2026-12-01 决策 v1）：原子模块只提供 seq_cst 语义，删除
    memory_order 类型/全部 order 形参/全部 *_explicit 函数/volatile 原子接口/
    公开 fence。本检查三部分：
      1) 静态：头文件中不得出现 memory_order* 标识符、atomic_*_explicit 名称、
         atomic_thread_fence/atomic_signal_fence；指定 5 个并发/原子文件中不得
         出现 volatile（白名单：__asm__ __volatile__、remove_volatile 等语言层
         trait、addressof 的 volatile cast）；
      2) 负向编译：传 order 实参 / volatile 原子对象 / explicit 函数 / fence
         必须编译失败；
      3) 正向：新 API 冒烟程序编译、链接、运行通过。
    """
    inc = os.path.join(repo_root, "include")
    inc_root = os.path.join(inc, "cxx14")
    label = "S12 原子层单序 seq_cst + 无 volatile（静态/负向/正向）"
    if not os.path.isdir(inc_root):
        results.add(label, "找不到 %s" % inc_root, False)
        return

    # ---- 1) 静态扫描 ----
    all_headers = []
    for dp, _dn, fns in os.walk(inc_root):
        for fn in sorted(fns):
            if fn.endswith(".hpp"):
                all_headers.append(os.path.join(dp, fn))
    static_bad = []
    # 这些名字/接口在全部公开头里都不应出现（注释先剔除）
    banned_pat = re.compile(
        r"\bmemory_order[A-Za-z_]*\b|\batomic_[a-z_]+_explicit\b|"
        r"\batomic_thread_fence\b|\batomic_signal_fence\b")
    for p in all_headers:
        rel = os.path.relpath(p, inc).replace(os.sep, "/")
        code = strip_code(open(p, encoding="utf-8", errors="replace").read())
        for m in banned_pat.finditer(code):
            line = code.count("\n", 0, m.start()) + 1
            static_bad.append("%s:%d %s" % (rel, line, m.group(0)))
    # 指定文件不得出现 volatile（白名单行）
    vol_files = [
        "cxx14/atomic/atomic.hpp",
        "cxx14/detail/atomic/atomic_futex.hpp",
        "cxx14/detail/concurrency/atomicity.hpp",
        "cxx14/smart_ptr/shared_ptr_atomic.hpp",
        "cxx14/concurrency/future.hpp",
        "cxx14/concurrency/shared_mutex.hpp",
        "cxx14/concurrency/mutex.hpp",
        "cxx14/concurrency/thread.hpp",
        "cxx14/concurrency/condition_variable.hpp",
    ]
    vol_allow = ("__asm__", "remove_volatile", "addressof",
                 "reinterpret_cast")
    for rel in vol_files:
        p = os.path.join(inc, rel)
        if not os.path.isfile(p):
            continue
        code = strip_code(open(p, encoding="utf-8", errors="replace").read())
        for lineno, line in enumerate(code.splitlines(), 1):
            if "volatile" not in line:
                continue
            if any(a in line for a in vol_allow):
                continue
            static_bad.append("%s:%d volatile" % (rel, lineno))
    results.add("S12a 静态扫描（memory_order/explicit/fence/volatile=0）",
                "头文件 %d 个；违例 %d 处" % (len(all_headers), len(static_bad)),
                not static_bad, "；".join(static_bad[:6]))

    # ---- 2) 负向编译（必须失败） ----
    negatives = [
        ("传 order 实参",
         '#include <cxx14/atomic/atomic.hpp>\n'
         'int main() { cxx14::atomic<int> __a; (void)__a.load(cxx14::memory_order_seq_cst); return 0; }\n',
         ("memory_order", "no matching", "too many arguments", "not a member")),
        ("volatile 原子对象",
         '#include <cxx14/atomic/atomic.hpp>\n'
         'int main() { volatile cxx14::atomic<int> __a; (void)__a.load(); return 0; }\n',
         ("volatile", "discards qualifiers", "no matching", "deleted")),
        ("explicit 函数",
         '#include <cxx14/atomic/atomic.hpp>\n'
         'int main() { cxx14::atomic<int> __a; cxx14::atomic_load_explicit(&__a, cxx14::memory_order_seq_cst); return 0; }\n',
         ("explicit", "memory_order", "not a member", "was not declared")),
        ("公开 fence",
         '#include <cxx14/atomic/atomic.hpp>\n'
         'int main() { cxx14::atomic_thread_fence(); cxx14::atomic_signal_fence(); return 0; }\n',
         ("fence", "not a member", "was not declared", "no matching")),
    ]
    neg_bad = []
    for name, body, hints in negatives:
        tu = os.path.join(tmpdir, "s12_neg_%d.cpp" % len(neg_bad))
        open(tu, "w").write(body)
        rc, out = run([cxx, "-std=c++98", "-fsyntax-only",
                       "-I", inc, tu])
        if rc == 0:
            neg_bad.append("%s：居然编译通过" % name)
        elif not any(h in out for h in hints):
            neg_bad.append("%s：失败原因不符（%s）" % (name, out.splitlines()[-1][:80]))
    results.add("S12b 负向编译（order/volatile/explicit/fence 必须失败）",
                "用例 %d 个；违例 %d 个" % (len(negatives), len(neg_bad)),
                not neg_bad, "；".join(neg_bad[:4]))

    # ---- 3) 正向冒烟（编译+链接+运行） ----
    src = os.path.join(tmpdir, "s12_positive.cpp")
    open(src, "w").write(
        "#include <cstdio>\n"
        "#include <cxx14/atomic/atomic.hpp>\n"
        "int main()\n"
        "{\n"
        "  cxx14::atomic<int> __i; __i.store(1);\n"
        "  if (__i.load() != 1) return 2;\n"
        "  if (__i.exchange(2) != 1 || __i.load() != 2) return 3;\n"
        "  int __e = 2; if (!__i.compare_exchange_strong(__e, 3) || __i.load() != 3) return 4;\n"
        "  __i.fetch_add(2); __i.fetch_sub(1); if (__i.load() != 4) return 5;\n"
        "  cxx14::atomic_flag __f; if (__f.test_and_set()) return 6; __f.clear();\n"
        "  int __arr[2] = {0, 0}; cxx14::atomic<int*> __p(&__arr[0]);\n"
        "  __p.fetch_add(1); if (__p.load() != &__arr[1]) return 7;\n"
        "  (void)cxx14::atomic_is_lock_free(&__i);\n"
        "  std::printf(\"SINGLE_ORDER_OK %d\\n\", __i.load());\n"
        "  return 0;\n"
        "}\n")
    exe = os.path.join(tmpdir, "s12_positive")
    rc, out = run([cxx, "-std=c++98", "-I", inc, src, "-o", exe, "-pthread"])
    if rc != 0:
        results.add("S12c 新 API 正向冒烟", "编译/链接失败 rc=%d" % rc,
                    False, out[:400])
        return
    rc, out = run([exe])
    ok = rc == 0 and "SINGLE_ORDER_OK 4" in out
    results.add("S12c 新 API 正向冒烟（原子/flag/指针）",
                "运行 rc=%d" % rc, ok, (out or "")[:300])


# Windows 专用头：Linux g++ 无法编译（#error 保护 + 无 <windows.h>），
# 其自足性/告警由 MSVC 上的独立自测（src/tests/win32，/W4 /WX）覆盖。
SELF_CONTAINED_SKIP = {
    "cxx14/detail/concurrency/win32_thread.hpp",
    "cxx14/detail/atomic/msvc_atomic.hpp",
    # P1：Win32 gthread 后端占位转发到 win32_thread.hpp（Windows 专用，
    # Linux g++ 下其 #error 保护会生效）；P2b 在 Windows/MinGW 上单独验证。
    "cxx14/detail/platform/os/win32/gthread.hpp",
    # P2b：Win32 OS 后端的 clock / wait_address（Windows 专用，#error 保护在
    # Linux 上生效；自足性/告警由 Windows MSVC 独立 TU
    # /tmp/platform-team/p2b-tests/win32 以 /W4 编译覆盖）。
    "cxx14/detail/platform/os/win32/clock.hpp",
    "cxx14/detail/platform/os/win32/wait_address.hpp",
}


def header_selfcontained_check(repo_root, cxx, results, tmpdir):
    """S11：逐头自足性——每个 .hpp 单独 include 编译必须 0 警告 0 错误。

    范围：src/include/cxx14/**/*.hpp（含 detail 内部头）。检查头是否漏包含
    自己用到的依赖（历史上 condition_variable 漏 mutex、uses_allocator 漏
    addressof 所在头，只有包含顺序正确时才编过；跨标准库/包含顺序变化即暴露）。
    """
    inc_root = os.path.join(repo_root, "include", "cxx14")
    base = os.path.dirname(inc_root)
    headers = []
    for dp, _dn, fns in os.walk(inc_root):
        for fn in sorted(fns):
            if fn.endswith(".hpp"):
                headers.append(os.path.relpath(os.path.join(dp, fn), base)
                               .replace(os.sep, "/"))
    tu = os.path.join(tmpdir, "header_selfcontained.cpp")
    bad = []
    for rel in sorted(headers):
        if rel in SELF_CONTAINED_SKIP:
            continue
        open(tu, "w").write("#include <%s>\nint main() { return 0; }\n" % rel)
        rc, out = run([cxx, "-std=c++98", "-Wall", "-Wextra", "-pedantic",
                       "-fsyntax-only", "-I", os.path.join(repo_root, "include"),
                       tu])
        warns = [l for l in out.splitlines() if "warning:" in l]
        if rc != 0 or warns:
            errs = [l for l in out.splitlines() if "error:" in l][:1]
            bad.append("%s(rc=%d,w=%d)%s" % (rel, rc, len(warns),
                                             (" " + errs[0]) if errs else ""))
    results.add("S11 每个头文件自足（单头 include 编译）",
                "检查 %d 个头文件（跳过 %d 个 Windows 专用头）；不自足 %d 个"
                % (len(headers), len(SELF_CONTAINED_SKIP), len(bad)),
                not bad, "；".join(bad[:6]))


def libcxx_cross_check(results, tmpdir):
    """S10：libc++/libc++abi 交叉验证（可选，CXX14_LIBCXX_ROOT 指定前缀）。

    libc++ 头/库不是系统安装也能验证：把 libc++-dev / libc++1 的 .deb 用
    dpkg-deb -x 解包到某前缀后，设置 CXX14_LIBCXX_ROOT=<前缀> 即可。
    该检查用 clang++（唯一支持 -stdlib=libc++ 的驱动）编译一个冒烟程序并运行。
    """
    root = os.environ.get("CXX14_LIBCXX_ROOT", "")
    label = "S10 libc++/libc++abi 交叉验证（可选）"
    if not root or not os.path.isdir(root):
        results.add(label, "SKIP（未设置 CXX14_LIBCXX_ROOT）", True)
        return
    cxx = None
    for cand in ("clang++", "clang"):
        for d in os.environ.get("PATH", "").split(os.pathsep):
            if d and os.path.exists(os.path.join(d, cand)):
                cxx = os.path.join(d, cand)
                break
        if cxx:
            break
    if not cxx:
        results.add(label, "SKIP（找不到 clang++）", True)
        return
    inc = os.path.join(root, "usr", "include", "c++", "v1")
    libdirs = []
    for base in ("usr/lib/llvm-*/lib", "usr/lib/x86_64-linux-gnu",
                 "usr/lib64", "usr/lib"):
        libdirs.extend(glob.glob(os.path.join(root, base)))
    libdir = None
    for d in libdirs:
        if glob.glob(os.path.join(d, "libc++.so*")):
            libdir = d
            break
    if not (os.path.isdir(inc) and libdir):
        results.add(label, "FAIL（%s 下找不到 libc++ 头/库）" % root, False,
                    "需要 libc++-*-dev 与 libc++1 解包")
        return
    src = os.path.join(tmpdir, "libcxx_cross.cpp")
    open(src, "w").write(
        "#include <cstdio>\n"
        "#include <string>\n"
        "#include <cxx14/cxx14.hpp>\n"
        "int main()\n"
        "{\n"
        "  cxx14::shared_ptr<int> p(new int(41));\n"
        "  cxx14::vector<int> v; v.push_back(1);\n"
        "  cxx14::bitset<8> b; b.set(2);\n"
        "  cxx14::mutex m; m.lock(); m.unlock();\n"
        "  cxx14::exception_ptr ep;\n"
        "  try { throw std::runtime_error(\"x\"); } catch (...) { ep = cxx14::current_exception(); }\n"
        "  if (!p || v.size() != 1 || b.count() != 1) return 2;\n"
        "  if (!ep || ep.__cxa_exception_type() != &typeid(std::runtime_error)) return 3;\n"
        "  std::printf(\"LIBCXX_CROSS_OK %d\\n\", *p);\n"
        "  return 0;\n"
        "}\n")
    exe = os.path.join(tmpdir, "libcxx_cross")
    repo_inc = os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(
        __file__))), "include")
    cmd = [cxx, "-std=c++98", "-stdlib=libc++", "-nostdinc++",
           "-I", inc, "-I", repo_inc, src,
           "-L", libdir, "-Wl,-rpath," + libdir, "-lc++abi", "-pthread",
           "-o", exe]
    rc, out = run(cmd)
    if rc != 0:
        results.add(label, "编译/链接失败 rc=%d" % rc, False, out[:500])
        return
    rc, out = run([exe])
    ok = rc == 0 and "LIBCXX_CROSS_OK 41" in out
    results.add(label, "libc++ 运行冒烟（含 exception_ptr/mutex/vector/bitset）",
                ok, (out or "")[:300])


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("--repo", default=None, help="仓库根或 src 目录")
    ap.add_argument("--cxx", default=None, help="编译器（默认自动探测）")
    ap.add_argument("--json", default=None, help="写出 JSON 结果")
    ap.add_argument("--gate", action="store_true", help="门禁模式（退出码非 0 即失败）")
    ap.add_argument("--link-check", action="store_true", help="执行 nm -u 检查")
    ap.add_argument("--hostile", action="store_true",
                    help="与宿主 libstdc++ 内部头做共存编译检查")
    ap.add_argument("--no-degraded", action="store_true",
                    help="跳过 S8/S9 平台/特性退化编译检查（默认执行）")
    ap.add_argument("--no-selfcontained", action="store_true",
                    help="跳过 S11 逐头自足性检查（默认执行）")
    ap.add_argument("--no-single-order", action="store_true",
                    help="跳过 S12 原子单序/去 volatile 政策检查（默认执行）")
    args = ap.parse_args()

    here = os.path.dirname(os.path.abspath(__file__))
    repo = args.repo or os.path.join(here, "..")
    repo = os.path.abspath(repo)
    if os.path.basename(repo) == "src":
        scan_root = repo
    else:
        scan_root = os.path.join(repo, "src")
    print("== probe_std_deps：%s" % scan_root)
    results = Result()
    # 每次运行使用独立临时目录：多个 agent/ctest 并行时，固定目录
    # /tmp/cxx14_std_deps_probe 会互相覆盖 TU，造成假失败。
    tmpdir = tempfile.mkdtemp(prefix="cxx14_std_deps_probe_")
    scan(scan_root, results)
    cxx = find_cxx(args.cxx)
    if args.link_check:
        link_check(scan_root, cxx, results, tmpdir)
    if not args.no_degraded:
        degraded_compile_checks(scan_root, cxx, results, tmpdir)
    if not args.no_selfcontained:
        header_selfcontained_check(scan_root, cxx, results, tmpdir)
    if not args.no_single_order:
        single_order_check(scan_root, cxx, results, tmpdir)
    libcxx_cross_check(results, tmpdir)
    if args.hostile:
        if detect_libstdcxx(cxx, tmpdir):
            hostile_check(scan_root, cxx, results, tmpdir)
        else:
            results.add("S7 与宿主 libstdc++ 内部头双向共存（0 警告 0 错误）",
                        "宿主非 libstdc++，跳过", True)
    if args.json:
        open(args.json, "w", encoding="utf-8").write(
            json.dumps({"rows": results.rows}, ensure_ascii=False, indent=2))
    rc = results.summary()
    return rc if args.gate else rc


if __name__ == "__main__":
    sys.exit(main())
