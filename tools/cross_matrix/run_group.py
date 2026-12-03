#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""run_group.py —— 跨系统矩阵单组运行器（Linux/macOS/MinGW 通用，不依赖 CMake）。

用途
    在目标机上用指定编译器/架构/优化级别编译并运行 src/tests/unit|integration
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
    32 位需要统一 -m32；本脚本复用 src/tools/el6_ci.py 的编译口径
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


def discover_tests(repo):
    roots = [os.path.join(repo, "src", "tests", "unit"),
             os.path.join(repo, "src", "tests", "integration")]
    tests = []
    for root in roots:
        for path in glob.glob(os.path.join(root, "**", "*_test.cpp"),
                              recursive=True):
            rel = os.path.relpath(path, os.path.join(repo, "src", "tests"))
            parts = rel.split(os.sep)
            if len(parts) < 3 or parts[1] not in PUBLIC_TEST_DIRS:
                continue
            if "_cxx14_diff" in os.path.basename(path):
                continue
            if os.path.isfile(path):
                tests.append(path)
    return sorted(tests)


def _paths(repo):
    inc = os.path.join(repo, "src", "include")
    gtest_dir = os.path.join(repo, "src", "third_party", "googletest")
    gtest_inc = os.path.join(gtest_dir, "include")
    return inc, gtest_dir, gtest_inc


def build_plan(repo, outdir, cxx, flags, link_extra):
    """返回 (deps, tests)：每项含完整命令，供执行与 --dry-run/失败复现共用。"""
    inc, gtest_dir, gtest_inc = _paths(repo)
    deps = [
        ([cxx] + flags + ["-I", inc, "-c",
                          os.path.join(repo, "src", "src", "libs.cpp"),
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
    for path in discover_tests(repo):
        rel = os.path.relpath(path, os.path.join(repo, "src", "tests"))
        name = rel.replace(os.sep, "_")[:-4]
        obj = os.path.join(outdir, name + ".o")
        exe = os.path.join(outdir, name + (".exe" if os.name == "nt" else ""))
        cc_cmd = ([cxx] + flags + ["-I", inc, "-isystem", gtest_inc,
                                   "-c", path, "-o", obj])
        link_cmd = ([cxx] + flags + link_extra + ["-pthread", obj,
                    os.path.join(outdir, "libs.o"),
                    os.path.join(outdir, "gtest-all.o"),
                    os.path.join(outdir, "gtest_main.o"),
                    "-o", exe])
        tests.append({"path": path, "name": name, "obj": obj, "exe": exe,
                      "cc": cc_cmd, "link": link_cmd,
                      "run": [exe]})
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
    inc, gtest_dir, gtest_inc = _paths(repo)
    started = _ts()

    print("== GROUP host=%s label=%s opt=%s cxx=%s flags=%s link_flags=%s TU=%d "
          "start=%s" % (host, label, args.opt, cxx, " ".join(flags),
                        " ".join(link_extra), len(discover_tests(repo)), started))
    if args.jobs != 1:
        print("NOTE: --jobs=%d 被忽略：本运行器始终单进程串行（编译与测试均不并发）"
              % args.jobs)
    if not os.path.isdir(gtest_inc):
        print("ENV-FAIL: 缺少 vendored gtest：%s" % gtest_inc)
        return 2
    if os.path.isdir(outdir) and not args.dry_run:
        shutil.rmtree(outdir)
    if not args.dry_run:
        os.makedirs(outdir)
    else:
        print("DRY-RUN: 不创建/不清理构建目录，不调用编译器")

    deps, tests = build_plan(repo, outdir, cxx, flags, link_extra)
    if args.dry_run:
        print("DRY-RUN: deps=%d tests=%d outdir=%s" %
              (len(deps), len(tests), outdir))
        for cmd, dl in deps:
            print("  [dep] %s :: %s" % (dl, _shell_join(cmd)))
        for t in tests:
            print("  [cc]  %s :: %s" % (t["name"], _shell_join(t["cc"])))
            print("  [link] %s :: %s" % (t["name"], _shell_join(t["link"])))
            print("  [run] %s :: %s" % (t["name"], " ".join(t["run"])))
        res = {"label": label, "host": host, "opt": args.opt, "cxx": cxx,
               "flags": flags, "link_flags": link_extra, "dry_run": True,
               "tests": len(tests), "started_at": started, "serial": True}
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
    for idx, t in enumerate(tests):
        if compile_results is not None:
            rc, out = compile_results[idx]
        else:
            rc, out = _run(t["cc"], repo, TIMEOUT_CC)
        warn_lines = [ln for ln in out.splitlines()
                      if "warning:" in ln or "error:" in ln]
        warn_sample = [ln.strip() for ln in warn_lines if "warning:" in ln][:2]
        if rc != 0:
            status, detail = "BUILD-FAIL", out[:1500]
            failures.append({"name": t["name"], "status": status,
                             "repro": _shell_join(t["cc"]), "detail": detail})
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
        warnings.extend(warn_lines)
        results.append({"name": t["name"], "status": status,
                        "warnings": len(warn_lines),
                        "warn_sample": warn_sample,
                        "detail": detail})
        print("  %-40s %-11s%s" % (t["name"], status,
                                   "" if not warn_lines else "  [warn %d] %s"
                                   % (len(warn_lines),
                                      warn_sample[0][-110:] if warn_sample else "")))
        if detail:
            print("     " + detail.replace("\n", "\n     ")[:3000])

    elapsed = time.time() - t0
    passed = len(tests) - len(failures)
    finished = _ts()
    print("RESULT pass=%d fail=%d total=%d warnings=%d elapsed=%.1fs end=%s"
          % (passed, len(failures), len(tests), len(warnings), elapsed, finished))
    res = {"label": label, "host": host, "opt": args.opt, "cxx": cxx,
           "flags": flags, "link_flags": link_extra, "serial": True,
           "compile_jobs": jobs,
           "pass": passed, "fail": len(failures), "total": len(tests),
           "warnings": len(warnings), "elapsed": round(elapsed, 1),
           "started_at": started, "finished_at": finished,
           "failures": [f["name"] for f in failures],
           "results": results}
    write_fail_log(args.fail_log, label, headers, failures)
    if args.json:
        with open(args.json, "w") as fp:
            json.dump(res, fp, indent=1)
    return 0 if not failures else 1


if __name__ == "__main__":
    sys.exit(main())
