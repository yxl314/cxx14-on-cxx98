#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""port_branch_guard.py —— 移植验证门禁：库头零标准分支 + 消费方标准记录。

背景（P1 移植重做）
    旧移植的“假绿”根因**不是**消费方用了 `-std=c++14`，而是库头当时存在
    C++11+ 消费方言分支（`CXX14_LANG_VERSION`/`__cplusplus`/`_MSVC_LANG` 守卫）：
    消费方以 C++14 编译时，库头走宿主 std 语义分支，测到的是宿主 std 而不是
    本库的 C++98 实现。纯 C++98 改造后库头只保留 C++98 实现——消费方继续用
    自己的标准（C++11/14/17 皆可），任何 `-std` 下执行的都是本库真实 C++98 代码。

零容忍项
    A. 库头标准分支：`include/**` 下的头文件（.hpp/.h/.tcc/.inc/.inl/.ipp 等）
       中**任何**预处理上下文（#if/#ifdef/#ifndef/#elif/#define/#undef）或普通
       代码里出现 `CXX14_LANG_VERSION` / `__cplusplus` / `_MSVC_LANG` → 违规。
       注释与字符串/字符字面量里的说明文字不参与（允许文档性提及“禁止…”），
       但库头不允许任何隐藏的语言标准分支。
    B. 移植证据（显式提供 `--port-dir` 时）：每个 `reports/<项目>.md` 必须记录：
         「消费方标准 = -std=c++XX」（XX ∈ 98/11/14/17/20）
         「库头分支 grep = 0」
       且 `logs/`、`evidence/` 下的构建/测试日志必须能检索到消费方标准
       （`-std=c++XX`）记录。不禁止消费方使用 -std=c++11/14/17（正常用法）；
       只禁止“不记录标准 / 用宿主 std 冒充本库实现”的假绿证据。

说明
    * 本门禁与 `tools/platform_guard.py` R6 的关系：R6 只禁止 `#if` 系列的
      语言版本分支（且在平台规则表内）；本门禁额外覆盖 `#define`/`#undef` 与
      普通代码中的标准宏使用，并负责移植证据（消费方标准）记录检查。
    * 无 allow/baseline/skip/waiver 参数：违规只能通过删除库头分支或补齐真实
      证据来消除。

用法
    python3 tools/guards/port_branch_guard.py --repo . --gate
    python3 tools/guards/port_branch_guard.py --repo . --port-dir /path/to/port-cxx98
    python3 tools/guards/port_branch_guard.py --selftest

退出码：0 = 无违规 / selftest 通过；1 = 有违规；2 = 用法/环境错误。
"""

from __future__ import print_function

import argparse
import json
import os
import re
import sys
import tempfile

DEFAULT_REPO = os.path.normpath(
    os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", ".."))

# 只有这些扩展名参与库头扫描（include/ 下可能混有 CMakeLists/README 等元数据）。
HEADER_SUFFIXES = (".hpp", ".h", ".hh", ".hxx", ".tcc", ".inc", ".inl", ".ipp")

# 纯 C++98 单标准库禁止在库头出现的语言标准宏。
FORBIDDEN_TOKENS = ("CXX14_LANG_VERSION", "__cplusplus", "_MSVC_LANG")
TOKEN_RE = re.compile(r"\b(" + "|".join(FORBIDDEN_TOKENS) + r")\b")

# 预处理上下文：条件分支 + 宏定义/取消定义。
DIRECTIVE_RE = re.compile(
    r"^[ \t]*#[ \t]*(if|ifdef|ifndef|elif|define|undef)\b")

# 移植报告必填两行（模板见 port-cxx98/report-template.md）。
CONSUMER_STD_RE = re.compile(
    r"消费方标准[^\n]{0,40}?-std=c\+\+(98|11|14|17|20)\b")
BRANCH_GREP_RE = re.compile(r"库头分支[^\n]{0,20}?grep[ \t]*[=:：][ \t]*0\b")
STD_IN_LOG_RE = re.compile(r"-std=c\+\+(98|11|14|17|20)\b")


class GuardError(Exception):
    """用法/环境错误（退出码 2，不是“通过”）。"""


def mask_noncode(text):
    """把注释、字符串、字符字面量替换为空格（保留换行与长度）。

    这样库头里“说明性提及禁止宏”的注释不会误报，而真实代码/预处理指令中的
    宏仍然可检出。
    """
    out = []
    i = 0
    n = len(text)
    state = None  # None | "line" | "block" | "string" | "char"
    while i < n:
        ch = text[i]
        nxt = text[i + 1] if i + 1 < n else ""
        if state is None:
            if ch == "/" and nxt == "/":
                state = "line"
                out.append("  ")
                i += 2
                continue
            if ch == "/" and nxt == "*":
                state = "block"
                out.append("  ")
                i += 2
                continue
            if ch == '"':
                state = "string"
                out.append(" ")
                i += 1
                continue
            if ch == "'":
                state = "char"
                out.append(" ")
                i += 1
                continue
            out.append(ch)
            i += 1
        elif state == "line":
            if ch == "\n":
                state = None
                out.append("\n")
            else:
                out.append(" ")
            i += 1
        elif state == "block":
            if ch == "*" and nxt == "/":
                state = None
                out.append("  ")
                i += 2
                continue
            out.append("\n" if ch == "\n" else " ")
            i += 1
        else:  # string / char
            if ch == "\\" and nxt:
                out.append(" ")
                if nxt == "\n":
                    out.append("\n")
                else:
                    out.append(" ")
                i += 2
                continue
            if (state == "string" and ch == '"') or \
               (state == "char" and ch == "'"):
                state = None
                out.append(" ")
                i += 1
                continue
            if ch == "\n":  # 未闭合字符串：按行结束，保持行号
                state = None
                out.append("\n")
                i += 1
                continue
            out.append(" ")
            i += 1
    return "".join(out)


class PortBranchGuard(object):
    def __init__(self, repo):
        self.repo = os.path.abspath(repo)
        self.include_dir = os.path.join(self.repo, "include")
        if not os.path.isdir(self.include_dir):
            raise GuardError("找不到库头目录：%s" % self.include_dir)
        self.violations = []
        self.notes = []
        self.header_count = 0
        self.port_records = []

    # -- A. 库头扫描 -------------------------------------------------------
    def header_files(self):
        out = []
        for root, dirs, files in os.walk(self.include_dir):
            dirs.sort()
            for fn in sorted(files):
                if fn.endswith(HEADER_SUFFIXES):
                    out.append(os.path.join(root, fn))
        return sorted(out)

    def add_violation(self, code, detail, file_rel=None, line=None):
        self.violations.append({
            "code": code,
            "detail": detail,
            "file": file_rel,
            "line": line,
        })

    def scan_headers(self):
        files = self.header_files()
        self.header_count = len(files)
        for path in files:
            rel = os.path.relpath(path, self.repo).replace(os.sep, "/")
            try:
                with open(path, "r", encoding="utf-8", errors="replace") as fh:
                    text = fh.read()
            except OSError as exc:
                raise GuardError("无法读取头文件 %s：%s" % (rel, exc))
            # 逐行扫描 masked 文本（长度/行号与原文一致）。
            masked = mask_noncode(text)
            for idx, line in enumerate(masked.split("\n"), 1):
                if not TOKEN_RE.search(line):
                    continue
                m = DIRECTIVE_RE.match(line)
                context = m.group(1) if m else "code"
                for tm in TOKEN_RE.finditer(line):
                    self.add_violation(
                        "dialect_branch",
                        "库头出现语言标准宏 %s（上下文：%s）——纯 C++98 单标准库"
                        "禁止任何标准分支" % (tm.group(1), context),
                        file_rel=rel, line=idx)

    # -- B. 移植证据（消费方标准记录） -------------------------------------
    def scan_port_evidence(self, port_dir):
        port_dir = os.path.abspath(port_dir)
        if not os.path.isdir(port_dir):
            raise GuardError("--port-dir 不存在：%s" % port_dir)
        reports_dir = os.path.join(port_dir, "reports")
        report_files = []
        if os.path.isdir(reports_dir):
            report_files = sorted(
                os.path.join(reports_dir, fn)
                for fn in os.listdir(reports_dir)
                if fn.endswith(".md") and not fn.startswith("README")
                and not fn.startswith("_"))
        if not report_files:
            self.add_violation(
                "port_report_missing",
                "移植工作区缺 reports/<项目>.md 报告（无法记录消费方标准）")
        for path in report_files:
            rel = os.path.relpath(path, port_dir).replace(os.sep, "/")
            try:
                with open(path, "r", encoding="utf-8", errors="replace") as fh:
                    text = fh.read()
            except OSError as exc:
                raise GuardError("无法读取移植报告 %s：%s" % (rel, exc))
            std_match = CONSUMER_STD_RE.search(text)
            if not std_match:
                self.add_violation(
                    "port_standard_missing",
                    "报告缺「消费方标准 = -std=c++XX」记录（%s）" % rel)
            else:
                self.port_records.append(
                    {"report": rel, "consumer_standard": "-std=c++" +
                     std_match.group(1)})
            if not BRANCH_GREP_RE.search(text):
                self.add_violation(
                    "port_branch_grep_missing",
                    "报告缺「库头分支 grep = 0」记录（%s）" % rel)

        # 构建/测试日志必须记录消费方标准（证明不是按宿主默认标准蒙混）。
        log_files = []
        for sub in ("logs", "evidence"):
            base = os.path.join(port_dir, sub)
            if not os.path.isdir(base):
                continue
            for root, dirs, files in os.walk(base):
                dirs.sort()
                for fn in sorted(files):
                    if fn.endswith((".log", ".out")):
                        log_files.append(os.path.join(root, fn))
        if not log_files:
            self.add_violation(
                "port_log_missing",
                "移植工作区缺构建/测试日志（logs/ 或 evidence/），"
                "无法确认消费方标准被记录")
        else:
            recorded = False
            for path in log_files:
                try:
                    with open(path, "r", encoding="utf-8",
                              errors="replace") as fh:
                        if STD_IN_LOG_RE.search(fh.read()):
                            recorded = True
                            break
                except OSError:
                    continue
            if not recorded:
                self.add_violation(
                    "port_log_standard_missing",
                    "构建/测试日志中未检索到消费方标准（-std=c++XX）记录")
            else:
                self.notes.append(
                    "构建/测试日志已记录消费方标准（%d 个日志文件参与检索）"
                    % len(log_files))

    # -- 汇总输出 ----------------------------------------------------------
    def summary(self):
        return {
            "violations": len(self.violations),
            "headers": self.header_count,
            "port_records": self.port_records,
        }

    def print_report(self):
        s = self.summary()
        print("PORT-BRANCH-GUARD repo=%s headers=%d" %
              (self.repo, s["headers"]))
        for v in self.violations:
            if v["file"]:
                print("VIOLATION rule=%s file=%s:%d %s" %
                      (v["code"], v["file"], v["line"], v["detail"]))
            else:
                print("VIOLATION rule=%s %s" % (v["code"], v["detail"]))
        for note in self.notes:
            print("NOTE: %s" % note)
        for rec in s["port_records"]:
            print("PORT 消费方标准：%s → %s" %
                  (rec["report"], rec["consumer_standard"]))
        print("SUMMARY violations=%d headers=%d port_records=%d" %
              (s["violations"], s["headers"], len(s["port_records"])))
        if s["violations"]:
            print("小结：FAIL（库头零标准分支 / 移植证据检查未通过）"
                  "—— 违规 %d 处，无 allowlist" % s["violations"])
            print("GATE FAIL: %d violation(s)" % s["violations"])
            return 1
        print("小结：PASS（include/ %d 个头文件零语言标准分支"
              "（CXX14_LANG_VERSION/__cplusplus/_MSVC_LANG）；"
              "不允许任何标准切换分支）" % s["headers"])
        print("GATE PASS: 0 violation(s)")
        return 0


# ---------------------------------------------------------------------------
# selftest：合成树正例/反例（证明规则生效、注释不误报、证据缺项必 FAIL）
# ---------------------------------------------------------------------------
def _write(path, text):
    parent = os.path.dirname(path)
    if parent and not os.path.isdir(parent):
        os.makedirs(parent)
    with open(path, "w", encoding="utf-8") as fh:
        fh.write(text)


def _run_guard(repo, port_dir=None):
    guard = PortBranchGuard(repo)
    guard.scan_headers()
    if port_dir:
        guard.scan_port_evidence(port_dir)
    return guard


def _run_port_evidence(port_dir, repo=None):
    """只验证移植证据：用给定 repo（默认主仓）做无害头扫描 + port 证据检查。"""
    guard = PortBranchGuard(repo or DEFAULT_REPO)
    guard.scan_headers()
    guard.scan_port_evidence(port_dir)
    return guard


def selftest():
    checks = []
    tmp = tempfile.mkdtemp(prefix="port-branch-guard-selftest-")

    # 1) 干净头：注释/字符串提及禁用宏不误报；平台宏不是语言标准宏。
    clean_dir = os.path.join(tmp, "clean")
    _write(os.path.join(clean_dir, "include", "cxx14", "clean.hpp"),
           "#ifndef DEMO_CLEAN_HPP\n"
           "#define DEMO_CLEAN_HPP 1\n"
           "// 说明：本库不使用 __cplusplus / _MSVC_LANG / CXX14_LANG_VERSION 分支。\n"
           "/* #if __cplusplus >= 201103L 也不允许（注释示例）。 */\n"
           "static const char *demo_text = \"__cplusplus _MSVC_LANG\";\n"
           "#if defined(CXX14_PLATFORM_POSIX)\n"
           "# define DEMO_POSIX 1\n"
           "#endif\n"
           "#endif\n")
    guard = _run_guard(clean_dir)
    checks.append(("干净头（注释/字符串不误报）",
                   len(guard.violations) == 0,
                   "违规 %d" % len(guard.violations)))

    # 2) 违规头：六种预处理上下文 + 普通代码，全部必须检出。
    bad_dir = os.path.join(tmp, "bad")
    bad_text = ("#if __cplusplus >= 201103L\n"
                "#endif\n"
                "#ifdef _MSVC_LANG\n"
                "#endif\n"
                "#ifndef CXX14_LANG_VERSION\n"
                "#endif\n"
                "#elif defined(__cplusplus)\n"
                "#endif\n"
                "#define CXX14_LANG_VERSION 201103\n"
                "#undef _MSVC_LANG\n"
                "static const long demo_std = __cplusplus;\n")
    _write(os.path.join(bad_dir, "include", "cxx14", "bad.hpp"), bad_text)
    guard = _run_guard(bad_dir)
    got_tokens = sorted(set(v["detail"].split("语言标准宏 ")[1].split("（")[0]
                            for v in guard.violations))
    got_contexts = sorted(set(re.search(r"上下文：(\w+)", v["detail"]).group(1)
                              for v in guard.violations))
    checks.append(("违规头全部检出（7 处）",
                   len(guard.violations) == 7,
                   "违规 %d（tokens=%s）" % (len(guard.violations), got_tokens)))
    checks.append(("三种禁用宏全部识别",
                   got_tokens == sorted(FORBIDDEN_TOKENS),
                   "tokens=%s" % got_tokens))
    checks.append(("预处理上下文分类正确",
                   got_contexts == ["code", "define", "elif", "if", "ifdef",
                                    "ifndef", "undef"],
                   "contexts=%s" % got_contexts))

    # 3) 非头文件中的宏不参与库头扫描（README/CMakeLists 不算头）。
    mixed_dir = os.path.join(tmp, "mixed")
    os.makedirs(os.path.join(mixed_dir, "include", "cxx14"))
    _write(os.path.join(mixed_dir, "include", "cxx14", "README.md"),
           "文档可以提及 __cplusplus（不是头文件）\n")
    _write(os.path.join(mixed_dir, "include", "cxx14", "clean.hpp"),
           "#ifndef CLEAN_HPP\n#define CLEAN_HPP 1\n#endif\n")
    guard = _run_guard(mixed_dir)
    checks.append(("库头扫描只认头文件扩展名",
                   len(guard.violations) == 0 and guard.header_count == 1,
                   "headers=%d 违规=%d" % (guard.header_count,
                                          len(guard.violations))))

    # 4) 移植证据正例：报告两行必填 + 日志记录消费方标准 → PASS。
    good_port = os.path.join(tmp, "good-port")
    _write(os.path.join(good_port, "reports", "cpp-sort.md"),
           "# cpp-sort 移植报告\n\n"
           "- 消费方标准 = -std=c++14\n"
           "- 库头分支 grep = 0（port_branch_guard violations=0）\n")
    _write(os.path.join(good_port, "logs", "cpp-sort-build.log"),
           "$ g++ -std=c++14 -I lib-include ... && ctest\n"
           "100% tests passed, 0 tests failed out of 1356\n")
    guard = _run_port_evidence(good_port)
    checks.append(("移植证据正例（标准+分支 grep+日志）",
                   len(guard.violations) == 0 and
                   len(guard.port_records) == 1,
                   "违规 %d records=%d" % (len(guard.violations),
                                           len(guard.port_records))))

    # 5) 移植证据反例：缺“消费方标准”“库头分支 grep”两行 + 缺日志 → FAIL。
    bad_port = os.path.join(tmp, "bad-port")
    _write(os.path.join(bad_port, "reports", "range-v3.md"),
           "# range-v3 移植报告\n\n- 只有结论，没有标准与分支 grep 记录\n")
    guard = _run_port_evidence(bad_port)
    codes = sorted(set(v["code"] for v in guard.violations))
    checks.append(("缺必填记录的移植报告必 FAIL",
                   codes == ["port_branch_grep_missing",
                             "port_log_missing", "port_standard_missing"],
                   "codes=%s" % codes))

    # 6) 日志有记录但无 -std=c++XX → 必须 FAIL（防“宿主默认标准”假绿）。
    bad_log_port = os.path.join(tmp, "bad-log-port")
    _write(os.path.join(bad_log_port, "reports", "cq.md"),
           "- 消费方标准 = -std=c++11\n- 库头分支 grep = 0\n")
    _write(os.path.join(bad_log_port, "logs", "build.log"),
           "$ cmake --build . && ctest\n")
    guard = _run_port_evidence(bad_log_port)
    codes = sorted(set(v["code"] for v in guard.violations))
    checks.append(("日志未记录消费方标准必 FAIL",
                   codes == ["port_log_standard_missing"] if codes else False,
                   "codes=%s" % codes))

    # 7) 主仓真实树扫描：include/ 零标准分支（基线的关键事实）。
    repo_guard = None
    try:
        repo_guard = _run_guard(DEFAULT_REPO)
    except GuardError as exc:
        checks.append(("主仓 include/ 可扫描", False, str(exc)))
    if repo_guard is not None:
        checks.append(("主仓 include/ 零标准分支",
                       len(repo_guard.violations) == 0,
                       "违规 %d（headers=%d）" % (len(repo_guard.violations),
                                                 repo_guard.header_count)))

    failed = [c for c in checks if not c[1]]
    for name, ok, detail in checks:
        print("[selftest] %-44s %s  %s" %
              (name, "PASS" if ok else "FAIL", detail))
    if failed:
        print("SELFTEST FAIL: %d/%d 失败" % (len(failed), len(checks)))
        return 1
    print("SELFTEST PASS: %d/%d 用例通过（正例 + 反例 + 主仓库头零分支）" %
          (len(checks), len(checks)))
    return 0


# ---------------------------------------------------------------------------
def main(argv):
    ap = argparse.ArgumentParser(
        description="移植验证门禁：库头零标准分支 + 消费方标准记录（无豁免参数）")
    ap.add_argument("--repo", default=DEFAULT_REPO,
                    help="仓库根目录（默认自动推导）")
    ap.add_argument("--port-dir", default=None,
                    help="移植工作区（reports/ + logs|evidence/）证据检查（可选）")
    ap.add_argument("--json", default="", help="结果 JSON 输出路径（可选）")
    ap.add_argument("--gate", action="store_true",
                    help="门禁模式：有任一违规 exit 1（默认行为相同）")
    ap.add_argument("--selftest", action="store_true",
                    help="运行合成树正例/反例 selftest")
    args = ap.parse_args(argv)

    if args.selftest:
        return selftest()

    try:
        guard = PortBranchGuard(args.repo)
        guard.scan_headers()
        if args.port_dir:
            guard.scan_port_evidence(args.port_dir)
    except GuardError as exc:
        print("PORT-BRANCH-GUARD ERROR: %s" % exc, file=sys.stderr)
        return 2
    except OSError as exc:
        print("PORT-BRANCH-GUARD ERROR: %s" % exc, file=sys.stderr)
        return 2

    rc = guard.print_report()
    if args.json:
        try:
            with open(args.json, "w", encoding="utf-8") as fh:
                json.dump({
                    "repo": guard.repo,
                    "headers": guard.header_count,
                    "violations": guard.violations,
                    "port_records": guard.port_records,
                    "notes": guard.notes,
                }, fh, ensure_ascii=False, indent=2)
        except OSError as exc:
            print("PORT-BRANCH-GUARD ERROR: 无法写 JSON %s：%s"
                  % (args.json, exc), file=sys.stderr)
            return 2
    return rc


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
