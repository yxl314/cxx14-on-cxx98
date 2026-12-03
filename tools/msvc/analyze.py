#!/usr/bin/env python3
"""Normalize and aggregate the MSVC compile/run matrix results.

Input (produced on the Windows host by run_one.bat, fetched by run_matrix.sh):

    <out>/<arch>/build_results.txt   arch|test|compile_rc|link_rc|status|layer|log
    <out>/<arch>/run_results.txt     arch|test|rc|status|layer|log
    <out>/<arch>/summary.txt         counters written by run_one.bat
    <out>/<arch>/logs/*.log          raw compiler/linker/program logs

Test layers (zero tolerance: nothing is skipped; the layer records HOW a test TU
was compiled and keeps the evidence classes apart):

    native           compiled WITHOUT the test-only POSIX shim; the library under
                     test runs its own Win32 backend. This is the only layer that
                     can count toward the MSVC public-module matrix numbers.
    win32-emulation  test source includes <pthread.h>/<sys/time.h>/<unistd.h>, so
                     MSVC compiles it against src/tests/msvc/ (a deliberately
                     minimal Win32 emulation, NOT a POSIX equivalent). A PASS here
                     is NOT POSIX/public-matrix evidence and is reported in its own
                     counters/file; it is never folded into public_matrix_pass.

Output:

    <out>/build_results.txt          merged rows (all arches, layer column kept)
    <out>/run_results.txt            merged rows (all arches, layer column kept)
    <out>/summary                    per-arch counters (combined + per layer),
                                     top error codes, consistency checks
    <out>/top_errors.txt             top error codes / files / (file, code)
    <out>/win32_emulation.txt        every win32-emulation row with build+run
                                     status (explicit "not public-matrix evidence")
    <out>/failed_logs/<arch>/        UTF-8 decoded copies of failing logs

Log decoding: run_one.bat runs `chcp 65001` and passes `/utf-8`, so on this
toolchain diagnostics are normally already UTF-8. A GB18030 fallback decoder is
kept for hosts/compilers that still emit the local ANSI codepage.

Exit codes:
    0 = processed successfully (test failures are data, not an error)
    1 = a requested architecture has no/invalid result files, a harness
        consistency problem, or --expected-emulation does not match
    3 = --strict and at least one test did not compile, link or pass
"""
from __future__ import annotations

import argparse
import collections
import datetime
import re
import sys
from pathlib import Path

BUILD_COLUMNS = ["arch", "test", "compile_rc", "link_rc", "status", "layer", "log"]
RUN_COLUMNS = ["arch", "test", "rc", "status", "layer", "log"]

NATIVE = "native"
EMULATION = "win32-emulation"
KNOWN_LAYERS = (NATIVE, EMULATION)

POS_ERROR_RE = re.compile(
    r"^(?P<file>.+?)\((?P<line>\d+)(?:,\d+)?\)\s*:\s*"
    r"(?P<kind>fatal error|error|warning)\s+(?P<code>[A-Z]+\d+)\s*:\s*(?P<msg>.*)$"
)
TOOL_ERROR_RE = re.compile(
    r"^(?P<file>cl|link)(?:\.exe)?\s*:\s*(?P<kind>fatal error|error)\s+"
    r"(?P<code>[A-Z]+\d+)\s*:\s*(?P<msg>.*)$",
    re.IGNORECASE,
)


def warn(msg: str) -> None:
    print(f"[analyze] WARN: {msg}", file=sys.stderr)


def decode_log(path: Path) -> str:
    """Decode a raw MSVC log: UTF-8 first, GB18030 fallback."""
    data = path.read_bytes()
    for enc in ("utf-8-sig", "utf-8", "gb18030"):
        try:
            return data.decode(enc)
        except UnicodeDecodeError:
            continue
    return data.decode("utf-8", "replace")


def read_rows(path: Path, columns: list[str]) -> list[dict]:
    rows: list[dict] = []
    if not path.exists():
        return rows
    for lineno, raw in enumerate(path.read_text(encoding="utf-8", errors="replace").splitlines(), 1):
        if not raw.strip() or raw.startswith("arch|"):
            continue
        parts = raw.split("|")
        if len(parts) != len(columns):
            warn(f"{path.name}:{lineno}: expected {len(columns)} fields, got {len(parts)}; skipped")
            continue
        rows.append(dict(zip(columns, parts)))
    return rows


def parse_errors(text: str) -> list[dict]:
    out: list[dict] = []
    for raw in text.splitlines():
        line = raw.rstrip("\r")
        m = POS_ERROR_RE.match(line) or TOOL_ERROR_RE.match(line)
        if not m:
            continue
        d = m.groupdict()
        d["file"] = d["file"].strip()
        d["file_base"] = re.split(r"[\\/]", d["file"])[-1]
        d["code"] = d["code"].upper()
        d["kind"] = d["kind"].lower()
        out.append(d)
    return out


def short(msg: str, limit: int = 160) -> str:
    msg = re.sub(r"\s+", " ", msg or "").strip()
    return msg if len(msg) <= limit else msg[: limit - 1] + "…"


def count(rows, pred) -> int:
    return sum(1 for r in rows if pred(r))


def layer_counts(tests: list[dict], runs: list[dict]) -> dict:
    """Counters for one layer only (tests = build rows of that layer)."""
    return {
        "tests": len(tests),
        "compile_pass": count(tests, lambda r: r["compile_rc"] == "0"),
        "compile_fail": count(tests, lambda r: r["compile_rc"] != "0"),
        "link_ok": count(tests, lambda r: r["status"] == "BUILD_OK"),
        "link_fail": count(tests, lambda r: r["status"] == "LINK_FAIL"),
        "link_skip": count(tests, lambda r: r["status"] == "LINK_SKIP"),
        "run_pass": count(runs, lambda r: r["status"] == "PASS"),
        "run_fail": count(runs, lambda r: r["status"] in ("FAIL", "NO_RC")),
        "run_timeout": count(runs, lambda r: r["status"] == "TIMEOUT"),
        "run_rows": len(runs),
    }


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--out", required=True, help="local matrix result directory")
    ap.add_argument("--arches", default="x64 x86", help="space/comma separated arch list")
    ap.add_argument("--expected", type=int, default=0, help="expected test count per arch")
    ap.add_argument(
        "--expected-emulation",
        type=int,
        default=-1,
        help="expected win32-emulation test count per arch from run_matrix.sh "
        "(negative = do not check)",
    )
    ap.add_argument("--canonical", type=int, default=0, help="canonical full-matrix test count (0 = omit)")
    ap.add_argument("--top", type=int, default=10, help="top-N entries in reports")
    ap.add_argument("--strict", action="store_true", help="exit 3 if anything failed")
    ap.add_argument("--commit", default="unknown", help="git commit label")
    ap.add_argument("--branch", default="unknown", help="git branch label")
    ap.add_argument("--dirty", default="unknown", help="clean/dirty label")
    ap.add_argument("--label", default="", help="free-form label")
    args = ap.parse_args()

    out = Path(args.out)
    arches = [a for a in re.split(r"[,\s]+", args.arches) if a]
    if not arches:
        print("[analyze] ERROR: empty arch list", file=sys.stderr)
        return 1
    if args.expected <= 0:
        print("[analyze] ERROR: --expected must be > 0", file=sys.stderr)
        return 1

    merged_build: list[dict] = []
    merged_run: list[dict] = []
    stats: dict[str, dict] = {}
    consistency: list[str] = []
    missing: list[str] = []

    for arch in arches:
        adir = out / arch
        build_path = adir / "build_results.txt"
        run_path = adir / "run_results.txt"
        if not build_path.exists() or not run_path.exists():
            missing.append(arch)
            continue
        build = read_rows(build_path, BUILD_COLUMNS)
        run = read_rows(run_path, RUN_COLUMNS)
        merged_build.extend(build)
        merged_run.extend(run)

        tests = [r for r in build if not r["test"].startswith("__")]
        libs = [r for r in build if r["test"] == "__libs__"]
        libs_row = libs[0] if libs else {}
        gtest = [r for r in build if r["test"] == "__gtest__"]
        gtest_row = gtest[0] if gtest else {}

        # ---- layer classification checks (never silently mix the evidence) --
        unknown_layers = sorted({r["layer"] for r in tests + run if r["layer"] not in KNOWN_LAYERS})
        for layer in unknown_layers:
            consistency.append(
                f"{arch}: unknown layer value {layer!r} in result rows "
                f"(expected one of {KNOWN_LAYERS})"
            )
        test_layer = {(r["arch"], r["test"]): r["layer"] for r in tests}
        for r in run:
            want = test_layer.get((r["arch"], r["test"]))
            if want is None:
                consistency.append(f"{arch}: run row for unknown test {r['test']}")
            elif r["layer"] != want:
                consistency.append(
                    f"{arch}: {r['test']} run layer {r['layer']!r} != build layer {want!r}"
                )

        native_tests = [r for r in tests if r["layer"] == NATIVE]
        emu_tests = [r for r in tests if r["layer"] == EMULATION]
        native_runs = [r for r in run if r["layer"] == NATIVE]
        emu_runs = [r for r in run if r["layer"] == EMULATION]

        s = layer_counts(tests, run)
        s["native"] = layer_counts(native_tests, native_runs)
        s["win32-emulation"] = layer_counts(emu_tests, emu_runs)
        # public_matrix_pass: only the native layer counts as MSVC public-module
        # matrix evidence. win32-emulation PASS is deliberately excluded.
        s["public_matrix_pass"] = s["native"]["run_pass"]
        s["libs_rc"] = libs_row.get("compile_rc", "?")
        s["libs_status"] = libs_row.get("status", "?")
        s["gtest_rc"] = gtest_row.get("compile_rc", "?")
        s["gtest_status"] = gtest_row.get("status", "?")
        stats[arch] = s

        # ---- harness self-consistency checks (never silently accept a lie) --
        if s["tests"] != args.expected:
            consistency.append(
                f"{arch}: expected {args.expected} test rows, found {s['tests']}"
            )
        unknown_count = len([r for r in tests if r["layer"] not in KNOWN_LAYERS])
        if s["native"]["tests"] + s["win32-emulation"]["tests"] + unknown_count != s["tests"]:
            consistency.append(f"{arch}: native+win32-emulation != tests")
        if args.expected_emulation >= 0 and s["win32-emulation"]["tests"] != args.expected_emulation:
            consistency.append(
                f"{arch}: expected {args.expected_emulation} win32-emulation tests, "
                f"found {s['win32-emulation']['tests']}"
            )
        for name, part in (("native", s["native"]), ("win32-emulation", s["win32-emulation"]), ("all", s)):
            if part["compile_pass"] + part["compile_fail"] != part["tests"]:
                consistency.append(f"{arch}: {name}: compile_pass+compile_fail != tests")
            if part["link_ok"] + part["link_fail"] + part["link_skip"] != part["compile_pass"]:
                consistency.append(f"{arch}: {name}: link_ok+link_fail+link_skip != compile_pass")
            if part["run_rows"] != part["link_ok"]:
                consistency.append(
                    f"{arch}: {name}: run rows {part['run_rows']} != link_ok {part['link_ok']}"
                )

        summary_txt = adir / "summary.txt"
        if summary_txt.exists():
            kv = {}
            for line in summary_txt.read_text(encoding="utf-8", errors="replace").splitlines():
                if "=" in line:
                    k, v = line.split("=", 1)
                    kv[k.strip()] = v.strip()
            checks = {
                "tests_total": s["tests"],
                "compile_pass": s["compile_pass"],
                "compile_fail": s["compile_fail"],
                "link_ok": s["link_ok"],
                "link_fail": s["link_fail"],
                "link_skip": s["link_skip"],
                "run_pass": s["run_pass"],
                "run_fail": s["run_fail"],
                "run_timeout": s["run_timeout"],
            }
            for layer_key, layer_part in (
                ("native", s["native"]),
                ("win32_emulation", s["win32-emulation"]),
            ):
                checks[f"tests_{layer_key}"] = layer_part["tests"]
                for key in (
                    "compile_pass",
                    "compile_fail",
                    "link_ok",
                    "link_fail",
                    "link_skip",
                    "run_pass",
                    "run_fail",
                    "run_timeout",
                ):
                    checks[f"{layer_key}_{key}"] = layer_part[key]
            checks["public_matrix_pass"] = s["public_matrix_pass"]
            for key, want in checks.items():
                if key in kv and kv[key] != str(want):
                    consistency.append(
                        f"{arch}: summary.txt {key}={kv[key]} but parsed rows say {want}"
                    )
            for required in ("tests_native", "tests_win32_emulation", "public_matrix_pass"):
                if required not in kv:
                    consistency.append(
                        f"{arch}: summary.txt missing layer key {required} "
                        f"(runner/analyzer version mismatch?)"
                    )
            if kv.get("result") != "complete":
                consistency.append(f"{arch}: summary.txt result={kv.get('result')!r}, not complete")
            s["compiler"] = kv.get("cl", "")
            s["cl_arch"] = kv.get("cl_arch", "")
            if s["cl_arch"] and s["cl_arch"] != arch:
                consistency.append(f"{arch}: compiler target is {s['cl_arch']}")
        else:
            consistency.append(f"{arch}: summary.txt missing")

    if missing:
        print(f"[analyze] ERROR: no result files for arch(es): {' '.join(missing)}", file=sys.stderr)
        return 1
    if not merged_build:
        print("[analyze] ERROR: build_results.txt is empty", file=sys.stderr)
        return 1

    # ---- write merged tables ----------------------------------------------
    def write_table(path: Path, columns: list[str], rows: list[dict]) -> None:
        with path.open("w", encoding="utf-8", newline="\n") as fh:
            fh.write("|".join(columns) + "\n")
            for r in rows:
                fh.write("|".join(r.get(c, "") for c in columns) + "\n")

    write_table(out / "build_results.txt", BUILD_COLUMNS, merged_build)
    write_table(out / "run_results.txt", RUN_COLUMNS, merged_run)

    # ---- win32-emulation 单列证据（不得计为 POSIX/公开矩阵通过）------------
    run_by_key: dict[tuple, dict] = {(r["arch"], r["test"]): r for r in merged_run}
    emu_lines: list[str] = []
    emu_lines.append("# win32-emulation: MSVC tests compiled against the test-only POSIX shim")
    emu_lines.append("# (src/tests/msvc). NOT POSIX/public-matrix evidence. A PASS here is")
    emu_lines.append("# reported separately and never folded into public_matrix_pass.")
    emu_lines.append("# layer=" + EMULATION)
    emu_lines.append("arch|test|build_status|compile_rc|run_status|run_rc")
    for r in sorted(
        (r for r in merged_build if r["layer"] == EMULATION),
        key=lambda r: (r["arch"], r["test"]),
    ):
        rr = run_by_key.get((r["arch"], r["test"]), {})
        emu_lines.append(
            f"{r['arch']}|{r['test']}|{r['status']}|{r['compile_rc']}|"
            f"{rr.get('status', 'NOT_RUN')}|{rr.get('rc', '-')}"
        )
    (out / "win32_emulation.txt").write_text("\n".join(emu_lines) + "\n", encoding="utf-8")

    # ---- decode logs, collect errors, copy failing logs --------------------
    error_lines: list[dict] = []
    warning_count = 0
    fatal_count = 0
    first_blockers: collections.Counter = collections.Counter()
    first_blocker_sample: dict[tuple, str] = {}
    code_counter: collections.Counter = collections.Counter()
    file_counter: collections.Counter = collections.Counter()
    file_code_counter: collections.Counter = collections.Counter()
    file_code_sample: dict[tuple, str] = {}
    failed_logs_dir = out / "failed_logs"

    def log_local_path(arch: str, win_path: str) -> Path:
        name = re.split(r"[\\/]", win_path.strip())[-1]
        return out / arch / "logs" / name

    def read_win_log(arch: str, win_path: str) -> str:
        local = log_local_path(arch, win_path)
        if not local.exists():
            return ""
        return decode_log(local)

    def record_errors(errs: list[dict]) -> None:
        nonlocal warning_count, fatal_count
        for e in errs:
            if e["kind"] == "warning":
                warning_count += 1
                continue
            error_lines.append(e)
            if e["kind"] == "fatal error":
                fatal_count += 1
            code_counter[e["code"]] += 1
            file_counter[e["file_base"]] += 1
            key = (e["file_base"], e["code"])
            file_code_counter[key] += 1
            file_code_sample.setdefault(key, e["msg"])

    def record_test_first_error(arch: str, test: str, status: str, win_path: str) -> None:
        if status not in ("COMPILE_FAIL", "LINK_FAIL"):
            return
        errs = [e for e in parse_errors(read_win_log(arch, win_path)) if e["kind"] != "warning"]
        if not errs:
            first_blockers[("NO_ERROR_LINE", "-")] += 1
            return
        e = errs[0]
        key = (e["code"], e["file_base"])
        first_blockers[key] += 1
        first_blocker_sample.setdefault(key, e["msg"])

    for r in merged_build:
        arch, test = r["arch"], r["test"]
        if test == "__libs__":
            record_errors(parse_errors(read_win_log(arch, r["log"])))
            if r["status"] != "LIBS_OK":
                record_test_first_error(arch, test, r["status"], r["log"])
                src = log_local_path(arch, r["log"])
                if src.exists():
                    dst = failed_logs_dir / arch / src.name
                    dst.parent.mkdir(parents=True, exist_ok=True)
                    dst.write_text(decode_log(src), encoding="utf-8")
            continue
        record_errors(parse_errors(read_win_log(arch, r["log"])))
        record_test_first_error(arch, test, r["status"], r["log"])
        if r["status"] != "BUILD_OK":
            src = log_local_path(arch, r["log"])
            if src.exists():
                dst = failed_logs_dir / arch / src.name
                dst.parent.mkdir(parents=True, exist_ok=True)
                dst.write_text(decode_log(src), encoding="utf-8")

    for r in merged_run:
        if r["status"] == "PASS":
            continue
        arch = r["arch"]
        src = log_local_path(arch, r["log"])
        if src.exists():
            dst = failed_logs_dir / arch / src.name
            dst.parent.mkdir(parents=True, exist_ok=True)
            dst.write_text(decode_log(src), encoding="utf-8")

    # ---- top_errors.txt ---------------------------------------------------
    top = max(1, args.top)
    lines: list[str] = []
    lines.append("# MSVC matrix error analysis")
    lines.append(f"# generated_utc={datetime.datetime.now(datetime.timezone.utc).strftime('%Y-%m-%dT%H:%M:%SZ')}")
    lines.append(f"# commit={args.commit} branch={args.branch} tree={args.dirty}")
    if args.label:
        lines.append(f"# label={args.label}")
    lines.append(f"# arches={' '.join(arches)}")
    lines.append(
        f"# error_lines={len(error_lines)} fatal={fatal_count} warnings={warning_count}"
    )
    lines.append("")
    lines.append(f"## [A] first blocking error per failing test (top {top})")
    lines.append("rank|tests|codes|file|sample message")
    total_blocked = sum(first_blockers.values())
    for rank, (key, n) in enumerate(first_blockers.most_common(top), 1):
        code, fname = key
        lines.append(f"{rank}|{n}|{code}|{fname}|{short(first_blocker_sample.get(key, ''))}")
    lines.append(f"# total_failing_tests={total_blocked}")
    lines.append("")
    lines.append(f"## [B] top error codes (all compile+link error lines, top {top})")
    lines.append("rank|count|code")
    for rank, (code, n) in enumerate(code_counter.most_common(top), 1):
        lines.append(f"{rank}|{n}|{code}")
    lines.append("")
    lines.append(f"## [C] top source files (error lines, top {top})")
    lines.append("rank|count|file")
    for rank, (fname, n) in enumerate(file_counter.most_common(top), 1):
        lines.append(f"{rank}|{n}|{fname}")
    lines.append("")
    lines.append(f"## [D] top (file, code) pairs with sample message (top {top})")
    lines.append("rank|count|file|code|sample message")
    for rank, (key, n) in enumerate(file_code_counter.most_common(top), 1):
        fname, code = key
        lines.append(f"{rank}|{n}|{fname}|{code}|{short(file_code_sample.get(key, ''))}")
    (out / "top_errors.txt").write_text("\n".join(lines) + "\n", encoding="utf-8")

    # ---- summary ----------------------------------------------------------
    def fmt_arch(arch: str) -> list[str]:
        s = stats[arch]
        out_lines = [
            (
                f"{arch}: tests={s['tests']} compile_pass={s['compile_pass']} "
                f"compile_fail={s['compile_fail']} link_ok={s['link_ok']} "
                f"link_fail={s['link_fail']} link_skip={s['link_skip']} "
                f"run_pass={s['run_pass']} run_fail={s['run_fail']} "
                f"run_timeout={s['run_timeout']} "
                f"libs_compile_rc={s['libs_rc']} libs_status={s['libs_status']} "
                f"gtest_compile_rc={s['gtest_rc']} gtest_status={s['gtest_status']}"
            )
        ]
        for layer in KNOWN_LAYERS:
            p = s[layer]
            out_lines.append(
                f"{arch}: {layer} tests={p['tests']} compile_pass={p['compile_pass']} "
                f"compile_fail={p['compile_fail']} link_ok={p['link_ok']} "
                f"link_fail={p['link_fail']} link_skip={p['link_skip']} "
                f"run_pass={p['run_pass']} run_fail={p['run_fail']} "
                f"run_timeout={p['run_timeout']}"
            )
        out_lines.append(
            f"{arch}: public_matrix_pass={s['public_matrix_pass']} "
            f"scope=native-only (win32-emulation excluded, not POSIX/public evidence)"
        )
        return out_lines

    overall = {
        "tests": sum(s["tests"] for s in stats.values()),
        "compile_pass": sum(s["compile_pass"] for s in stats.values()),
        "compile_fail": sum(s["compile_fail"] for s in stats.values()),
        "link_ok": sum(s["link_ok"] for s in stats.values()),
        "link_fail": sum(s["link_fail"] for s in stats.values()),
        "link_skip": sum(s["link_skip"] for s in stats.values()),
        "run_pass": sum(s["run_pass"] for s in stats.values()),
        "run_fail": sum(s["run_fail"] for s in stats.values()),
        "run_timeout": sum(s["run_timeout"] for s in stats.values()),
    }
    overall_layer = {
        layer: {key: sum(s[layer][key] for s in stats.values()) for key in stats[arches[0]][layer]}
        for layer in KNOWN_LAYERS
    }

    summary: list[str] = []
    summary.append("# MSVC matrix summary")
    if args.label:
        summary.append(f"label={args.label}")
    summary.append(f"generated_utc={datetime.datetime.now(datetime.timezone.utc).strftime('%Y-%m-%dT%H:%M:%SZ')}")
    summary.append(f"commit={args.commit}")
    summary.append(f"branch={args.branch}")
    summary.append(f"tree={args.dirty}")
    summary.append(f"arches={' '.join(arches)}")
    summary.append(f"expected_tests_per_arch={args.expected}")
    if args.expected_emulation >= 0:
        summary.append(f"expected_win32_emulation_per_arch={args.expected_emulation}")
    if args.canonical > 0:
        summary.append(f"canonical_tests={args.canonical}")
    for arch in arches:
        for line in fmt_arch(arch):
            summary.append(line)
        if stats[arch].get("compiler"):
            summary.append(f"{arch}: compiler={stats[arch]['compiler']}")
    summary.append(
        "overall: "
        f"tests={overall['tests']} compile_pass={overall['compile_pass']} "
        f"compile_fail={overall['compile_fail']} link_ok={overall['link_ok']} "
        f"link_fail={overall['link_fail']} link_skip={overall['link_skip']} "
        f"run_pass={overall['run_pass']} run_fail={overall['run_fail']} "
        f"run_timeout={overall['run_timeout']}"
    )
    for layer in KNOWN_LAYERS:
        p = overall_layer[layer]
        summary.append(
            f"overall: {layer} tests={p['tests']} compile_pass={p['compile_pass']} "
            f"compile_fail={p['compile_fail']} link_ok={p['link_ok']} "
            f"link_fail={p['link_fail']} link_skip={p['link_skip']} "
            f"run_pass={p['run_pass']} run_fail={p['run_fail']} "
            f"run_timeout={p['run_timeout']}"
        )
    public_matrix_pass = sum(s["public_matrix_pass"] for s in stats.values())
    summary.append(
        f"public_matrix_pass={public_matrix_pass} "
        f"(native layer only; win32-emulation excluded and never counted as POSIX/public pass)"
    )
    summary.append(
        "evidence_scope=win32-emulation 是 src/tests/msvc 测试专用 POSIX 兼容层上的行为，"
        "非 POSIX 等价实现；不得作为 POSIX/公开矩阵通过证据"
    )
    summary.append(f"error_lines={len(error_lines)} fatal_errors={fatal_count} warnings={warning_count}")
    summary.append("top_error_codes:")
    for rank, (code, n) in enumerate(code_counter.most_common(top), 1):
        summary.append(f"  {rank}. {code} x{n}")
    summary.append("consistency=" + ("ok" if not consistency else "PROBLEMS"))
    for problem in consistency:
        summary.append(f"  consistency_problem={problem}")
    summary.append(
        "result_files=build_results.txt run_results.txt summary top_errors.txt "
        "win32_emulation.txt failed_logs/"
    )
    summary.append(
        "note=compile/link failures are recorded as results and never as passes; "
        "run PASS means the test exe returned exit code 0 only"
    )
    (out / "summary").write_text("\n".join(summary) + "\n", encoding="utf-8")

    # ---- console report ---------------------------------------------------
    print()
    print("\n".join(summary))
    print()
    print("[analyze] per-arch:", ", ".join(f"{a}({stats[a]['tests']} tests)" for a in arches))
    for arch in arches:
        s = stats[arch]
        print(
            f"[analyze] {arch}: native={s[NATIVE]['tests']} "
            f"win32-emulation={s[EMULATION]['tests']} "
            f"public_matrix_pass={s['public_matrix_pass']} "
            f"(win32-emulation not counted)"
        )
    print(f"[analyze] emulation rows: {out / 'win32_emulation.txt'}")
    print(f"[analyze] top redirects: {out / 'top_errors.txt'}")
    print(f"[analyze] failed logs : {failed_logs_dir}/<arch>/")

    problems = bool(consistency)
    strict_fail = problems or any(
        s["compile_fail"] or s["link_fail"] or s["link_skip"]
        or s["run_fail"] or s["run_timeout"] or s["run_rows"] != s["link_ok"]
        for s in stats.values()
    )
    if problems:
        print("[analyze] WARN: harness consistency problems detected (see summary)", file=sys.stderr)
        return 1
    if args.strict and strict_fail:
        print("[analyze] STRICT: gate failure (failures are real; win32-emulation rows are not public evidence)", file=sys.stderr)
        return 3
    return 0


if __name__ == "__main__":
    sys.exit(main())
