#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""64 位公开 API 语义冒烟（task-118）。

复用 task-115 的 5 个独立小 TU（docs/evidence/fixtures/32bit_api_smoke/*.cpp，
同一批源码，不重复维护）：atomic、shared_ptr/make_shared/weak_ptr、
vector/deque/map/unordered_map、thread/mutex/condition_variable、chrono。

本脚本用**默认 64 位目标** + `-std=c++98 -pthread -latomic` 真实编译、链接、
运行，记录逐 TU 的 rc/ELF 类型/编译与运行输出；不改库代码/测试，无
allowlist/baseline/skip。运行前请用 `--workdir` 指定非 tmpfs 工作目录，
避免在 /tmp 落大文件（本机 /tmp 为 tmpfs）。
"""
import argparse
import json
import os
import shutil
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
FLAGS = ["-std=c++98", "-pthread"]
LINK_FLAGS = ["-latomic"]
FIXTURE_DIR = "docs/evidence/fixtures/32bit_api_smoke"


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


def is_elf64(path):
    """真实 ELF 类型判定：file(1) 必须报告 ELF 64-bit。"""
    return "ELF 64-bit" in file_type(path)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--repo", default=None)
    ap.add_argument("--json", default=None)
    ap.add_argument("--log", default=None)
    ap.add_argument("--workdir", default=None,
                    help="编译/运行临时目录的父目录（默认系统临时目录；"
                         "本机建议指定非 tmpfs 目录）")
    ap.add_argument("--keep", action="store_true",
                    help="保留临时目录（默认运行完清理）")
    args = ap.parse_args()

    repo = os.path.abspath(args.repo or os.path.join(
        os.path.dirname(os.path.abspath(__file__)), "..", ".."))
    include_dir = os.path.join(repo, "src", "include")
    src_root = os.path.join(repo, FIXTURE_DIR)
    parent = os.path.abspath(args.workdir) if args.workdir else None
    if parent:
        os.makedirs(parent, exist_ok=True)

    summary = {
        "schema": "cxx14-64bit-api-semantics-smoke/1",
        "repo": repo,
        "generated_by": "docs/evidence/64bit_api_semantics_smoke.py",
        "generated_at": time.strftime("%Y-%m-%dT%H:%M:%S%z"),
        "compile_flags": FLAGS + ["-I", "src/include"],
        "link_flags": LINK_FLAGS,
        "fixture_dir": FIXTURE_DIR,
        "sources": [FIXTURE_DIR + "/" + s for s in SOURCES],
        "target_bitness_expected": 64,
        "compiler_versions": {},
        "host": {},
        "bitness_probe": {"available": None, "probe": []},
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

    td = tempfile.mkdtemp(prefix="cxx14-64bit-api-", dir=parent)
    try:
        # 环境探针：默认 64 位目标链接 + 运行最小程序，并核对 ELF 类型。
        probe_src = os.path.join(td, "probe.cpp")
        with open(probe_src, "w", encoding="utf-8") as fh:
            fh.write("int main() { return 7; }\n")
        for cc in COMPILERS:
            exe = os.path.join(td, "probe_" + cc.replace("+", "p"))
            cmd = ([cc] + FLAGS + ["-I", include_dir, probe_src, "-o", exe]
                   + LINK_FLAGS)
            lrc, lout, lerr, lsecs = run(cmd)
            rrc, rout, rerr, rsecs = (None, "", "", 0)
            ftype = "-"
            if lrc == 0 and os.path.isfile(exe):
                ftype = file_type(exe)
                rrc, rout, rerr, rsecs = run([exe], timeout=30)
            summary["bitness_probe"]["probe"].append({
                "compiler": cc,
                "link_ok": lrc == 0,
                "link_rc": lrc,
                "file_type": ftype,
                "elf64": "ELF 64-bit" in ftype,
                "run_rc": rrc,
                "link_output": (lout + lerr)[-4000:],
                "run_output": (rout + rerr)[-4000:],
                "command": cmd,
            })
        summary["bitness_probe"]["available"] = all(
            p["link_ok"] and p["elf64"] and p["run_rc"] == 7
            for p in summary["bitness_probe"]["probe"])

        for cc in COMPILERS:
            for src_name in SOURCES:
                src = os.path.join(src_root, src_name)
                exe = os.path.join(
                    td, "exe_%s_%s" % (cc.replace("+", "p"),
                                       src_name[:-4]))
                cmd = ([cc] + FLAGS + ["-I", include_dir, src, "-o", exe]
                       + LINK_FLAGS)
                lrc, lout, lerr, lsecs = run(cmd)
                ftype = "-"
                rrc, rout, rerr, rsecs = (None, "", "", 0)
                if lrc == 0 and os.path.isfile(exe):
                    ftype = file_type(exe)
                    rrc, rout, rerr, rsecs = run([exe], timeout=60)
                rec = {
                    "compiler": cc,
                    "source": FIXTURE_DIR + "/" + src_name,
                    "link_ok": lrc == 0 and os.path.isfile(exe),
                    "link_rc": lrc,
                    "link_output": (lout + lerr)[-8000:],
                    "file_type": ftype,
                    "elf64": "ELF 64-bit" in ftype,
                    "run_ok": rrc == 0,
                    "run_rc": rrc,
                    "run_output": (rout + rerr)[-8000:],
                    "link_seconds": round(lsecs, 2),
                    "run_seconds": round(rsecs, 2),
                    "command": cmd,
                }
                summary["results"].append(rec)
                if not (rec["link_ok"] and rec["elf64"] and rec["run_ok"]):
                    summary["failures"].append(rec)
    finally:
        if not args.keep:
            shutil.rmtree(td, ignore_errors=True)

    summary["totals"] = {
        "builds": len(summary["results"]),
        "link_ok": sum(1 for r in summary["results"] if r["link_ok"]),
        "elf64_ok": sum(1 for r in summary["results"] if r["elf64"]),
        "run_ok": sum(1 for r in summary["results"] if r["run_ok"]),
        "failed": len(summary["failures"]),
        "by_compiler": {
            cc: {
                "builds": sum(1 for r in summary["results"]
                              if r["compiler"] == cc),
                "failed": sum(1 for r in summary["results"]
                              if r["compiler"] == cc and
                              not (r["link_ok"] and r["elf64"] and
                                   r["run_ok"])),
            } for cc in COMPILERS
        },
    }

    long_bit = summary["host"].get("getconf LONG_BIT", "").strip()
    host64 = long_bit == "64"
    summary["totals"]["host_long_bit"] = long_bit
    summary["totals"]["host_64bit"] = host64
    summary["totals"]["bitness_probe_ok"] = bool(
        summary["bitness_probe"]["available"])

    if args.json:
        d = os.path.dirname(args.json)
        if d:
            os.makedirs(d, exist_ok=True)
        with open(args.json, "w", encoding="utf-8") as fh:
            json.dump(summary, fh, ensure_ascii=False, indent=1)

    lines = [
        "== 64 位公开 API 语义冒烟（task-118）",
        "repo=%s" % repo,
        "generated_at=%s" % summary["generated_at"],
        "compile_flags=%s" % " ".join(FLAGS + ["-I", "src/include"]),
        "link_flags=%s" % " ".join(LINK_FLAGS),
        "sources=%d（atomic/smart_ptr/containers/concurrency/chrono，"
        "复用 %s）" % (len(SOURCES), FIXTURE_DIR),
        "compilers:",
    ] + ["  %-8s %s" % (cc, summary["compiler_versions"].get(cc, ""))
         for cc in COMPILERS] + [
        "host=%s" % json.dumps(summary["host"], ensure_ascii=False),
        "host_64bit=%s（getconf LONG_BIT=%s）" % (host64, long_bit),
        "bitness_probe.available=%s" % summary["bitness_probe"]["available"],
    ]
    for p in summary["bitness_probe"]["probe"]:
        lines.append("  probe %-8s link_ok=%s elf64=%s run_rc=%s file=%s" % (
            p["compiler"], p["link_ok"], p["elf64"], p["run_rc"],
            p["file_type"].split(",")[0]))
    lines.append("totals=%s" % json.dumps(summary["totals"],
                                          ensure_ascii=False,
                                          sort_keys=True))
    for r in summary["results"]:
        status = "PASS" if (r["link_ok"] and r["elf64"] and r["run_ok"]) \
            else "FAIL"
        lines.append("  [%s] %-8s %-22s link_rc=%s run_rc=%s file=%s" % (
            status, r["compiler"], os.path.basename(r["source"]),
            r["link_rc"], r["run_rc"], r["file_type"].split(",")[0]))
        if status == "FAIL":
            for dl in (r["link_output"] + "\n" +
                       r["run_output"]).splitlines()[:15]:
                lines.append("      " + dl)
    if summary["failures"]:
        lines.append("")
        lines.append("FAILURES: %d" % len(summary["failures"]))
    else:
        lines.append("all 64-bit API semantics smoke passed "
                     "(5 TUs x 2 compilers)")

    text = "\n".join(lines) + "\n"
    if args.log:
        d = os.path.dirname(args.log)
        if d:
            os.makedirs(d, exist_ok=True)
        with open(args.log, "w", encoding="utf-8") as fh:
            fh.write(text)
    sys.stdout.write(text)
    return 0 if (not summary["failures"] and host64 and
                 summary["bitness_probe"]["available"]) else 1


if __name__ == "__main__":
    sys.exit(main())
