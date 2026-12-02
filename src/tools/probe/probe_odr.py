#!/usr/bin/env python3
"""探测项 3：多 TU ODR（2/3 TU 同时包含伞头并链接）。

覆盖：
  * 链接规模：2 TU（main_min + tu1）/ 3 TU（main + tu1+tu2）/ 4 TU（main + tu1+tu2+tu3）；
  * 优化级别：-O0/-O1/-O2/-O3；
  * 编译器：g++ / clang++；
  * 检查项：链接成功、运行结果（内联函数 static 局部变量全程序共用、shared_ptr 正常）、
    g++ -flto -Wodr 是否报 ODR 违规；
  * 额外做一次 `-D_GLIBCXX_DEBUG`？不做（宿主 debug 模式不属于本库承诺）。

探针源码：src/tests/integration/composite/cross/odr_*.{hpp,cpp}

复跑：
    python3 src/tools/probe/probe_odr.py --repo src
退出码：0 = 全部通过；1 = 有失败。
"""

from __future__ import annotations

import argparse
import sys
import tempfile
from pathlib import Path

from common import (ProbeResult, add_common_args, compilers, main_guard,
                    parallel_map, repo_paths, run)


def main() -> int:
    ap = argparse.ArgumentParser(description="多 TU ODR 探测")
    add_common_args(ap)
    args = ap.parse_args()

    include, _ = repo_paths(args.repo)
    tests_dir = (Path(args.repo).resolve() / "tests" / "integration"
                 / "composite" / "cross")
    cxxs = compilers(include_gcc44=False, only=args.cxx) or compilers(include_gcc44=False)
    if not cxxs:
        print("错误：需要 g++/clang++", file=sys.stderr)
        return 2

    # 3TU 的 main 在脚本里生成（复用 main_min 形态但不依赖未链接的 tu3）
    MAIN3 = """#include "odr_common.hpp"
#include <cstdio>
int cross_tu1(); int cross_tu2();
int main() {
    int ok = cross_tu1() && cross_tu2();
    int c = cross_odr_static_counter();
    std::printf("odr_main3: ok=%d counter=%d expect_counter=3\\n", ok, c);
    return (ok && c == 3) ? 0 : 1;
}
"""
    links = {
        "2TU(main_min+tu1)": ["odr_main_min.cpp", "odr_tu1.cpp"],
        "3TU(gen_main+tu1+tu2)": ["@gen@odr_main3.cpp", "odr_tu1.cpp", "odr_tu2.cpp"],
        "4TU(main+tu1+tu2+tu3)": ["odr_main.cpp", "odr_tu1.cpp", "odr_tu2.cpp",
                                   "odr_tu3.cpp"],
    }
    opts = ["-O0", "-O1", "-O2", "-O3"]

    def job(item):
        cname, opt, link_name, files = item
        tmp = Path(tempfile.mkdtemp(prefix="cxx14odr-"))
        binary = tmp / "a.out"
        resolved = []
        for f in files:
            if f.startswith("@gen@"):
                p = tmp / f[len("@gen@"):]
                p.write_text(MAIN3, encoding="utf-8")
                resolved.append(str(p))
            else:
                resolved.append(str(tests_dir / f))
        cmd = ([cxxs[cname], "-std=c++98", opt, "-Wall", "-Wextra", "-pedantic",
                "-I", str(include), "-I", str(tests_dir)]
               + resolved
               + ["-pthread", "-o", str(binary)])
        rc, out = run(cmd, cwd=tmp)
        if rc != 0:
            return cname, opt, link_name, "BUILD_FAIL", out[-600:]
        rc, out = run([str(binary)], cwd=tmp, timeout=120)
        return cname, opt, link_name, ("PASS" if rc == 0 else "RUN_FAIL"), out[-400:]

    tasks = [(c, o, ln, fs) for c in cxxs for o in opts for ln, fs in links.items()]
    result = ProbeResult("探测项 3：多 TU ODR")
    rows = parallel_map(job, tasks, args.jobs)
    for cname, opt, link_name, status, detail in rows:
        result.add("ODR/%s %s" % (cname, opt), link_name, status == "PASS",
                   "" if status == "PASS" else "%s: %s" % (status, detail))

    # -flto -Wodr（GCC 专有；GCC 4.4.7 不支持，优先用 g++9）
    lto_cxx = cxxs.get("g++9") or cxxs.get("g++")
    lto_ok = False
    if lto_cxx:
        tmp = Path(tempfile.mkdtemp(prefix="cxx14ltochk-"))
        (tmp / "t.cpp").write_text("#include <cxx14/cxx14.hpp>\nint main(){return 0;}\n",
                                   encoding="utf-8")
        rc, _ = run([lto_cxx, "-std=c++98", "-O2", "-flto", "-Wodr",
                     "-I", str(include), str(tmp / "t.cpp"), "-o", str(tmp / "t")],
                    cwd=tmp)
        lto_ok = rc == 0
    if lto_ok:
        def lto_job(opt):
            tmp = Path(tempfile.mkdtemp(prefix="cxx14lto-"))
            binary = tmp / "a.out"
            cmd = [lto_cxx, "-std=c++98", opt, "-flto", "-Wodr",
                   "-I", str(include), "-I", str(tests_dir),
                   str(tests_dir / "odr_main.cpp"), str(tests_dir / "odr_tu1.cpp"),
                   str(tests_dir / "odr_tu2.cpp"), str(tests_dir / "odr_tu3.cpp"),
                   "-pthread", "-o", str(binary)]
            rc, out = run(cmd, cwd=tmp)
            if rc != 0:
                return opt, False, out[-800:]
            rc, out = run([str(binary)], cwd=tmp, timeout=120)
            # 只在诊断行里找 ODR 告警（stdout 里的 odr_main 不算）
            diag = "\n".join(l for l in out.splitlines()
                             if "warning" in l.lower() or "ODR" in l)
            return opt, (rc == 0 and "ODR" not in diag), out[-500:]

        for opt, ok, detail in parallel_map(lto_job, opts, max(2, args.jobs // 4)):
            result.add("LTO -Wodr/%s" % Path(lto_cxx).name, opt, ok, "" if ok else detail)
    else:
        result.add_raw("LTO -Wodr", "N/A", "N/A",
                       "当前编译器不支持 -flto/-Wodr（GCC 4.4.7）；多 TU 链接检查仍覆盖")

    # 静态局部变量语义（单独再跑一次 3TU 并检查输出计数）
    def static_job(cname):
        tmp = Path(tempfile.mkdtemp(prefix="cxx14static-"))
        binary = tmp / "a.out"
        cmd = [cxxs[cname], "-std=c++98", "-O2", "-I", str(include), "-I", str(tests_dir),
               str(tests_dir / "odr_main.cpp"), str(tests_dir / "odr_tu1.cpp"),
               str(tests_dir / "odr_tu2.cpp"), str(tests_dir / "odr_tu3.cpp"),
               "-pthread", "-o", str(binary)]
        rc, out = run(cmd, cwd=tmp)
        if rc != 0:
            return cname, False, out[-300:]
        rc, out = run([str(binary)], cwd=tmp, timeout=120)
        ok = rc == 0 and "counter=4" in out
        return cname, ok, out.strip()

    for cname, ok, detail in parallel_map(static_job, list(cxxs), len(cxxs)):
        result.add("静态局部变量共用", cname, ok,
                   "" if ok else detail)

    result.print(show_pass=False)
    if not result.failures():
        print("\n结论：多 TU 链接（-O0/-O1/-O2/-O3，g++/clang++）无重复符号/ODR 问题；"
              "内联函数 static 局部变量全程序共用。")
    return result.exit_code()


if __name__ == "__main__":
    main_guard(main)
