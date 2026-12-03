#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""全模块公开头独立包含/顺序/严格告警编译审计（task-107）。

用途：对 18 个公开头（17 模块聚合头 + version.hpp）与 cxx14.hpp 伞头分别生成
独立 TU，在 g++/clang++ C++98 严格告警（-Wall -Wextra -pedantic -Werror）下做
-fsyntax-only。另含重复包含、伞头先/后顺序、全头正/逆序、32 位可用性检查。

只读库代码；输出 JSON/日志由调用方写入 docs/evidence/。脚本不修改仓库。
"""
import argparse
import json
import os
import shutil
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
FLAGS = ["-std=c++98", "-Wall", "-Wextra", "-pedantic", "-Werror",
         "-fsyntax-only"]


def run(cmd, cwd):
    t0 = time.time()
    try:
        proc = subprocess.run(cmd, cwd=cwd, stdout=subprocess.PIPE,
                              stderr=subprocess.STDOUT, timeout=180)
        out = proc.stdout.decode("utf-8", "replace")
        return proc.returncode, out, time.time() - t0
    except subprocess.TimeoutExpired:
        return 124, "TIMEOUT after 180s\n", time.time() - t0
    except OSError as exc:
        return 127, "OSError: %s\n" % exc, time.time() - t0


def compile_tu(compiler, include_dir, text, extra=None, tmpdir=None):
    fd, path = tempfile.mkstemp(prefix="cxx14-audit-", suffix=".cpp",
                                dir=tmpdir)
    with os.fdopen(fd, "w", encoding="utf-8") as fh:
        fh.write(text)
    cmd = [compiler] + FLAGS + ["-I", include_dir]
    if extra:
        cmd.extend(extra)
    cmd.append(path)
    rc, out, secs = run(cmd, os.path.dirname(include_dir) or ".")
    try:
        os.remove(path)
    except OSError:
        pass
    return rc == 0, rc, out, secs, cmd


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--repo", default=None)
    ap.add_argument("--json", default=None)
    ap.add_argument("--log", default=None)
    args = ap.parse_args()
    repo = os.path.abspath(args.repo or os.path.join(
        os.path.dirname(os.path.abspath(__file__)), "..", ".."))
    include_dir = os.path.join(repo, "src", "include")
    compilers = ["g++", "clang++"]
    summary = {
        "schema": "cxx14-module-header-compile-audit/1",
        "repo": repo,
        "generated_by": "docs/evidence/module_header_compile_audit.py",
        "generated_at": time.strftime("%Y-%m-%dT%H:%M:%S%z"),
        "flags": FLAGS,
        "public_headers": ["cxx14/" + h for h in PUBLIC_HEADERS],
        "umbrella": "cxx14/" + UMBRELLA,
        "compilers": compilers,
        "modes": {},
        "results": [],
        "failures": [],
        "multilib_32bit": {"available": None, "probe": []},
    }

    # 32 位环境能力探测（只语法检查；不链接）
    probe_src = "int main() { return 0; }\n"
    for cc in compilers:
        ok, rc, out, secs, cmd = compile_tu(cc, include_dir, probe_src,
                                            extra=["-m32"])
        summary["multilib_32bit"]["probe"].append({
            "compiler": cc, "ok": ok, "rc": rc, "command": cmd,
            "output": out, "seconds": round(secs, 2),
        })
    summary["multilib_32bit"]["available"] = all(
        p["ok"] for p in summary["multilib_32bit"]["probe"])
    summary["compiler_versions"] = {}
    for cc in compilers:
        rc, out, secs = run([cc, "--version"], repo)
        summary["compiler_versions"][cc] = out.splitlines()[0] if out else ""

    def add_result(compiler, header, mode, arch, text, extra=None):
        ok, rc, out, secs, cmd = compile_tu(compiler, include_dir, text,
                                            extra=extra)
        rec = {
            "compiler": compiler,
            "arch": arch,
            "header": header,
            "mode": mode,
            "ok": ok,
            "rc": rc,
            "seconds": round(secs, 2),
            "command": cmd,
            "diagnostics": out[-8000:] if out else "",
        }
        summary["results"].append(rec)
        summary["modes"].setdefault(mode, {"total": 0, "fail": 0})
        summary["modes"][mode]["total"] += 1
        if not ok:
            summary["modes"][mode]["fail"] += 1
            summary["failures"].append(rec)
        return rec

    for cc in compilers:
        for h in PUBLIC_HEADERS:
            inc = "#include <cxx14/%s>\n" % h
            add_result(cc, "cxx14/" + h, "standalone", "64",
                       inc + "int main() { return 0; }\n")
            add_result(cc, "cxx14/" + h, "double_include", "64",
                       inc + inc + "int main() { return 0; }\n")
            add_result(cc, "cxx14/" + h, "umbrella_first", "64",
                       "#include <cxx14/cxx14.hpp>\n" + inc +
                       "int main() { return 0; }\n")
            add_result(cc, "cxx14/" + h, "umbrella_last", "64",
                       inc + "#include <cxx14/cxx14.hpp>\n"
                       "int main() { return 0; }\n")
            add_result(cc, "cxx14/" + h, "standalone_32", "32",
                       inc + "int main() { return 0; }\n",
                       extra=["-m32"])
        add_result(cc, "cxx14/" + UMBRELLA, "standalone", "64",
                   "#include <cxx14/cxx14.hpp>\nint main() { return 0; }\n")
        add_result(cc, "cxx14/" + UMBRELLA, "double_include", "64",
                   "#include <cxx14/cxx14.hpp>\n"
                   "#include <cxx14/cxx14.hpp>\nint main() { return 0; }\n")
        add_result(cc, "cxx14/" + UMBRELLA, "standalone_32", "32",
                   "#include <cxx14/cxx14.hpp>\nint main() { return 0; }\n",
                   extra=["-m32"])
        all_forward = "".join("#include <cxx14/%s>\n" % h
                              for h in PUBLIC_HEADERS)
        all_reverse = "".join("#include <cxx14/%s>\n" % h
                              for h in reversed(PUBLIC_HEADERS))
        add_result(cc, "all-public-headers", "all_forward", "64",
                   all_forward + "int main() { return 0; }\n")
        add_result(cc, "all-public-headers", "all_reverse", "64",
                   all_reverse + "int main() { return 0; }\n")

    summary["totals"] = {
        "compiles": len(summary["results"]),
        "passed": sum(1 for r in summary["results"] if r["ok"]),
        "failed": len(summary["failures"]),
        "by_arch": {
            arch: {
                "compiles": sum(1 for r in summary["results"]
                                if r["arch"] == arch),
                "failed": sum(1 for r in summary["results"]
                              if r["arch"] == arch and not r["ok"]),
            } for arch in ("64", "32")
        },
        "by_compiler": {
            cc: {
                "compiles": sum(1 for r in summary["results"]
                                if r["compiler"] == cc),
                "failed": sum(1 for r in summary["results"]
                              if r["compiler"] == cc and not r["ok"]),
            } for cc in compilers
        },
    }

    if args.json:
        d = os.path.dirname(args.json)
        if d:
            os.makedirs(d, exist_ok=True)
        with open(args.json, "w", encoding="utf-8") as fh:
            json.dump(summary, fh, ensure_ascii=False, indent=1)

    lines = []
    lines.append("== 全模块公开头独立编译审计（task-107）")
    lines.append("repo=%s" % repo)
    lines.append("flags=%s" % " ".join(FLAGS))
    lines.append("public_headers=%d + umbrella=1 (total %d headers)" % (
        len(PUBLIC_HEADERS), len(PUBLIC_HEADERS) + 1))
    lines.append("compilers=%s" % ", ".join(compilers))
    for cc in compilers:
        lines.append("  %-8s %s" % (cc, summary["compiler_versions"].get(cc, "")))
    lines.append("generated_at=%s" % summary["generated_at"])
    lines.append("multilib_32bit.available=%s" % summary["multilib_32bit"]["available"])
    for p in summary["multilib_32bit"]["probe"]:
        lines.append("  32bit probe %-8s ok=%s rc=%d" % (
            p["compiler"], p["ok"], p["rc"]))
    lines.append("")
    lines.append("totals=%s" % json.dumps(summary["totals"],
                                          ensure_ascii=False, sort_keys=True))
    for mode, st in sorted(summary["modes"].items()):
        lines.append("mode %-16s total=%3d fail=%3d" % (
            mode, st["total"], st["fail"]))
    if summary["failures"]:
        lines.append("")
        lines.append("FAILURES:")
        for r in summary["failures"]:
            lines.append("- %s %s %s %s:%s rc=%d" % (
                r["compiler"], r["arch"], r["mode"], r["header"],
                r["mode"], r["rc"]))
            for dl in r["diagnostics"].splitlines()[:12]:
                lines.append("    " + dl)
    else:
        lines.append("all compiles passed")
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
