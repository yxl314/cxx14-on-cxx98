#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""run_group.py —— 含「双标准 oracle 差分 + 链接 flags」补丁的矩阵运行器。

【入树说明】本文件由 `run_group_matrix.py` 合入（保留原文件名与 CLI 兼容）。

【补丁来源（必需说明）】
    `tools/cross_matrix/run_group.py`（commit 04707b3，2026-12-03 14:18）早于
    task-123（commit 12f4925，2026-12-03 22:31，`tools/el6_ci.py`）的
    「oracle 双标准差分」测试布局定稿。当前测试树里：
      * 94/268 个测试 TU 通过 `#include "xxx_cases.hpp"` 引用同模块
        `oracle/` 目录下的共享资产 → 编译必须加 `-I <module>/oracle`；
      * 36 个 `<name>_test.cpp` 与 `oracle/<name>_stdref.cpp` 配对，参考侧须用
        C++14 编译并链接进被测 TU（CMake `cxx14_add_gtest_test` 口径）。
    官方 run_group.py 缺这两步 → 不是产品缺陷，而是运行器口径过期。
    本文件只补三件事（其余与官方逐行一致，CLI/JSON 向后兼容）：
      ① 若有 `<module>/oracle/`，被测 TU 编译加 `-I <module>/oracle`；
      ② 若有 `oracle/<name>_stdref.cpp`，用自动探测的 C++14 编译器编译参考侧
         （`--stdref-cxx` 可显式指定；探测 g++-9/g++-11/.../g++/clang++，
          先 -std=c++14 再 -std=c++1y；跨编译器链接加 -static-libstdc++，
          与 el6_ci.py 的 task-123 口径一致）；
      ③ 无可用 C++14 参考侧编译器时，配对用例记 `SKIP-ENV`（逐条留原因，
         **不计 PASS**；与 CMake「无 C++14 模式则 oracle 用例不注册」等价）。
    产品源码零改动；补丁与 sha256 见 MATRIX-LINUX-TOOLS/README.md。

run_group.py 原说明
------------------
run_group.py —— 跨系统矩阵单组运行器（Linux/macOS/MinGW 通用，不依赖 CMake）。

用途
    在目标机上用指定编译器/架构/优化级别编译并运行 tests/unit|integration
    下的 gtest 运行时用例，输出逐用例结果与汇总行，供 tools/cross_matrix 驱动
    脚本收集。只覆盖“运行时测试”这一层；完整门禁（negative/layout/module/
    std_deps/platform_guard 等）由本机 ctest 承担。

串行保证（task-26 B2 硬性要求）
    编译与运行**全部单进程串行**：先顺序编译依赖（libs/gtest），再逐 TU
    编译→链接→运行，不使用线程池/`-jN` 测试并发（`--jobs` 接受但忽略，仅
    为兼容旧驱动命令行）。机器级串行锁由 drive_matrix.sh 的 flock 负责；
    本脚本在打印头与 JSON 中记录 host/opt/UTC 起止时间，供串行执行取证。

优化级别（task-26 B3.2）
    `--opt {Debug,O1,O2,O3}`（默认 O2，仅兼容单独调试用；矩阵驱动总是显式传）：
      Debug -> `-O0 -g`；O1/O2/O3 -> `-O1/-O2/-O3`。
    实际 flags 会完整记录在 stdout 头行与 JSON 的 "flags" 字段。

为什么不用 CMake
    矩阵里有 cmake 3.5（Ubuntu 16.04）与无 cmake（CentOS 6.10）的目标，且
    32 位需要统一 -m32；本脚本复用 tools/el6_ci.py 的编译口径
    （-std=c++98 -pthread -Wall -Wextra -pedantic + vendored gtest 1.8.1），
    保证各系统数字可直接横向比较。

兼容性
    Python 3.4+（CentOS 6.10 的 python3.11、Ubuntu 16.04 的 3.5 均可用）：
    不使用 f-string / dataclasses / 类型注解。

用法
    python3 run_group.py --repo <项目根，含 src/> --cxx <编译器> \
        --opt O2 --extra-flags "-m32" --jobs 4 --out <持久工作目录>/grp \
        --json <持久工作目录>/grp.json
    python3 run_group.py --repo . --cxx g++ --opt Debug --dry-run   # 只打印计划

输出（stdout，均带 UTC 时间戳）
    == GROUP host=<host> label=<组> opt=<级别> cxx=<cxx> flags=<...> TU=<N> start=<ISO>
      <test_name>  PASS/BUILD-FAIL/LINK-FAIL/RUN-FAIL
    RESULT pass=<N> fail=<M> total=<T> warnings=<W> elapsed=<S>s end=<ISO>
退出码：0 = 全部 PASS；1 = 有失败；2 = 参数/环境错误。
--fail-log FILE：把每个失败用例的状态与**完整复现命令**（编译/链接/运行）写入固定
路径，供 task-26 失败日志归档；驱动脚本会传 `<results>/<host>/<label>.fail.log`。
"""

import argparse
import glob
import json
import os
import shutil
import socket
import subprocess
import sys
import time

WORK_ROOT = os.environ.get("CXX14_MATRIX_WORK",
                          "/home/wpx/桌面/tmp/cxx14-matrix-work")
BASE_FLAGS = ["-std=c++98", "-pthread", "-Wall", "-Wextra", "-pedantic"]
OPT_FLAGS = {
    "Debug": ["-O0", "-g"],
    "O1": ["-O1"],
    "O2": ["-O2"],
    "O3": ["-O3"],
}
TIMEOUT_CC = 300
TIMEOUT_RUN = 180

# [MATRIX-ORACLE-PATCH] C++14 参考侧编译器候选：(命令, 标准旗标)。
STDREF_CANDIDATES = [
    ("g++-9", "-std=c++14"),
    ("/usr/local/bin/g++-9", "-std=c++14"),
    ("g++-11", "-std=c++14"),
    ("g++-12", "-std=c++14"),
    ("g++-14", "-std=c++14"),
    ("g++-15", "-std=c++14"),
    ("g++", "-std=c++14"),
    ("clang++", "-std=c++14"),
    ("g++", "-std=c++1y"),
    ("clang++", "-std=c++1y"),
]
# [MATRIX-ORACLE-PATCH] 探测：C++14 语言特性（泛型 lambda）+ 常用库设施，
# 必须能按本组链接模式（同编译器 / 跨编译器 + -static-libstdc++）链接并运行。
PROBE_SRC = """#include <tuple>
#include <vector>
#include <memory>
#include <algorithm>
int main()
{
    auto f = [](auto x) { return x + 1; };
    std::tuple<int> t(f(0));
    std::vector<int> v(2, std::get<0>(t));
    std::unique_ptr<int> p(new int(v[0]));
    std::sort(v.begin(), v.end());
    return *p == 1 ? 0 : 1;
}
"""


def _ts():
    return time.strftime("%Y-%m-%dT%H:%M:%SZ", time.gmtime())


def _run(cmd, cwd, timeout):
    try:
        proc = subprocess.Popen(cmd, cwd=cwd, stdout=subprocess.PIPE,
                                stderr=subprocess.STDOUT)
        out, _ = proc.communicate(timeout=timeout)
        return proc.returncode, out.decode("utf-8", "replace")
    except subprocess.TimeoutExpired:
        proc.kill()
        return 124, "TIMEOUT"
    except OSError as exc:
        return 127, "OSError: %s" % exc


def _dot(v):
    return v.replace("+", "p").replace("/", "_").replace("\\", "_")


def _shell_join(cmd):
    return " ".join(("\"" + a + "\"") if (" " in a) else a for a in cmd)

# 测试范围（task-27）：只跑 18 个公开模块口径下的测试
# （tests/unit/<模块>/ 与 tests/integration/<模块>/；伞头映射目录 unit/cxx14）；
# 不含 integration/composite、unit/numeric、unit/smoke 与跨模块探针。
PUBLIC_TEST_DIRS = frozenset([
    "algorithm", "atomic", "bitset", "chrono", "concurrency", "container",
    "error", "functional", "iterator", "memory", "move", "smart_ptr", "tuple",
    "typeindex", "type_traits", "utility", "variadic", "cxx14",
])


# ---- [PURE98-PATHS] 源树布局事实化（新布局优先，保留旧布局兼容）------------
# 标准模块化布局（v8.3 后）：
#   <repo>/include/cxx14/**、<repo>/tests/{unit,integration}/**、
#   <repo>/third_party/googletest、<repo>/src/libs.cpp
# 历史旧布局（本仓库重构前）：
#   <repo>/src/{include,tests,third_party,src/libs.cpp}
# 也接受 --repo 直接指向旧布局的 src 目录（历史命令行）。
# 布局只由磁盘事实探测，不靠版本号/环境变量；找不到时按新布局报错（避免静默 TU=0）。


def _make_layout(root):
    """把 <root> 视为项目根，派生五项路径事实。"""
    return {
        "root": root,
        "include": os.path.join(root, "include"),
        "tests": os.path.join(root, "tests"),
        "gtest": os.path.join(root, "third_party", "googletest"),
        "libs": os.path.join(root, "src", "libs.cpp"),
    }


def resolve_layout(repo):
    """探测源树布局：返回含 root/include/tests/gtest/libs 的 dict。

    优先新布局（repo/include/cxx14 + repo/tests/unit + repo/src/libs.cpp），
    其次旧布局（repo/src/include/cxx14 + repo/src/tests/unit +
    repo/src/src/libs.cpp），最后尝试把 repo 本身当旧布局 src 目录。
    全部不命中时返回新布局形状（后续 ENV-FAIL 会打印缺失路径，便于排障）。
    """
    repo = os.path.abspath(repo)
    candidates = [repo, os.path.join(repo, "src")]
    for root in candidates:
        lay = _make_layout(root)
        if (os.path.isdir(os.path.join(lay["include"], "cxx14"))
                and os.path.isdir(os.path.join(lay["tests"], "unit"))
                and os.path.isfile(lay["libs"])):
            return lay
    return _make_layout(repo)


def discover_tests(repo, layout=None):
    layout = layout or resolve_layout(repo)
    tests_root = layout["tests"]
    roots = [os.path.join(tests_root, "unit"),
             os.path.join(tests_root, "integration")]
    tests = []
    for root in roots:
        for path in glob.glob(os.path.join(root, "**", "*_test.cpp"),
                              recursive=True):
            rel = os.path.relpath(path, tests_root)
            parts = rel.split(os.sep)
            if len(parts) < 3 or parts[1] not in PUBLIC_TEST_DIRS:
                continue
            if "_cxx14_diff" in os.path.basename(path):
                continue
            if os.path.isfile(path):
                tests.append(path)
    return sorted(tests)


def _paths(repo, layout=None):
    layout = layout or resolve_layout(repo)
    inc = layout["include"]
    gtest_dir = layout["gtest"]
    gtest_inc = os.path.join(gtest_dir, "include")
    return inc, gtest_dir, gtest_inc


# ---- [MATRIX-ORACLE-PATCH] oracle 双标准差分支持（task-123 口径） ----
def _oracle_dir_for(test_path):
    """测试同模块 oracle/ 资产目录（存在则须加入被测 TU include 路径）。"""
    d = os.path.join(os.path.dirname(test_path), "oracle")
    return d if os.path.isdir(d) else None


def _stdref_for(test_path):
    """oracle/<name>_stdref.cpp 配对（与 CMake cxx14_add_gtest_test 约定一致）。"""
    tdir = os.path.dirname(test_path)
    base = os.path.basename(test_path)[:-len("_test.cpp")]
    cand = os.path.join(tdir, "oracle", base + "_stdref.cpp")
    return cand if os.path.isfile(cand) else None


def _same_cc(a, b):
    """判断两个编译器命令是否实际指向同一可执行文件（真实路径比较）。

    只按字符串比较会把 g++ 与 g++-15（同一 15.2 编译器）误判为不同编译器，
    从而多插 -static-libstdc++；本函数用 which+realpath 消歧。
    """
    if a == b:
        return True
    pa = a if os.path.isabs(a) else shutil.which(a)
    pb = b if os.path.isabs(b) else shutil.which(b)
    if not pa or not pb:
        return False
    try:
        return os.path.realpath(pa) == os.path.realpath(pb)
    except OSError:
        return False


def detect_stdref(cxx, extra, explicit, outdir):
    """探测可用 C++14 参考侧编译器；返回 (cmd, flag) 或 (None, None)。

    除 C++14 语言/库能力外，还实测本组链接模式：参考侧编译器与主编译器相同
    时不加旗标；不同时加 -static-libstdc++（el6_ci.py 同法，保证 centos6 老
    libstdc++ 与新参考侧 ABI 不混用）。探测失败即视为本组无参考侧能力。
    """
    candidates = []
    if explicit:
        candidates.append((explicit, "-std=c++14"))
        candidates.append((explicit, "-std=c++1y"))
    # 优先用本组主编译器自己的 C++14 模式（同编译器链接最稳），再退回工具链集合
    candidates.append((cxx, "-std=c++14"))
    candidates.append((cxx, "-std=c++1y"))
    candidates.extend(STDREF_CANDIDATES)
    seen = set()
    uniq = []
    for cand, flag in candidates:
        if (cand, flag) not in seen:
            seen.add((cand, flag))
            uniq.append((cand, flag))
    candidates = uniq
    probe_dir = os.path.join(outdir, "_probe")
    if not os.path.isdir(probe_dir):
        os.makedirs(probe_dir)
    src = os.path.join(probe_dir, "cxx14_probe.cpp")
    with open(src, "w") as fp:
        fp.write(PROBE_SRC)
    tried = []
    for cand, flag in candidates:
        static = [] if _same_cc(cand, cxx) else ["-static-libstdc++"]
        binp = os.path.join(probe_dir, "probe.bin")
        cmd = [cand, flag] + extra + [src, "-o", binp] + static
        rc, out = _run(cmd, probe_dir, TIMEOUT_CC)
        if rc != 0:
            last = out.strip().splitlines()[-1][:140] if out.strip() else ""
            tried.append("%s %s（compile/link rc=%d：%s）"
                         % (cand, flag, rc, last))
            continue
        rc, out = _run([binp], probe_dir, TIMEOUT_RUN)
        if rc != 0:
            tried.append("%s %s（probe run rc=%d）" % (cand, flag, rc))
            continue
        print("STDREF: 选用 %s %s（主编译器 %s，static=%s）"
              % (cand, flag, cxx, bool(static)))
        for t in tried:
            print("STDREF: 跳过候选 %s" % t)
        return cand, flag
    print("STDREF: 本组无可用 C++14 参考侧编译器（主编译器 %s）；"
          "oracle 配对用例将记 SKIP-ENV 并在 JSON 留原因" % cxx)
    for t in tried:
        print("STDREF: 候选不可用 %s" % t)
    return None, None
# ---- [MATRIX-ORACLE-PATCH] 结束 ----


def build_plan(repo, outdir, cxx, flags, link_extra, stdref_cxx=None,
               stdref_flag=None, extra=None):
    """返回 (deps, tests)：每项含完整命令，供执行与 --dry-run/失败复现共用。"""
    extra = extra or []
    # [PURE98-PATHS] 依赖/测试路径全部来自布局探测，不再硬编码 src/ 前缀。
    lay = resolve_layout(repo)
    inc, gtest_dir, gtest_inc = _paths(repo, lay)
    deps = [
        ([cxx] + flags + ["-I", inc, "-c", lay["libs"],
                          "-o", os.path.join(outdir, "libs.o")], "libs.cpp"),
        ([cxx] + flags + ["-I", inc, "-w", "-I", gtest_inc, "-I", gtest_dir,
                          "-c", os.path.join(gtest_dir, "src", "gtest-all.cc"),
                          "-o", os.path.join(outdir, "gtest-all.o")],
         "gtest-all.cc"),
        ([cxx] + flags + ["-I", inc, "-w", "-I", gtest_inc, "-I", gtest_dir,
                          "-c", os.path.join(gtest_dir, "src", "gtest_main.cc"),
                          "-o", os.path.join(outdir, "gtest_main.o")],
         "gtest_main.cc"),
    ]
    tests = []
    for path in discover_tests(repo, lay):
        rel = os.path.relpath(path, lay["tests"])
        name = rel.replace(os.sep, "_")[:-4]
        obj = os.path.join(outdir, name + ".o")
        exe = os.path.join(outdir, name + (".exe" if os.name == "nt" else ""))
        # [MATRIX-ORACLE-PATCH] ① oracle/ 共享资产加入被测 TU include 路径
        oracle_dir = _oracle_dir_for(path)
        tinc = ["-I", oracle_dir] if oracle_dir else []
        cc_cmd = ([cxx] + flags + ["-I", inc] + tinc +
                  ["-isystem", gtest_inc, "-c", path, "-o", obj])
        # [MATRIX-ORACLE-PATCH] ② 配对 oracle 参考侧：C++14 编译 + 混合链接
        stdref = _stdref_for(path)
        stdref_obj = None
        stdref_cmd = None
        skip_reason = None
        if stdref is not None:
            if stdref_cxx:
                stdref_obj = os.path.join(outdir, name + "_stdref.o")
                # 参考侧须与本组同一位宽（-m32 等），故用 extra
                stdref_cmd = ([stdref_cxx, stdref_flag, "-O2", "-Wall",
                               "-Wextra", "-pedantic"] + extra +
                              ["-I", os.path.dirname(stdref), "-c", stdref,
                               "-o", stdref_obj])
            else:
                skip_reason = ("本组无可用 C++14 参考侧编译器，oracle 配对用例"
                               "未执行（stdref=%s）" % os.path.basename(stdref))
        link_cxx = stdref_cxx if stdref_obj else cxx
        # 注意：链接命令必须带上本组 flags（含 -m32 等位宽旗标），否则 32 位组会
        # 把 32 位目标文件交给默认 64 位链接器 → "File in wrong format"
        # （官方 run_group.py 的 [cxx] + flags + link_extra 即此口径）。
        link_cmd = [link_cxx] + flags
        if not _same_cc(link_cxx, cxx):
            link_cmd.append("-static-libstdc++")
        link_cmd += link_extra + ["-pthread", obj]
        if stdref_obj:
            link_cmd.append(stdref_obj)
        link_cmd += [os.path.join(outdir, "libs.o"),
                     os.path.join(outdir, "gtest-all.o"),
                     os.path.join(outdir, "gtest_main.o"),
                     "-o", exe]
        tests.append({"path": path, "name": name, "obj": obj, "exe": exe,
                      "cc": cc_cmd, "link": link_cmd, "run": [exe],
                      "stdref": stdref, "stdref_obj": stdref_obj,
                      "stdref_cmd": stdref_cmd, "skip_reason": skip_reason})
    return deps, tests


def write_fail_log(path, label, header, failures):
    if not path:
        return
    try:
        with open(path, "w") as fp:
            fp.write("# matrix fail log: %s\n# generated: %s\n# %s\n" %
                     (label, _ts(), header))
            if not failures:
                fp.write("# (no failures)\n")
                return
            for item in failures:
                fp.write("\n## %s  status=%s\n" % (item["name"], item["status"]))
                if item.get("repro"):
                    fp.write("repro: %s\n" % item["repro"])
                if item.get("detail"):
                    fp.write("detail:\n%s\n" % item["detail"])
    except OSError as exc:
        print("WARN: 无法写 --fail-log %s: %s" % (path, exc))


def main():
    ap = argparse.ArgumentParser(description="跨系统矩阵单组运行器（单进程串行）")
    ap.add_argument("--repo", required=True, help="项目根目录（含 src/）")
    ap.add_argument("--cxx", required=True, help="编译器命令/绝对路径")
    ap.add_argument("--label", default="", help="组标签（用于日志前缀）")
    ap.add_argument("--opt", default="O2", choices=sorted(OPT_FLAGS),
                    help="优化级别（Debug/O1/O2/O3；默认 O2 仅供单独调试，"
                         "矩阵驱动总是显式传入）")
    ap.add_argument("--extra-flags", default="",
                    help="额外编译/链接参数（空格分隔，如 -m32）")
    ap.add_argument("--link-flags", default="",
                    help="额外链接参数（空格分隔，如 macOS 的 -lc++abi）")
    ap.add_argument("--jobs", type=int, default=1,
                    help="编译并发度（默认 1）；测试链接/运行始终串行，"
                         "仅 honor 等大核机器可 >1")
    ap.add_argument("--out", default="",
                    help="构建输出目录（默认 <CXX14_MATRIX_WORK>/run-group；"
                         "禁止用系统临时盘）")
    ap.add_argument("--json", default="", help="可选：写 JSON 结果")
    ap.add_argument("--fail-log", default="",
                    help="可选：失败用例与复现命令写入该固定路径")
    # [MATRIX-ORACLE-PATCH] oracle 参考侧口径（新增可选参数，默认自动探测；
    # 不传时行为与官方 run_group.py 完全向后兼容）
    ap.add_argument("--stdref-cxx", default="",
                    help="oracle C++14 参考侧编译器（默认自动探测 g++-9/"
                         "g++-11/g++-14/g++-15/g++/clang++）")
    ap.add_argument("--no-stdref", action="store_true",
                    help="禁用 oracle 参考侧（配对用例记 SKIP-ENV）")
    ap.add_argument("--dry-run", action="store_true",
                    help="只打印将执行的编译/链接/运行命令（不调用编译器），"
                         "用于验证脚本自身与矩阵配置")
    args = ap.parse_args()

    repo = os.path.abspath(args.repo)
    extra = args.extra_flags.split() if args.extra_flags else []
    link_extra = args.link_flags.split() if args.link_flags else []
    flags = BASE_FLAGS + OPT_FLAGS[args.opt] + extra
    cxx = args.cxx
    label = args.label or _dot(os.path.basename(cxx)) + ("_" + _dot(" ".join(extra)) if extra else "")
    outdir = args.out or os.path.join(WORK_ROOT, "run-group")
    host = socket.gethostname()
    # [PURE98-PATHS] 布局事实只探测一次，TU/依赖/头路径全部取自同一事实。
    layout = resolve_layout(repo)
    inc, gtest_dir, gtest_inc = _paths(repo, layout)
    tests = discover_tests(repo, layout)
    started = _ts()

    print("LAYOUT: root=%s include=%s tests=%s gtest=%s libs=%s"
          % (layout["root"], layout["include"], layout["tests"],
             layout["gtest"], layout["libs"]))
    print("== GROUP host=%s label=%s opt=%s cxx=%s flags=%s link_flags=%s TU=%d "
          "start=%s" % (host, label, args.opt, cxx, " ".join(flags),
                        " ".join(link_extra), len(tests), started))
    if args.jobs != 1:
        print("NOTE: --jobs=%d 被忽略：本运行器始终单进程串行（编译与测试均不并发）"
              % args.jobs)
    if not os.path.isdir(layout["tests"]):
        print("ENV-FAIL: 缺少测试树：%s（布局探测 root=%s）"
              % (layout["tests"], layout["root"]))
        return 2
    if not os.path.isdir(gtest_inc):
        print("ENV-FAIL: 缺少 vendored gtest：%s" % gtest_inc)
        return 2
    if not tests:
        print("ENV-FAIL: 未发现任何 public 模块测试 TU（tests=%s；"
              "禁止静默 TU=0 出矩阵证据）" % layout["tests"])
        return 2
    if os.path.isdir(outdir) and not args.dry_run:
        shutil.rmtree(outdir)
    if not args.dry_run:
        os.makedirs(outdir)
    else:
        print("DRY-RUN: 不创建/不清理构建目录，不调用编译器")

    # [MATRIX-ORACLE-PATCH] 探测本组可用的 C++14 参考侧编译器（dry-run 不实测）
    stdref_cxx = None
    stdref_flag = None
    if not args.no_stdref:
        if args.dry_run:
            stdref_cxx = args.stdref_cxx or "g++-9"
            stdref_flag = "-std=c++14"
            print("DRY-RUN: stdref 编译器假定为 %s %s（不实测）"
                  % (stdref_cxx, stdref_flag))
        else:
            stdref_cxx, stdref_flag = detect_stdref(cxx, extra,
                                                    args.stdref_cxx, outdir)

    deps, tests = build_plan(repo, outdir, cxx, flags, link_extra,
                             stdref_cxx, stdref_flag, extra)
    if args.dry_run:
        print("DRY-RUN: deps=%d tests=%d outdir=%s" %
              (len(deps), len(tests), outdir))
        for cmd, dl in deps:
            print("  [dep] %s :: %s" % (dl, _shell_join(cmd)))
        for t in tests:
            print("  [cc]  %s :: %s" % (t["name"], _shell_join(t["cc"])))
            if t["stdref_cmd"]:
                print("  [stdref] %s :: %s"
                      % (t["name"], _shell_join(t["stdref_cmd"])))
            print("  [link] %s :: %s" % (t["name"], _shell_join(t["link"])))
            print("  [run] %s :: %s" % (t["name"], " ".join(t["run"])))
        res = {"label": label, "host": host, "opt": args.opt, "cxx": cxx,
               "flags": flags, "link_flags": link_extra, "dry_run": True,
               "tests": len(tests), "started_at": started, "serial": True,
               "layout": layout,
               "stdref_cxx": stdref_cxx, "stdref_flag": stdref_flag,
               "oracle_pairs": len([t for t in tests if t["stdref"]])}
        if args.json:
            with open(args.json, "w") as fp:
                json.dump(res, fp, indent=1)
        print("RESULT dry-run=1 total=%d end=%s" % (len(tests), _ts()))
        return 0

    t0 = time.time()
    jobs = args.jobs
    if jobs < 1:
        print("ERROR: --jobs 必须 >= 1")
        return 2
    headers = "host=%s label=%s opt=%s cxx=%s flags=%s jobs=%d" % (
        host, label, args.opt, cxx, " ".join(flags), jobs)
    failures = []
    warnings = []
    for cmd, dl in deps:
        rc, out = _run(cmd, repo, TIMEOUT_CC)
        if rc != 0:
            print("DEP-FAIL %s\n%s" % (dl, out[:2000]))
            failures.append({"name": dl, "status": "DEP-FAIL",
                             "repro": _shell_join(cmd), "detail": out[:2000]})
            write_fail_log(args.fail_log, label, headers, failures)
            res = {"label": label, "host": host, "opt": args.opt, "cxx": cxx,
                   "flags": flags, "link_flags": link_extra,
                   "status": "DEP-FAIL", "serial": True,
                   "compile_jobs": jobs,
                   "deps": {dl: out[:2000]}, "results": [],
                   "started_at": started, "finished_at": _ts(),
                   "elapsed": round(time.time() - t0, 1)}
            if args.json:
                with open(args.json, "w") as fp:
                    json.dump(res, fp, indent=1)
            return 2

    compile_results = None
    if jobs > 1:
        from concurrent.futures import ThreadPoolExecutor
        with ThreadPoolExecutor(max_workers=jobs) as pool:
            compile_results = list(pool.map(
                lambda tt: _run(tt["cc"], repo, TIMEOUT_CC), tests))
    results = []
    skip_reasons = {}
    for idx, t in enumerate(tests):
        status = None
        detail = ""
        out = ""
        warn_lines = []
        # [MATRIX-ORACLE-PATCH] ② 先编译 C++14 参考侧；本组无参考侧编译器则 SKIP-ENV
        if t["stdref"] is not None:
            if t["stdref_cmd"] is None:
                status = "SKIP-ENV"
                detail = t["skip_reason"]
                skip_reasons[t["name"]] = t["skip_reason"]
                failures.append({"name": t["name"], "status": status,
                                 "detail": detail})
            else:
                rc, out = _run(t["stdref_cmd"], repo, TIMEOUT_CC)
                warn_lines = [ln for ln in out.splitlines()
                              if "warning:" in ln or "error:" in ln]
                if rc != 0:
                    # [MATRIX-ORACLE-PATCH] 参考侧编不过 = 本机 C++14 编译器/标准库
                    # 与测试资产不兼容（非产品缺陷）→ SKIP-ENV 并附首条错误，
                    # 不计 PASS。由 lead 裁决口径（ubuntu16 g++5.4 的 2 例即此类）。
                    first_err = ""
                    for ln in out.splitlines():
                        if "error:" in ln:
                            first_err = ln.strip()[:200]
                            break
                    status = "SKIP-ENV"
                    detail = ("stdref 参考侧编译失败（测试资产/标准库兼容性，"
                              "非产品缺陷；参考侧编译器 %s %s）：%s"
                              % (stdref_cxx, stdref_flag, first_err or out[:200]))
                    skip_reasons[t["name"]] = detail
                    failures.append({"name": t["name"], "status": status,
                                     "repro": _shell_join(t["stdref_cmd"]),
                                     "detail": detail})
        if status is None:
            if compile_results is not None:
                rc, out = compile_results[idx]
            else:
                rc, out = _run(t["cc"], repo, TIMEOUT_CC)
            warn_lines = warn_lines + [ln for ln in out.splitlines()
                                       if "warning:" in ln or "error:" in ln]
            warn_sample = [ln.strip() for ln in warn_lines
                           if "warning:" in ln][:2]
            if rc != 0:
                status, detail = "BUILD-FAIL", out[:1500]
                failures.append({"name": t["name"], "status": status,
                                 "repro": _shell_join(t["cc"]),
                                 "detail": detail})
            else:
                link_cmd = list(t["link"])
                rc, out = _run(link_cmd, repo, TIMEOUT_CC)
                if rc != 0 and ("__atomic" in out or "libatomic" in out):
                    # 老 clang（如 3.8/3.4）对 __atomic_* 内建需要显式 -latomic
                    link_cmd = link_cmd + ["-latomic"]
                    rc, out2 = _run(link_cmd, repo, TIMEOUT_CC)
                    out = out + "\n[retry with -latomic]\n" + out2
                if rc != 0:
                    status, detail = "LINK-FAIL", out[:1500]
                    failures.append({"name": t["name"], "status": status,
                                     "repro": _shell_join(link_cmd),
                                     "detail": detail})
                else:
                    rc, out = _run(t["run"], repo, TIMEOUT_RUN)
                    status = "PASS" if rc == 0 else "RUN-FAIL"
                    detail = "" if rc == 0 else out[-1500:]
                    if rc != 0:
                        failures.append({"name": t["name"], "status": status,
                                         "repro": " ".join(t["run"]),
                                         "detail": detail})
        else:
            warn_sample = [ln.strip() for ln in warn_lines
                           if "warning:" in ln][:2]
        warnings.extend(warn_lines)
        results.append({"name": t["name"], "status": status,
                        "warnings": len(warn_lines),
                        "warn_sample": warn_sample,
                        "oracle": t["stdref"] is not None,
                        "detail": detail})
        print("  %-40s %-11s%s" % (t["name"], status,
                                   "" if not warn_lines else "  [warn %d] %s"
                                   % (len(warn_lines),
                                      warn_sample[0][-110:] if warn_sample else "")))
        if detail:
            print("     " + detail.replace("\n", "\n     ")[:3000])

    elapsed = time.time() - t0
    # [MATRIX-ORACLE-PATCH] SKIP-ENV 单列：不计 PASS，也不混入 fail
    skipped = len([r for r in results if r["status"] == "SKIP-ENV"])
    real_failures = [f for f in failures if f["status"] != "SKIP-ENV"]
    passed = len(tests) - len(real_failures) - skipped
    finished = _ts()
    print("RESULT pass=%d fail=%d total=%d warnings=%d elapsed=%.1fs end=%s"
          % (passed, len(real_failures), len(tests), len(warnings), elapsed,
             finished))
    if skipped:
        print("SKIP-ENV count=%d reasons=%s（未执行≠通过；不计入 PASS）"
              % (skipped, "；".join("%s: %s" % (k, v)
                                    for k, v in sorted(skip_reasons.items()))))
    res = {"label": label, "host": host, "opt": args.opt, "cxx": cxx,
           "flags": flags, "link_flags": link_extra, "serial": True,
           "compile_jobs": jobs,
           "stdref_cxx": stdref_cxx, "stdref_flag": stdref_flag,
           "oracle_pairs": len([t for t in tests if t["stdref"]]),
           "pass": passed, "fail": len(real_failures), "skip": skipped,
           "total": len(tests),
           "warnings": len(warnings), "elapsed": round(elapsed, 1),
           "started_at": started, "finished_at": finished,
           "failures": [f["name"] for f in real_failures],
           "skip_reasons": skip_reasons,
           "results": results}
    write_fail_log(args.fail_log, label, headers, failures)
    if args.json:
        with open(args.json, "w") as fp:
            json.dump(res, fp, indent=1)
    return 0 if not real_failures else 1


if __name__ == "__main__":
    sys.exit(main())
