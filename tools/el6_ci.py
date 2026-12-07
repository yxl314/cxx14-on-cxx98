#!/usr/bin/env python3
"""el6 统一验证脚本：在 el6（CentOS 6.10，无 CMake）上代替 ctest 做全量门禁。

背景（用户流程约定）
    honor 与开发机本机不再编译/运行代码；所有编译、运行、测试统一在 el6 执行。
    el6 没有 CMake，无法直接跑 `ctest`，本脚本把 ctest 承载的门禁用等价方式执行：

      1. 逐个编译并运行 tests/unit|integration 下的 *_test.cpp（gtest 1.8.1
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
    python3.11 tools/el6_ci.py --repo . --cxx g++
    python3.11 tools/el6_ci.py --repo . --cxx /usr/local/bin/g++-9 --jobs 2
    python3.11 tools/el6_ci.py --repo . --cxx g++ --json /tmp/el6-ci.json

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


def _src_root(repo):
    """源码根（含 include/cxx14）：新布局 = 仓库根；旧布局 = <repo>/src。"""
    if os.path.isdir(os.path.join(repo, "include", "cxx14")):
        return repo
    return os.path.join(repo, "src")


def _third_party_root(repo):
    """third_party 根：新布局 = 仓库根；旧布局 = <repo>/src。"""
    if os.path.isdir(os.path.join(repo, "third_party", "googletest")):
        return os.path.join(repo, "third_party")
    return os.path.join(repo, "src", "third_party")


def _discover_tests(repo):
    """发现新布局的 gtest 用例 TU；C++14 差分用例不在 el6 C++98 口径内。"""
    src_root = _src_root(repo)
    roots = [os.path.join(src_root, "tests", "unit"),
             os.path.join(src_root, "tests", "integration")]
    tests = []
    for root in roots:
        for path in glob.glob(os.path.join(root, "**", "*_test.cpp"), recursive=True):
            if os.path.isfile(path) and "_cxx14_diff" not in os.path.basename(path):
                tests.append(path)
    return sorted(tests)


def _stdref_for(test_path):
    """按 CMake 命名约定返回要链接的 std:: 参考侧 TU（无则 None）。

    约定（CMakeLists.txt cxx14_add_gtest_test）：
        <dir>/<name>_test.cpp  +  <dir>/oracle/<name>_stdref.cpp
    参考侧用 -std=c++14 编译（el6 上 g++4.4.7 编不了，需 --stdref-cxx / g++-9）。
    """
    tdir = os.path.dirname(test_path)
    base = os.path.basename(test_path)[:-len("_test.cpp")]
    cand = os.path.join(tdir, "oracle", base + "_stdref.cpp")
    return cand if os.path.isfile(cand) else None


def _detect_cxx14(candidates, outdir):
    """探测可用的 C++14 编译器（无则 None → 参考侧 SKIP，登记环境限制）。"""
    probe_src = os.path.join(outdir, "cxx14_probe.cpp")
    probe_bin = os.path.join(outdir, "cxx14_probe.bin")
    with open(probe_src, "w") as f:
        f.write("#include <tuple>\n#include <vector>\n"
                "int main() { std::tuple<int> t(1); (void)t; return 0; }\n")
    for cand in candidates:
        if not cand:
            continue
        rc, _out = _run([cand, "-std=c++14", "-O0", probe_src, "-o", probe_bin],
                        outdir, 120)
        if rc == 0:
            return cand
    return None


def _extra_runtime_libdirs():
    """返回额外运行时库目录（如 centos6 devtoolset-9 的新 libstdc++.so.6）。

    stdref 用 g++-9 编译时，测试二进制链接的是 g++-9 的新 libstdc++；若系统默认
    libstdc++ 较老（centos6 系统库是 GCC 4.4 的），运行时需要把 g++-9 的运行时库
    目录加入 LD_LIBRARY_PATH（否则报 GLIBCXX_3.4.xx not found）。
    """
    dirs = []
    for pat in ("/opt/rh/*/root/usr/lib64", "/opt/rh/*/root/usr/lib",
                "/opt/rh/*/root/usr/lib/gcc/*/*"):
        for d in sorted(glob.glob(pat)):
            if glob.glob(os.path.join(d, "libstdc++.so.6*")):
                dirs.append(d)
    return dirs


def _run_env(extra_dirs):
    if not extra_dirs:
        return None
    env = dict(os.environ)
    cur = env.get("LD_LIBRARY_PATH", "")
    env["LD_LIBRARY_PATH"] = ":".join(extra_dirs + ([cur] if cur else []))
    return env


def _write_log(outdir, name, suffix, text):
    logdir = os.path.join(outdir, "logs")
    if not os.path.isdir(logdir):
        os.makedirs(logdir)
    with open(os.path.join(logdir, name + suffix), "w") as f:
        f.write(text or "")


def compile_and_run_tests(repo, cxx, jobs, outdir, stdref_cxx=None):
    """编译并运行新布局 gtest 用例；返回 (结果列表, 警告行列表)。

    与 CMake cxx14_add_gtest_test 口径对齐：
      * 发现 tests/unit|integration/**/*_test.cpp（排除 *_cxx14_diff*）；
      * tests/<m>/oracle/ 存在 → 加入被测 TU include 路径（helper/cases 头）；
      * <name>_test.cpp + oracle/<name>_stdref.cpp 成对 → 用 C++14 编译器
        （--stdref-cxx，el6 默认探测 g++-9）编译参考侧并链接进被测 TU；
      * 无 C++14 编译器 → 参考侧 SKIP（与 CMake 老环境口径一致，登记环境限制）。
    """
    src_root = _src_root(repo)
    inc = os.path.join(src_root, "include")
    gtest_dir = os.path.join(_third_party_root(repo), "googletest")
    gtest_inc = os.path.join(gtest_dir, "include")
    tests = _discover_tests(repo)
    print("== 自测 TU：%d 个（编译器 %s，gtest 1.8.1；stdref 编译器 %s）"
          % (len(tests), cxx, stdref_cxx or "SKIP"))

    if os.path.isdir(outdir):
        shutil.rmtree(outdir)
    os.makedirs(outdir)

    lib_obj = os.path.join(outdir, "libs.o")
    gtest_obj = os.path.join(outdir, "gtest-all.o")
    gtest_main_obj = os.path.join(outdir, "gtest_main.o")
    # 先编译依赖静态库（libs.cpp + gtest 1.8.1）；gtest 自身用 -w 静默老版本
    # 在 C++98 下的 anonymous variadic macro 等第三方告警。
    for src, obj, extra, label in [
        (os.path.join(src_root, "src", "libs.cpp"), lib_obj, [], "libs.cpp"),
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

    results, warnings = [], []
    for t in tests:
        rel = os.path.relpath(t, os.path.join(src_root, "tests"))
        name = rel.replace(os.sep, "_")[:-4]
        obj = os.path.join(outdir, name + ".o")
        exe = os.path.join(outdir, name)
        tdir = os.path.dirname(t)
        oracle_dir = os.path.join(tdir, "oracle")
        tinc = ["-I", oracle_dir] if os.path.isdir(oracle_dir) else []
        stdref = _stdref_for(t)
        stdref_obj = None
        status = None
        detail = ""
        out = ""
        # ---- 双标准差分参考侧（C++14；el6 主编译器不支持时 SKIP）----
        if stdref is not None:
            if not stdref_cxx:
                print("  %-34s SKIP  oracle 参考侧（无 C++14 编译器，登记环境限制）"
                      % name)
            else:
                stdref_obj = os.path.join(outdir, name + "_stdref.o")
                rc, out = _run([stdref_cxx, "-std=c++14", "-O2", "-Wall",
                                "-Wextra", "-pedantic", "-I", oracle_dir,
                                "-c", stdref, "-o", stdref_obj], repo, TIMEOUT_CC)
                _write_log(outdir, name, ".stdref.log", out)
                if rc != 0:
                    status = "BUILD-FAIL"
                    detail = ("stdref 参考侧编译失败（%s）：\n%s"
                              % (os.path.basename(stdref), out[:1500]))
        # ---- 被测 TU（C++98）----
        if status is None:
            rc, out = _run([cxx] + FLAGS + ["-I", inc] + tinc +
                           ["-isystem", gtest_inc, "-c", t, "-o", obj],
                           repo, TIMEOUT_CC)
            warn_lines = [ln for ln in out.splitlines() if "warning:" in ln]
            if rc != 0:
                status, detail = "BUILD-FAIL", out[:1500]
            else:
                # 参考侧若是另一个（更新的）编译器编的，用它来链接：
                # 老系统 libstdc++ 缺参考侧需要的符号（如 _M_hook /
                # __throw_out_of_range_fmt / future_category），必须链新运行时。
                link_cxx = stdref_cxx if (stdref_obj and stdref_cxx) else cxx
                link = [link_cxx, "-pthread", obj, lib_obj, gtest_obj,
                        gtest_main_obj]
                if link_cxx != cxx:
                    # 混合编译器：系统运行库可能是老 libstdc++（centos6 是
                    # GCC4.4），新头文件+旧运行时会破坏异常/静态初始化 ABI
                    # （实测 error 模块 SIGSEGV/terminate），静态链入新
                    # libstdc++.a 使整二进制运行时一致。
                    link.append("-static-libstdc++")
                if stdref_obj:
                    link.append(stdref_obj)
                link += ["-o", exe]
                rc, out = _run(link, repo, TIMEOUT_CC)
                if rc != 0:
                    status, detail = "LINK-FAIL", out[:1500]
                else:
                    rc, out = _run([exe], repo, TIMEOUT_RUN)
                    status = "PASS" if rc == 0 else "RUN-FAIL"
                    detail = "" if rc == 0 else out[-1500:]
            if warn_lines:
                warnings.extend(["%s: %s" % (name, ln) for ln in warn_lines])
        else:
            warn_lines = [ln for ln in out.splitlines() if "warning:" in ln]
            if warn_lines:
                warnings.extend(["%s(stdref): %s" % (name, ln) for ln in warn_lines])
        if status != "PASS":
            _write_log(outdir, name, ".error.log", detail or out)
        results.append({"name": name, "status": status,
                        "warnings": len(warn_lines) if status is not None else 0,
                        "detail": detail})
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
    cmd = [py, os.path.join(_src_root(repo), "tools", script)] + args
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
    ap.add_argument("--out", default="", help="构建输出目录（默认 /tmp/el6-ci-<cc>）")
    ap.add_argument("--stdref-cxx", default="",
                    help="oracle C++14 参考侧编译器（默认自动探测：--cxx、"
                         "g++-9、/usr/local/bin/g++-9、g++-11、g++-14）")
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
    if not os.path.isdir(outdir):
        os.makedirs(outdir)
    candidates = ([args.stdref_cxx] if args.stdref_cxx else
                  [args.cxx, "g++-9", "/usr/local/bin/g++-9", "g++-11",
                   "g++-14"])
    stdref_cxx = _detect_cxx14([c for c in candidates if c], outdir)
    report["stdref_cxx"] = stdref_cxx
    results, warnings = compile_and_run_tests(repo, args.cxx, args.jobs, outdir,
                                              stdref_cxx)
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
