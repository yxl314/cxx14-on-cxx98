#!/usr/bin/env python3
# cxx14-on-cxx98 1.1.12 conformance runner
# 同一 case 源文件分别用 C++14 std oracle 与 C++98 + cxx14 目标编译/运行，
# 比较 ACCEPT/REJECT、运行输出；对 reject case 记录诊断类别。
# 目标只支持 cxx14 的 case 用 `target=cxx14` 标记（std 无对应 API），输出与 `output=` 比较。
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
        # MSVC 无 C++98 模式：两侧都用 /std:c++14；cxx14 侧仍以 CONFORMANCE_STD=0 选择头/命名空间。
        cmd = [compiler, "/nologo", "/utf-8", "/std:c++14", "/O2", "/W4", "/WX", "/EHsc",
               "/DCONFORMANCE_STD=" + ("1" if mode == "std" else "0"),
               *inc, str(case), "/Fe:" + str(out)]
    else:
        cmd = [compiler, "-std=" + std, "-O2", "-Wall", "-Wextra", "-Werror",
               "-pedantic-errors", "-DCONFORMANCE_STD=" + ("1" if mode == "std" else "0"),
               *inc, str(case), "-o", str(out)]
    p = subprocess.run(cmd, capture_output=True, text=True, errors="replace")
    return p.returncode, p.stderr


def run_one(exe, timeout=30):
    try:
        p = subprocess.run([str(exe)], capture_output=True, text=True, timeout=timeout, errors="replace")
        return p.returncode, p.stdout, p.stderr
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
                        detail = f"cxx14 compile failed: {cx_err[:500]!r}"
                    elif mode in ("run", "runtime"):
                        cr, co, ce = run_one(cx_exe)
                        exp = meta.get("output", "")
                        if cr != 0 or (exp and co.strip() != exp.strip()):
                            ok = False
                            detail = f"cxx14 run rc={cr} out={co!r} expected={exp!r}"
                        else:
                            detail = f"cxx14-only rc={cr} out={co.strip()!r}"
                    else:
                        detail = "cxx14-only compile"
                else:
                    if cx_rc == 0:
                        ok = False
                        detail = "expected reject but cxx14 compiled"
                    else:
                        detail = f"cxx14-only reject category={classify(cx_err)}"
            else:
                std_rc, std_err = compile_one(case, a.compiler, "std", "c++14", std_exe, repo)
                cx_rc, cx_err = compile_one(case, a.compiler, "cxx14", "c++98", cx_exe, repo)
                if expect == "reject":
                    if std_rc == 0 or cx_rc == 0:
                        ok = False
                        detail = f"expected reject, std_rc={std_rc} cxx14_rc={cx_rc}"
                    else:
                        sc, cc = classify(std_err), classify(cx_err)
                        # 只记录诊断类别，不把“都拒绝但措辞类别不同”判失败：类别用于分析，
                        # MSVC/GCC/Clang 的访问/删除措辞差异不改变标准可观察结论。
                        detail = f"reject categories std={sc} cxx14={cc}"
                elif expect == "accept":
                    if std_rc != 0 or cx_rc != 0:
                        ok = False
                        detail = (f"expected accept, std_rc={std_rc} cxx14_rc={cx_rc}; "
                                  f"std_err={std_err[:300]!r}; cxx14_err={cx_err[:300]!r}")
                    elif mode in ("run", "runtime"):
                        sr, so, se = run_one(std_exe)
                        cr, co, ce = run_one(cx_exe)
                        if sr != cr or so != co:
                            ok = False
                            detail = f"runtime mismatch rc std={sr} cxx14={cr} out_std={so!r} out_cxx14={co!r}"
                        else:
                            detail = f"runtime rc={sr} out={so.strip()!r}"
                    else:
                        detail = "compile"
                else:
                    ok = False
                    detail = f"bad expect={expect}"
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
    print(f"conformance cases={len(rows)} failures={failures}")
    for r in rows:
        if not r["ok"]:
            print(f"FAIL {r['module']}/{r['case']}: {r['detail']}")
    return 1 if failures else 0


if __name__ == "__main__":
    sys.exit(main())
