#!/usr/bin/env python3
import argparse
import os
import re
import subprocess
import sys
from pathlib import Path

META_RE = re.compile(r'^\s*//\s*CONFORMANCE:\s*(.*)$')
CATEGORIES = [
    ("access_or_deleted", re.compile(r"private|protected|inaccessible|deleted|use of deleted|无法访问|不可访问|已删除|被删除", re.I)),
    ("no_match", re.compile(r"no matching|no match|cannot convert|无法匹配|没有匹配|不匹配|invalid conversion", re.I)),
    ("ambiguous", re.compile(r"ambiguous|二义", re.I)),
    ("conversion", re.compile(r"conversion|转换", re.I)),
]


def parse_meta(path):
    meta = {"mode": "run", "expect": "accept", "target": "both", "output": ""}
    with path.open(encoding="utf-8", errors="replace") as f:
        for line in f:
            m = META_RE.match(line)
            if not m:
                continue
            for part in m.group(1).split(";"):
                if "=" in part:
                    k, v = part.split("=", 1)
                    meta[k.strip()] = v.strip()
    return meta


def classify(stderr):
    for name, rx in CATEGORIES:
        if rx.search(stderr):
            return name
    return "other"


def is_msvc(compiler):
    return Path(compiler).name.lower() in ("cl", "cl.exe")


def compile_one(case, compiler, mode, std, out, repo):
    inc = ["-I", str(repo / "tests/conformance"), "-I", str(repo / "include")]
    if is_msvc(compiler):
        cmd = [compiler, "/nologo", "/utf-8", "/std:c++14", "/O2", "/W4", "/WX", "/EHsc",
               "/DCONFORMANCE_STD=" + ("1" if mode == "std" else "0"),
               *inc, str(case), "/Fe:" + str(out)]
    else:
        # 2.0.0 v32（u16 一手 493 双红同根=GNU 分支缺 -pthread）：
        # ①thread_atomic 双臂 undefined reference pthread_create（模板在
        #   用户 TU 具化，链接期直调）；②future std 臂运行时 std::system_error
        #   (-1)→terminate（libstdc++5.x 对 libpthread 为弱引用，glibc 合并
        #   前旧宿主可执行文件不链即运行期裸失败）。u26/mac 等 glibc≥2.34
        #   主机 pthread 符号在 libc 内无感——又一枚"只有老机踩得响"。
        #   -pthread 为 GNU 族通行链接旗标，新主机 no-op；用例零改动契约不破。
        cmd = [compiler, "-std=" + std, "-O2", "-pthread", "-Wall", "-Wextra", "-Werror",
               "-pedantic-errors", "-DCONFORMANCE_STD=" + ("1" if mode == "std" else "0"),
               *inc, str(case), "-o", str(out)]
    # 2.0.0 v30（u16 py3.5.2 一手 TypeError）：capture_output/text/errors 三个
    # 关键字均为 3.6+/3.7+ 新增，本 runner 自家底线=py3.5（v27 清了 f-string，
    # 本轮 clang 面过关后才走到这行才显形）。改 3.5 原生形态+手动解码。
    p = subprocess.run(cmd, stdout=subprocess.PIPE, stderr=subprocess.PIPE)
    return p.returncode, p.stderr.decode("utf-8", "replace")


def run_one(exe, timeout=30):
    try:
        p = subprocess.run([str(exe)], stdout=subprocess.PIPE,
                           stderr=subprocess.PIPE, timeout=timeout)
        return (p.returncode, p.stdout.decode("utf-8", "replace"),
                p.stderr.decode("utf-8", "replace"))
    except subprocess.TimeoutExpired:
        return -1, "", "timeout"


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--repo", required=True)
    ap.add_argument("--compiler", required=True)
    ap.add_argument("--modules", default="")
    ap.add_argument("--work-dir", required=True)
    ap.add_argument("--report", required=True)
    a = ap.parse_args()
    repo = Path(a.repo).resolve()
    cases_root = repo / "tests/conformance/cases"
    mods = [m for m in a.modules.split(",") if m] or sorted(p.name for p in cases_root.iterdir() if p.is_dir())
    work = Path(a.work_dir)
    work.mkdir(parents=True, exist_ok=True)
    rows = []
    failures = 0
    for mod in mods:
        for case in sorted((cases_root / mod).glob("*.cpp")):
            meta = parse_meta(case)
            base = work / mod / case.stem
            base.mkdir(parents=True, exist_ok=True)
            suffix = ".exe" if os.name == "nt" else ""
            std_exe, cx_exe = base / ("std" + suffix), base / ("cxx14" + suffix)
            target = meta["target"].lower()
            expect = meta["expect"].lower()
            mode = meta["mode"].lower()
            ok = True
            detail = ""
            if target == "cxx14":
                cx_rc, cx_err = compile_one(case, a.compiler, "cxx14", "c++98", cx_exe, repo)
                if expect == "accept":
                    if cx_rc != 0:
                        ok = False
                        detail = "cxx14 compile failed: %r" % (cx_err[:500],)
                    elif mode in ("run", "runtime"):
                        cr, co, ce = run_one(cx_exe)
                        exp = meta.get("output", "")
                        if cr != 0 or (exp and co.strip() != exp.strip()):
                            ok = False
                            detail = "cxx14 run rc=%d out=%r expected=%r" % (cr, co, exp)
                        else:
                            detail = "cxx14-only rc=%d out=%r" % (cr, co.strip())
                    else:
                        detail = "cxx14-only compile"
                else:
                    if cx_rc == 0:
                        ok = False
                        detail = "expected reject but cxx14 compiled"
                    else:
                        detail = "cxx14-only reject category=%s" % classify(cx_err)
            else:
                std_rc, std_err = compile_one(case, a.compiler, "std", "c++14", std_exe, repo)
                cx_rc, cx_err = compile_one(case, a.compiler, "cxx14", "c++98", cx_exe, repo)
                if expect == "reject":
                    if std_rc == 0 or cx_rc == 0:
                        ok = False
                        detail = "expected reject, std_rc=%d cxx14_rc=%d" % (std_rc, cx_rc)
                    else:
                        sc, cc = classify(std_err), classify(cx_err)
                        detail = "reject categories std=%s cxx14=%s" % (sc, cc)
                elif expect == "accept":
                    if std_rc != 0 or cx_rc != 0:
                        ok = False
                        detail = ("expected accept, std_rc=%d cxx14_rc=%d; "
                                   "std_err=%r; cxx14_err=%r"
                                   % (std_rc, cx_rc, std_err[:300],
                                      cx_err[:300]))
                    elif mode in ("run", "runtime"):
                        sr, so, se = run_one(std_exe)
                        cr, co, ce = run_one(cx_exe)
                        if sr != cr or so != co:
                            ok = False
                            detail = ("runtime mismatch rc std=%d cxx14=%d out_std=%r"
                                      " out_cxx14=%r" % (sr, cr, so, co))
                        else:
                            detail = "runtime rc=%d out=%r" % (sr, so.strip())
                    else:
                        detail = "compile"
                else:
                    ok = False
                    detail = "bad expect=%s" % expect
            rows.append({"module": mod, "case": case.stem, "mode": mode, "expect": expect,
                         "target": target, "ok": ok, "detail": detail})
            if not ok:
                failures += 1
    report = Path(a.report)
    report.parent.mkdir(parents=True, exist_ok=True)
    lines = ["| module | case | target | mode | expect | result | detail |", "|---|---|---|---|---|---|---|"]
    for r in rows:
        detail = r["detail"].replace("|", "\\|")
        lines.append("| %s | %s | %s | %s | %s | %s | %s |" % (
            r["module"], r["case"], r["target"], r["mode"], r["expect"],
            "PASS" if r["ok"] else "FAIL", detail))
    report.write_text("\n".join(lines) + "\n", encoding="utf-8")
    print("conformance cases=%d failures=%d" % (len(rows), failures))
    for r in rows:
        if not r["ok"]:
            print("FAIL %s/%s: %s" % (r["module"], r["case"], r["detail"]))
    return 1 if failures else 0


if __name__ == "__main__":
    sys.exit(main())
