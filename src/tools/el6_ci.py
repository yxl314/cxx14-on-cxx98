#!/usr/bin/env python3
"""el6 统一验证脚本：在 el6（CentOS 6.10，无 CMake）上代替 ctest 做全量门禁。

背景（用户流程约定）
    honor 与开发机本机不再编译/运行代码；所有编译、运行、测试统一在 el6 执行。
    el6 没有 CMake，无法直接跑 `ctest`，本脚本把 ctest 承载的门禁用等价方式执行：

      1. 逐个编译并运行 src/tests/unit|integration 下的 *_test.cpp（gtest 1.8.1
         由 vendored 源码编译并链接；C++14 差分 _cxx14_diff 用例不在 el6 C++98
         口径内，跳过）；编译参数与库的 INTERFACE 属性一致：
         -std=c++98 -O2 -pthread -Wall -Wextra -pedantic -I src/include，
         并统计警告（要求 0 警告）；
      2. negative_tests：必须编译失败的负向用例门禁（python 运行器）；
      3. layout_guard：公开面布局守卫；
      4. port_audit：智能指针移植保真度审计（纯文本，无需编译）；
     4b. std_deps_guard：仅依赖 C++98 标准库/编译器内建（含 nm 链接级审计
         与宿主 libstdc++ 内部头共存编译）；
      5. （可选）GCC 原生测试集：run_gcc_tests.py --profile cxx98。

用法（在 el6 上执行，repo 为项目根目录，包含 src/）
    python3.11 src/tools/el6_ci.py --repo . --cxx g++
    python3.11 src/tools/el6_ci.py --repo . --cxx /usr/local/bin/g++-9 --jobs 2
    python3.11 src/tools/el6_ci.py --repo . --cxx g++ --json /tmp/el6-ci.json

退出码：0 = 全部门禁通过；1 = 有失败。
"""

from __future__ import print_function

import argparse
import glob
import json
import os
import shutil
import subprocess
import sys
import time

FLAGS = ["-std=c++98", "-O2", "-pthread", "-Wall", "-Wextra", "-pedantic"]
TIMEOUT_RUN = 180
TIMEOUT_CC = 300


def _run(cmd, cwd, timeout, env=None):
    try:
        p = subprocess.run(cmd, cwd=cwd, stdout=subprocess.PIPE,
                           stderr=subprocess.STDOUT, universal_newlines=True,
                           encoding="utf-8", errors="replace",
                           timeout=timeout, env=env)
        return p.returncode, p.stdout or ""
    except subprocess.TimeoutExpired:
        return 124, "TIMEOUT after %ss: %s" % (timeout, " ".join(cmd))
    except OSError as e:
        return 127, "OSError: %s" % e


def _discover_tests(repo):
    """发现新布局的 gtest 用例 TU；C++14 差分用例不在 el6 C++98 口径内。"""
    roots = [os.path.join(repo, "src", "tests", "unit"),
             os.path.join(repo, "src", "tests", "integration")]
    tests = []
    for root in roots:
        for path in glob.glob(os.path.join(root, "**", "*_test.cpp"), recursive=True):
            if os.path.isfile(path) and "_cxx14_diff" not in os.path.basename(path):
                tests.append(path)
    return sorted(tests)


def compile_and_run_tests(repo, cxx, jobs, outdir):
    """编译并运行新布局 gtest 用例；返回 (结果列表, 警告总行数)。"""
    inc = os.path.join(repo, "src", "include")
    gtest_dir = os.path.join(repo, "src", "third_party", "googletest")
    gtest_inc = os.path.join(gtest_dir, "include")
    tests = _discover_tests(repo)
    print("== 自测 TU：%d 个（编译器 %s，gtest 1.8.1）" % (len(tests), cxx))

    if os.path.isdir(outdir):
        shutil.rmtree(outdir)
    os.makedirs(outdir)

    lib_obj = os.path.join(outdir, "libs.o")
    gtest_obj = os.path.join(outdir, "gtest-all.o")
    gtest_main_obj = os.path.join(outdir, "gtest_main.o")
    results, warnings = [], []
    # 先编译依赖静态库（libs.cpp + gtest 1.8.1）；gtest 自身用 -w 静默老版本
    # 在 C++98 下的 anonymous variadic macro 等第三方告警。
    for src, obj, extra, label in [
        (os.path.join(repo, "src", "src", "libs.cpp"), lib_obj, [], "libs.cpp"),
        (os.path.join(gtest_dir, "src", "gtest-all.cc"), gtest_obj,
         ["-w", "-I", gtest_inc, "-I", gtest_dir], "gtest-all.cc"),
        (os.path.join(gtest_dir, "src", "gtest_main.cc"), gtest_main_obj,
         ["-w", "-I", gtest_inc, "-I", gtest_dir], "gtest_main.cc"),
    ]:
        rc, out = _run([cxx] + FLAGS + ["-I", inc] + extra + ["-c", src, "-o", obj],
                       repo, TIMEOUT_CC)
        if rc != 0:
            print("  依赖 TU %s 编译失败：\n%s" % (label, out[:2000]))
            return [{"name": label, "status": "BUILD-FAIL", "detail": out[:500]}], [out]

    for t in tests:
        rel = os.path.relpath(t, os.path.join(repo, "src", "tests"))
        name = rel.replace(os.sep, "_")[:-4]
        obj = os.path.join(outdir, name + ".o")
        exe = os.path.join(outdir, name)
        # gtest 头按系统头引入，避免把第三方头告警算进项目 0-warning 口径。
        rc, out = _run([cxx] + FLAGS + ["-I", inc, "-isystem", gtest_inc,
                                         "-c", t, "-o", obj],
                       repo, TIMEOUT_CC)
        warn_lines = [ln for ln in out.splitlines()
                      if "warning:" in ln or "error:" in ln]
        if rc != 0:
            status, detail = "BUILD-FAIL", out[:1500]
        else:
            rc, out = _run([cxx, "-pthread", obj, lib_obj, gtest_obj,
                            gtest_main_obj, "-o", exe], repo, TIMEOUT_CC)
            if rc != 0:
                status, detail = "LINK-FAIL", out[:1500]
            else:
                rc, out = _run([exe], repo, TIMEOUT_RUN)
                status = "PASS" if rc == 0 else "RUN-FAIL"
                detail = "" if rc == 0 else out[-1500:]
        if warn_lines:
            warnings.extend(warn_lines)
        results.append({"name": name, "status": status,
                        "warnings": len(warn_lines), "detail": detail})
        mark = {"PASS": "PASS", "BUILD-FAIL": "BUILD-FAIL",
                "LINK-FAIL": "LINK-FAIL", "RUN-FAIL": "RUN-FAIL"}[status]
        print("  %-34s %-11s%s" % (name, mark,
                                   "" if not warn_lines else "  [warn %d]" % len(warn_lines)))
        if detail:
            print(indent(detail, "      ")[:4000])
    return results, warnings


def indent(text, prefix):
    return "\n".join(prefix + ln for ln in text.splitlines()[:40])


def run_python_gate(repo, script, args, name):
    py = sys.executable
    cmd = [py, os.path.join(repo, "src", "tools", script)] + args
    print("== %s" % name)
    rc, out = _run(cmd, repo, 1800)
    ok = rc == 0
    print(indent(out.strip(), "  ")[:6000])
    return {"name": name, "status": "PASS" if ok else "FAIL", "detail": out[-3000:]}


def main():
    ap = argparse.ArgumentParser(description="el6 统一验证（无 CMake 的 ctest 等价）")
    ap.add_argument("--repo", required=True, help="项目根目录（包含 src/）")
    ap.add_argument("--cxx", required=True, help="编译器，如 g++ 或 /usr/local/bin/g++-9")
    ap.add_argument("--jobs", type=int, default=2)
    ap.add_argument("--json", default="", help="可选：结果写 JSON")
    ap.add_argument("--skip-gcc-tests", action="store_true",
                    help="跳过 GCC 原生测试集（较慢）")
    ap.add_argument("--out", default="", help="构建输出目录（默认 /tmp/el6-ci-<cc>）")
    ap.add_argument("--define", action="append", default=[],
                    help="额外编译宏（可重复，如 -DCXX14_ABI_GNU_HOST_EP=0）；"
                         "用于旧 libstdc++ ABI 等平台差异")
    args = ap.parse_args()

    repo = os.path.abspath(args.repo)
    cc_tag = os.path.basename(args.cxx).replace("+", "p")
    outdir = args.out or os.path.join("/tmp", "el6-ci-" + cc_tag)
    t0 = time.time()
    report = {"repo": repo, "cxx": args.cxx, "tests": [], "gates": []}

    global FLAGS
    FLAGS = FLAGS + ["-D" + d for d in args.define]
    results, warnings = compile_and_run_tests(repo, args.cxx, args.jobs, outdir)
    report["tests"] = results
    report["warnings"] = warnings
    bad = [r for r in results if r["status"] != "PASS"]
    print("")
    print("自测：PASS %d / %d%s" % (len(results) - len(bad), len(results),
                                   "" if not bad else "  FAIL: " + ",".join(r["name"] for r in bad)))
    print("警告：%d 行" % len(warnings))

    gates = []
    gates.append(run_python_gate(repo, "run_negative_tests.py",
                                 ["--repo", "src", "--cxx", args.cxx, "--jobs", str(args.jobs)],
                                 "negative_tests"))
    gates.append(run_python_gate(repo, "check_layout.py", ["--repo", "src"], "layout_guard"))
    gates.append(run_python_gate(
        repo, os.path.join("probe", "probe_modules.py"),
        ["--repo", "src", "--cxx", args.cxx, "--jobs", str(args.jobs)],
        "module_guard"))
    gates.append(run_python_gate(repo, "port_audit.py", [], "port_audit"))
    gates.append(run_python_gate(
        repo, "probe_std_deps.py",
        ["--repo", "src", "--cxx", args.cxx, "--link-check", "--hostile", "--gate"],
        "std_deps_guard"))
    if not args.skip_gcc_tests:
        gates.append(run_python_gate(repo, "run_gcc_tests.py",
                                     ["--profile", "cxx98", "--jobs", str(args.jobs)],
                                     "gcc_tests"))
    report["gates"] = gates
    report["elapsed_sec"] = round(time.time() - t0, 1)

    failed_gates = [g["name"] for g in gates if g["status"] != "PASS"]
    print("")
    print("=" * 70)
    print("汇总（%s，el6）：自测 %d/%d，警告 %d，门禁 %s，耗时 %.1fs" % (
        args.cxx, len(results) - len(bad), len(results), len(warnings),
        "全部通过" if not failed_gates else "FAIL=" + ",".join(failed_gates),
        report["elapsed_sec"]))
    ok = not bad and not warnings and not failed_gates
    print("结论：%s" % ("PASS" if ok else "FAIL"))
    if args.json:
        with open(args.json, "w") as f:
            json.dump(report, f, indent=1, ensure_ascii=False)
        print("JSON: %s" % args.json)
    return 0 if ok else 1


if __name__ == "__main__":
    sys.exit(main())
