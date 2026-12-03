#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""Evidence: P102 owner public-contract ABI/layout + multi-standard compile/run.

This script is read-only with respect to library/test sources.  It writes only
the JSON/log evidence paths it is given.  There is no allowlist/baseline/
skip/waiver switch: every expected build/run must succeed and every layout
value must match the pre-P102 tree byte-for-byte.

What it verifies:
  1. contract_use.cpp compiles+links+runs with g++ and clang++ under
     C++98/11/14/17; the runtime checks the container/atomic/functional
     contracts plus public smart-pointer/container types.
  2. layout_probe.cpp prints sizeof/alignof for the task's key types.  The same
     source is compiled against the pre-P102 headers (default eeacab3^) and the
     current tree; all current values must equal the pre-P102 known values.
  3. The fixture TU is also compiled under all four language modes to catch
     standard-dependent header/layout changes.

Usage (from the repository root):
  python3 docs/evidence/public_contract_abi_layout.py --repo . \
      --json docs/evidence/public_contract_abi_layout.json \
      --log docs/evidence/public_contract_abi_layout.log

All temporary build output stays inside the repository worktree; TMPDIR/TMP/
TEMP are redirected there so compiler temporary files stay inside the worktree.
"""

import argparse
import json
import os
import shutil
import subprocess
import sys
import tempfile

STANDARDS = ("c++98", "c++11", "c++14", "c++17")
COMPILERS = ("g++", "clang++")
DEFAULT_BASELINE_REF = "eeacab3^"   # parent of P102 (架构：收口 cross-module 公开面 detail 引用)
SCHEMA = "cxx14-public-contract-abi-layout/1"


def _tail(text, limit=4000):
    text = text or ""
    if len(text) <= limit:
        return text
    return "...<truncated>...\n" + text[-limit:]


def _run(cmd, cwd, env, timeout=300):
    return subprocess.run(cmd, cwd=cwd, env=env, stdout=subprocess.PIPE,
                          stderr=subprocess.PIPE, timeout=timeout)


def _compiler_version(compiler):
    try:
        proc = _run([compiler, "--version"], cwd=None, env=os.environ.copy(),
                    timeout=30)
        first = proc.stdout.decode("utf-8", "replace").splitlines()
        return first[0] if first else compiler
    except (OSError, subprocess.SubprocessError):
        return compiler


def _extract_headers(repo, ref, dest):
    """git archive <ref> src/include | tar -x -C dest; worktree-local only."""
    os.makedirs(dest, exist_ok=True)
    archive = subprocess.run(
        ["git", "-C", repo, "archive", ref, "src/include"],
        stdout=subprocess.PIPE, stderr=subprocess.PIPE)
    if archive.returncode != 0:
        return False, archive.stderr.decode("utf-8", "replace")
    tar = subprocess.run(
        ["tar", "-x", "-C", dest], input=archive.stdout,
        stdout=subprocess.PIPE, stderr=subprocess.PIPE)
    if tar.returncode != 0:
        return False, tar.stderr.decode("utf-8", "replace")
    if not os.path.isfile(os.path.join(dest, "src", "include", "cxx14",
                                       "cxx14.hpp")):
        return False, "archive extracted but cxx14.hpp is missing"
    return True, ""


def _compile_link(env, compiler, std, include_dir, source, out_path, cwd):
    cmd = [compiler, "-std=" + std, "-O2", "-Wall", "-Wextra",
           "-I" + include_dir, source, "-o", out_path, "-pthread"]
    proc = _run(cmd, cwd=cwd, env=env)
    return {
        "command": " ".join(cmd),
        "rc": proc.returncode,
        "stdout": proc.stdout.decode("utf-8", "replace"),
        "stderr": proc.stderr.decode("utf-8", "replace"),
    }


def _run_binary(env, binary, cwd):
    proc = _run([binary], cwd=cwd, env=env)
    return {
        "command": binary,
        "rc": proc.returncode,
        "stdout": proc.stdout.decode("utf-8", "replace"),
        "stderr": proc.stderr.decode("utf-8", "replace"),
    }


def _parse_layout(stdout):
    values = {}
    for line in stdout.splitlines():
        line = line.strip()
        if not line:
            continue
        parts = line.split("|")
        if len(parts) != 3:
            raise ValueError("bad layout line: %r" % line)
        name, size_s, align_s = parts
        values[name] = {"sizeof": int(size_s), "alignof": int(align_s)}
    if not values:
        raise ValueError("empty layout output")
    return values


def _entry_log(lines, title, entry, sections):
    lines.append(title)
    for key in sections:
        value = entry.get(key)
        if isinstance(value, str):
            lines.append("%s=%s" % (key, value))
    lines.append("")


def main(argv=None):
    ap = argparse.ArgumentParser(
        description="P102 public contracts ABI/layout + multi-standard evidence")
    here = os.path.dirname(os.path.abspath(__file__))
    default_repo = os.path.dirname(os.path.dirname(here))
    ap.add_argument("--repo", default=default_repo)
    ap.add_argument("--baseline-ref", default=DEFAULT_BASELINE_REF,
                    help="pre-P102 commit/ref whose headers provide known ABI")
    ap.add_argument("--contract-src", default=os.path.join(
        here, "fixtures", "public_contract_abi", "contract_use.cpp"))
    ap.add_argument("--layout-src", default=os.path.join(
        here, "fixtures", "public_contract_abi", "layout_probe.cpp"))
    ap.add_argument("--compilers", nargs="+", default=list(COMPILERS))
    ap.add_argument("--standards", nargs="+", default=list(STANDARDS))
    ap.add_argument("--json", default=os.path.join(
        here, "public_contract_abi_layout.json"))
    ap.add_argument("--log", default=os.path.join(
        here, "public_contract_abi_layout.log"))
    args = ap.parse_args(argv)

    repo = os.path.abspath(args.repo)
    include_dir = os.path.join(repo, "src", "include")
    if not os.path.isfile(os.path.join(include_dir, "cxx14", "cxx14.hpp")):
        print("ERROR: %s does not contain src/include/cxx14/cxx14.hpp" % repo)
        return 2

    log = []
    result = {
        "schema": SCHEMA,
        "repo": repo,
        "main_commit": "",
        "baseline_ref": args.baseline_ref,
        "baseline_commit": "",
        "compilers": {},
        "contract_builds": [],
        "layout": {"baseline": {}, "current": [], "comparisons": []},
        "pass": False,
        "failures": [],
        "commands": [],
    }
    failures = result["failures"]

    try:
        main_commit = subprocess.check_output(
            ["git", "-C", repo, "rev-parse", "--short", "HEAD"],
            stderr=subprocess.STDOUT).decode("utf-8", "replace").strip()
        base_commit = subprocess.check_output(
            ["git", "-C", repo, "rev-parse", "--short", args.baseline_ref],
            stderr=subprocess.STDOUT).decode("utf-8", "replace").strip()
        result["main_commit"] = main_commit
        result["baseline_commit"] = base_commit
    except (OSError, subprocess.CalledProcessError) as exc:
        failures.append("cannot resolve git commit/ref: %s" % exc)
        main_commit = "?"
        base_commit = "?"

    workdir = tempfile.mkdtemp(prefix=".public_contract_abi_", dir=repo)
    build_tmp = os.path.join(workdir, "compiler-tmp")
    bin_dir = os.path.join(workdir, "bin")
    baseline_root = os.path.join(workdir, "baseline")
    os.makedirs(build_tmp, exist_ok=True)
    os.makedirs(bin_dir, exist_ok=True)
    env = os.environ.copy()
    env["TMPDIR"] = build_tmp
    env["TMP"] = build_tmp
    env["TEMP"] = build_tmp
    env.pop("PYTHONPATH", None)

    try:
        log.append("PUBLIC-CONTRACT-ABI-LAYOUT")
        log.append("repo=%s" % repo)
        log.append("main=%s" % main_commit)
        log.append("baseline_ref=%s baseline_commit=%s" %
                   (args.baseline_ref, base_commit))
        log.append("contract_src=%s" % args.contract_src)
        log.append("layout_src=%s" % args.layout_src)
        log.append("")
        for compiler in args.compilers:
            path = shutil.which(compiler)
            if path is None:
                failures.append("compiler not found: %s" % compiler)
                result["compilers"][compiler] = {
                    "path": None, "version": "NOT FOUND"}
            else:
                result["compilers"][compiler] = {
                    "path": path, "version": _compiler_version(compiler)}
                log.append("compiler %s: %s" % (compiler, path))
        log.append("")

        # ---- 1. contract use builds: compile + link + run ----------------
        for compiler in args.compilers:
            if compiler not in result["compilers"] or \
                    result["compilers"][compiler]["path"] is None:
                for std in args.standards:
                    result["contract_builds"].append({
                        "compiler": compiler, "std": std,
                        "compile_link_rc": None, "run_rc": None,
                        "status": "FAIL", "reason": "compiler missing"})
                continue
            for std in args.standards:
                tag = "%s_%s" % (compiler.replace("+", "p"), std)
                binary = os.path.join(bin_dir, "contract_" + tag)
                entry = {"compiler": compiler, "std": std}
                try:
                    build = _compile_link(
                        env, compiler, std, include_dir,
                        os.path.abspath(args.contract_src), binary, workdir)
                except (OSError, subprocess.SubprocessError) as exc:
                    build = {"command": "-", "rc": -1, "stdout": "",
                             "stderr": str(exc)}
                entry.update({
                    "command": build["command"],
                    "compile_link_rc": build["rc"],
                    "compile_warning_count": build["stderr"].count("warning:"),
                    "compile_stderr_tail": _tail(build["stderr"]),
                    "run_rc": None, "stdout": "", "status": "FAIL"})
                if build["rc"] != 0:
                    failures.append("contract build failed: %s %s" %
                                    (compiler, std))
                    result["contract_builds"].append(entry)
                    log.append("-- contract %s %s: COMPILE/LINK FAIL rc=%d" %
                               (compiler, std, build["rc"]))
                    log.append(_tail(build["stderr"]))
                    log.append("")
                    continue
                try:
                    run = _run_binary(env, binary, workdir)
                except (OSError, subprocess.SubprocessError) as exc:
                    run = {"rc": -1, "stdout": "", "stderr": str(exc)}
                entry.update({
                    "run_rc": run["rc"],
                    "stdout": run["stdout"].strip(),
                    "run_stderr_tail": _tail(run["stderr"]),
                })
                ok = (run["rc"] == 0 and
                      run["stdout"].startswith("CONTRACT_ABI_OK"))
                entry["status"] = "PASS" if ok else "FAIL"
                if not ok:
                    failures.append("contract run failed: %s %s" %
                                    (compiler, std))
                result["contract_builds"].append(entry)
                log.append("-- contract %s %s: compile/link rc=%d run rc=%d "
                           "status=%s" % (compiler, std, build["rc"],
                                          run["rc"], entry["status"]))
                log.append("cmd=%s" % build["command"])
                log.append("stdout=%s" % run["stdout"].strip())
                if build["stderr"].strip():
                    log.append("compile_stderr=%s" % _tail(build["stderr"]))
                if run["rc"] != 0:
                    log.append("stderr=%s" % _tail(run["stderr"]))
                log.append("")

        # ---- 2. baseline known ABI (pre-P102 headers) -------------------
        base_ok, base_err = _extract_headers(
            repo, args.baseline_ref, baseline_root)
        baseline_include = os.path.join(baseline_root, "src", "include")
        if not base_ok:
            failures.append("cannot extract pre-P102 headers: %s" % base_err)
            log.append("baseline headers: FAIL %s" % base_err)
        else:
            log.append("baseline headers: %s" % baseline_include)
        log.append("")

        baseline_layout = {}
        if base_ok:
            for compiler in args.compilers:
                if compiler not in result["compilers"] or \
                        result["compilers"][compiler]["path"] is None:
                    continue
                binary = os.path.join(
                    bin_dir, "baseline_layout_" + compiler.replace("+", "p"))
                try:
                    build = _compile_link(
                        env, compiler, "c++98", baseline_include,
                        os.path.abspath(args.layout_src), binary, workdir)
                except (OSError, subprocess.SubprocessError) as exc:
                    build = {"command": "-", "rc": -1, "stderr": str(exc)}
                entry = {"compiler": compiler, "std": "c++98",
                         "command": build["command"],
                         "compile_link_rc": build["rc"],
                         "compile_warning_count": build["stderr"].count(
                             "warning:"),
                         "stdout": "", "run_rc": None,
                         "stderr_tail": _tail(build.get("stderr", ""))}
                if build["rc"] == 0:
                    run = _run_binary(env, binary, workdir)
                    entry["run_rc"] = run["rc"]
                    entry["stdout"] = run["stdout"]
                    entry["stderr_tail"] = _tail(run["stderr"])
                    try:
                        baseline_layout[compiler] = _parse_layout(
                            run["stdout"])
                    except ValueError as exc:
                        failures.append("baseline layout parse failed: %s" %
                                        exc)
                else:
                    failures.append("baseline layout build failed: %s" %
                                    compiler)
                result["layout"]["baseline"][compiler] = entry
                log.append("-- baseline layout %s c++98: compile/link rc=%d "
                           "run rc=%s" % (compiler, build["rc"],
                                          entry["run_rc"]))
                if entry["stdout"]:
                    log.append(entry["stdout"].rstrip())
                if build["rc"] != 0:
                    log.append(entry["stderr_tail"])
                log.append("")

        if not baseline_layout:
            failures.append("no usable pre-P102 baseline layout")

        # ---- 3. current layout under all compilers/standards -----------
        for compiler in args.compilers:
            if compiler not in result["compilers"] or \
                    result["compilers"][compiler]["path"] is None:
                continue
            for std in args.standards:
                tag = "%s_%s" % (compiler.replace("+", "p"), std)
                binary = os.path.join(bin_dir, "layout_" + tag)
                try:
                    build = _compile_link(
                        env, compiler, std, include_dir,
                        os.path.abspath(args.layout_src), binary, workdir)
                except (OSError, subprocess.SubprocessError) as exc:
                    build = {"command": "-", "rc": -1, "stderr": str(exc)}
                entry = {"compiler": compiler, "std": std,
                         "command": build["command"],
                         "compile_link_rc": build["rc"],
                         "compile_warning_count": build["stderr"].count(
                             "warning:"),
                         "run_rc": None, "stdout": "",
                         "stderr_tail": _tail(build.get("stderr", "")),
                         "equal_to_baseline": False, "diff": ""}
                if build["rc"] != 0:
                    failures.append("layout build failed: %s %s" %
                                    (compiler, std))
                else:
                    run = _run_binary(env, binary, workdir)
                    entry["run_rc"] = run["rc"]
                    entry["stdout"] = run["stdout"]
                    entry["stderr_tail"] = _tail(run["stderr"])
                    if run["rc"] != 0:
                        failures.append("layout run failed: %s %s" %
                                        (compiler, std))
                    else:
                        try:
                            values = _parse_layout(run["stdout"])
                        except ValueError as exc:
                            failures.append("layout parse failed: %s" % exc)
                        else:
                            reference = baseline_layout.get(compiler)
                            if reference is None:
                                reference = baseline_layout.get(
                                    args.compilers[0])
                            if reference is None:
                                failures.append(
                                    "no baseline layout reference for %s" %
                                    compiler)
                            elif values == reference:
                                entry["equal_to_baseline"] = True
                            else:
                                names = sorted(set(reference) | set(values))
                                diffs = []
                                for name in names:
                                    old = reference.get(name)
                                    new = values.get(name)
                                    if old != new:
                                        diffs.append(
                                            "%s: baseline=%r current=%r" %
                                            (name, old, new))
                                entry["diff"] = "\n".join(diffs)
                                failures.append(
                                    "layout changed: %s %s (%d diffs)" %
                                    (compiler, std, len(diffs)))
                result["layout"]["current"].append(entry)
                result["layout"]["comparisons"].append({
                    "compiler": compiler, "std": std,
                    "equal": entry["equal_to_baseline"],
                    "diff": entry["diff"]})
                log.append("-- current layout %s %s: compile/link rc=%d "
                           "run rc=%s equal_to_baseline=%s" %
                           (compiler, std, build["rc"], entry["run_rc"],
                            entry["equal_to_baseline"]))
                if entry["stdout"]:
                    log.append(entry["stdout"].rstrip())
                if build["stderr"].strip():
                    log.append("compile_stderr=%s" % _tail(build["stderr"]))
                if entry["diff"]:
                    log.append("DIFF:\n" + entry["diff"])
                if build["rc"] != 0:
                    log.append(entry["stderr_tail"])
                log.append("")

        expected_contracts = len(args.compilers) * len(args.standards)
        passed_contracts = sum(
            1 for e in result["contract_builds"]
            if e.get("status") == "PASS")
        expected_layouts = len(args.compilers) * len(args.standards)
        passed_layouts = sum(
            1 for e in result["layout"]["current"]
            if e.get("equal_to_baseline"))
        result["summary"] = {
            "contract_builds": "%d/%d" % (passed_contracts,
                                          expected_contracts),
            "layout_equal_to_pre_p102": "%d/%d" %
                                       (passed_layouts, expected_layouts),
            "failures": len(failures),
        }
        result["pass"] = not failures

        log.append("SUMMARY contract_builds=%d/%d "
                   "layout_equal_to_pre_p102=%d/%d failures=%d" %
                   (passed_contracts, expected_contracts,
                    passed_layouts, expected_layouts, len(failures)))
        if failures:
            log.append("FAILURES:")
            for item in failures:
                log.append("  - " + item)
            log.append("PUBLIC-CONTRACT-ABI: FAIL")
        else:
            log.append("PUBLIC-CONTRACT-ABI: PASS")
    finally:
        try:
            shutil.rmtree(workdir, ignore_errors=True)
        except OSError:
            pass

    json_path = os.path.join(repo, args.json) if not os.path.isabs(args.json) \
        else args.json
    log_path = os.path.join(repo, args.log) if not os.path.isabs(args.log) \
        else args.log
    for path in (json_path, log_path):
        parent = os.path.dirname(os.path.abspath(path))
        os.makedirs(parent, exist_ok=True)
    with open(json_path, "w", encoding="utf-8") as fp:
        json.dump(result, fp, ensure_ascii=False, indent=2, sort_keys=False)
        fp.write("\n")
    with open(log_path, "w", encoding="utf-8") as fp:
        fp.write("\n".join(log) + "\n")
    print("\n".join(log[-8:]))
    return 0 if result["pass"] else 1


if __name__ == "__main__":
    sys.exit(main())
