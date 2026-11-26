#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""GCC 6.4 libstdc++ 智能指针测试集运行器（cxx14_on_cxx98 项目）。

本工具把 GCC 6.4 自带的 libstdc++ 智能指针测试（testsuite/20_util 下
shared_ptr / weak_ptr / unique_ptr / enable_shared_from_this / owner_less /
default_delete 六个目录）接到本仓库的 cxx14:: 智能指针实现上：

1. 扫描 ``src/third_party/gcc-6.4/testsuite/20_util/<dir>/**/*.cc``；
2. 为每个测试生成"适配副本"：
   - ``#include <memory>`` -> ``#include <cxx14/smart_ptr.h>``；
   - 智能指针相关名字的 ``std::`` 前缀 -> ``cxx14::``（其它 std:: 名字保持不动）；
   - 对 ``std::hash<std::shared_ptr<...>>`` 形态做定向替换（智能指针的 hash 特化
     位于 cxx14 命名空间）；
3. 用 profile 指定的编译命令编译（run 型测试再链接 testsuite/util 并执行）；
4. 输出 PASS / FAIL / SKIP 三态的人类可读报告 + JSON 摘要 + TAP，退出码 0/1。

用法示例::

    # 列出全部测试（含 SKIP 原因与模式）
    python3 src/tools/run_gcc_tests.py --list

    # 基线 profile（C++14 + 随库分发的 GCC 6.4 头文件树）全量运行
    python3 src/tools/run_gcc_tests.py

    # 只看 shared_ptr 目录，8 路并行，失败 3 个即早停
    python3 src/tools/run_gcc_tests.py --filter shared_ptr/ --jobs 8 --max-fail 3

    # 切到未来的纯 C++98 profile
    python3 src/tools/run_gcc_tests.py --profile cxx98 --list
    python3 src/tools/run_gcc_tests.py --profile cxx98

profile 切换只需 ``--profile``；两个 profile 的编译命令定义在 ``PROFILES``：

* ``baseline``：``g++ -std=c++14 -nostdinc++ -isystem <third_party>/c++/6
  -isystem <third_party>/<arch>/c++/6 -I src/include ...``，其中 arch 由
  ``g++ -dumpmachine`` 推导；
* ``cxx98``：``g++ -std=c++98``，不带 ``-nostdinc++``/``-isystem``，走宿主
  libstdc++。当前 ``src/include/cxx14/smart_ptr.h`` 仍为 C++14 基线，因此该
  profile 下使用 C++11 语法的测试由静态检查列为 SKIP（cxx11-only），其余测试
  会尝试编译并 FAIL——这正是 C++98 移植的待办清单；移植落地后 profile 会自动
  "变绿"。

退出码：0 = 全部 PASS/SKIP；1 = 存在 FAIL；2 = 运行器自身环境错误。
"""

from __future__ import annotations

import argparse
import json
import os
import re
import subprocess
import sys
import threading
import time
from collections import OrderedDict, deque
from concurrent.futures import FIRST_COMPLETED, ThreadPoolExecutor, wait
from pathlib import Path

# ---------------------------------------------------------------------------
# 路径与常量
# ---------------------------------------------------------------------------

SRC_DIR = Path(__file__).resolve().parents[1]          # <repo>/src
REPO_DIR = SRC_DIR.parent                              # <repo>
TESTS_ROOT = SRC_DIR / "third_party" / "gcc-6.4" / "testsuite"
UTIL_DIR = TESTS_ROOT / "util"
GCC_INCLUDE = SRC_DIR / "third_party" / "gcc-6.4" / "include"
SMART_HEADER = SRC_DIR / "include" / "cxx14" / "smart_ptr.h"
DEFAULT_BUILD_DIR = REPO_DIR / "build" / "gcc-tests"

DEFAULT_TEST_DIRS = (
    "shared_ptr",
    "weak_ptr",
    "unique_ptr",
    "enable_shared_from_this",
    "owner_less",
    "default_delete",
)

# 需要链接进 run 型测试的 testsuite 辅助实现（testsuite_hooks.h 的 VERIFY/异常
# 辅助，testsuite_allocator.h 的计数分配器单例等）。
UTIL_SOURCES = (
    "testsuite_hooks.cc",
    "testsuite_allocator.cc",
)

# 被测库的类外定义（bad_weak_ptr 的 vtable/what、_Sp_locker 构造析构等）。
# 这些符号不在头文件里，run 型测试链接时必须提供，否则会出现 undefined
# reference to `vtable for cxx14::bad_weak_ptr` 之类的链接错误。
PROJECT_SUPPORT_SOURCES = (
    "libs.cpp",
    "shared_ptr_support.cpp",
)
PROJECT_SRC_DIR = SRC_DIR / "src"

PROFILES = OrderedDict(
    [
        (
            "baseline",
            {
                "std": "c++14",
                "nostdinc": True,
                "description": (
                    "C++14 + 随库分发的 GCC 6.4 libstdc++ 头文件树"
                    "（-nostdinc++ + -isystem，基线）"
                ),
            },
        ),
        (
            "cxx98",
            {
                "std": "c++98",
                "nostdinc": False,
                "description": (
                    "纯 C++98 + 宿主 libstdc++（-std=c++98，"
                    "不带 -nostdinc++/-isystem；面向移植后的实现）"
                ),
            },
        ),
    ]
)

# SKIP 分类：category -> 一句话原因（具体测试的原因会附加细节）。
SKIP_CATEGORIES = OrderedDict(
    [
        (
            "dejagnu-negative",
            "负向编译测试（dg-error）：需要 DejaGnu 校验预期编译错误，运行器不做预期错误匹配",
        ),
        (
            "auto_ptr",
            "依赖 std::auto_ptr：vendor 后的 cxx14 头已移除 auto_ptr（C++17 删除），无法等价适配",
        ),
        (
            "libstdc++-internal",
            "依赖 libstdc++ 私有实现类型/设施（如 std::_Sp_*、std::__shared_ptr、std::_S_single），cxx14 命名空间不提供",
        ),
        (
            "cxx11-only",
            "源文件使用 C++11 语法/头文件，纯 C++98 下不可能通过（cxx98 profile 自动跳过，baseline profile 正常执行）",
        ),
        (
            "std-option",
            "测试通过 dg-options 要求当前 profile 不提供的 -std 选项",
        ),
    ]
)

# "软 SKIP"：只在对应 profile 下"按标准模式无法执行"的测试——cxx98 profile 下
# 使用 C++11 语法/头文件、或 dg-options 明确要求 C++11/14 的测试。它们是移植期
# 的观察对象，可用 --no-auto-skip 强制执行（例如观察 C++98 适配后的编译错误），
# 因此与 dejagnu-negative / auto_ptr / libstdc++-internal 这类"硬 SKIP"区分开。
SOFT_SKIP_CATEGORIES = ("cxx11-only", "std-option")

# ---------------------------------------------------------------------------
# DejaGnu 指令解析
# ---------------------------------------------------------------------------

DG_DO_RE = re.compile(r"dg-do\s+(run|compile)\b")
DG_ERROR_RE = re.compile(r"dg-error\b")
DG_OPT_RE = re.compile(r'dg-options\s+"([^"]*)"')
DG_REQ_RE = re.compile(r"dg-require-([A-Za-z0-9_+-]+)")
DG_REQUIRE_HANDLED = {"cstdint", "gthreads"}  # 由编译命令天然满足/加 -pthread

# 依赖 libstdc++ 私有实现的名字：std::_Sp_*、std::__shared_ptr、std::_S_single ...
INTERNAL_RE = re.compile(r"std::(?:__[A-Za-z_]|_[A-Z][A-Za-z0-9_]*)")

# 显式使用 std::auto_ptr 的测试无法适配（基线已移除 auto_ptr）。
AUTO_PTR_RE = re.compile(r"\bstd::auto_ptr\b")

# ---------------------------------------------------------------------------
# C++11 依赖静态探测（仅用于 cxx98 profile 的 SKIP 分类与报告字段）
# ---------------------------------------------------------------------------

CXX11_HEADER_RE = re.compile(
    r"#\s*include\s*<("
    + "|".join(
        [
            "type_traits",
            "random",
            "thread",
            "atomic",
            "mutex",
            "chrono",
            "ratio",
            "regex",
            "unordered_map",
            "unordered_set",
            "initializer_list",
            "tuple",
            "future",
            "condition_variable",
            "system_error",
            "codecvt",
            "typeindex",
            "shared_mutex",
            "filesystem",
            "any",
            "optional",
            "variant",
            "string_view",
            "memory_resource",
            "numbers",
            "ranges",
            "concepts",
            "coroutine",
            "bit",
            "compare",
            "source_location",
            "format",
            "span",
            "barrier",
            "latch",
            "semaphore",
            "charconv",
            "execution",
        ]
    )
    + r")>"
)

CXX11_PATTERNS = (
    (re.compile(r"\bnullptr\b"), "nullptr"),
    (re.compile(r"\bconstexpr\b"), "constexpr"),
    (re.compile(r"\bstatic_assert\b"), "static_assert"),
    (re.compile(r"\bnoexcept\b"), "noexcept"),
    (re.compile(r"=\s*delete\b"), "= delete"),
    (re.compile(r"=\s*default\b"), "= default"),
    (re.compile(r"\busing\s+[A-Za-z_][A-Za-z0-9_]*\s*="), "using 别名"),
    (re.compile(r"\bdecltype\b"), "decltype"),
    (re.compile(r"\bauto\s+[A-Za-z_&*]"), "auto"),
    (re.compile(r"\btemplate\s*<[^;>]*\.\.\."), "可变参数模板"),
    (re.compile(r"\bstd::(?:move|forward)\b"), "std::move/forward"),
    (
        re.compile(
            r"\bstd::(?:is_[a-z_]+|enable_if|conditional|integral_constant|declval|"
            r"remove_[a-z_]+|add_[a-z_]+|decay|common_type|underlying_type|"
            r"aligned_storage|result_of|tuple|initializer_list|atomic|thread|"
            r"mutex|chrono|random|memory_order|to_string|u16string|u32string)\b"
        ),
        "C++11 标准库设施",
    ),
    (re.compile(r"\[\s*(?:&|=)?\s*(?:[A-Za-z_][A-Za-z0-9_]*)?\s*\]\s*\("), "lambda"),
    (re.compile(r"\b(?:override|final)\b"), "override/final"),
    (re.compile(r"\benum\s+class\b"), "enum class"),
    (re.compile(r"\bthread_local\b"), "thread_local"),
    (re.compile(r"\b(?:char16_t|char32_t)\b"), "char16_t/char32_t"),
)

# ---------------------------------------------------------------------------
# 源码适配：<memory> -> <cxx14/smart_ptr.h>，智能指针名字 std:: -> cxx14::
# ---------------------------------------------------------------------------

# 需要把 std:: 前缀换成 cxx14:: 的名字（覆盖任务要求的全部名字 + GCC 测试实际
# 用到的 _explicit 原子自由函数）。按长度倒序排列更直观，但匹配用 \b 边界，
# 顺序不影响正确性（atomic_*_explicit 不会被 atomic_* 抢先匹配）。
SMART_POINTER_NAMES = (
    "unique_ptr",
    "shared_ptr",
    "weak_ptr",
    "enable_shared_from_this",
    "owner_less",
    "default_delete",
    "bad_weak_ptr",
    "make_shared",
    "make_unique",
    "allocate_shared",
    "get_deleter",
    "static_pointer_cast",
    "dynamic_pointer_cast",
    "const_pointer_cast",
    "atomic_load",
    "atomic_store",
    "atomic_exchange",
    "atomic_compare_exchange_weak",
    "atomic_compare_exchange_strong",
    "atomic_load_explicit",
    "atomic_store_explicit",
    "atomic_exchange_explicit",
    "atomic_compare_exchange_weak_explicit",
    "atomic_compare_exchange_strong_explicit",
    "atomic_is_lock_free",
)

NAME_RE = re.compile(
    r"\bstd::(" + "|".join(sorted(SMART_POINTER_NAMES, key=len, reverse=True)) + r")\b"
)

# std::hash<std::shared_ptr<...>> 等：智能指针的 hash 特化在 cxx14 命名空间。
HASH_RE = re.compile(r"\bstd::hash<\s*std::(shared_ptr|weak_ptr|unique_ptr)\b")

INCLUDE_MEMORY_RE = re.compile(r"^([ \t]*#[ \t]*include[ \t]*)<memory>", re.MULTILINE)


def adapt_source(text: str) -> str:
    """把 GCC 测试源码适配到 cxx14:: 智能指针。

    只做"名字空间搬家"级别的机械变换：
    * <memory> -> <cxx14/smart_ptr.h>（只替换 include 指令，不动其它头文件）；
    * std::<智能指针名字> -> cxx14::<名字>（含原子自由函数、转型函数、get_deleter）；
    * std::hash<std::shared_ptr|weak_ptr|unique_ptr> 的前缀一起搬；
    * 其余 std:: 名字（vector/string/cout/move/forward/is_same ...）保持不动。
    """
    text = INCLUDE_MEMORY_RE.sub(r"\1<cxx14/smart_ptr.h>", text)
    text = HASH_RE.sub(lambda m: "cxx14::hash<cxx14::" + m.group(1), text)
    text = NAME_RE.sub(lambda m: "cxx14::" + m.group(1), text)
    return text


# ---------------------------------------------------------------------------
# 测试发现与元数据
# ---------------------------------------------------------------------------


class TestCase:
    __slots__ = (
        "id",
        "path",
        "relpath",
        "dirname",
        "mode",
        "requested_std",
        "extra_flags",
        "has_dg_error",
        "requires",
        "cxx11_deps",
        "skip_category",
        "skip_reason",
        "skip_soft",
        "text",
    )

    def __init__(self, path: Path, tests_root: Path):
        self.path = path
        self.relpath = path.relative_to(tests_root / "20_util").as_posix()
        self.id = self.relpath[:-3] if self.relpath.endswith(".cc") else self.relpath
        self.dirname = self.relpath.split("/", 1)[0]
        self.text = path.read_text(encoding="utf-8", errors="replace")
        self.mode = "run"
        self.requested_std = ""
        self.extra_flags = []
        self.has_dg_error = False
        self.requires = []
        self.cxx11_deps = []
        self.skip_category = None
        self.skip_reason = None
        self.skip_soft = False
        self._parse_directives()

    def _parse_directives(self) -> None:
        head = "\n".join(self.text.splitlines()[:200])

        m = DG_DO_RE.search(head)
        if m and m.group(1) == "compile":
            self.mode = "compile"

        self.has_dg_error = bool(DG_ERROR_RE.search(head))

        flags = []
        for m in DG_OPT_RE.finditer(head):
            for token in m.group(1).split():
                if not token.startswith("-"):
                    continue
                if token.startswith("-std="):
                    self.requested_std = token[len("-std=") :]
                    continue
                if token == "-pthreads":  # Solaris 拼写，Linux 上等价 -pthread
                    token = "-pthread"
                if token not in flags:
                    flags.append(token)
        self.extra_flags = flags

        self.requires = [m.group(1) for m in DG_REQ_RE.finditer(head)]
        if "gthreads" in self.requires and "-pthread" not in self.extra_flags:
            self.extra_flags.append("-pthread")

        # C++11 依赖探测（只为 cxx98 profile 分类 / 报告字段）
        deps = []
        for m in CXX11_HEADER_RE.finditer(self.text):
            deps.append("<%s>" % m.group(1))
        for rx, label in CXX11_PATTERNS:
            if rx.search(self.text):
                deps.append(label)
        # 去重保序
        seen = set()
        self.cxx11_deps = [d for d in deps if not (d in seen or seen.add(d))]

    @property
    def safe_id(self) -> str:
        return self.id.replace("/", "__")

    def __repr__(self) -> str:  # pragma: no cover - 调试用
        return "TestCase(%r)" % self.id


def classify(case: TestCase, profile: str, auto_skip: bool = True) -> None:
    """按优先级判定 SKIP；不满足 SKIP 条件的测试保持 READY（待执行）。

    auto_skip=False 时只保留硬 SKIP（负向测试 / auto_ptr / libstdc++ 私有设施），
    软 SKIP（cxx11-only、std-option）会被强制执行，便于移植期观察。
    """
    if case.has_dg_error:
        case.skip_category = "dejagnu-negative"
        case.skip_reason = SKIP_CATEGORIES["dejagnu-negative"]
        return

    if AUTO_PTR_RE.search(case.text):
        case.skip_category = "auto_ptr"
        case.skip_reason = SKIP_CATEGORIES["auto_ptr"]
        return

    m = INTERNAL_RE.search(case.text)
    if m:
        case.skip_category = "libstdc++-internal"
        case.skip_reason = (
            SKIP_CATEGORIES["libstdc++-internal"] + "；实际用到：" + m.group(0)
        )
        return

    if profile != "baseline":
        if case.cxx11_deps:
            case.skip_category = "cxx11-only"
            case.skip_reason = (
                SKIP_CATEGORIES["cxx11-only"]
                + "；探测到："
                + "、".join(case.cxx11_deps[:4])
            )
        else:
            std = case.requested_std
            if std and not std.startswith("c++98"):
                case.skip_category = "std-option"
                case.skip_reason = (
                    SKIP_CATEGORIES["std-option"] + "；dg-options 要求 -std=" + std
                )
        if case.skip_category:
            case.skip_soft = True

    if not auto_skip and case.skip_soft:
        case.skip_category = None
        case.skip_reason = None
        case.skip_soft = False


def discover(
    tests_root: Path = TESTS_ROOT,
    test_dirs=DEFAULT_TEST_DIRS,
    filters=(),
) -> list:
    root = tests_root / "20_util"
    if not root.is_dir():
        raise SystemExit("错误：找不到测试目录 %s" % root)

    cases = []
    for d in test_dirs:
        dirpath = root / d
        if not dirpath.is_dir():
            print("警告：跳过不存在的目录 %s" % dirpath, file=sys.stderr)
            continue
        for path in sorted(dirpath.rglob("*.cc")):
            case = TestCase(path, tests_root)
            if filters and not any(f in case.id for f in filters):
                continue
            cases.append(case)
    return cases


# ---------------------------------------------------------------------------
# Profile 编译命令
# ---------------------------------------------------------------------------


def target_triple(cxx: str) -> str:
    try:
        out = subprocess.check_output(
            [cxx, "-dumpmachine"], text=True, stderr=subprocess.STDOUT
        ).strip()
    except (OSError, subprocess.CalledProcessError) as exc:
        raise SystemExit("错误：无法通过 %s -dumpmachine 推导目标三元组：%s" % (cxx, exc))
    return out.splitlines()[0].strip()


def profile_flags(profile: str, cxx: str) -> list:
    """返回某个 profile 下所有测试共用的编译/链接选项。"""
    if profile not in PROFILES:
        raise SystemExit("错误：未知 profile %r" % profile)
    p = PROFILES[profile]
    triple = target_triple(cxx)

    flags = ["-std=" + p["std"], "-O0", "-g0", "-fno-diagnostics-color"]
    if p["nostdinc"]:
        flags += [
            "-nostdinc++",
            "-isystem",
            str(GCC_INCLUDE / "c++" / "6"),
            "-isystem",
            str(GCC_INCLUDE / triple / "c++" / "6"),
        ]
    flags += [
        "-I",
        str(SRC_DIR / "include"),
        "-I",
        str(UTIL_DIR),
        # 让 VERIFY 展开为 assert：GCC testsuite 的测试通常写
        # `int main(){ test01(); return 0; }`，只有 assert 版本才能在运行时
        # 真正暴露 VERIFY 失败（否则失败会被静默吞掉）。
        "-D_GLIBCXX_ASSERT",
        "-pthread",
    ]
    return flags


def build_util_objects(profile: str, flags: list, cxx: str, build_dir: Path) -> list:
    """预编译 testsuite/util 的辅助实现，供 run 型测试链接。"""
    util_build = build_dir / "_util"
    util_build.mkdir(parents=True, exist_ok=True)
    objects = []
    for source in UTIL_SOURCES:
        src = UTIL_DIR / source
        obj = util_build / (src.stem + ".o")
        cmd = [cxx] + flags + ["-c", str(src), "-o", str(obj)]
        proc = subprocess.run(
            cmd,
            cwd=str(util_build),
            stdout=subprocess.PIPE,
            stderr=subprocess.STDOUT,
            text=True,
            timeout=180,
        )
        if proc.returncode != 0:
            if profile == "baseline":
                sys.stderr.write(
                    "错误：profile %s 的 testsuite 辅助文件编译失败：%s\n%s\n"
                    % (profile, src, proc.stdout)
                )
                raise SystemExit(2)
            sys.stderr.write(
                "警告：profile %s 下 testsuite 辅助文件编译失败（移植期预期），"
                "跳过 %s：%s\n" % (profile, source, summarize_output(proc.stdout))
            )
            continue
        objects.append(obj)
    return objects


def build_support_objects(profile: str, flags: list, cxx: str, build_dir: Path) -> list:
    """预编译被测库的类外定义（src/src/*.cpp）。

    baseline profile 下这是硬性依赖；cxx98 profile 下这些源码仍是 C++14 基线，
    编译失败属于"移植尚未完成"的预期情况：打印警告并返回空列表，让测试继续
    执行（后续会以链接失败的形式暴露待移植的符号）。
    """
    support_build = build_dir / "_support"
    support_build.mkdir(parents=True, exist_ok=True)
    objects = []
    for source in PROJECT_SUPPORT_SOURCES:
        src = PROJECT_SRC_DIR / source
        obj = support_build / (src.stem + ".o")
        cmd = [cxx] + flags + ["-c", str(src), "-o", str(obj)]
        proc = subprocess.run(
            cmd,
            cwd=str(support_build),
            stdout=subprocess.PIPE,
            stderr=subprocess.STDOUT,
            text=True,
            timeout=180,
        )
        if proc.returncode != 0:
            if profile == "baseline":
                sys.stderr.write(
                    "错误：link 支持 TU 编译失败：%s\n%s\n" % (src, proc.stdout)
                )
                raise SystemExit(2)
            sys.stderr.write(
                "警告：profile %s 下 %s 仍按 C++14 基线编译失败，"
                "跳过该支持对象（移植完成后自然恢复）：\n%s\n"
                % (profile, source, summarize_output(proc.stdout))
            )
            continue
        objects.append(obj)
    return objects


# ---------------------------------------------------------------------------
# 单个测试的执行
# ---------------------------------------------------------------------------


def _run_process(cmd, cwd: Path, timeout: float):
    """执行命令，返回 (returncode, 合并输出)。超时返回 124。"""
    try:
        proc = subprocess.run(
            [str(c) for c in cmd],
            cwd=str(cwd),
            stdout=subprocess.PIPE,
            stderr=subprocess.STDOUT,
            text=True,
            timeout=timeout,
        )
        return proc.returncode, proc.stdout
    except subprocess.TimeoutExpired as exc:
        out = exc.stdout or ""
        if isinstance(out, bytes):
            out = out.decode("utf-8", "replace")
        return 124, out + "\n[超时：%.0fs]" % timeout
    except FileNotFoundError:
        return 127, "命令不存在：%s" % cmd[0]


def summarize_output(output: str, limit: int = 3) -> str:
    lines = [line.strip() for line in output.splitlines() if line.strip()]
    errors = [
        line
        for line in lines
        if "error:" in line or "undefined reference" in line or "Assertion" in line
    ]
    picked = errors[:limit] if errors else lines[:limit]
    text = " | ".join(picked)
    if len(text) > 600:
        text = text[:597] + "..."
    return text


def run_test(case: TestCase, ctx) -> dict:
    started = time.time()
    build_dir = ctx.build_dir / "tests" / case.safe_id
    build_dir.mkdir(parents=True, exist_ok=True)

    adapted = adapt_source(case.text)
    source = build_dir / "test.cc"
    source.write_text(adapted, encoding="utf-8")

    flags = list(ctx.flags) + list(case.extra_flags)
    result = {
        "id": case.id,
        "dir": case.dirname,
        "file": case.relpath,
        "mode": case.mode,
        "status": None,
        "stage": None,
        "detail": "",
        "duration_s": 0.0,
        "cxx11_deps": list(case.cxx11_deps),
        "skip_category": None,
        "skip_reason": None,
        "skip_soft": False,
        "compile_command": None,
    }

    if case.mode == "compile":
        obj = build_dir / "test.o"
        cmd = [ctx.cxx] + flags + ["-c", str(source), "-o", str(obj)]
        result["compile_command"] = cmd
        rc, out = _run_process(cmd, build_dir, ctx.timeout)
        (build_dir / "compile.log").write_text(out, encoding="utf-8")
        if rc != 0:
            result.update(
                status="FAIL",
                stage="compile",
                detail=summarize_output(out),
            )
        else:
            result["status"] = "PASS"
    else:
        binary = build_dir / "test"
        cmd = (
            [ctx.cxx]
            + flags
            + [str(source)]
            + [str(o) for o in ctx.support_objects]
            + [str(o) for o in ctx.util_objects]
            + ["-o", str(binary)]
        )
        result["compile_command"] = cmd
        rc, out = _run_process(cmd, build_dir, ctx.timeout)
        (build_dir / "compile.log").write_text(out, encoding="utf-8")
        if rc != 0:
            result.update(status="FAIL", stage="compile", detail=summarize_output(out))
        else:
            rc, out = _run_process([str(binary)], build_dir, ctx.timeout)
            (build_dir / "run.log").write_text(out, encoding="utf-8")
            if rc != 0:
                result.update(
                    status="FAIL",
                    stage="run",
                    detail="运行退出码 %d：%s" % (rc, summarize_output(out)),
                )
            else:
                result["status"] = "PASS"

    result["duration_s"] = round(time.time() - started, 2)
    return result


def skipped_result(case: TestCase) -> dict:
    return {
        "id": case.id,
        "dir": case.dirname,
        "file": case.relpath,
        "mode": case.mode,
        "status": "SKIP",
        "stage": None,
        "detail": "",
        "duration_s": 0.0,
        "cxx11_deps": list(case.cxx11_deps),
        "skip_category": case.skip_category,
        "skip_reason": case.skip_reason,
        "skip_soft": case.skip_soft,
        "compile_command": None,
    }


# ---------------------------------------------------------------------------
# 并行执行（支持 --max-fail 早停）
# ---------------------------------------------------------------------------


def execute(cases, ctx, jobs: int, max_fail: int, progress: bool):
    """并行执行测试；返回 (results_by_id, not_run_ids, stopped_early)。"""
    total = len(cases)
    results = {}
    notrun = []
    failed = 0
    stopped = False
    queue = deque(cases)
    running = {}
    finished = 0
    lock_stdout = threading.Lock()

    def report_line(text):
        if not progress:
            return
        with lock_stdout:
            sys.stderr.write(text + "\n")
            sys.stderr.flush()

    with ThreadPoolExecutor(max_workers=max(1, jobs)) as pool:
        while True:
            while queue and len(running) < jobs and not stopped:
                case = queue.popleft()
                running[pool.submit(run_test, case, ctx)] = case

            if not running:
                break

            done, _ = wait(list(running), return_when=FIRST_COMPLETED)
            for fut in done:
                case = running.pop(fut)
                try:
                    res = fut.result()
                except Exception as exc:  # pragma: no cover - 防御性
                    res = {
                        "id": case.id,
                        "dir": case.dirname,
                        "file": case.relpath,
                        "mode": case.mode,
                        "status": "FAIL",
                        "stage": "runner",
                        "detail": "运行器内部异常：%r" % (exc,),
                        "duration_s": 0.0,
                        "cxx11_deps": list(case.cxx11_deps),
                        "skip_category": None,
                        "skip_reason": None,
                        "skip_soft": False,
                        "compile_command": None,
                    }
                results[case.id] = res
                finished += 1
                report_line(
                    "[%3d/%3d] %-4s %-52s %5.1fs"
                    % (finished, total, res["status"], case.id, res["duration_s"])
                )
                if res["status"] == "FAIL":
                    failed += 1
                    if max_fail and failed >= max_fail:
                        stopped = True

    if stopped:
        while queue:
            notrun.append(queue.popleft().id)

    return results, notrun, stopped


# ---------------------------------------------------------------------------
# 报告
# ---------------------------------------------------------------------------


def aggregate(results, cases):
    by_dir = OrderedDict()
    for d in DEFAULT_TEST_DIRS:
        by_dir[d] = OrderedDict(total=0, PASS=0, FAIL=0, SKIP=0)
    for case in cases:
        by_dir.setdefault(
            case.dirname, OrderedDict(total=0, PASS=0, FAIL=0, SKIP=0)
        )
        by_dir[case.dirname]["total"] += 1
    for res in results.values():
        by_dir.setdefault(
            res["dir"], OrderedDict(total=0, PASS=0, FAIL=0, SKIP=0)
        )
        by_dir[res["dir"]][res["status"]] += 1

    skip_categories = OrderedDict()
    for res in results.values():
        if res["status"] != "SKIP":
            continue
        cat = res["skip_category"] or "other"
        item = skip_categories.setdefault(cat, 0)
        skip_categories[cat] = item + 1

    summary = OrderedDict(
        total=len(cases),
        PASS=sum(1 for r in results.values() if r["status"] == "PASS"),
        FAIL=sum(1 for r in results.values() if r["status"] == "FAIL"),
        SKIP=sum(1 for r in results.values() if r["status"] == "SKIP"),
    )
    return by_dir, skip_categories, summary


def human_report(
    args, cases, results, notrun, stopped, flags, cxx, build_dir, elapsed=0.0, out=None
):
    by_dir, skip_categories, summary = aggregate(results, cases)
    total = len(cases)
    if out is None:
        out = sys.stdout
    width = 72

    def line(text=""):
        out.write(text + "\n")

    line("=" * width)
    line("GCC 6.4 libstdc++ 智能指针测试集 — profile: %s" % args.profile)
    line("=" * width)
    line("编译器  : %s (%s)" % (compiler_banner(cxx), target_triple(cxx)))
    line("profile : %s" % PROFILES[args.profile]["description"])
    line("编译选项: %s" % " ".join(flags))
    line("构建目录: %s" % build_dir)
    line("耗时    : %.1fs" % elapsed)
    line("")
    line(
        "总计 %d 个测试： PASS %d  FAIL %d  SKIP %d%s"
        % (
            summary["total"],
            summary["PASS"],
            summary["FAIL"],
            summary["SKIP"],
            ("  未执行 %d（--max-fail 早停）" % len(notrun)) if notrun else "",
        )
    )
    line("")
    line("按目录：")
    line("  %-28s %5s %5s %5s %5s" % ("目录", "总数", "PASS", "FAIL", "SKIP"))
    for d, counts in by_dir.items():
        if counts["total"] == 0:
            continue
        line(
            "  %-28s %5d %5d %5d %5d"
            % (d, counts["total"], counts["PASS"], counts["FAIL"], counts["SKIP"])
        )
    line("")

    if skip_categories:
        line("SKIP 分类：")
        soft_total = 0
        for cat, count in skip_categories.items():
            soft = cat in SOFT_SKIP_CATEGORIES
            soft_total += count if soft else 0
            line(
                "  %-22s %4d  %s%s"
                % (cat, count, SKIP_CATEGORIES.get(cat, ""), "（软）" if soft else "（硬）")
            )
        if soft_total:
            line("")
            line(
                "提示：%d 个软 SKIP（cxx11-only/std-option）可用 --no-auto-skip 强制执行，"
                "用于 C++98 移植期观察编译错误。" % soft_total
            )
        line("")

    failures = [r for r in results.values() if r["status"] == "FAIL"]
    if failures:
        line("FAIL（%d）：" % len(failures))
        for res in sorted(failures, key=lambda r: r["id"]):
            tag = (
                res["stage"]
                if res["stage"] == res["mode"]
                else "%s/%s" % (res["mode"], res["stage"])
            )
            line("  - %s [%s] %s" % (res["id"], tag, res["detail"]))
        line("")

    if stopped:
        line("注意：达到 --max-fail 限制提前停止，剩余 %d 个测试未执行。" % len(notrun))
        line("")

    if not failures:
        line("结论：全部可执行测试通过（FAIL=0）。")
    else:
        line("结论：存在 %d 个 FAIL，退出码 1。" % len(failures))
    line("")
    line("机器可读报告（JSON）：%s" % (args.json_path or "<未写>"))
    line("适配副本与日志目录  ：%s" % build_dir)
    line("切换 profile        ：--profile cxx98（纯 C++98，-std=c++98，不走 -nostdinc++）")
    line("=" * width)
    return summary, by_dir, skip_categories


def tap_report(results, cases, out=None):
    if out is None:
        out = sys.stdout
    print("TAP version 13", file=out)
    ordered = [results[c.id] for c in cases if c.id in results]
    for idx, res in enumerate(ordered, 1):
        if res["status"] == "SKIP":
            print(
                "ok %d - %s # SKIP %s"
                % (idx, res["id"], (res["skip_reason"] or "").replace("\n", " ")),
                file=out,
            )
        elif res["status"] == "PASS":
            print("ok %d - %s" % (idx, res["id"]), file=out)
        else:
            print(
                "not ok %d - %s # %s"
                % (idx, res["id"], (res["detail"] or "").replace("\n", " ")),
                file=out,
            )
    print("1..%d" % len(ordered), file=out)
    out.flush()


def write_json(path: Path, args, cases, results, notrun, stopped, flags, cxx, build_dir, elapsed=0.0):
    by_dir, skip_categories, summary = aggregate(results, cases)
    payload = OrderedDict(
        schema="cxx14-gcc-smart-ptr-tests/1",
        tool="src/tools/run_gcc_tests.py",
        generated_at=time.strftime("%Y-%m-%dT%H:%M:%S%z"),
        profile=OrderedDict(
            name=args.profile,
            std=PROFILES[args.profile]["std"],
            description=PROFILES[args.profile]["description"],
        ),
        compiler=OrderedDict(
            command=cxx,
            version=compiler_banner(cxx),
            target=target_triple(cxx),
        ),
        flags=list(flags),
        build_dir=str(build_dir),
        duration_s=round(elapsed, 2),
        summary=OrderedDict(
            total=summary["total"],
            **{"pass": summary["PASS"]},
            fail=summary["FAIL"],
            skip=summary["SKIP"],
            not_run=len(notrun),
            stopped_early=stopped,
        ),
        by_dir={d: dict(c) for d, c in by_dir.items() if c["total"]},
        skip_categories={c: n for c, n in skip_categories.items()},
        results=[results[c.id] for c in cases if c.id in results],
        not_run=list(notrun),
    )
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text(
        json.dumps(payload, ensure_ascii=False, indent=2) + "\n", encoding="utf-8"
    )


# ---------------------------------------------------------------------------
# 入口
# ---------------------------------------------------------------------------


def compiler_banner(cxx: str) -> str:
    try:
        out = subprocess.check_output(
            [cxx, "--version"], text=True, stderr=subprocess.STDOUT
        )
        return out.splitlines()[0].strip()
    except (OSError, subprocess.CalledProcessError):
        return cxx


class RunContext:
    __slots__ = ("cxx", "flags", "util_objects", "support_objects", "build_dir", "timeout")

    def __init__(self, cxx, flags, util_objects, support_objects, build_dir, timeout):
        self.cxx = cxx
        self.flags = flags
        self.util_objects = util_objects
        self.support_objects = support_objects
        self.build_dir = build_dir
        self.timeout = timeout


def parse_args(argv):
    parser = argparse.ArgumentParser(
        description="编译/运行 GCC 6.4 libstdc++ 智能指针测试集（cxx14:: 实现）",
        formatter_class=argparse.RawDescriptionHelpFormatter,
        epilog="profile：baseline（默认，C++14 + GCC 6.4 头文件树）/ cxx98（纯 C++98，移植后用）",
    )
    parser.add_argument(
        "--list",
        action="store_true",
        help="只列出发现的测试（模式与 SKIP 原因），不编译",
    )
    parser.add_argument(
        "--filter",
        action="append",
        default=[],
        metavar="SUBSTR",
        help="只运行 id 包含该子串的测试（可重复）",
    )
    parser.add_argument(
        "--jobs", type=int, default=min(8, os.cpu_count() or 4), help="并行任务数"
    )
    parser.add_argument(
        "--max-fail",
        type=int,
        default=0,
        metavar="N",
        help="失败 N 个后提前停止（0=不限制）",
    )
    parser.add_argument(
        "--no-auto-skip",
        action="store_true",
        help=(
            "强制执行为 cxx11-only/std-option 的软 SKIP 测试（只保留负向/auto_ptr/"
            "私有设施等硬 SKIP）；移植期观察 C++98 编译错误用"
        ),
    )
    parser.add_argument(
        "--profile",
        choices=list(PROFILES),
        default="baseline",
        help="编译 profile（默认 baseline）",
    )
    parser.add_argument(
        "--cxx", default=os.environ.get("CXX", "g++"), help="编译器命令（默认 g++）"
    )
    parser.add_argument(
        "--build-dir",
        default=str(DEFAULT_BUILD_DIR),
        help="构建目录（默认为 <repo>/build/gcc-tests，已被 .gitignore 忽略）",
    )
    parser.add_argument(
        "--json",
        default=None,
        metavar="PATH",
        help="JSON 报告路径（默认 <build-dir>/<profile>/report.json；'-' 输出到 stdout）",
    )
    parser.add_argument(
        "--tap", action="store_true", help="额外输出 TAP 风格结果"
    )
    parser.add_argument(
        "--timeout",
        type=float,
        default=120.0,
        help="单个测试编译/运行超时秒数（默认 120）",
    )
    parser.add_argument(
        "--quiet", action="store_true", help="不打印逐测试进度行"
    )
    parser.add_argument(
        "--clean",
        action="store_true",
        help="运行前清空该 profile 的构建目录（适配副本会重新生成）",
    )
    return parser.parse_args(argv)


def cmd_list(args, cases, cxx):
    flags = profile_flags(args.profile, cxx)
    print("GCC 6.4 智能指针测试集 — profile: %s（仅列出，不编译）" % args.profile)
    print("编译选项: %s" % " ".join(flags))
    print("")
    id_width = min(76, max([len(c.id) for c in cases] + [31]))
    for case in cases:
        status = "SKIP" if case.skip_category else "RUN "
        tail = ""
        if case.skip_category:
            tail = "  [%s] %s" % (case.skip_category, case.skip_reason)
        print("%-*s %-7s %s%s" % (id_width, case.id, case.mode, status, tail))
    by_cat = OrderedDict()
    for case in cases:
        if case.skip_category:
            by_cat[case.skip_category] = by_cat.get(case.skip_category, 0) + 1
    ready = len(cases) - sum(by_cat.values())
    soft = sum(by_cat.get(c, 0) for c in SOFT_SKIP_CATEGORIES)
    print("")
    print(
        "总计 %d 个测试： 可执行 %d，SKIP %d（其中软 SKIP %d）"
        % (len(cases), ready, sum(by_cat.values()), soft)
    )
    for cat, count in by_cat.items():
        marker = "（软，--no-auto-skip 可强制）" if cat in SOFT_SKIP_CATEGORIES else "（硬）"
        print(
            "  %-22s %4d  %s%s"
            % (cat, count, SKIP_CATEGORIES.get(cat, ""), marker)
        )
    return 0


def main(argv=None):
    started_at = time.time()
    args = parse_args(argv if argv is not None else sys.argv[1:])

    if not TESTS_ROOT.is_dir():
        print("错误：找不到测试集 %s" % TESTS_ROOT, file=sys.stderr)
        return 2
    if not SMART_HEADER.is_file():
        print("错误：找不到被测头文件 %s" % SMART_HEADER, file=sys.stderr)
        return 2

    cases = discover(TESTS_ROOT, DEFAULT_TEST_DIRS, args.filter)
    if not cases:
        print("错误：没有匹配的测试（--filter 是否过严？）", file=sys.stderr)
        return 2

    profile = args.profile
    auto_skip = not args.no_auto_skip
    for case in cases:
        classify(case, profile, auto_skip=auto_skip)

    if args.list:
        return cmd_list(args, cases, args.cxx)

    cxx = args.cxx
    flags = profile_flags(profile, cxx)
    build_dir = Path(args.build_dir).resolve() / profile
    if args.clean and build_dir.exists():
        import shutil

        shutil.rmtree(build_dir)
    build_dir.mkdir(parents=True, exist_ok=True)

    args.json_path = None
    if args.json == "-":
        json_path = None
    elif args.json:
        json_path = Path(args.json).resolve()
    else:
        json_path = build_dir / "report.json"
    args.json_path = str(json_path) if json_path else "-"

    if not args.quiet:
        print(
            "profile: %s — %s" % (profile, PROFILES[profile]["description"]),
            file=sys.stderr,
        )
        print(
            "编译器 : %s (%s)" % (compiler_banner(cxx), target_triple(cxx)),
            file=sys.stderr,
        )
        print("构建目录: %s" % build_dir, file=sys.stderr)

    try:
        util_objects = build_util_objects(profile, flags, cxx, build_dir)
    except SystemExit as exc:
        return int(exc.code or 2)
    support_objects = build_support_objects(profile, flags, cxx, build_dir)

    ctx = RunContext(
        cxx, flags, util_objects, support_objects, build_dir, args.timeout
    )

    ready = [c for c in cases if not c.skip_category]
    skipped = [c for c in cases if c.skip_category]

    results = OrderedDict((c.id, skipped_result(c)) for c in skipped)

    stopped = False
    notrun = []
    if ready:
        if not args.quiet:
            print(
                "开始执行 %d 个可执行测试（SKIP %d，jobs=%d）..."
                % (len(ready), len(skipped), args.jobs),
                file=sys.stderr,
            )
        exec_results, notrun, stopped = execute(
            ready, ctx, args.jobs, args.max_fail, not args.quiet
        )
        results.update(exec_results)

    # 按发现顺序整理结果，保证报告稳定。
    ordered_results = OrderedDict((c.id, results[c.id]) for c in cases if c.id in results)

    # stdout 留给机器可读输出：--json - 时 stdout 只有 JSON；--tap 时 stdout 只有
    # TAP。人类可读汇总在两种情况下都转到 stderr，避免破坏解析。
    json_to_stdout = json_path is None
    if json_to_stdout:
        human_out = sys.stderr
    elif args.tap:
        human_out = sys.stderr
    else:
        human_out = sys.stdout

    if args.tap:
        tap_report(ordered_results, cases, out=sys.stderr if json_to_stdout else sys.stdout)

    elapsed = time.time() - started_at
    summary, by_dir, skip_categories = human_report(
        args,
        cases,
        ordered_results,
        notrun,
        stopped,
        flags,
        cxx,
        build_dir,
        elapsed,
        out=human_out,
    )

    if json_path is not None:
        write_json(
            json_path,
            args,
            cases,
            ordered_results,
            notrun,
            stopped,
            flags,
            cxx,
            build_dir,
            elapsed,
        )
        if not args.quiet:
            print("已写入 JSON 报告：%s" % json_path, file=human_out)
    else:
        payload = OrderedDict(
            profile=profile,
            summary=OrderedDict(
                total=len(cases),
                **{"pass": summary["PASS"]},
                fail=summary["FAIL"],
                skip=summary["SKIP"],
                not_run=len(notrun),
            ),
            results=[ordered_results[c.id] for c in cases if c.id in ordered_results],
        )
        print(json.dumps(payload, ensure_ascii=False, indent=2))

    return 1 if summary["FAIL"] else 0


if __name__ == "__main__":
    sys.exit(main())
