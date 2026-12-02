#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""run_group.py —— 跨系统矩阵单组运行器（Linux/macOS/MinGW 通用，不依赖 CMake）。

用途
    在目标机上用指定编译器/架构编译并运行 src/tests/unit|integration 下的
    gtest 运行时用例，输出逐用例结果与汇总行，供 tools/cross_matrix 驱动脚本
    收集。只覆盖“运行时测试”这一层；完整门禁（negative/layout/module/std_deps/
    platform_guard 等）由本机 ctest 承担。

为什么不用 CMake
    矩阵里有 cmake 3.5（Ubuntu 16.04）与无 cmake（CentOS 6.10）的目标，且
    32 位需要统一 -m32；本脚本复用 src/tools/el6_ci.py 的编译口径
    （-std=c++98 -O2 -pthread -Wall -Wextra -pedantic + vendored gtest 1.8.1），
    保证各系统数字可直接横向比较。

兼容性
    Python 3.4+（CentOS 6.10 的 python3.11、Ubuntu 16.04 的 3.5 均可用）：
    不使用 f-string / dataclasses / 类型注解。

用法
    python3 run_group.py --repo <项目根，含 src/> --cxx <编译器> \
        --extra-flags "-m32" --jobs 4 --out /tmp/grp --json /tmp/grp.json

输出（stdout）
    == 矩阵组：... 编译参数 ...
      <test_name>  PASS/BUILD-FAIL/LINK-FAIL/RUN-FAIL
    RESULT pass=<N> fail=<M> total=<T> warnings=<W> elapsed=<S>s
退出码：0 = 全部 PASS；1 = 有失败；2 = 参数/环境错误。
"""

import argparse
import glob
import json
import os
import shutil
import subprocess
import sys
import time

BASE_FLAGS = ["-std=c++98", "-O2", "-pthread", "-Wall", "-Wextra", "-pedantic"]
TIMEOUT_CC = 300
TIMEOUT_RUN = 180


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


def discover_tests(repo):
    roots = [os.path.join(repo, "src", "tests", "unit"),
             os.path.join(repo, "src", "tests", "integration")]
    tests = []
    for root in roots:
        for path in glob.glob(os.path.join(root, "**", "*_test.cpp"),
                              recursive=True):
            if os.path.isfile(path) and "_cxx14_diff" not in os.path.basename(path):
                tests.append(path)
    return sorted(tests)


def main():
    ap = argparse.ArgumentParser(description="跨系统矩阵单组运行器")
    ap.add_argument("--repo", required=True, help="项目根目录（含 src/）")
    ap.add_argument("--cxx", required=True, help="编译器命令/绝对路径")
    ap.add_argument("--label", default="", help="组标签（用于日志前缀）")
    ap.add_argument("--extra-flags", default="",
                    help="额外编译/链接参数（空格分隔，如 -m32）")
    ap.add_argument("--link-flags", default="",
                    help="额外链接参数（空格分隔，如 macOS 的 -lc++abi）")
    ap.add_argument("--jobs", type=int, default=1)
    ap.add_argument("--out", default="", help="构建输出目录（默认 /tmp/cxx14-grp）")
    ap.add_argument("--json", default="", help="可选：写 JSON 结果")
    args = ap.parse_args()

    repo = os.path.abspath(args.repo)
    extra = args.extra_flags.split() if args.extra_flags else []
    link_extra = args.link_flags.split() if args.link_flags else []
    flags = BASE_FLAGS + extra
    cxx = args.cxx
    label = args.label or _dot(os.path.basename(cxx)) + ("_" + _dot(" ".join(extra)) if extra else "")
    outdir = args.out or os.path.join("/tmp", "cxx14-grp")
    inc = os.path.join(repo, "src", "include")
    gtest_dir = os.path.join(repo, "src", "third_party", "googletest")
    gtest_inc = os.path.join(gtest_dir, "include")
    tests = discover_tests(repo)

    t0 = time.time()
    print("== 矩阵组：%s（cxx=%s flags=%s link_flags=%s）TU=%d" %
          (label, cxx, " ".join(flags), " ".join(link_extra), len(tests)))
    if not os.path.isdir(gtest_inc):
        print("ENV-FAIL: 缺少 vendored gtest：%s" % gtest_inc)
        return 2
    if os.path.isdir(outdir):
        shutil.rmtree(outdir)
    os.makedirs(outdir)

    results = []
    warnings = []
    deps = [
        (os.path.join(repo, "src", "src", "libs.cpp"),
         os.path.join(outdir, "libs.o"), [], "libs.cpp"),
        (os.path.join(gtest_dir, "src", "gtest-all.cc"),
         os.path.join(outdir, "gtest-all.o"),
         ["-w", "-I", gtest_inc, "-I", gtest_dir], "gtest-all.cc"),
        (os.path.join(gtest_dir, "src", "gtest_main.cc"),
         os.path.join(outdir, "gtest_main.o"),
         ["-w", "-I", gtest_inc, "-I", gtest_dir], "gtest_main.cc"),
    ]
    for src, obj, xtra, dl in deps:
        rc, out = _run([cxx] + flags + ["-I", inc] + xtra + ["-c", src, "-o", obj], repo, TIMEOUT_CC)
        if rc != 0:
            print("DEP-FAIL %s\n%s" % (dl, out[:2000]))
            res = {"label": label, "cxx": cxx, "flags": flags, "link_flags": link_extra,
                   "status": "DEP-FAIL", "deps": {dl: out[:2000]},
                   "results": [], "elapsed": round(time.time() - t0, 1)}
            if args.json:
                with open(args.json, "w") as fp:
                    json.dump(res, fp, indent=1)
            return 2

    for path in tests:
        rel = os.path.relpath(path, os.path.join(repo, "src", "tests"))
        name = rel.replace(os.sep, "_")[:-4]
        obj = os.path.join(outdir, name + ".o")
        exe = os.path.join(outdir, name + (".exe" if os.name == "nt" else ""))
        rc, out = _run([cxx] + flags + ["-I", inc, "-isystem", gtest_inc,
                                        "-c", path, "-o", obj], repo, TIMEOUT_CC)
        warn_lines = [ln for ln in out.splitlines()
                      if "warning:" in ln or "error:" in ln]
        warn_sample = [ln.strip() for ln in warn_lines if "warning:" in ln][:2]
        if rc != 0:
            status, detail = "BUILD-FAIL", out[:1500]
        else:
            link_cmd = [cxx] + flags + link_extra + ["-pthread", obj,
                                        os.path.join(outdir, "libs.o"),
                                        os.path.join(outdir, "gtest-all.o"),
                                        os.path.join(outdir, "gtest_main.o"),
                                        "-o", exe]
            rc, out = _run(link_cmd, repo, TIMEOUT_CC)
            if rc != 0 and ("__atomic" in out or "libatomic" in out):
                # 老 clang（如 3.8/3.4）对 __atomic_* 内建需要显式 -latomic
                rc, out2 = _run(link_cmd + ["-latomic"], repo, TIMEOUT_CC)
                out = out + "\n[retry with -latomic]\n" + out2
            if rc != 0:
                status, detail = "LINK-FAIL", out[:1500]
            else:
                rc, out = _run([exe], repo, TIMEOUT_RUN)
                status = "PASS" if rc == 0 else "RUN-FAIL"
                detail = "" if rc == 0 else out[-1500:]
        warnings.extend(warn_lines)
        results.append({"name": name, "status": status,
                        "warnings": len(warn_lines), "detail": detail,
                        "warn_sample": warn_sample})
        print("  %-40s %-11s%s" % (name, status,
                                   "" if not warn_lines else "  [warn %d] %s"
                                   % (len(warn_lines),
                                      warn_sample[0][-110:] if warn_sample else "")))
        if detail:
            print("     " + detail.replace("\n", "\n     ")[:3000])

    elapsed = time.time() - t0
    passed = len([r for r in results if r["status"] == "PASS"])
    failed = len(results) - passed
    print("RESULT pass=%d fail=%d total=%d warnings=%d elapsed=%.1fs"
          % (passed, failed, len(results), len(warnings), elapsed))
    res = {"label": label, "cxx": cxx, "flags": flags, "link_flags": link_extra,
           "pass": passed, "fail": failed, "total": len(results),
           "warnings": len(warnings), "elapsed": round(elapsed, 1),
           "results": results}
    if args.json:
        with open(args.json, "w") as fp:
            json.dump(res, fp, indent=1)
    return 0 if failed == 0 else 1


if __name__ == "__main__":
    sys.exit(main())
