#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""32 位公开头链接 + 运行冒烟（task-112）。

对 18 个公开头（17 模块聚合头 + version.hpp）与 cxx14.hpp 伞头分别生成最小
`main`，用 -m32 编译并链接可执行文件，真实运行并记录 rc/stdout/stderr。
不链接/运行库测试；不修改仓库。
"""
import argparse
import json
import os
import subprocess
import sys
import tempfile
import time

PUBLIC_HEADERS = [
    "algorithm/algorithm.hpp",
    "atomic/atomic.hpp",
    "bitset/bitset.hpp",
    "chrono/chrono.hpp",
    "concurrency/concurrency.hpp",
    "container/container.hpp",
    "error/error.hpp",
    "functional/functional.hpp",
    "iterator/iterator.hpp",
    "memory/memory.hpp",
    "move/move.hpp",
    "smart_ptr/smart_ptr.hpp",
    "tuple/tuple.hpp",
    "type_traits/type_traits.hpp",
    "typeindex/typeindex.hpp",
    "utility/utility.hpp",
    "variadic/variadic.hpp",
    "version.hpp",
]
UMBRELLA = "cxx14.hpp"
COMPILERS = ["g++", "clang++"]
COMMON_FLAGS = ["-m32", "-std=c++98", "-Wall", "-Wextra", "-pedantic",
                "-Werror"]
LINK_FLAGS = ["-pthread", "-latomic"]


def run(cmd, timeout=180, cwd=None):
    t0 = time.time()
    try:
        proc = subprocess.run(cmd, cwd=cwd, stdout=subprocess.PIPE,
                              stderr=subprocess.PIPE, timeout=timeout)
        return (proc.returncode,
                proc.stdout.decode("utf-8", "replace"),
                proc.stderr.decode("utf-8", "replace"),
                time.time() - t0)
    except subprocess.TimeoutExpired:
        return 124, "", "TIMEOUT\n", time.time() - t0
    except OSError as exc:
        return 127, "", "OSError: %s\n" % exc, time.time() - t0


def file_type(path):
    rc, out, err, _ = run(["file", "-b", path], timeout=30)
    if rc == 0:
        return out.strip()
    return err.strip()


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--repo", default=None)
    ap.add_argument("--json", default=None)
    ap.add_argument("--log", default=None)
    args = ap.parse_args()
    repo = os.path.abspath(args.repo or os.path.join(
        os.path.dirname(os.path.abspath(__file__)), "..", ".."))
    include_dir = os.path.join(repo, "src", "include")
    summary = {
        "schema": "cxx14-32bit-link-run-smoke/1",
        "repo": repo,
        "generated_by": "docs/evidence/32bit_link_run_smoke.py",
        "generated_at": time.strftime("%Y-%m-%dT%H:%M:%S%z"),
        "compile_flags": COMMON_FLAGS,
        "link_flags": LINK_FLAGS,
        "public_headers": ["cxx14/" + h for h in PUBLIC_HEADERS],
        "umbrella": "cxx14/" + UMBRELLA,
        "multilib": {"available": None, "probe": []},
        "compiler_versions": {},
        "host": {},
        "results": [],
        "failures": [],
    }
    for cc in COMPILERS:
        rc, out, err, secs = run([cc, "--version"], timeout=30)
        summary["compiler_versions"][cc] = (
            out.splitlines()[0] if out else err.splitlines()[0] if err else "")
    for cmd in (["uname", "-a"], ["getconf", "LONG_BIT"]):
        rc, out, err, secs = run(cmd, timeout=30)
        summary["host"][" ".join(cmd)] = (out or err).strip()
    # multilib / 32 位执行能力探针：编译、链接、运行一个返回 7 的最小程序。
    with tempfile.TemporaryDirectory(prefix="cxx14-32bit-probe-") as td:
        probe_src = os.path.join(td, "probe.cpp")
        with open(probe_src, "w", encoding="utf-8") as fh:
            fh.write("int main() { return 7; }\n")
        for cc in COMPILERS:
            exe = os.path.join(td, "probe_" + cc.replace("+", "p"))
            cmd = [cc] + COMMON_FLAGS + [probe_src, "-o", exe] + LINK_FLAGS
            link_rc, link_out, link_err, link_secs = run(cmd)
            run_rc, run_out, run_err, run_secs = (None, "", "", 0)
            ftype = "-"
            if link_rc == 0:
                ftype = file_type(exe)
                run_rc, run_out, run_err, run_secs = run([exe], timeout=30)
            summary["multilib"]["probe"].append({
                "compiler": cc,
                "link_ok": link_rc == 0,
                "link_rc": link_rc,
                "link_output": (link_out + link_err)[-4000:],
                "file_type": ftype,
                "run_rc": run_rc,
                "run_output": (run_out + run_err)[-4000:],
                "link_seconds": round(link_secs, 2),
                "run_seconds": round(run_secs, 2),
                "command": cmd,
            })
    summary["multilib"]["available"] = all(
        p["link_ok"] and p["run_rc"] == 7 for p in summary["multilib"]["probe"])

    with tempfile.TemporaryDirectory(prefix="cxx14-32bit-smoke-") as td:
        for cc in COMPILERS:
            for header in PUBLIC_HEADERS + [UMBRELLA]:
                name = "cxx14/" + header
                slug = header.replace("/", "_").replace(".", "_")
                src = os.path.join(td, "tu_%s_%s.cpp" %
                                   (cc.replace("+", "p"), slug))
                exe = os.path.join(td, "exe_%s_%s" %
                                   (cc.replace("+", "p"), slug))
                with open(src, "w", encoding="utf-8") as fh:
                    fh.write("#include <cxx14/%s>\nint main() { return 0; }\n"
                             % header)
                cmd = [cc] + COMMON_FLAGS + ["-I", include_dir, src,
                                             "-o", exe] + LINK_FLAGS
                link_rc, link_out, link_err, link_secs = run(cmd)
                ftype = "-"
                run_rc, run_out, run_err, run_secs = (None, "", "", 0)
                if link_rc == 0 and os.path.isfile(exe):
                    ftype = file_type(exe)
                    run_rc, run_out, run_err, run_secs = run([exe],
                                                             timeout=30)
                rec = {
                    "compiler": cc,
                    "header": name,
                    "link_ok": link_rc == 0 and os.path.isfile(exe),
                    "link_rc": link_rc,
                    "link_output": (link_out + link_err)[-8000:],
                    "file_type": ftype,
                    "run_rc": run_rc,
                    "run_output": (run_out + run_err)[-8000:],
                    "run_ok": run_rc == 0,
                    "link_seconds": round(link_secs, 2),
                    "run_seconds": round(run_secs, 2),
                    "command": cmd,
                }
                summary["results"].append(rec)
                if not (rec["link_ok"] and rec["run_ok"]):
                    summary["failures"].append(rec)
    summary["totals"] = {
        "tus": len(summary["results"]),
        "link_ok": sum(1 for r in summary["results"] if r["link_ok"]),
        "run_ok": sum(1 for r in summary["results"] if r["run_ok"]),
        "failed": len(summary["failures"]),
        "by_compiler": {
            cc: {
                "tus": sum(1 for r in summary["results"]
                           if r["compiler"] == cc),
                "failed": sum(1 for r in summary["results"]
                              if r["compiler"] == cc and
                              not (r["link_ok"] and r["run_ok"])),
            } for cc in COMPILERS
        },
    }
    if args.json:
        d = os.path.dirname(args.json)
        if d:
            os.makedirs(d, exist_ok=True)
        with open(args.json, "w", encoding="utf-8") as fh:
            json.dump(summary, fh, ensure_ascii=False, indent=1)
    lines = [
        "== 32 位公开头链接 + 运行冒烟（task-112）",
        "repo=%s" % repo,
        "generated_at=%s" % summary["generated_at"],
        "compile_flags=%s" % " ".join(COMMON_FLAGS),
        "link_flags=%s" % " ".join(LINK_FLAGS),
        "public_headers=%d + umbrella=1 (total %d TUs)" % (
            len(PUBLIC_HEADERS), len(PUBLIC_HEADERS) + 1),
        "compilers:",
    ] + ["  %-8s %s" % (cc, summary["compiler_versions"].get(cc, ""))
         for cc in COMPILERS] + [
        "host=%s" % json.dumps(summary["host"], ensure_ascii=False),
        "multilib.available=%s" % summary["multilib"]["available"],
    ]
    for p in summary["multilib"]["probe"]:
        lines.append("  probe %-8s link_ok=%s run_rc=%s file=%s" % (
            p["compiler"], p["link_ok"], p["run_rc"], p["file_type"]))
    lines.append("totals=%s" % json.dumps(summary["totals"],
                                          ensure_ascii=False,
                                          sort_keys=True))
    if summary["failures"]:
        lines.append("")
        lines.append("FAILURES:")
        for r in summary["failures"]:
            lines.append("- %s %s link_ok=%s link_rc=%s run_rc=%s" % (
                r["compiler"], r["header"], r["link_ok"], r["link_rc"],
                r["run_rc"]))
            for dl in (r["link_output"] + "\n" + r["run_output"]).splitlines()[:15]:
                lines.append("    " + dl)
    else:
        lines.append("all 32-bit link+run passed (19 TUs x 2 compilers)")
    text = "\n".join(lines) + "\n"
    if args.log:
        d = os.path.dirname(args.log)
        if d:
            os.makedirs(d, exist_ok=True)
        with open(args.log, "w", encoding="utf-8") as fh:
            fh.write(text)
    sys.stdout.write(text)
    return 0 if not summary["failures"] else 1


if __name__ == "__main__":
    sys.exit(main())
