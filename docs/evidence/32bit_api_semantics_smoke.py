#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""32 位公开 API 语义冒烟（task-115）。

独立小 TU（docs/evidence/fixtures/32bit_api_smoke/*.cpp）覆盖：
atomic、shared_ptr/make_shared/weak_ptr、vector/deque/map/unordered_map、
thread/mutex/condition_variable、chrono；用 -m32 -std=c++98 -pthread -latomic
真实编译、链接、运行，记录 rc/输出。不修改库代码/测试。
"""
import argparse
import json
import os
import subprocess
import sys
import tempfile
import time

SOURCES = [
    "atomic_smoke.cpp",
    "smart_ptr_smoke.cpp",
    "containers_smoke.cpp",
    "concurrency_smoke.cpp",
    "chrono_smoke.cpp",
]
COMPILERS = ["g++", "clang++"]
FLAGS = ["-m32", "-std=c++98", "-pthread"]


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
    return out.strip() if rc == 0 else err.strip()


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--repo", default=None)
    ap.add_argument("--json", default=None)
    ap.add_argument("--log", default=None)
    args = ap.parse_args()
    repo = os.path.abspath(args.repo or os.path.join(
        os.path.dirname(os.path.abspath(__file__)), "..", ".."))
    include_dir = os.path.join(repo, "src", "include")
    src_root = os.path.join(repo, "docs", "evidence", "fixtures",
                            "32bit_api_smoke")
    summary = {
        "schema": "cxx14-32bit-api-semantics-smoke/1",
        "repo": repo,
        "generated_by": "docs/evidence/32bit_api_semantics_smoke.py",
        "generated_at": time.strftime("%Y-%m-%dT%H:%M:%S%z"),
        "compile_flags": FLAGS + ["-I", "src/include"],
        "link_flags": ["-pthread", "-latomic"],
        "sources": ["docs/evidence/fixtures/32bit_api_smoke/" + s
                    for s in SOURCES],
        "compiler_versions": {},
        "host": {},
        "multilib": {"available": None, "probe": []},
        "results": [],
        "failures": [],
    }
    for cc in COMPILERS:
        rc, out, err, _ = run([cc, "--version"], timeout=30)
        summary["compiler_versions"][cc] = (
            (out or err).splitlines()[0] if (out or err) else "")
    for cmd in (["uname", "-a"], ["getconf", "LONG_BIT"]):
        rc, out, err, _ = run(cmd, timeout=30)
        summary["host"][" ".join(cmd)] = (out or err).strip()

    with tempfile.TemporaryDirectory(prefix="cxx14-32bit-api-") as td:
        # 环境探针：-m32 链接+运行最小程序。
        probe_src = os.path.join(td, "probe.cpp")
        with open(probe_src, "w", encoding="utf-8") as fh:
            fh.write("int main() { return 7; }\n")
        for cc in COMPILERS:
            exe = os.path.join(td, "probe_" + cc.replace("+", "p"))
            cmd = ([cc] + FLAGS + ["-I", include_dir, probe_src, "-o", exe]
                   + ["-latomic"])
            lrc, lout, lerr, lsecs = run(cmd)
            rrc, rout, rerr, rsecs = (None, "", "", 0)
            ftype = "-"
            if lrc == 0:
                ftype = file_type(exe)
                rrc, rout, rerr, rsecs = run([exe], timeout=30)
            summary["multilib"]["probe"].append({
                "compiler": cc, "link_ok": lrc == 0, "link_rc": lrc,
                "file_type": ftype, "run_rc": rrc,
                "link_output": (lout + lerr)[-4000:],
                "run_output": (rout + rerr)[-4000:],
                "command": cmd,
            })
        summary["multilib"]["available"] = all(
            p["link_ok"] and p["run_rc"] == 7
            for p in summary["multilib"]["probe"])

        for cc in COMPILERS:
            for src_name in SOURCES:
                src = os.path.join(src_root, src_name)
                exe = os.path.join(
                    td, "exe_%s_%s" % (cc.replace("+", "p"),
                                       src_name[:-4]))
                cmd = ([cc] + FLAGS + ["-I", include_dir, src, "-o", exe]
                       + ["-latomic"])
                lrc, lout, lerr, lsecs = run(cmd)
                ftype = "-"
                rrc, rout, rerr, rsecs = (None, "", "", 0)
                if lrc == 0 and os.path.isfile(exe):
                    ftype = file_type(exe)
                    rrc, rout, rerr, rsecs = run([exe], timeout=60)
                rec = {
                    "compiler": cc,
                    "source": "docs/evidence/fixtures/32bit_api_smoke/"
                              + src_name,
                    "link_ok": lrc == 0 and os.path.isfile(exe),
                    "link_rc": lrc,
                    "link_output": (lout + lerr)[-8000:],
                    "file_type": ftype,
                    "run_ok": rrc == 0,
                    "run_rc": rrc,
                    "run_output": (rout + rerr)[-8000:],
                    "link_seconds": round(lsecs, 2),
                    "run_seconds": round(rsecs, 2),
                    "command": cmd,
                }
                summary["results"].append(rec)
                if not (rec["link_ok"] and rec["run_ok"]):
                    summary["failures"].append(rec)
    summary["totals"] = {
        "builds": len(summary["results"]),
        "link_ok": sum(1 for r in summary["results"] if r["link_ok"]),
        "run_ok": sum(1 for r in summary["results"] if r["run_ok"]),
        "failed": len(summary["failures"]),
        "by_compiler": {
            cc: {
                "builds": sum(1 for r in summary["results"]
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
        "== 32 位公开 API 语义冒烟（task-115）",
        "repo=%s" % repo,
        "generated_at=%s" % summary["generated_at"],
        "compile_flags=%s" % " ".join(FLAGS + ["-I", "src/include"]),
        "link_flags=-pthread -latomic",
        "sources=%d（atomic/smart_ptr/containers/concurrency/chrono）"
        % len(SOURCES),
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
    for r in summary["results"]:
        status = "PASS" if (r["link_ok"] and r["run_ok"]) else "FAIL"
        lines.append("  [%s] %-8s %-22s link_rc=%s run_rc=%s file=%s" % (
            status, r["compiler"], os.path.basename(r["source"]),
            r["link_rc"], r["run_rc"], r["file_type"].split(",")[0]))
        if status == "FAIL":
            for dl in (r["link_output"] + "\n" + r["run_output"]).splitlines()[:15]:
                lines.append("      " + dl)
    if summary["failures"]:
        lines.append("")
        lines.append("FAILURES: %d" % len(summary["failures"]))
    else:
        lines.append("all 32-bit API semantics smoke passed (5 TUs x 2 compilers)")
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
