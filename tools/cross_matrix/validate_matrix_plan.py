#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""validate_matrix_plan.py —— task-26 矩阵清单 dry-run 校验器（不构建/不跑测试）。

校验 tools/cross_matrix/matrix_plan.json 与 matrix_plan.md 是否与**当前执行器**
（P37 后：drive_matrix.sh 在目标机统一跑 run_group.py；MSVC 单列 run_matrix.sh）
一致：

  * 数字自洽：有效 92 + 排除 20 = 理论 112；(另有 MSVC 2 单列，不混入 92)
  * 每台设备/编译器/位宽/优化档的分项数量与排除项一致；
  * 组合 id 唯一、必填字段齐全、命令模板完整（无未解析占位符）；
  * 92 组均为 run_group.py 命令：--label/--opt/--extra-flags/--link-flags/
    --jobs 1/--out/--json/--fail-log 与执行器分组一致，不含 CMake/ctest 旧路径；
  * 机器锁 /tmp/cxx14-matrix-<host>.lock、flock 等待 21600（默认）、串行证据说明；
  * 与 drive_matrix.sh / run_group.py / tools/msvc/run_matrix.sh 的源码参数交叉校验；
  * MSVC 2 组命令使用 run_matrix.sh --arch/--out，与 92 组分开。
  * **[R4 P1-2 补盲区] 新布局事实断言**（只 dry-run/打包，不构建、不跑测试）：
      - 真实执行 `run_group.py --repo . --cxx g++ --dry-run`：退出 0、无 ENV-FAIL、
        `TU>0` 且 `RESULT dry-run=1 total=TU`（旧布局回归会 TU=0 + 缺 vendored gtest）；
      - `drive_matrix.sh` 的 PACKAGE_PATHS 与 76 组 stage 模板、matrix_plan.md 的
        tar 清单一致，且真实打包出的 tar 顶层含 include/ tests/ third_party/ src/
        （只打旧 src/ 会令目标机 TU=0）；
      - tools/msvc/run_matrix.sh 与 run_api_guard_windows.ps1 不再含旧布局
        `$REPO_ROOT/src/{include,tests}` 路径。

用法：
  python3 tools/cross_matrix/validate_matrix_plan.py [--print]

退出码：0 = 全部通过；1 = 不一致。
"""
import json
import os
import re
import shutil
import subprocess
import sys
import tarfile
import tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
PLAN = os.path.join(HERE, "matrix_plan.json")
MD = os.path.join(HERE, "matrix_plan.md")
DRIVE = os.path.join(HERE, "drive_matrix.sh")
RUN_GROUP = os.path.join(HERE, "run_group.py")
RUN_MATRIX = os.path.join(HERE, "..", "msvc", "run_matrix.sh")
PS1 = os.path.join(HERE, "..", "msvc", "run_api_guard_windows.ps1")
REPO_ROOT = os.path.normpath(os.path.join(HERE, "..", ".."))
DOC = os.path.join(HERE, "README.md")
# [R4 P1-2] 新布局打包事实：tar 顶层必须有这些目录（只打旧 src/ 会让目标机 TU=0）。
PACKAGE_TOP_DIRS = ("include", "tests", "third_party", "src", "tools")
PACKAGE_KEY_FILES = (
    "include/cxx14/cxx14.hpp",
    "src/libs.cpp",
    "tests/unit",
    "tools/cross_matrix/run_group.py",
)
ORDER = ["ubuntu26", "ubuntu22", "ubuntu16", "centos6", "win11", "macos", "honor"]
OPT = ["Debug", "O1", "O2", "O3"]
REQUIRED = ["id", "host", "os", "arch", "compiler", "compiler_version", "cxx",
            "bits", "opt", "build_type", "build_method", "build_dir",
            "result_dir", "jobs", "lock", "commands"]
EXCLUDE_EXPECT = {"win11": 4, "macos": 8, "honor": 8}
PLACEHOLDER = re.compile(r"<[^>\n]{1,60}>|\{[a-zA-Z_][a-zA-Z0-9_]*\}")

# 执行器（drive_matrix.sh）事实：host -> (style, root, python, ssh)
HOST_EXPECT = {
    "ubuntu26": ("local", "$REPO", "python3", None),
    "ubuntu22": ("remote", "/home/wpx/cxx14-p7-matrix", "python3", "ubuntu22"),
    "ubuntu16": ("remote", "/home/wpx/cxx14-p7-matrix", "python3", "ubuntu16"),
    "centos6": ("remote", "/home/wpx/cxx14-p7-matrix", "/usr/local/bin/python3.11", "centos6"),
    "win11": ("win", "/c/Users/wpx/p7-matrix", "/ucrt64/bin/python3", "win11"),
    "macos": ("remote", "/Users/wpx/cxx14-p7-matrix", "python3", "macos"),
    "honor": ("remote", "/tmp/cxx14-p7-matrix", "$HONOR_PY", "$HONOR_SSH"),
}
# drive_matrix.sh host_groups()：label -> (cxx, extra_flags, link_flags)
LINUX_GROUPS = {
    ("gcc", 64): ("gcc64", "g++", "", ""),
    ("clang", 64): ("clang64", "clang++", "", ""),
    ("gcc", 32): ("gcc32", "g++", "-m32", ""),
    ("clang", 32): ("clang32", "clang++", "-m32", ""),
}
MAC_GROUPS = {
    ("gcc", 64): ("gnu-gcc14-64", "/usr/local/bin/g++-14", "", ""),
    ("clang", 64): ("clang64", "/usr/bin/clang++", "", "-lc++abi"),
}
WIN_GROUPS = {
    ("gcc", 64): ("mingw-gcc64", "/ucrt64/bin/g++.exe", "", ""),
    ("gcc", 32): ("mingw-gcc32", "/mingw32/bin/g++.exe", "", ""),
    ("clang", 64): ("mingw-clang64", "/ucrt64/bin/clang++.exe", "", ""),
}
# honor：aarch64 仅 64 位（P28 排除 gcc32/clang32 × 4 档 = 8 组）
HONOR_GROUPS = {
    ("gcc", 64): ("gcc64", "g++", "", ""),
    ("clang", 64): ("clang64", "clang++", "", ""),
}

errors = []
checks = []


def check(cond, msg, detail=""):
    checks.append(msg)
    if not cond:
        errors.append(msg + (("：" + detail) if detail else ""))


def expected_group(host, compiler, bits):
    if host == "macos":
        return MAC_GROUPS[(compiler, bits)]
    if host == "win11":
        return WIN_GROUPS[(compiler, bits)]
    if host == "honor":
        return HONOR_GROUPS[(compiler, bits)]
    return LINUX_GROUPS[(compiler, bits)]


def read(path):
    with open(path, "r", encoding="utf-8") as fp:
        return fp.read()


def main():
    p = json.load(open(PLAN, "r", encoding="utf-8"))
    combos = p["combos"]
    excluded = p["excluded"]
    msvc = p["msvc"]
    md = read(MD)

    # ---------------- 1. 数字自洽 ----------------
    check(p["theory_combos"] == 112, "理论组合数 = 112")
    check(p["effective_combos"] == 92, "有效组合数 = 92")
    check(p["excluded_combos"] == 20, "排除组合数 = 20")
    check(p["msvc_combos"] == 2, "MSVC 单列 = 2")
    check(len(combos) == 92, "manifest combos 实际 92 条")
    check(len(excluded) == 20, "manifest excluded 实际 20 条")
    check(len(msvc) == 2, "manifest msvc 实际 2 条")
    check(p["effective_combos"] + p["excluded_combos"] == p["theory_combos"],
          "92 + 20 = 112 自洽")
    check(len(combos) + len(excluded) == p["theory_combos"],
          "combos(92)+excluded(20) = 理论(112)")

    ids = [c["id"] for c in combos]
    check(len(ids) == len(set(ids)), "组合 id 唯一")
    per = {}
    for host in ORDER:
        for comp in ("gcc", "clang"):
            for bits in (64, 32):
                for opt in OPT:
                    per[(host, comp, bits, opt)] = 0
    for c in combos:
        key = (c["host"], c["compiler"], c["bits"], c["opt"])
        check(key in per, "组合在理论网格内：%s" % c["id"])
        if key in per:
            per[key] += 1
    exc = [(e["host"], e["compiler"], e["bits"], e["opt"]) for e in excluded]
    check(len(exc) == len(set(exc)), "排除项唯一")
    for key, n in per.items():
        want = 0 if key in exc else 1
        check(n == want, "格 %s 数量 %d（期望 %d）" % (str(key), n, want))
    for host, want in EXCLUDE_EXPECT.items():
        got = len([e for e in excluded if e["host"] == host])
        check(got == want, "%s 排除 %d（期望 %d）" % (host, got, want))
    check(sum(EXCLUDE_EXPECT.values()) == 20, "排除分项合计 20")

    # ---------------- 2. 执行器一致性：hosts 元数据 ----------------
    check("executor" in p, "含 executor 执行器说明")
    check(p.get("executor", {}).get("method") == "run_group.py",
          "executor.method = run_group.py（P37 后统一执行器）")
    check("run_group.py" in p.get("executor", {}).get("runner", ""), "executor.runner 指向 run_group.py")
    check("run_matrix.sh" in p.get("executor", {}).get("msvc", ""), "executor.msvc 指向 run_matrix.sh")
    check("不使用 CMake/ctest" in p.get("executor", {}).get("note", ""), "executor.note 声明不使用 CMake/ctest")
    for host in ORDER:
        h = p["hosts"].get(host)
        check(bool(h), "hosts 含 %s" % host)
        if not h:
            continue
        style, root, py, ssh = HOST_EXPECT[host]
        check(h.get("style") == style, "hosts.%s.style = %s" % (host, style))
        check(h.get("root") == root, "hosts.%s.root 与执行器一致" % host, str(h.get("root")))
        check(h.get("python") == py, "hosts.%s.python 与执行器一致" % host, str(h.get("python")))
        check(h.get("method") == "run_group.py", "hosts.%s.method = run_group.py" % host)
        if host == "honor":
            check(h.get("cores") == 2, "honor 2 核")
        gl = {g["label"] for g in h.get("groups", [])}
        want_labels = set()
        for comp in ("gcc", "clang"):
            for bits in (64, 32):
                try:
                    want_labels.add(expected_group(host, comp, bits)[0])
                except KeyError:
                    pass
        check(gl == want_labels, "hosts.%s.groups 与执行器分组一致" % host,
              "实际 %s / 期望 %s" % (sorted(gl), sorted(want_labels)))

    # serial_rule 与执行器串行口径
    sr = json.dumps(p.get("serial_rule", {}), ensure_ascii=False)
    for token in ("21600", "flock", "run_group.py", "--jobs", "honor", "mkdir"):
        check(token in sr, "serial_rule 含串行口径 %r" % token)
    check("ctest" not in sr or "不使用 ctest" in sr, "serial_rule 不把 ctest 当矩阵测试入口")

    # ---------------- 3. 92 组命令模板（run_group.py 单进程） ----------------
    for c in combos:
        for f in REQUIRED:
            check(f in c, "组合 %s 含字段 %s" % (c.get("id", "?"), f))
        host = c["host"]
        try:
            label, cxx, flags, lflags = expected_group(host, c["compiler"], c["bits"])
        except KeyError:
            check(False, "组合 %s 的设备/编译器/位宽存在于执行器分组" % c.get("id"))
            continue
        tag = "%s-%s-%s" % (host, label, c["opt"])
        check(c["build_method"] == "run_group.py", "组合 %s 方法 = run_group.py" % c["id"])
        check(c["cxx"] == cxx, "组合 %s cxx 与执行器分组一致（%s）" % (c["id"], cxx))
        check(c["label"] == label, "组合 %s group label 一致（%s）" % (c["id"], label))
        check(c["executor_tag"] == tag, "组合 %s executor tag = %s" % (c["id"], tag))
        check(c["lock"] == "/tmp/cxx14-matrix-%s.lock" % host, "组合 %s 锁路径" % c["id"])
        check(c["build_dir"] == "/tmp/cxx14-grp-%s" % tag, "组合 %s run out 目录" % c["id"])
        check(c["bits"] in (64, 32), "组合 %s 位宽合法" % c["id"])
        check(c["opt"] in OPT, "组合 %s 优化档合法" % c["id"])
        check((c["build_type"] == "Debug") == (c["opt"] == "Debug"),
              "组合 %s 构建类型与优化档一致" % c["id"])
        cmds = c.get("commands") or {}
        need = ["stage", "lock", "run", "test", "collect"]
        for k in need:
            v = cmds.get(k)
            check(bool(v), "组合 %s 有命令 %s" % (c["id"], k))
            if isinstance(v, list):
                check(all(isinstance(x, str) and x for x in v),
                      "组合 %s 命令列表 %s 非空" % (c["id"], k))
                v = " ".join(v)
            if isinstance(v, str) and v:
                m = PLACEHOLDER.search(v)
                check(m is None, "组合 %s 命令 %s 无未解析占位符（发现 %r）"
                      % (c["id"], k, m.group(0) if m else ""))
        run = cmds.get("run", "")
        test = cmds.get("test", "")
        lock = cmds.get("lock", "")
        stage = " ".join(cmds.get("stage") or []) if isinstance(cmds.get("stage"), list) else str(cmds.get("stage"))
        if isinstance(run, str) and run:
            check("run_group.py" in run, "组合 %s run 用 run_group.py" % c["id"])
            check("cmake" not in run.lower() and "ctest" not in run.lower(),
                  "组合 %s run 不含 CMake/ctest 旧路径" % c["id"])
            for frag in ("--opt %s" % c["opt"], "--jobs 1", "--label %s" % tag,
                         '--extra-flags "%s"' % flags, '--link-flags "%s"' % lflags,
                         "--out /tmp/cxx14-grp-%s" % tag, "%s.json" % tag):
                check(frag in run, "组合 %s run 含 %r" % (c["id"], frag), run)
            check(run == test, "组合 %s run/test 均由 run_group.py 一次执行" % c["id"])
        if isinstance(lock, str) and lock:
            check("flock" in lock and "21600" in lock, "组合 %s 锁含 flock/21600" % c["id"])
            check("/tmp/cxx14-matrix-%s.lock" % host in lock, "组合 %s 锁文件路径" % c["id"])
        if isinstance(stage, str) and stage:
            check(("$REPO" in stage) if host == "ubuntu26" else (p["hosts"][host]["root"] in stage),
                  "组合 %s stage 与主机根一致" % c["id"])

    # ---------------- 4. 排除原因 / MSVC 单列 ----------------
    for e in excluded:
        check(bool(e.get("reason")), "排除 %s 有原因" % e["id"])
        if e["host"] == "win11":
            check("clang" in e["reason"] and ("32" in e["reason"] or "-m32" in e["reason"]), "win11 排除原因=clang32")
        elif e["host"] == "macos":
            check("i386" in e["reason"] or "32" in e["reason"], "macos 排除原因=32 位不存在")
        elif e["host"] == "honor":
            check("m32" in e["reason"] or "32" in e["reason"], "honor 排除原因=aarch64 无 32 位")
    check({m["id"] for m in msvc} == {"win11-msvc-x64", "win11-msvc-x86"}, "MSVC id = win11-msvc-x64/x86")
    for m in msvc:
        c = m.get("commands", {})
        for k in ("run", "test", "dry_run"):
            check(bool(c.get(k)), "MSVC %s 有命令 %s" % (m["id"], k))
        run = c.get("run", "")
        test = c.get("test", "")
        check("run_matrix.sh" in run and "--arch %s" % m["arch"] in run
              and "--out tools/msvc/out/task26-%s" % m["arch"] in run,
              "MSVC %s run 用 run_matrix.sh --arch/--out" % m["id"])
        check("run_matrix.sh" in test and "--strict" in test, "MSVC %s test 用 run_matrix.sh --strict" % m["id"])
        check("--dry-run" in c.get("dry_run", ""), "MSVC %s 提供 --dry-run 最小验证" % m["id"])
        check("不混入" in m.get("reason", ""), "MSVC %s 注明不混入 92" % m["id"])

    # ---------------- 5. 与执行器源码参数交叉校验（P37 事实） ----------------
    drive = read(DRIVE)
    rg = read(RUN_GROUP)
    rm = read(RUN_MATRIX)
    doc = read(DOC)
    check("run_group.py" in drive, "drive_matrix.sh 调用 run_group.py")
    check("--opt" in drive, "drive_matrix.sh 显式传 --opt")
    check("CXX14_MATRIX_LOCK_TIMEOUT:-21600" in drive, "drive_matrix.sh 锁默认 21600 s")
    check("CXX14_MATRIX_JOBS:-1" in drive, "drive_matrix.sh --jobs 默认 1（兼容参数）")
    check("flock -w" in drive, "drive_matrix.sh 用 flock -w 串行锁")
    check("mkdir" in drive and "LOCK.d" in drive, "drive_matrix.sh 有 mkdir 锁退化")
    check("cmake --build" not in drive and "ctest " not in drive,
          "drive_matrix.sh 不再走 CMake/ctest 执行路径")
    for flag in ("--repo", "--cxx", "--label", "--opt", "--extra-flags", "--link-flags",
                 "--jobs", "--out", "--json", "--fail-log", "--dry-run"):
        check(flag in rg, "run_group.py 提供 %s" % flag)
    check("argparse" in rg, "run_group.py 用 argparse 解析参数")
    for flag in ("--arch", "--out", "--dry-run", "--strict"):
        check(flag in rm, "tools/msvc/run_matrix.sh 提供 %s" % flag)
    check("flock" in rm, "tools/msvc/run_matrix.sh 有机器锁")
    check("不使用 ctest" in doc, "README 声明矩阵不使用 ctest")

    # ---------------- 6. MD 一致性 ----------------
    missing = [i for i in ids if ("`%s`" % i) not in md]
    check(not missing, "MD 逐项列出全部 92 个组合 id（缺 %d 个）" % len(missing))
    for token in ("112", "92", "20", "2", "run_group.py", "flock", "21600", "aarch64", "honor"):
        check(token in md, "MD 含关键内容 %s" % token)
    check(md.count("| `") >= 92, "MD 表格行 >= 92（实际 %d）" % md.count("| `"))

    # ---------------- 7. 新布局事实断言（R4 P1-2 补盲区） ----------------
    # 盲区回归形态：drive 只打旧 `src/`、run_group 只认 `src/include` ⇒ 目标机
    # TU=0 + `ENV-FAIL 缺少 vendored gtest`，而旧校验器仍 PASS 4873 项。这里
    # 直接执行真实 dry-run 与打包（不构建、不跑测试），断言事实而非模板文本。
    ps1 = read(PS1)

    # 7.1 drive_matrix.sh：打包清单变量（tar 与 dry-run 共用）
    m = re.search(r'^PACKAGE_PATHS="([^"]+)"', drive, re.M)
    check(m is not None, "drive_matrix.sh 声明 PACKAGE_PATHS 打包清单")
    pkg_paths = m.group(1).split() if m else []
    for d in ("include", "tests", "third_party", "src"):
        check(d in pkg_paths,
              "drive PACKAGE_PATHS 含 %s/（实际 %s）" % (d, pkg_paths))
    check("tools/cross_matrix/run_group.py" in pkg_paths,
          "drive PACKAGE_PATHS 含 tools/cross_matrix/run_group.py（实际 %s）"
          % pkg_paths)
    check('tar czf "$STAGE_TAR" -C "$REPO" $PACKAGE_EXCLUDES $PACKAGE_PATHS'
          in drive, "drive 打包命令使用 PACKAGE_PATHS（tar 与 dry-run 同源）")

    # 7.2 76 组 stage 模板 + matrix_plan.md 的 tar 清单同步
    stage_tars = []
    for c in combos:
        if c["host"] == "ubuntu26":
            continue  # 本机直跑，无 tar
        stage = " ".join(c["commands"].get("stage") or [])
        stage_tars.append((c["id"], stage))
    check(len(stage_tars) == 76, "远端 stage 模板 76 组（实际 %d）"
          % len(stage_tars))
    for cid, stage in stage_tars:
        for d in ("include", "tests", "third_party", "src"):
            check((" %s " % d) in (" %s " % stage),
                  "stage 模板 %s 含 %s/ 打包目录" % (cid, d))
        check("tools/cross_matrix/run_group.py" in stage,
              "stage 模板 %s 含 tools/cross_matrix/run_group.py" % cid)
    md_tar = "include tests third_party src tools/cross_matrix/run_group.py"
    check(md_tar in md, "matrix_plan.md 的 tar 清单含新布局四目录 + 运行器")

    # 7.3 真实打包：tar 顶层必须含 include/ tests/ third_party/ src/ tools/
    excl = re.search(r'^PACKAGE_EXCLUDES="([^"]+)"', drive, re.M)
    check(excl is not None, "drive_matrix.sh 声明 PACKAGE_EXCLUDES")
    excludes = excl.group(1).split() if excl else []
    tmpdir = tempfile.mkdtemp(prefix="cxx14_plan_tar_")
    try:
        tar_path = os.path.join(tmpdir, "stage.tgz")
        cmd = ["tar", "czf", tar_path, "-C", REPO_ROOT] + excludes + pkg_paths
        try:
            proc = subprocess.Popen(cmd, stdout=subprocess.PIPE,
                                    stderr=subprocess.STDOUT)
            out, _ = proc.communicate()
            rc = proc.returncode
        except OSError as exc:
            out, rc = str(exc).encode("utf-8", "replace"), 127
        check(rc == 0, "源码打包命令可执行（rc=%d：%s）"
              % (rc, out.decode("utf-8", "replace")[-300:]))
        if rc == 0:
            with tarfile.open(tar_path, "r:gz") as tf:
                names = tf.getnames()
            tops = set(n.split("/")[0] for n in names)
            for d in PACKAGE_TOP_DIRS:
                check(d in tops, "tar 顶层含 %s/（实际顶层 %s）"
                      % (d, sorted(tops)))
            for rel in PACKAGE_KEY_FILES:
                check(any(n == rel or n.startswith(rel + "/") for n in names),
                      "tar 含关键路径 %s" % rel)
    finally:
        shutil.rmtree(tmpdir, ignore_errors=True)

    # 7.4 run_group.py 真实 dry-run：TU>0 且无 ENV-FAIL（旧布局回归即失败）
    try:
        proc = subprocess.Popen(
            [sys.executable, RUN_GROUP, "--repo", REPO_ROOT,
             "--cxx", "g++", "--dry-run"],
            cwd=REPO_ROOT, stdout=subprocess.PIPE,
            stderr=subprocess.STDOUT)
        dry_out, _ = proc.communicate()
        dry_rc = proc.returncode
    except OSError as exc:
        dry_out, dry_rc = str(exc).encode("utf-8", "replace"), 127
    dry = dry_out.decode("utf-8", "replace")
    check(dry_rc == 0, "run_group.py --dry-run 退出 0（rc=%d）" % dry_rc)
    check("ENV-FAIL" not in dry, "run_group.py --dry-run 无 ENV-FAIL")
    m = re.search(r"TU=(\d+)", dry)
    tu = int(m.group(1)) if m else 0
    check(tu > 0, "run_group.py --dry-run TU>0（实际 %d；旧布局=0）" % tu)
    check(("RESULT dry-run=1 total=%d" % tu) in dry,
          "dry-run RESULT total 与 TU 一致（TU=%d）" % tu)
    for frag in ("include", "third_party/googletest", "src/libs.cpp"):
        check(frag in dry, "dry-run 依赖/测试路径含 %s（新布局事实）" % frag)

    # 7.5 drive_matrix.sh --dry-run：打包清单打印三目录（不执行 tar/scp/ssh）
    try:
        proc = subprocess.Popen(["bash", DRIVE, "--dry-run"],
                                cwd=REPO_ROOT, stdout=subprocess.PIPE,
                                stderr=subprocess.STDOUT)
        drv_out, _ = proc.communicate()
        drv_rc = proc.returncode
    except OSError as exc:
        drv_out, drv_rc = str(exc).encode("utf-8", "replace"), 127
    drv = drv_out.decode("utf-8", "replace")
    check(drv_rc == 0, "drive_matrix.sh --dry-run 退出 0（rc=%d）" % drv_rc)
    check("源码打包清单" in drv, "drive --dry-run 打印源码打包清单")
    check("include tests third_party src tools/cross_matrix/run_group.py" in drv,
          "drive --dry-run 打包清单含 include/tests/third_party/src")

    # 7.6 MSVC harness / PowerShell 入口无旧布局路径
    check('"$REPO_ROOT/tests"' in rm,
          "tools/msvc/run_matrix.sh 校验 $REPO_ROOT/tests（新布局）")
    check("$REPO_ROOT/src/tests" not in rm,
          "tools/msvc/run_matrix.sh 无旧布局 $REPO_ROOT/src/tests")
    check("$REPO_ROOT/src/include" not in rm,
          "tools/msvc/run_matrix.sh 无旧布局 $REPO_ROOT/src/include")
    check("include src tests third_party tools" in rm,
          "tools/msvc/run_matrix.sh 镜像 tar 含新布局五目录")
    check("run_one.bat $arch . out" in rm,
          "run_one.bat 以仓库根为 <src-root>（新布局）")
    check('Join-Path $Repo "include"' in ps1,
          "run_api_guard_windows.ps1 使用 Repo/include（新布局）")
    check('Join-Path $Repo "src"' not in ps1,
          "run_api_guard_windows.ps1 无旧布局 Repo/src")
    check('Join-Path $Repo "tools\\api_guard.py"' in ps1,
          "run_api_guard_windows.ps1 api_guard 路径为新布局")

    # ---------------- 8. 汇总 ----------------
    methods = {}
    for c in combos:
        methods[c["build_method"]] = methods.get(c["build_method"], 0) + 1
    print("== 矩阵清单 dry-run 校验 ==")
    print("理论 %d = 有效 %d + 排除 %d（MSVC 单列 %d，不混入）"
          % (p["theory_combos"], len(combos), len(excluded), len(msvc)))
    print("执行方式：run_group.py %d 组（drive_matrix.sh 统一单进程；无 CMake/ctest）"
          % methods.get("run_group.py", 0))
    print("各设备有效组合：" + "，".join(
        "%s=%d" % (h, len([c for c in combos if c["host"] == h])) for h in ORDER))
    print("校验项 %d，失败 %d" % (len(checks), len(errors)))
    if errors:
        print("\nFAIL 明细：")
        for e in errors[:40]:
            print("  - " + e)
        return 1
    print("PASS：数字自洽、92 组命令模板与当前 run_group.py 执行器一致、"
          "锁/串行/honor -j2/MSVC 单列口径完整；"
          "新布局事实（dry-run TU=%d>0 无 ENV-FAIL、tar 含 %s）已验证"
          "（未构建/未跑测试）" % (tu, "/".join(PACKAGE_TOP_DIRS)))

    if "--print" in sys.argv:
        print("\n== dry-run 示例命令（仅打印，不执行）==")
        seen = set()
        for c in combos:
            key = c["host"]
            if key in seen:
                continue
            seen.add(key)
            print("[%s] %s" % (c["host"], c["id"]))
            for k, v in c["commands"].items():
                if isinstance(v, list):
                    for x in v:
                        print("  %s: %s" % (k, x))
                else:
                    print("  %s: %s" % (k, v))
            print("")
        print("[msvc] %s\n  %s" % (msvc[0]["id"], msvc[0]["commands"]["run"]))
    return 0


if __name__ == "__main__":
    sys.exit(main())
